# Stage FUNCTIONAL pass 5 — measured C variants

Apply each numbered hand trial independently to `e16f128e1801c9a2deb367fc1b880dd67e1d041f`. Zero-context hunks show only project-authored C. The hard log gives the BASE comparison for each row. Figures below compare against the reference function and give differing listing lines, score, and built/expected bytes. The unchanged-codegen label compares the function with compiled BASE C and identifies the build context. Later sections specify the starting C for plain-form checks and search outputs.

Six st17 measurements used the [shared ring definitions](#shared-st17-ring-definitions) in the same translation unit. Four reference scores changed with those neighbors. Each hand entry that used later enclosing source names the exact commit. To reproduce it, apply the candidate edits by function and declaration name at that revision.

## P122 · Stg_watch_update

Source `src/ovl/st14/stage_objects.c`.

### P122-typed-entry

Name the translated current row alongside its original segment-preserving address, reducing repeated address-to-pointer conversions.

105 lines / 3746 score / 1216/1216 bytes. Private single-function link 105 lines / 3746 score / 1216/1216 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -128,0 +129 @@
+    StgWatch *ent = PS1_P(StgWatch, entry_addr);
@@ -131 +132 @@
-    if (PS1_P(StgWatch, entry_addr)->end != -1) {
+    if (ent->end != -1) {
@@ -133,5 +134,5 @@
-            if (PS1_P(StgWatch, entry_addr)->key != (s8)((u8 *)watch_fields)[8]) { /* PS1-layout */
-                u32 dx = (D_800B51C4[0] >> 9) - PS1_P(StgWatch, entry_addr)->x;
-                u32 dz = (D_800B51C8[0] >> 9) - PS1_P(StgWatch, entry_addr)->z;
-
-                if (dx < PS1_P(StgWatch, entry_addr)->w && dz < PS1_P(StgWatch, entry_addr)->h) {
+            if (ent->key != (s8)((u8 *)watch_fields)[8]) { /* PS1-layout */
+                u32 dx = (D_800B51C4[0] >> 9) - ent->x;
+                u32 dz = (D_800B51C8[0] >> 9) - ent->z;
+
+                if (dx < ent->w && dz < ent->h) {
@@ -176 +177 @@
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
+                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
@@ -220 +221 @@
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
+                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
@@ -228 +229,2 @@
-        } while (PS1_P(StgWatch, entry_addr)->end != -1);
+            ent = PS1_P(StgWatch, entry_addr);
+        } while (ent->end != -1);
```

## P123 · Stg_init_entry_object

Source `src/ovl/st14/stage_objects.c`.

### P123-rotation-pair

Retain the upper halves of the initialized words while clearing their lower rotation lanes through the declared fields.

47 lines / 1215 score / 1104/1084 bytes. Private single-function link 47 lines / 1215 score / 1104/1084 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -566,2 +566,2 @@
-    *(s16 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
-    *(s16 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
+    obj->f30 &= 0xffff0000u; /* PS1-layout */
+    obj->f34 &= 0xffff0000u; /* PS1-layout */
```

### P123-registered-halfwords

Use registered partial-word stores for the three rotation lanes and the registered high-half read for yaw.

2 lines / 20 score / 1084/1084 bytes. Private single-function link 2 lines / 20 score / 1084/1084 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -566,2 +566,2 @@
-    *(s16 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
-    *(s16 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 0, 0); /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f34, 0, 0); /* PS1-layout */
@@ -569 +569 @@
-    *(s16 *)((u8 *)obj + 0x32) = (s32)((u32)obj->f0F << 0x18) >> 0x14; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 1, (s32)((u32)obj->f0F << 0x18) >> 0x14); /* PS1-layout */
@@ -606 +606 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(obj->f30) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -630 +630 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(obj->f30) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
```

### P123-matrix-translation

Address the three-word translation subarray of the matrix passed to RotMatrixYXZ. Read yaw from the high half of its second word and use its first word for the ground coordinate.

0 lines / 0 score / 1084/1084 bytes. Private single-function link 0 lines / 0 score / 1084/1084 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -543 +543 @@
-    u8 *p2c;
+    s32 *translation;
@@ -566,2 +566,2 @@
-    *(s16 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
-    *(s16 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 0, 0); /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f34, 0, 0); /* PS1-layout */
@@ -569 +569 @@
-    *(s16 *)((u8 *)obj + 0x32) = (s32)((u32)obj->f0F << 0x18) >> 0x14; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 1, (s32)((u32)obj->f0F << 0x18) >> 0x14); /* PS1-layout */
@@ -572 +572 @@
-    p2c = (u8 *)obj + 0x2C; /* PS1-layout: f2C and the halfword at +0x32 */
+    translation = ((MATRIX *)((u8 *)obj + 0x18))->t; /* PS1-layout: f2C and the halfword at +0x32 */
@@ -606 +606 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -630 +630 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -634 +634 @@
-                *(u32 *)p2c = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
+                translation[0] = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
@@ -662 +662 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -666 +666 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -669 +669 @@
-            *(u32 *)p2c = obj->f38.y;
+            translation[0] = obj->f38.y;
```

### P123-single-height

Store the selected global height directly to its declared halfword and eliminate the unexplained narrow duplicate.

6 lines / 240 score / 1084/1084 bytes. Private single-function link 6 lines / 240 score / 1084/1084 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -543 +543 @@
-    u8 *p2c;
+    s32 *translation;
@@ -566,2 +566,2 @@
-    *(s16 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
-    *(s16 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 0, 0); /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f34, 0, 0); /* PS1-layout */
@@ -569 +569 @@
-    *(s16 *)((u8 *)obj + 0x32) = (s32)((u32)obj->f0F << 0x18) >> 0x14; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 1, (s32)((u32)obj->f0F << 0x18) >> 0x14); /* PS1-layout */
@@ -572 +572 @@
-    p2c = (u8 *)obj + 0x2C; /* PS1-layout: f2C and the halfword at +0x32 */
+    translation = ((MATRIX *)((u8 *)obj + 0x18))->t; /* PS1-layout: f2C and the halfword at +0x32 */
@@ -606 +606 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -630 +630 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -634 +634 @@
-                *(u32 *)p2c = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
+                translation[0] = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
@@ -662 +662 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -666 +666 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -669 +669 @@
-            *(u32 *)p2c = obj->f38.y;
+            translation[0] = obj->f38.y;
@@ -671 +671 @@
-            w2 = v;
+
@@ -673 +673 @@
-                obj->f38.y = w2;
+                obj->f38.y = v;
```

### P123-selected-height

Use one local of the source and destination height type for the branch and the store.

6 lines / 620 score / 1084/1084 bytes. Private single-function link 6 lines / 620 score / 1084/1084 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -543 +543 @@
-    u8 *p2c;
+    s32 *translation;
@@ -545 +545 @@
-    s32 v;
+    s16 v;
@@ -566,2 +566,2 @@
-    *(s16 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
-    *(s16 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 0, 0); /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f34, 0, 0); /* PS1-layout */
@@ -569 +569 @@
-    *(s16 *)((u8 *)obj + 0x32) = (s32)((u32)obj->f0F << 0x18) >> 0x14; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 1, (s32)((u32)obj->f0F << 0x18) >> 0x14); /* PS1-layout */
@@ -572 +572 @@
-    p2c = (u8 *)obj + 0x2C; /* PS1-layout: f2C and the halfword at +0x32 */
+    translation = ((MATRIX *)((u8 *)obj + 0x18))->t; /* PS1-layout: f2C and the halfword at +0x32 */
@@ -606 +606 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -630 +630 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -634 +634 @@
-                *(u32 *)p2c = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
+                translation[0] = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
@@ -662 +662 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -666 +666 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -669 +669 @@
-            *(u32 *)p2c = obj->f38.y;
+            translation[0] = obj->f38.y;
@@ -671 +671 @@
-            w2 = v;
+
@@ -673 +673 @@
-                obj->f38.y = w2;
+                obj->f38.y = v;
```

### P123-branch-heights

Select each height in its own branch and test and store the loaded halfword, reusing the existing height local.

31 lines / 1307 score / 1100/1084 bytes. Private single-function link 31 lines / 1307 score / 1100/1084 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -543 +543 @@
-    u8 *p2c;
+    s32 *translation;
@@ -545,2 +545 @@
-    s32 v;
-    s16 w2; /* matching form: narrow copy of v for the halfword store, which keeps the load sign-extended and the store from a second register */
+
@@ -566,2 +565,2 @@
-    *(s16 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
-    *(s16 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 0, 0); /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f34, 0, 0); /* PS1-layout */
@@ -569 +568 @@
-    *(s16 *)((u8 *)obj + 0x32) = (s32)((u32)obj->f0F << 0x18) >> 0x14; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 1, (s32)((u32)obj->f0F << 0x18) >> 0x14); /* PS1-layout */
@@ -572 +571 @@
-    p2c = (u8 *)obj + 0x2C; /* PS1-layout: f2C and the halfword at +0x32 */
+    translation = ((MATRIX *)((u8 *)obj + 0x18))->t; /* PS1-layout: f2C and the halfword at +0x32 */
@@ -606 +605 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -630 +629 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -634 +633 @@
-                *(u32 *)p2c = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
+                translation[0] = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
@@ -662 +661 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -666 +665 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -669,6 +668,13 @@
-            *(u32 *)p2c = obj->f38.y;
-            v = (obj->f0B == 0) ? D_800C1CA6 : D_800C1CA8;
-            w2 = v;
-            if (v != 0) {
-                obj->f38.y = w2;
-                obj->f05 = (obj->f05 & 0xF0) | 2;
+            translation[0] = obj->f38.y;
+            if (obj->f0B == 0) {
+                w = D_800C1CA6;
+                if (w != 0) {
+                    obj->f38.y = w;
+                    obj->f05 = (obj->f05 & 0xF0) | 2;
+                }
+            } else {
+                w = D_800C1CA8;
+                if (w != 0) {
+                    obj->f38.y = w;
+                    obj->f05 = (obj->f05 & 0xF0) | 2;
+                }
```

### P123-selected-source

Choose the source halfword by address and load it once for the condition and store.

35 lines / 1726 score / 1080/1084 bytes. Private single-function link 35 lines / 1726 score / 1080/1084 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -543 +543 @@
-    u8 *p2c;
+    s32 *translation;
@@ -545,2 +545 @@
-    s32 v;
-    s16 w2; /* matching form: narrow copy of v for the halfword store, which keeps the load sign-extended and the store from a second register */
+    const s16 *source;
@@ -566,2 +565,2 @@
-    *(s16 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
-    *(s16 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 0, 0); /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f34, 0, 0); /* PS1-layout */
@@ -569 +568 @@
-    *(s16 *)((u8 *)obj + 0x32) = (s32)((u32)obj->f0F << 0x18) >> 0x14; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 1, (s32)((u32)obj->f0F << 0x18) >> 0x14); /* PS1-layout */
@@ -572 +571 @@
-    p2c = (u8 *)obj + 0x2C; /* PS1-layout: f2C and the halfword at +0x32 */
+    translation = ((MATRIX *)((u8 *)obj + 0x18))->t; /* PS1-layout: f2C and the halfword at +0x32 */
@@ -606 +605 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -630 +629 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -634 +633 @@
-                *(u32 *)p2c = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
+                translation[0] = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
@@ -662 +661 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -666 +665 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -669,5 +668,5 @@
-            *(u32 *)p2c = obj->f38.y;
-            v = (obj->f0B == 0) ? D_800C1CA6 : D_800C1CA8;
-            w2 = v;
-            if (v != 0) {
-                obj->f38.y = w2;
+            translation[0] = obj->f38.y;
+            source = obj->f0B == 0 ? &D_800C1CA6 : &D_800C1CA8;
+            w = *source;
+            if (w != 0) {
+                obj->f38.y = w;
```

### P123-sign-tested-height

Test the selected height at the signed width of the source and destination without an independent copy.

6 lines / 240 score / 1084/1084 bytes. Private single-function link 6 lines / 240 score / 1084/1084 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -543 +543 @@
-    u8 *p2c;
+    s32 *translation;
@@ -545,2 +545 @@
-    s32 v;
-    s16 w2; /* matching form: narrow copy of v for the halfword store, which keeps the load sign-extended and the store from a second register */
+    s32 height;
@@ -566,2 +565,2 @@
-    *(s16 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
-    *(s16 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 0, 0); /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f34, 0, 0); /* PS1-layout */
@@ -569 +568 @@
-    *(s16 *)((u8 *)obj + 0x32) = (s32)((u32)obj->f0F << 0x18) >> 0x14; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 1, (s32)((u32)obj->f0F << 0x18) >> 0x14); /* PS1-layout */
@@ -572 +571 @@
-    p2c = (u8 *)obj + 0x2C; /* PS1-layout: f2C and the halfword at +0x32 */
+    translation = ((MATRIX *)((u8 *)obj + 0x18))->t; /* PS1-layout: f2C and the halfword at +0x32 */
@@ -606 +605 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -630 +629 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -634 +633 @@
-                *(u32 *)p2c = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
+                translation[0] = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
@@ -662 +661 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -666 +665 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -669,5 +668,4 @@
-            *(u32 *)p2c = obj->f38.y;
-            v = (obj->f0B == 0) ? D_800C1CA6 : D_800C1CA8;
-            w2 = v;
-            if (v != 0) {
-                obj->f38.y = w2;
+            translation[0] = obj->f38.y;
+            height = obj->f0B == 0 ? D_800C1CA6 : D_800C1CA8;
+            if ((s16)height != 0) {
+                obj->f38.y = height;
```

### P123-common-height

Use the existing height variable on both the default and selected-height paths.

16 lines / 1025 score / 1088/1084 bytes. Private single-function link 16 lines / 1025 score / 1088/1084 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -543 +543 @@
-    u8 *p2c;
+    s32 *translation;
@@ -545,2 +545 @@
-    s32 v;
-    s16 w2; /* matching form: narrow copy of v for the halfword store, which keeps the load sign-extended and the store from a second register */
+
@@ -566,2 +565,2 @@
-    *(s16 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
-    *(s16 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 0, 0); /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f34, 0, 0); /* PS1-layout */
@@ -569 +568 @@
-    *(s16 *)((u8 *)obj + 0x32) = (s32)((u32)obj->f0F << 0x18) >> 0x14; /* PS1-layout */
+    PS1_SET_WORD_HALF(obj->f30, 1, (s32)((u32)obj->f0F << 0x18) >> 0x14); /* PS1-layout */
@@ -572 +571 @@
-    p2c = (u8 *)obj + 0x2C; /* PS1-layout: f2C and the halfword at +0x32 */
+    translation = ((MATRIX *)((u8 *)obj + 0x18))->t; /* PS1-layout: f2C and the halfword at +0x32 */
@@ -606 +605 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -630 +629 @@
-                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
+                pl->rot.y = (PS1_GET_WORD_HI_U16(translation[1]) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
@@ -634 +633 @@
-                *(u32 *)p2c = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
+                translation[0] = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
@@ -662 +661 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -666 +665 @@
-                *(u32 *)p2c = obj->f38.y;
+                translation[0] = obj->f38.y;
@@ -669,5 +668,5 @@
-            *(u32 *)p2c = obj->f38.y;
-            v = (obj->f0B == 0) ? D_800C1CA6 : D_800C1CA8;
-            w2 = v;
-            if (v != 0) {
-                obj->f38.y = w2;
+            translation[0] = obj->f38.y;
+            if (obj->f0B == 0) w = D_800C1CA6;
+            else w = D_800C1CA8;
+            if (w != 0) {
+                obj->f38.y = w;
```

## P124 · Stg_row_spawn_walk

Source `src/ovl/st14/stage_objects.c`.

### P124-wide-boolean

Use an int latch for the boolean that lives only in s2.

15 lines / 1585 score / 688/700 bytes. Private single-function link 15 lines / 1585 score / 688/700 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -1662 +1662 @@
-    s8 skip = 0; /* a 0x20 row inherits it; other kinds clear it on entry, and a 0x60 row may set it again */
+    s32 skip = 0; /* a 0x20 row inherits it; other kinds clear it on entry, and a 0x60 row may set it again */
```

### P124-enum-latch

Express the two-state row latch as a native enum and use equality with its skip state.

26 lines / 2530 score / 700/700 bytes. Private single-function link 26 lines / 2530 score / 700/700 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -1662 +1662 @@
-    s8 skip = 0; /* a 0x20 row inherits it; other kinds clear it on entry, and a 0x60 row may set it again */
+    enum { SPAWN, SKIP } skip = SPAWN; /* a 0x20 row inherits it; other kinds clear it on entry, and a 0x60 row may set it again */
@@ -1669,3 +1669,3 @@
-                skip = 1;
-            }
-            if (skip != 0) {
+                skip = SKIP;
+            }
+            if (skip == SKIP) {
@@ -1697 +1697 @@
-            skip = 0;
+            skip = SPAWN;
@@ -1704 +1704 @@
-                            skip = 1;
+                            skip = SKIP;
@@ -1708 +1708 @@
-                if (skip != 0) {
+                if (skip == SKIP) {
```

### P124-native-predicate

Assign the normalized flag predicate directly in both selector branches and retain it across rows as a native boolean.

18 lines / 1980 score / 672/700 bytes. Private single-function link 18 lines / 1980 score / 672/700 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -1662 +1662 @@
-    s8 skip = 0; /* a 0x20 row inherits it; other kinds clear it on entry, and a 0x60 row may set it again */
+    int skip = 0; /* a 0x20 row inherits it; other kinds clear it on entry, and a 0x60 row may set it again */
@@ -1703,3 +1703 @@
-                        if (Sce_flag_test(flags->f4) != 0) {
-                            skip = 1;
-                        }
+                        skip = Sce_flag_test(flags->f4) != 0;
```

### P124-word-mask

Use one unsigned word state and conditionally set it in either flag branch.

15 lines / 1585 score / 688/700 bytes. Private single-function link 15 lines / 1585 score / 688/700 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -1662 +1662 @@
-    s8 skip = 0; /* a 0x20 row inherits it; other kinds clear it on entry, and a 0x60 row may set it again */
+    unsigned int skip = 0; /* a 0x20 row inherits it; other kinds clear it on entry, and a 0x60 row may set it again */
@@ -1701 +1701 @@
-                        skip = Sce_flag_test(flags->f0) != 0;
+                        if (Sce_flag_test(flags->f0)) skip = 1;
```

## P126 · Stg_fx_sparks_update

Source `src/ovl/st14/stage_objects.c`.

### P126-slot-cursor

Use the real advancing spark-slot pointer for every member and leave the index to count four iterations.

132 lines / 7201 score / 888/864 bytes. Private single-function link 132 lines / 7201 score / 888/864 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -2498,4 +2498,4 @@
-    for (i = 0; i < 4; i++) {
-        if (ents[i].f2 == 0) {
-            s32 angle = (s16)((u32)ents[i].f1 << 8);
-            s32 yaw = ents[i].f0 << 7;
+    for (i = 0; i < 4; i++, ents++) {
+        if (ents->f2 == 0) {
+            s32 angle = (s16)((u32)ents->f1 << 8);
+            s32 yaw = ents->f0 << 7;
@@ -2507,2 +2507,2 @@
-            radial = (rsin(angle) * ents[i].f6) >> 12;
-            height = (rcos(angle) * ents[i].f6) >> 12;
+            radial = (rsin(angle) * ents->f6) >> 12;
+            height = (rcos(angle) * ents->f6) >> 12;
@@ -2512,2 +2512,2 @@
-            radial = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            height = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
+            radial = (rsin(angle) * (ents->f6 + ents->f3)) >> 12;
+            height = (rcos(angle) * (ents->f6 + ents->f3)) >> 12;
@@ -2517 +2517 @@
-            brightness = ents[i].f6 >= 24 ? 16 : ents[i].f6 - 8;
+            brightness = ents->f6 >= 24 ? 16 : ents->f6 - 8;
@@ -2525,10 +2525,10 @@
-            if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents[i].f4 != 2)
-                ents[i].f4--;
-            ents[i].f6 -= ents[i].f4;
-            if (ents[i].f6 < 8) {
-                ents[i].f0 = rand() & 0x1f;
-                ents[i].f1 = rand() & 0x0f;
-                ents[i].f2 = (rand() & 0x3f) + 1;
-                ents[i].f3 = D_80115A64[effect->f03].val + (rand() & 0x1f);
-                ents[i].f4 = D_80115A64[effect->f03].h2;
-                ents[i].f6 = D_80115A64[effect->f03].h4 + (rand() & 0x3f);
+            if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents->f4 != 2)
+                ents->f4--;
+            ents->f6 -= ents->f4;
+            if (ents->f6 < 8) {
+                ents->f0 = rand() & 0x1f;
+                ents->f1 = rand() & 0x0f;
+                ents->f2 = (rand() & 0x3f) + 1;
+                ents->f3 = D_80115A64[effect->f03].val + (rand() & 0x1f);
+                ents->f4 = D_80115A64[effect->f03].h2;
+                ents->f6 = D_80115A64[effect->f03].h4 + (rand() & 0x3f);
@@ -2537 +2537 @@
-            ents[i].f2--;
+            ents->f2--;
```

### P126-coordinate-arguments

Overlay each complete eight-byte coordinate with the by-value argument that consumes it. The caller leaves both pad lanes unwritten on console and the callee ignores them.

69 lines / 3610 score / 808/864 bytes. Private single-function link 69 lines / 3610 score / 808/864 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -2503 +2503 @@
-            SVECTOR p0, p1;
+            union { SVECTOR coordinates; StgSparkPt argument; } p0, p1;
@@ -2509,3 +2509,5 @@
-            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p0.vy = owner->f38.y + height;
+            PS1_RESIDUE(p0.coordinates.pad);
+            PS1_RESIDUE(p1.coordinates.pad);
+            p0.coordinates.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
+            p0.coordinates.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p0.coordinates.vy = owner->f38.y + height;
@@ -2514,3 +2516,3 @@
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            p1.coordinates.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
+            p1.coordinates.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p1.coordinates.vy = owner->f38.y + height;
@@ -2518,7 +2520 @@
-            {
-                /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
-                 * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
-                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
-                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
-                Stg_fx_spark_line(end, start, brightness);
-            }
+            Stg_fx_spark_line(p0.argument, p1.argument, brightness);
```

### P126-initialized-arguments

Compare the same two by-value coordinate records with both unused high halfwords initialized to zero on every build.

70 lines / 3865 score / 816/864 bytes. Private single-function link 70 lines / 3865 score / 816/864 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -2503 +2503 @@
-            SVECTOR p0, p1;
+            union { SVECTOR coordinates; StgSparkPt argument; } p0, p1;
@@ -2509,3 +2509,5 @@
-            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p0.vy = owner->f38.y + height;
+            p0.coordinates.pad = 0;
+            p1.coordinates.pad = 0;
+            p0.coordinates.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
+            p0.coordinates.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p0.coordinates.vy = owner->f38.y + height;
@@ -2514,3 +2516,3 @@
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            p1.coordinates.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
+            p1.coordinates.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p1.coordinates.vy = owner->f38.y + height;
@@ -2518,7 +2520 @@
-            {
-                /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
-                 * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
-                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
-                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
-                Stg_fx_spark_line(end, start, brightness);
-            }
+            Stg_fx_spark_line(p0.argument, p1.argument, brightness);
```

## P128 · Stg_actor_init

Source `src/ovl/st14/interactive_and_patrol_actors.c`.

### P128-split-scale-and-life

Apply the sibling initialization analysis from P154. Track the real descriptor lifetime and use separate halfword scale stores.

14 lines / 270 score / 300/300 bytes. Private single-function link 10 lines / 250 score / 300/300 bytes.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1910,4 +1910,7 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    s32 life;
+
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -1925,0 +1929 @@
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -1927,2 +1931,2 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
@@ -1930,4 +1934,4 @@
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
```

### P128-descriptor-then-scale

Control for the already-registered word write in the st14 sibling when using the separated life and scale initialization.

14 lines / 270 score / 300/300 bytes. Private single-function link 10 lines / 250 score / 300/300 bytes.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1910,4 +1910,7 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    s32 life;
+
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -1925,0 +1929 @@
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -1927,2 +1931,2 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
@@ -1930,4 +1934,4 @@
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
```

## P129 · St14_step_walk_and_turn

Source `src/ovl/st14/boss_and_lake_group.c`.

### P129-reverse-products

Reverse the two interpolation terms to change which product remains live in LO.

60 lines / 1330 score / 1084/1076 bytes. Private single-function link 60 lines / 1330 score / 1084/1076 bytes.

```diff
--- src/ovl/st14/boss_and_lake_group.c
+++ src/ovl/st14/boss_and_lake_group.c
@@ -241 +241 @@
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        rec->f56 = ((group->fA - (s16)group->f8) * group->f3A + (s16)group->f8 * group->f38) / group->fA;
@@ -272 +272 @@
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        rec->f56 = ((group->fA - (s16)group->f8) * group->f3A + (s16)group->f8 * group->f38) / group->fA;
```

### P129-weighted-heading

Give the weighted heading one accumulator and add the other endpoint product before the signed divide.

34 lines / 250 score / 1076/1076 bytes. Private single-function link 34 lines / 250 score / 1076/1076 bytes.

```diff
--- src/ovl/st14/boss_and_lake_group.c
+++ src/ovl/st14/boss_and_lake_group.c
@@ -241 +241,5 @@
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        {
+            s32 heading = (s16)group->f8 * group->f38;
+            heading += (group->fA - (s16)group->f8) * group->f3A;
+            rec->f56 = heading / group->fA;
+        }
@@ -272 +276,5 @@
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        {
+            s32 heading = (s16)group->f8 * group->f38;
+            heading += (group->fA - (s16)group->f8) * group->f3A;
+            rec->f56 = heading / group->fA;
+        }
```

### P129-weighted-modulo

Compute the interpolated numerator in modulo-word arithmetic, then use the signed quotient. Replace the cast word clear with the registered store to the two halfword fields.

4 lines / 20 score / 1076/1076 bytes. Private single-function link 4 lines / 20 score / 1076/1076 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st14/boss_and_lake_group.c
+++ src/ovl/st14/boss_and_lake_group.c
@@ -241 +241 @@
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        rec->f56 = (s32)((u32)((s16)group->f8 * group->f38) + (u32)(group->fA - (s16)group->f8) * group->f3A) / group->fA;
@@ -272 +272 @@
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        rec->f56 = (s32)((u32)((s16)group->f8 * group->f38) + (u32)(group->fA - (s16)group->f8) * group->f3A) / group->fA;
@@ -315 +315 @@
-            *(u32 *)((u8 *)rec + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
+            PS1_SET_HALF_PAIR(rec->f48, rec->f4A, 0, 0);
```

### P129-weighted-endpoint

Keep each endpoint contribution distinct from the remaining and elapsed frame counts. Replace the cast word clear with the registered store to the two halfword fields.

4 lines / 20 score / 1076/1076 bytes. Private single-function link 4 lines / 20 score / 1076/1076 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st14/boss_and_lake_group.c
+++ src/ovl/st14/boss_and_lake_group.c
@@ -241 +241,7 @@
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        {
+            s32 remaining = (s16)group->f8;
+            s32 elapsed = group->fA - remaining;
+            u32 from = remaining * group->f38;
+            u32 to = (u32)elapsed * group->f3A;
+            rec->f56 = (s32)(from + to) / group->fA;
+        }
@@ -272 +278,7 @@
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        {
+            s32 remaining = (s16)group->f8;
+            s32 elapsed = group->fA - remaining;
+            u32 from = remaining * group->f38;
+            u32 to = (u32)elapsed * group->f3A;
+            rec->f56 = (s32)(from + to) / group->fA;
+        }
@@ -315 +327 @@
-            *(u32 *)((u8 *)rec + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
+            PS1_SET_HALF_PAIR(rec->f48, rec->f4A, 0, 0);
```

### P129-weighted-duration

Read the shared duration once for the elapsed multiplier and signed divisor. Replace the cast word clear with the registered store to the two halfword fields.

60 lines / 1330 score / 1084/1076 bytes. Private single-function link 60 lines / 1330 score / 1084/1076 bytes.

```diff
--- src/ovl/st14/boss_and_lake_group.c
+++ src/ovl/st14/boss_and_lake_group.c
@@ -241 +241,6 @@
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        {
+            s32 remaining = (s16)group->f8;
+            s32 duration = group->fA;
+            s32 to = (s32)((u32)(duration - remaining) * group->f3A);
+            rec->f56 = (s32)((u32)(remaining * group->f38) + to) / duration;
+        }
@@ -272 +277,6 @@
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        {
+            s32 remaining = (s16)group->f8;
+            s32 duration = group->fA;
+            s32 to = (s32)((u32)(duration - remaining) * group->f3A);
+            rec->f56 = (s32)((u32)(remaining * group->f38) + to) / duration;
+        }
@@ -315 +325 @@
-            *(u32 *)((u8 *)rec + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
+            PS1_SET_HALF_PAIR(rec->f48, rec->f4A, 0, 0);
```

## P130 · St14_spawn_crossing_fx

Source `src/ovl/st14/boss_and_lake_group.c`.

### P130-saved-position

Retain the source position subobject across allocation for the coordinate loads and audio call, inspecting the prologue before the shared tail.

25 lines / 1849 score / 160/112 bytes. Private single-function link 25 lines / 1849 score / 160/112 bytes.

```diff
--- src/ovl/st14/boss_and_lake_group.c
+++ src/ovl/st14/boss_and_lake_group.c
@@ -602,0 +603 @@
+    StgPos *position = &rec->pos;
@@ -615,4 +616,4 @@
-        fx->f38.y = (u16)rec->pos.y - 0x80;
-        fx->f38.z = rec->pos.z;
-    }
-    func_8001A050((arg & 1) ? 0x195 : 0x192, &rec->pos);
+        fx->f38.y = (u16)position->y - 0x80;
+        fx->f38.z = position->z;
+    }
+    func_8001A050((arg & 1) ? 0x195 : 0x192, position);
```

## P135 · St17_cursor_effect_start

Source `src/ovl/st17/orbit_actor.c`.

### P135-cursor-array

Walk the four real output slots through one cursor to target s2 formation and increment.

21 lines / 946 score / 264/280 bytes. Private single-function link 21 lines / 946 score / 264/280 bytes.

```diff
--- src/ovl/st17/orbit_actor.c
+++ src/ovl/st17/orbit_actor.c
@@ -1334 +1334 @@
-    StgCursorFx *cursor;
+    u32 *effect_slot;
@@ -1343 +1343 @@
-    cursor = (StgCursorFx *)((u8 *)obj + 0x4E0); /* PS1-layout */
+    effect_slot = ((StgCursorFx *)((u8 *)obj + 0x4E0))->fx; /* PS1-layout */
@@ -1347 +1347 @@
-        cursor->fx[i] = PS1_A(Stg_particle_emitter_spawn_warmed(point, 0x80, 1, 0x10, -8, 0));
+        *effect_slot++ = PS1_A(Stg_particle_emitter_spawn_warmed(point, 0x80, 1, 0x10, -8, 0));
```

## P137 · Stg_ring_rows_emit_expand

Source `src/ovl/st17/point_actors_shots.c`.

### P137-row-cursor

Walk one typed table row per iteration alongside the counter, replacing repeated base-plus-row-size expressions.

119 lines / 6442 score / 652/668 bytes. Private single-function link 119 lines / 6442 score / 652/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2852 +2852,2 @@
-    for (i = 0; i < 24; i++) {
+    StgRingRow *row;
+    for (i = 0, row = D_8011C138; i < 24; i++, row++) {
@@ -2854 +2855 @@
-        if (D_8011C138[i].start < t && t < D_8011C138[i].start + 16) {
+        if (row->start < t && t < row->start + 16) {
@@ -2857 +2858 @@
-            delta = (u32)r->fCC - (u16)D_8011C138[i].start;
+            delta = (u32)r->fCC - (u16)row->start;
@@ -2860,3 +2861,3 @@
-            angle = ((u16)D_8011C138[i].angle + d * 24) & 0xFFF;
-            rise = (s32)((u32)D_8011C138[i].rise - delta * (u32)(D_8011C138[i].rise / 16));
-            radial = (s32)((u32)D_8011C138[i].radius - delta * (u32)(D_8011C138[i].radius / 16));
+            angle = ((u16)row->angle + d * 24) & 0xFFF;
+            rise = (s32)((u32)row->rise - delta * (u32)(row->rise / 16));
+            radial = (s32)((u32)row->radius - delta * (u32)(row->radius / 16));
@@ -2885 +2886 @@
-        if (t == D_8011C138[i].start + 16) {
+        if (t == row->start + 16) {
```

### P137-sibling-phase-and-packet

Use the st0a masked-code family’s halfword phase, local vector and packet-store sequence. Translate table subscripts into the receiving overlay’s declared fields and retain its width store.

27 lines / 304 score / 672/668 bytes. Private single-function link 27 lines / 304 score / 672/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2841 +2840,0 @@
-    u32 *packet;
@@ -2843,9 +2842,3 @@
-    s16 t;
-    s16 d;
-    u32 delta;
-    s32 angle;
-    s32 rise;
-    s32 radial;
-    s32 red, green, blue;
-    SVECTOR v;
-
+
+    (void)unused_z;
+    (void)unused_count;
@@ -2853,13 +2846,17 @@
-        t = r->fCC;
-        if (D_8011C138[i].start < t && t < D_8011C138[i].start + 16) {
-            packet = Effect_take_sprite_primitive();
-            /* PS1 word arithmetic: unsigned (modular) delta, products and differences, converted to the signed word afterward. */
-            delta = (u32)r->fCC - (u16)D_8011C138[i].start;
-            t = (s16)delta;
-            d = (s16)delta;
-            angle = ((u16)D_8011C138[i].angle + d * 24) & 0xFFF;
-            rise = (s32)((u32)D_8011C138[i].rise - delta * (u32)(D_8011C138[i].rise / 16));
-            radial = (s32)((u32)D_8011C138[i].radius - delta * (u32)(D_8011C138[i].radius / 16));
-            if (d < 8) {
-                red = (d + 1) * 12;
-                green = (d + 1) * 28;
+        s16 phase = r->fCC;
+
+        if (D_8011C138[i].start < phase && phase < D_8011C138[i].start + 16) {
+            u32 *packet = Effect_take_sprite_primitive();
+            s32 red, green, blue;
+            s16 height;
+            s16 radial;
+            s16 angle;
+            SVECTOR point;
+
+            phase = r->fCC - D_8011C138[i].start;
+            angle = (D_8011C138[i].angle + phase * 24) & 0xFFF;
+            height = D_8011C138[i].rise - phase * (D_8011C138[i].rise / 16);
+            radial = D_8011C138[i].radius - phase * (D_8011C138[i].radius / 16);
+            if (phase < 8) {
+                red = (phase + 1) * 12;
+                green = (phase + 1) * 28;
@@ -2872,8 +2869,10 @@
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = (u16)r->pos.y + (u32)rise;
-            packet[1] = ((blue & 0xFF) << 16) | 0x2E000000 | ((green & 0xFF) << 8) | (red & 0xFF);
-            packet[2] = ((u32)(s32)v.vy << 16) + v.vx;
-            packet[3] = 0x3D482040;
-            packet[4] = v.vz;
-            packet[5] = 0x2E205F;
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
+            packet[7] = 0x3f40;
+            packet[9] = 0x3f5f;
+            packet[5] = 0x2e205f;
@@ -2881 +2879,0 @@
-            packet[7] = 0x3F40;
@@ -2883,3 +2881,2 @@
-            packet[9] = 0x3F5F;
-        }
-        if (t == D_8011C138[i].start + 16) {
+        }
+        if (phase == D_8011C138[i].start + 16) {
```

### P137-sibling-unsigned-phase

Use modulo-word arithmetic for the timer products and subtraction after allocation. The timer and signed row coefficients can otherwise overflow signed int before narrowing.

27 lines / 304 score / 672/668 bytes. Private single-function link 27 lines / 304 score / 672/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2841 +2840,0 @@
-    u32 *packet;
@@ -2843,9 +2842,3 @@
-    s16 t;
-    s16 d;
-    u32 delta;
-    s32 angle;
-    s32 rise;
-    s32 radial;
-    s32 red, green, blue;
-    SVECTOR v;
-
+
+    (void)unused_z;
+    (void)unused_count;
@@ -2853,13 +2846,17 @@
-        t = r->fCC;
-        if (D_8011C138[i].start < t && t < D_8011C138[i].start + 16) {
-            packet = Effect_take_sprite_primitive();
-            /* PS1 word arithmetic: unsigned (modular) delta, products and differences, converted to the signed word afterward. */
-            delta = (u32)r->fCC - (u16)D_8011C138[i].start;
-            t = (s16)delta;
-            d = (s16)delta;
-            angle = ((u16)D_8011C138[i].angle + d * 24) & 0xFFF;
-            rise = (s32)((u32)D_8011C138[i].rise - delta * (u32)(D_8011C138[i].rise / 16));
-            radial = (s32)((u32)D_8011C138[i].radius - delta * (u32)(D_8011C138[i].radius / 16));
-            if (d < 8) {
-                red = (d + 1) * 12;
-                green = (d + 1) * 28;
+        s16 phase = r->fCC;
+
+        if (D_8011C138[i].start < phase && phase < D_8011C138[i].start + 16) {
+            u32 *packet = Effect_take_sprite_primitive();
+            s32 red, green, blue;
+            s16 height;
+            s16 radial;
+            s16 angle;
+            SVECTOR point;
+
+            phase = r->fCC - D_8011C138[i].start;
+            angle = (D_8011C138[i].angle + phase * 24) & 0xFFF;
+            height = D_8011C138[i].rise - phase * (D_8011C138[i].rise / 16);
+            radial = D_8011C138[i].radius - phase * (D_8011C138[i].radius / 16);
+            if (phase < 8) {
+                red = (phase + 1) * 12;
+                green = (phase + 1) * 28;
@@ -2872,8 +2869,10 @@
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = (u16)r->pos.y + (u32)rise;
-            packet[1] = ((blue & 0xFF) << 16) | 0x2E000000 | ((green & 0xFF) << 8) | (red & 0xFF);
-            packet[2] = ((u32)(s32)v.vy << 16) + v.vx;
-            packet[3] = 0x3D482040;
-            packet[4] = v.vz;
-            packet[5] = 0x2E205F;
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
+            packet[7] = 0x3f40;
+            packet[9] = 0x3f5f;
+            packet[5] = 0x2e205f;
@@ -2881 +2879,0 @@
-            packet[7] = 0x3F40;
@@ -2883,3 +2881,2 @@
-            packet[9] = 0x3F5F;
-        }
-        if (t == D_8011C138[i].start + 16) {
+        }
+        if (phase == D_8011C138[i].start + 16) {
```

### P137-ring-kind-phase

Use the shared, layout-checked ring kind at the expand width update. Preserve signed halfword phase and modulo-word timer arithmetic. Fade needs no width update.

0 lines / 0 score / 668/668 bytes. Private single-function link 0 lines / 0 score / 668/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -6,0 +7 @@
+#include "ovl/stgring.h"
@@ -2841,11 +2842,4 @@
-    u32 *packet;
-    u8 i;
-    s16 t;
-    s16 d;
-    u32 delta;
-    s32 angle;
-    s32 rise;
-    s32 radial;
-    s32 red, green, blue;
-    SVECTOR v;
-
+    u8 i; /* The row subscript and loop bound both use the low byte. */
+
+    (void)unused_z;
+    (void)unused_count;
@@ -2853,13 +2847,17 @@
-        t = r->fCC;
-        if (D_8011C138[i].start < t && t < D_8011C138[i].start + 16) {
-            packet = Effect_take_sprite_primitive();
-            /* PS1 word arithmetic: unsigned (modular) delta, products and differences, converted to the signed word afterward. */
-            delta = (u32)r->fCC - (u16)D_8011C138[i].start;
-            t = (s16)delta;
-            d = (s16)delta;
-            angle = ((u16)D_8011C138[i].angle + d * 24) & 0xFFF;
-            rise = (s32)((u32)D_8011C138[i].rise - delta * (u32)(D_8011C138[i].rise / 16));
-            radial = (s32)((u32)D_8011C138[i].radius - delta * (u32)(D_8011C138[i].radius / 16));
-            if (d < 8) {
-                red = (d + 1) * 12;
-                green = (d + 1) * 28;
+        s16 phase = r->fCC; /* The saved phase is a signed halfword before and after allocation. */
+
+        if (D_8011C138[i].start < phase && phase < D_8011C138[i].start + 16) {
+            u32 *packet = Effect_take_sprite_primitive();
+            s32 red, green, blue;
+            s16 height;
+            s16 radial;
+            s16 angle;
+            SVECTOR point;
+
+            phase = (u32)r->fCC - D_8011C138[i].start;
+            angle = (D_8011C138[i].angle + phase * 24) & 0xFFF;
+            height = D_8011C138[i].rise - phase * (D_8011C138[i].rise / 16);
+            radial = D_8011C138[i].radius - phase * (D_8011C138[i].radius / 16);
+            if (phase < 8) {
+                red = (phase + 1) * 12;
+                green = (phase + 1) * 28;
@@ -2872,8 +2870,10 @@
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = (u16)r->pos.y + (u32)rise;
-            packet[1] = ((blue & 0xFF) << 16) | 0x2E000000 | ((green & 0xFF) << 8) | (red & 0xFF);
-            packet[2] = ((u32)(s32)v.vy << 16) + v.vx;
-            packet[3] = 0x3D482040;
-            packet[4] = v.vz;
-            packet[5] = 0x2E205F;
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
+            packet[7] = 0x3f40;
+            packet[9] = 0x3f5f;
+            packet[5] = 0x2e205f;
@@ -2881 +2880,0 @@
-            packet[7] = 0x3F40;
@@ -2883,4 +2882,2 @@
-            packet[9] = 0x3F5F;
-        }
-        if (t == D_8011C138[i].start + 16) {
-            u16 width;
+        }
+        if (phase == D_8011C138[i].start + 16) {
@@ -2888,3 +2885 @@
-            memcpy(&width, (u8 *)r + 0x98 /* PS1-layout */, sizeof(width));
-            width += 8;
-            memcpy((u8 *)r + 0x98 /* PS1-layout */, &width, sizeof(width));
+            ((StgRingRec *)r)->f98 += 8;
```

## P138 · Stg_ring_rows_emit_fade

Source `src/ovl/st17/point_actors_shots.c`.

### P138-row-cursor

Walk one typed table row per iteration alongside the counter, replacing repeated base-plus-row-size expressions.

134 lines / 6798 score / 716/764 bytes. Private single-function link 134 lines / 6798 score / 716/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2904,2 +2904,3 @@
-    for (i = 0; i < 24; i++) {
-        if ((u32)r->fCC < (u32)(D_8011C138[i].start + 16)) {
+    StgRingRow *row;
+    for (i = 0, row = D_8011C138; i < 24; i++, row++) {
+        if ((u32)r->fCC < (u32)(row->start + 16)) {
@@ -2908 +2909 @@
-            s32 base = D_8011C138[i].start;
+            s32 base = row->start;
@@ -2919,3 +2920,3 @@
-                angle = D_8011C138[i].angle;
-                height = (D_8011C138[i].rise / 16) * elapsed;
-                radial = (D_8011C138[i].radius / 16) * elapsed;
+                angle = row->angle;
+                height = (row->rise / 16) * elapsed;
+                radial = (row->radius / 16) * elapsed;
@@ -2928,5 +2929,5 @@
-                angle = D_8011C138[i].angle;
-                height = base * (D_8011C138[i].rise / 16);
-                radial = base * (D_8011C138[i].radius / 16);
-                height += delta * (D_8011C138[i].rise / 32);
-                radial += delta * (D_8011C138[i].radius / 32);
+                angle = row->angle;
+                height = base * (row->rise / 16);
+                radial = base * (row->radius / 16);
+                height += delta * (row->rise / 32);
+                radial += delta * (row->radius / 32);
@@ -2947 +2948 @@
-        if (r->fCC == D_8011C138[i].start + 16)
+        if (r->fCC == row->start + 16)
```

### P138-sibling-phase-and-packet

Use the st0a masked-code family’s halfword phase, local vector and packet-store sequence. Translate table subscripts into the receiving overlay’s declared fields and retain its width store.

10 lines / 50 score / 764/764 bytes. Private single-function link 0 lines / 0 score / 764/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2903,0 +2904 @@
+
@@ -2907,2 +2907,0 @@
-            u32 elapsed = r->fCC;
-            s32 base = D_8011C138[i].start;
@@ -2910 +2909,2 @@
-            s32 height, radial;
+            s16 height;
+            s16 radial;
@@ -2912,4 +2912,3 @@
-            SVECTOR v;
-            s32 unused[2]; /* Original sibling: func_801144B4 (same file) leaves sp+0x10..0x27 unused, covering this
-                            * function's sp+0x18..0x1F above v. */
-            if (elapsed < (u32)base) {
+            SVECTOR point;
+
+            if ((u32)r->fCC < (u32)D_8011C138[i].start) {
@@ -2917 +2916 @@
-                green = 0xe0;
+                green = 0xE0;
@@ -2920,2 +2919,2 @@
-                height = (D_8011C138[i].rise / 16) * elapsed;
-                radial = (D_8011C138[i].radius / 16) * elapsed;
+                height = (D_8011C138[i].rise / 16) * r->fCC;
+                radial = (D_8011C138[i].radius / 16) * r->fCC;
@@ -2923,4 +2922,4 @@
-                u32 delta = elapsed - base;
-                s16 d = delta;
-                red = 0x60 - d * 6;
-                green = -0x20 - d * 14;
+                s16 phase = r->fCC - D_8011C138[i].start;
+
+                red = 0x60 - phase * 6;
+                green = -0x20 - phase * 14;
@@ -2929,10 +2928,12 @@
-                height = base * (D_8011C138[i].rise / 16);
-                radial = base * (D_8011C138[i].radius / 16);
-                height += delta * (D_8011C138[i].rise / 32);
-                radial += delta * (D_8011C138[i].radius / 32);
-            }
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = r->pos.y + height;
-            packet[1] = ((blue & 0xff) << 16) | ((green & 0xff) << 8) | 0x2e000000 | (red & 0xff);
-            packet[2] = ((u32)(u16)v.vy << 16) + v.vx;
+                height = D_8011C138[i].start * (D_8011C138[i].rise / 16);
+                radial = D_8011C138[i].start * (D_8011C138[i].radius / 16);
+                height += phase * (D_8011C138[i].rise / 32);
+                radial += phase * (D_8011C138[i].radius / 32);
+            }
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
@@ -2941 +2941,0 @@
-            packet[3] = 0x3d482040;
@@ -2945,3 +2945,2 @@
-            packet[4] = v.vz;
-        }
-        if (r->fCC == D_8011C138[i].start + 16)
+        }
+        if (r->fCC == D_8011C138[i].start + 16) {
@@ -2948,0 +2948 @@
+        }
```

### P138-sibling-unsigned-phase

Use modulo-word arithmetic for the timer products and subtraction after allocation. The timer and signed row coefficients can otherwise overflow signed int before narrowing.

10 lines / 50 score / 764/764 bytes. Private single-function link 0 lines / 0 score / 764/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2903,0 +2904 @@
+
@@ -2907,2 +2907,0 @@
-            u32 elapsed = r->fCC;
-            s32 base = D_8011C138[i].start;
@@ -2910 +2909,2 @@
-            s32 height, radial;
+            s16 height;
+            s16 radial;
@@ -2912,4 +2912,3 @@
-            SVECTOR v;
-            s32 unused[2]; /* Original sibling: func_801144B4 (same file) leaves sp+0x10..0x27 unused, covering this
-                            * function's sp+0x18..0x1F above v. */
-            if (elapsed < (u32)base) {
+            SVECTOR point;
+
+            if ((u32)r->fCC < (u32)D_8011C138[i].start) {
@@ -2917 +2916 @@
-                green = 0xe0;
+                green = 0xE0;
@@ -2920,2 +2919,2 @@
-                height = (D_8011C138[i].rise / 16) * elapsed;
-                radial = (D_8011C138[i].radius / 16) * elapsed;
+                height = (D_8011C138[i].rise / 16) * (u32)r->fCC;
+                radial = (D_8011C138[i].radius / 16) * (u32)r->fCC;
@@ -2923,4 +2922,4 @@
-                u32 delta = elapsed - base;
-                s16 d = delta;
-                red = 0x60 - d * 6;
-                green = -0x20 - d * 14;
+                s16 phase = (u32)r->fCC - D_8011C138[i].start;
+
+                red = 0x60 - phase * 6;
+                green = -0x20 - phase * 14;
@@ -2929,10 +2928,12 @@
-                height = base * (D_8011C138[i].rise / 16);
-                radial = base * (D_8011C138[i].radius / 16);
-                height += delta * (D_8011C138[i].rise / 32);
-                radial += delta * (D_8011C138[i].radius / 32);
-            }
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = r->pos.y + height;
-            packet[1] = ((blue & 0xff) << 16) | ((green & 0xff) << 8) | 0x2e000000 | (red & 0xff);
-            packet[2] = ((u32)(u16)v.vy << 16) + v.vx;
+                height = D_8011C138[i].start * (D_8011C138[i].rise / 16);
+                radial = D_8011C138[i].start * (D_8011C138[i].radius / 16);
+                height += phase * (D_8011C138[i].rise / 32);
+                radial += phase * (D_8011C138[i].radius / 32);
+            }
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
@@ -2941 +2941,0 @@
-            packet[3] = 0x3d482040;
@@ -2945,3 +2945,2 @@
-            packet[4] = v.vz;
-        }
-        if (r->fCC == D_8011C138[i].start + 16)
+        }
+        if (r->fCC == D_8011C138[i].start + 16) {
@@ -2948,0 +2948 @@
+        }
```

### P138-ring-kind-phase

Use the shared, layout-checked ring kind at the expand width update. Preserve signed halfword phase and modulo-word timer arithmetic. Fade needs no width update.

10 lines / 50 score / 764/764 bytes. Private single-function link 0 lines / 0 score / 764/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2903 +2903,2 @@
-    u8 i;
+    u8 i; /* The row subscript and loop bound both use the low byte. */
+
@@ -2907,2 +2907,0 @@
-            u32 elapsed = r->fCC;
-            s32 base = D_8011C138[i].start;
@@ -2910 +2909,2 @@
-            s32 height, radial;
+            s16 height;
+            s16 radial;
@@ -2912,4 +2912,3 @@
-            SVECTOR v;
-            s32 unused[2]; /* Original sibling: func_801144B4 (same file) leaves sp+0x10..0x27 unused, covering this
-                            * function's sp+0x18..0x1F above v. */
-            if (elapsed < (u32)base) {
+            SVECTOR point;
+
+            if ((u32)r->fCC < (u32)D_8011C138[i].start) {
@@ -2917 +2916 @@
-                green = 0xe0;
+                green = 0xE0;
@@ -2920,2 +2919,2 @@
-                height = (D_8011C138[i].rise / 16) * elapsed;
-                radial = (D_8011C138[i].radius / 16) * elapsed;
+                height = (D_8011C138[i].rise / 16) * (u32)r->fCC;
+                radial = (D_8011C138[i].radius / 16) * (u32)r->fCC;
@@ -2923,4 +2922,5 @@
-                u32 delta = elapsed - base;
-                s16 d = delta;
-                red = 0x60 - d * 6;
-                green = -0x20 - d * 14;
+                /* The colour ramp uses the signed low half of the elapsed time. */
+                s16 phase = (u32)r->fCC - D_8011C138[i].start;
+
+                red = 0x60 - phase * 6;
+                green = -0x20 - phase * 14;
@@ -2929,10 +2929,12 @@
-                height = base * (D_8011C138[i].rise / 16);
-                radial = base * (D_8011C138[i].radius / 16);
-                height += delta * (D_8011C138[i].rise / 32);
-                radial += delta * (D_8011C138[i].radius / 32);
-            }
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = r->pos.y + height;
-            packet[1] = ((blue & 0xff) << 16) | ((green & 0xff) << 8) | 0x2e000000 | (red & 0xff);
-            packet[2] = ((u32)(u16)v.vy << 16) + v.vx;
+                height = D_8011C138[i].start * (D_8011C138[i].rise / 16);
+                radial = D_8011C138[i].start * (D_8011C138[i].radius / 16);
+                height += phase * (D_8011C138[i].rise / 32);
+                radial += phase * (D_8011C138[i].radius / 32);
+            }
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
@@ -2941 +2942,0 @@
-            packet[3] = 0x3d482040;
@@ -2945,3 +2946,2 @@
-            packet[4] = v.vz;
-        }
-        if (r->fCC == D_8011C138[i].start + 16)
+        }
+        if (r->fCC == D_8011C138[i].start + 16) {
@@ -2948,0 +2949 @@
+        }
```

## P139 · St17_init_random_drift_motion

Source `src/ovl/st17/point_actors_shots.c`.

### P139-unsigned-mode

Express the outer zero/one and two mode ranges directly so the single random value can flow to either arm.

34 lines / 1275 score / 648/668 bytes. Private single-function link 36 lines / 1285 score / 648/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -3008,3 +3008 @@
-    switch (rec->f03) {
-    case 0:
-    case 1:
+    if (rec->f03 < 2) {
@@ -3024,2 +3022 @@
-        break;
-    case 2:
+        } else if (rec->f03 == 2) {
@@ -3056 +3053 @@
-        break;
+
```

### P139-distance-speed

Decode the signed speed increment and distance once in the straight-drift arm. The other switch arm consumes the undecoded random bits.

23 lines / 1675 score / 660/668 bytes. Private single-function link 45 lines / 1785 score / 660/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -3010 +3010,3 @@
-    case 1:
+    case 1: {
+        s32 speed = (r >> 2) & 3;
+        s32 distance = (r & 0xF) + 0x1900;
@@ -3012,2 +3014,2 @@
-            slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
-            rec->f44 = -0x50 - (s32)((r >> 2) & 3);
+            slot->fA = rec->pos.x - distance;
+            rec->f44 = -0x50 - (s32)speed;
@@ -3015,2 +3017,2 @@
-            slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
-            rec->f44 = ((r >> 2) & 3) + 0x50;
+            slot->fA = rec->pos.x + distance;
+            rec->f44 = speed + 0x50;
@@ -3024,0 +3027 @@
+    }
```

### P139-random-bits

Keep the signed rand result for straight motion and decode its unsigned bit fields only in the alternate drift mode.

36 lines / 975 score / 676/668 bytes. Private single-function link 37 lines / 980 score / 676/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2998 +2998 @@
-    u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */
+    s32 random_value; u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */
@@ -3007 +3007 @@
-    r = rand();
+    random_value = rand();
@@ -3012,2 +3012,2 @@
-            slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
-            rec->f44 = -0x50 - (s32)((r >> 2) & 3);
+            slot->fA = rec->pos.x - ((random_value & 0xF) + 0x1900);
+            rec->f44 = -0x50 - (s32)(((u32)random_value >> 2) & 3);
@@ -3015,2 +3015,2 @@
-            slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
-            rec->f44 = ((r >> 2) & 3) + 0x50;
+            slot->fA = rec->pos.x + ((random_value & 0xF) + 0x1900);
+            rec->f44 = (((u32)random_value >> 2) & 3) + 0x50;
@@ -3025,0 +3026 @@
+        r = (u32)random_value;
```

### P139-declared-widths

Issue the clears and position stores with registered operations on the declared scalar and byte lanes.

24 lines / 215 score / 664/668 bytes. Private single-function link 23 lines / 210 score / 664/668 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -3022,2 +3022,2 @@
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        PS1_SET_WORD_BYTE(rec->f94, 2, D_8011C210[0]);
+        PS1_SET_WORD_BYTE(rec->f94, 3, D_8011C211[0]);
@@ -3054,2 +3054,2 @@
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        PS1_SET_WORD_BYTE(rec->f94, 2, D_8011C21C[0]);
+        PS1_SET_WORD_BYTE(rec->f94, 3, D_8011C21D[0]);
@@ -3059,2 +3059,2 @@
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    STG_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
@@ -3063 +3063 @@
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
@@ -3068,3 +3068,3 @@
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    PS1_SET_WORD_HALF(rec->f90, 0, rec->pos.x);
+    PS1_SET_WORD_HALF(rec->f90, 1, rec->pos.y); /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f94, 0, rec->pos.z);
```

## P140 · St17_draw_sphere_quads

Source `src/ovl/st17/point_actors_shots.c`.

### P140-advance-angles

Walk the twelve packed angle pairs so the pair base can advance independently of the primitive counter.

72 lines / 3993 score / 464/496 bytes. Private single-function link 72 lines / 3993 score / 464/496 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -4174 +4174 @@
-        a = ang[(i & 0xFF) * 2 + 1] << 7;
+        a = ang[1] << 7;
@@ -4177 +4177 @@
-        b = ang[(i & 0xFF) * 2] << 7;
+        b = ang[0] << 7;
@@ -4198,0 +4199 @@
+        ang += 2;
```

### P140-position-halves

Read the two coordinate pairs through their actual consecutive halfwords. The unwritten fourth lane keeps its existing residue contract.

62 lines / 3299 score / 472/496 bytes. Private single-function link 62 lines / 3299 score / 472/496 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

Original full-unit source: `8c9d5d50d6` (the two ring functions use their promoted definitions).

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -4187,2 +4187,2 @@
-        packet[2] = *(u32 *)&pos.x;     /* PS1-layout: x, y */
-        packet[4] = *(u32 *)&pos.z;     /* PS1-layout: z, w */
+        packet[2] = PS1_GET_HALF_PAIR_WORD(pos.x, pos.y);     /* PS1-layout: x, y */
+        packet[4] = PS1_GET_HALF_PAIR_WORD(pos.z, pos.w);     /* PS1-layout: z, w */
```

### P140-angle-pairs

Walk the twelve fixed angle pairs as two byte lanes of each indexed row while retaining the two halfword-pair packet copies.

62 lines / 3299 score / 472/496 bytes. Private single-function link 62 lines / 3299 score / 472/496 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

Original full-unit source: `8c9d5d50d6` (the two ring functions use their promoted definitions).

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -4157 +4157 @@
-    u8 *ang;
+    u8 (*ang)[2];
@@ -4169 +4169 @@
-    ang = (u8 *)fx + 0x28; /* PS1-layout: the 12 angle pairs of the record */
+    ang = (u8 (*)[2])((u8 *)fx + 0x28); /* PS1-layout: the 12 angle pairs of the record */
@@ -4174 +4174 @@
-        a = ang[(i & 0xFF) * 2 + 1] << 7;
+        a = ang[i & 0xFF][1] << 7;
@@ -4177 +4177 @@
-        b = ang[(i & 0xFF) * 2] << 7;
+        b = ang[i & 0xFF][0] << 7;
@@ -4187,2 +4187,2 @@
-        packet[2] = *(u32 *)&pos.x;     /* PS1-layout: x, y */
-        packet[4] = *(u32 *)&pos.z;     /* PS1-layout: z, w */
+        packet[2] = PS1_GET_HALF_PAIR_WORD(pos.x, pos.y);     /* PS1-layout: x, y */
+        packet[4] = PS1_GET_HALF_PAIR_WORD(pos.z, pos.w);     /* PS1-layout: z, w */
```

## P142 · Stg_spawn_linked_records

Source `src/ovl/st17/air_battle_timeline.c`.

### P142-owner-byte

Capture the owner mode on allocation before writing the child header, avoiding overlap with the position loads.

31 lines / 1285 score / 1092/1096 bytes. Private single-function link 31 lines / 1285 score / 1092/1096 bytes.

```diff
--- src/ovl/st17/air_battle_timeline.c
+++ src/ovl/st17/air_battle_timeline.c
@@ -386,0 +387 @@
+        u8 mode = owner->f03;
@@ -390 +391 @@
-        pool_rec->f03 = owner->f03;
+        pool_rec->f03 = mode;
```

### P142-motion-record-copies

Use each new actor’s motion subrecord for both fixed-position initialization and its three previous-frame snapshots.

50 lines / 1975 score / 1096/1096 bytes. Private single-function link 50 lines / 1975 score / 1096/1096 bytes.

```diff
--- src/ovl/st17/air_battle_timeline.c
+++ src/ovl/st17/air_battle_timeline.c
@@ -380,0 +381 @@
+    StgMove *move;
@@ -400,6 +401,7 @@
-        pool_rec->f1C = (u32)(s32)pool_rec->pos.x << 16;
-        pool_rec->f24 = (u32)(s32)pool_rec->pos.z << 16;
-        pool_rec->f20 = (u32)(s32)pool_rec->pos.y << 16;
-        ((StgMove *)pool_rec)->pos2 = ((StgMove *)pool_rec)->pos;
-        ((StgMove *)pool_rec)->fix2 = ((StgMove *)pool_rec)->fix;
-        ((StgMove *)pool_rec)->rot2 = ((StgMove *)pool_rec)->rot;
+        move = (StgMove *)pool_rec;
+        move->fix.x = (u32)(s32)pool_rec->pos.x << 16;
+        move->fix.z = (u32)(s32)pool_rec->pos.z << 16;
+        move->fix.y = (u32)(s32)pool_rec->pos.y << 16;
+        move->pos2 = move->pos;
+        move->fix2 = move->fix;
+        move->rot2 = move->rot;
@@ -440,6 +442,7 @@
-            cam->f1C = (u32)(s32)cam->pos.x << 16;
-            cam->f20 = (u32)(s32)cam->pos.y << 16;
-            cam->f24 = (u32)(s32)cam->pos.z << 16;
-            ((StgMove *)cam)->pos2 = ((StgMove *)cam)->pos;
-            ((StgMove *)cam)->fix2 = ((StgMove *)cam)->fix;
-            ((StgMove *)cam)->rot2 = ((StgMove *)cam)->rot;
+            move = (StgMove *)cam;
+        move->fix.x = (u32)(s32)cam->pos.x << 16;
+            move->fix.y = (u32)(s32)cam->pos.y << 16;
+            move->fix.z = (u32)(s32)cam->pos.z << 16;
+            move->pos2 = move->pos;
+            move->fix2 = move->fix;
+            move->rot2 = move->rot;
@@ -480,6 +483,7 @@
-            pod->f1C = (u32)(s32)pod->pos.x << 16;
-            pod->f20 = (u32)(s32)pod->pos.y << 16;
-            pod->f24 = (u32)(s32)pod->pos.z << 16;
-            ((StgMove *)pod)->pos2 = ((StgMove *)pod)->pos;
-            ((StgMove *)pod)->fix2 = ((StgMove *)pod)->fix;
-            ((StgMove *)pod)->rot2 = ((StgMove *)pod)->rot;
+            move = (StgMove *)pod;
+        move->fix.x = (u32)(s32)pod->pos.x << 16;
+            move->fix.y = (u32)(s32)pod->pos.y << 16;
+            move->fix.z = (u32)(s32)pod->pos.z << 16;
+            move->pos2 = move->pos;
+            move->fix2 = move->fix;
+            move->rot2 = move->rot;
```

## P144 · St19_step_aim_release_child

Source `src/ovl/st19/near_actors_and_gun_foes.c`.

### P144-side-at-use

Keep the joint selector as a native index across the allocation and transform calls.

141 lines / 4931 score / 880/912 bytes. Private single-function link 141 lines / 4931 score / 880/912 bytes.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -2075 +2075 @@
-    u8 side;
+    s32 side;
@@ -2081,2 +2081 @@
-        side = 4;
-        if (!rec->f0B) side = 2;
+        side = rec->f0B ? 4 : 2;
```

## P146 · St19_step_point_fx_then_flag

Source `src/ovl/st19/near_actors_and_gun_foes.c`.

### P146-row-offset

Share the 10-byte row displacement for the slot and coordinates, using the mask on the declared scalar.

31 lines / 1353 score / 412/440 bytes. Private single-function link 30 lines / 1348 score / 412/440 bytes.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3687,0 +3688 @@
+    u32 offset;
@@ -3696,2 +3697,3 @@
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+                offset = (r->f360 & 7) * 10;
+                slot = D_80117B84[offset];
+                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[offset];
```

### P146-translated-slot

Use the declared flag byte, mask the named selector, and translate the entire unsigned point selector in RAM after allocation, as in the st1d burst.

39 lines / 1653 score / 416/440 bytes. Private single-function link 38 lines / 1648 score / 416/440 bytes.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3687,0 +3688 @@
+    SVECTOR *point;
@@ -3690 +3691 @@
-        if (*(u8 *)&r->f36A == 0) {
+        if (r->f36A == 0) {
@@ -3692 +3693 @@
-            *(u8 *)&r->f36A = 1;
+            r->f36A = 1;
@@ -3696,2 +3697,2 @@
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+                slot = D_80117B84[(r->f360 & 7) * 10];
+                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(r->f360 & 7) * 10];
@@ -3704,3 +3705,4 @@
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    point = PS1_P(SVECTOR, PS1_A(r) + STG_OFF(StgRec, f180) + slot * sizeof(SVECTOR));
+                    fx->f38.x = point->vx + r->f30C;
+                    fx->f38.y = point->vy + r->f30E;
+                    fx->f38.z = point->vz + r->f310;
```

## P148 · Stg_ring_rows_emit_expand

Source `src/ovl/st19/proximity_actor_shots.c`.

### P148-row-cursor

Walk one typed table row per iteration alongside the counter, replacing repeated base-plus-row-size expressions.

119 lines / 6442 score / 652/668 bytes. Private single-function link 119 lines / 6442 score / 652/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1581 +1581,2 @@
-    for (i = 0; i < 24; i++) {
+    StgRingRow *row;
+    for (i = 0, row = D_801180A4; i < 24; i++, row++) {
@@ -1583 +1584 @@
-        if (D_801180A4[i].start < t && t < D_801180A4[i].start + 16) {
+        if (row->start < t && t < row->start + 16) {
@@ -1586 +1587 @@
-            delta = (u32)r->fCC - (u16)D_801180A4[i].start;
+            delta = (u32)r->fCC - (u16)row->start;
@@ -1589,3 +1590,3 @@
-            angle = ((u16)D_801180A4[i].angle + d * 24) & 0xFFF;
-            rise = (s32)((u32)D_801180A4[i].rise - delta * (u32)(D_801180A4[i].rise / 16));
-            radial = (s32)((u32)D_801180A4[i].radius - delta * (u32)(D_801180A4[i].radius / 16));
+            angle = ((u16)row->angle + d * 24) & 0xFFF;
+            rise = (s32)((u32)row->rise - delta * (u32)(row->rise / 16));
+            radial = (s32)((u32)row->radius - delta * (u32)(row->radius / 16));
@@ -1614 +1615 @@
-        if (t == D_801180A4[i].start + 16) {
+        if (t == row->start + 16) {
```

### P148-sibling-phase-and-packet

Use the st0a masked-code family’s halfword phase, local vector and packet-store sequence. Translate table subscripts into the receiving overlay’s declared fields and retain its width store.

27 lines / 304 score / 672/668 bytes. Private single-function link 27 lines / 304 score / 672/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1570 +1569,0 @@
-    u32 *packet;
@@ -1572,9 +1571,3 @@
-    s16 t;
-    s16 d;
-    u32 delta;
-    s32 angle;
-    s32 rise;
-    s32 radial;
-    s32 red, green, blue;
-    SVECTOR v;
-
+
+    (void)unused_z;
+    (void)unused_count;
@@ -1582,13 +1575,17 @@
-        t = r->fCC;
-        if (D_801180A4[i].start < t && t < D_801180A4[i].start + 16) {
-            packet = Effect_take_sprite_primitive();
-            /* PS1 word arithmetic: unsigned (modular) delta, products and differences, converted to the signed word afterward. */
-            delta = (u32)r->fCC - (u16)D_801180A4[i].start;
-            t = (s16)delta;
-            d = (s16)delta;
-            angle = ((u16)D_801180A4[i].angle + d * 24) & 0xFFF;
-            rise = (s32)((u32)D_801180A4[i].rise - delta * (u32)(D_801180A4[i].rise / 16));
-            radial = (s32)((u32)D_801180A4[i].radius - delta * (u32)(D_801180A4[i].radius / 16));
-            if (d < 8) {
-                red = (d + 1) * 12;
-                green = (d + 1) * 28;
+        s16 phase = r->fCC;
+
+        if (D_801180A4[i].start < phase && phase < D_801180A4[i].start + 16) {
+            u32 *packet = Effect_take_sprite_primitive();
+            s32 red, green, blue;
+            s16 height;
+            s16 radial;
+            s16 angle;
+            SVECTOR point;
+
+            phase = r->fCC - D_801180A4[i].start;
+            angle = (D_801180A4[i].angle + phase * 24) & 0xFFF;
+            height = D_801180A4[i].rise - phase * (D_801180A4[i].rise / 16);
+            radial = D_801180A4[i].radius - phase * (D_801180A4[i].radius / 16);
+            if (phase < 8) {
+                red = (phase + 1) * 12;
+                green = (phase + 1) * 28;
@@ -1601,8 +1598,10 @@
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = (u16)r->pos.y + (u32)rise;
-            packet[1] = ((blue & 0xFF) << 16) | 0x2E000000 | ((green & 0xFF) << 8) | (red & 0xFF);
-            packet[2] = ((u32)(s32)v.vy << 16) + v.vx;
-            packet[3] = 0x3D482040;
-            packet[4] = v.vz;
-            packet[5] = 0x2E205F;
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
+            packet[7] = 0x3f40;
+            packet[9] = 0x3f5f;
+            packet[5] = 0x2e205f;
@@ -1610 +1608,0 @@
-            packet[7] = 0x3F40;
@@ -1612,3 +1610,2 @@
-            packet[9] = 0x3F5F;
-        }
-        if (t == D_801180A4[i].start + 16) {
+        }
+        if (phase == D_801180A4[i].start + 16) {
```

### P148-sibling-unsigned-phase

Use modulo-word arithmetic for the timer products and subtraction after allocation. The timer and signed row coefficients can otherwise overflow signed int before narrowing.

27 lines / 304 score / 672/668 bytes. Private single-function link 27 lines / 304 score / 672/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1570 +1569,0 @@
-    u32 *packet;
@@ -1572,9 +1571,3 @@
-    s16 t;
-    s16 d;
-    u32 delta;
-    s32 angle;
-    s32 rise;
-    s32 radial;
-    s32 red, green, blue;
-    SVECTOR v;
-
+
+    (void)unused_z;
+    (void)unused_count;
@@ -1582,13 +1575,17 @@
-        t = r->fCC;
-        if (D_801180A4[i].start < t && t < D_801180A4[i].start + 16) {
-            packet = Effect_take_sprite_primitive();
-            /* PS1 word arithmetic: unsigned (modular) delta, products and differences, converted to the signed word afterward. */
-            delta = (u32)r->fCC - (u16)D_801180A4[i].start;
-            t = (s16)delta;
-            d = (s16)delta;
-            angle = ((u16)D_801180A4[i].angle + d * 24) & 0xFFF;
-            rise = (s32)((u32)D_801180A4[i].rise - delta * (u32)(D_801180A4[i].rise / 16));
-            radial = (s32)((u32)D_801180A4[i].radius - delta * (u32)(D_801180A4[i].radius / 16));
-            if (d < 8) {
-                red = (d + 1) * 12;
-                green = (d + 1) * 28;
+        s16 phase = r->fCC;
+
+        if (D_801180A4[i].start < phase && phase < D_801180A4[i].start + 16) {
+            u32 *packet = Effect_take_sprite_primitive();
+            s32 red, green, blue;
+            s16 height;
+            s16 radial;
+            s16 angle;
+            SVECTOR point;
+
+            phase = r->fCC - D_801180A4[i].start;
+            angle = (D_801180A4[i].angle + phase * 24) & 0xFFF;
+            height = D_801180A4[i].rise - phase * (D_801180A4[i].rise / 16);
+            radial = D_801180A4[i].radius - phase * (D_801180A4[i].radius / 16);
+            if (phase < 8) {
+                red = (phase + 1) * 12;
+                green = (phase + 1) * 28;
@@ -1601,8 +1598,10 @@
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = (u16)r->pos.y + (u32)rise;
-            packet[1] = ((blue & 0xFF) << 16) | 0x2E000000 | ((green & 0xFF) << 8) | (red & 0xFF);
-            packet[2] = ((u32)(s32)v.vy << 16) + v.vx;
-            packet[3] = 0x3D482040;
-            packet[4] = v.vz;
-            packet[5] = 0x2E205F;
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
+            packet[7] = 0x3f40;
+            packet[9] = 0x3f5f;
+            packet[5] = 0x2e205f;
@@ -1610 +1608,0 @@
-            packet[7] = 0x3F40;
@@ -1612,3 +1610,2 @@
-            packet[9] = 0x3F5F;
-        }
-        if (t == D_801180A4[i].start + 16) {
+        }
+        if (phase == D_801180A4[i].start + 16) {
```

### P148-ring-kind-phase

Use the shared, layout-checked ring kind at the expand width update. Preserve signed halfword phase and modulo-word timer arithmetic. Fade needs no width update.

0 lines / 0 score / 668/668 bytes. Private single-function link 0 lines / 0 score / 668/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -8,0 +9 @@
+#include "ovl/stgring.h"
@@ -1570,11 +1571,4 @@
-    u32 *packet;
-    u8 i;
-    s16 t;
-    s16 d;
-    u32 delta;
-    s32 angle;
-    s32 rise;
-    s32 radial;
-    s32 red, green, blue;
-    SVECTOR v;
-
+    u8 i; /* The row subscript and loop bound both use the low byte. */
+
+    (void)unused_z;
+    (void)unused_count;
@@ -1582,13 +1576,17 @@
-        t = r->fCC;
-        if (D_801180A4[i].start < t && t < D_801180A4[i].start + 16) {
-            packet = Effect_take_sprite_primitive();
-            /* PS1 word arithmetic: unsigned (modular) delta, products and differences, converted to the signed word afterward. */
-            delta = (u32)r->fCC - (u16)D_801180A4[i].start;
-            t = (s16)delta;
-            d = (s16)delta;
-            angle = ((u16)D_801180A4[i].angle + d * 24) & 0xFFF;
-            rise = (s32)((u32)D_801180A4[i].rise - delta * (u32)(D_801180A4[i].rise / 16));
-            radial = (s32)((u32)D_801180A4[i].radius - delta * (u32)(D_801180A4[i].radius / 16));
-            if (d < 8) {
-                red = (d + 1) * 12;
-                green = (d + 1) * 28;
+        s16 phase = r->fCC; /* The saved phase is a signed halfword before and after allocation. */
+
+        if (D_801180A4[i].start < phase && phase < D_801180A4[i].start + 16) {
+            u32 *packet = Effect_take_sprite_primitive();
+            s32 red, green, blue;
+            s16 height;
+            s16 radial;
+            s16 angle;
+            SVECTOR point;
+
+            phase = (u32)r->fCC - D_801180A4[i].start;
+            angle = (D_801180A4[i].angle + phase * 24) & 0xFFF;
+            height = D_801180A4[i].rise - phase * (D_801180A4[i].rise / 16);
+            radial = D_801180A4[i].radius - phase * (D_801180A4[i].radius / 16);
+            if (phase < 8) {
+                red = (phase + 1) * 12;
+                green = (phase + 1) * 28;
@@ -1601,8 +1599,10 @@
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = (u16)r->pos.y + (u32)rise;
-            packet[1] = ((blue & 0xFF) << 16) | 0x2E000000 | ((green & 0xFF) << 8) | (red & 0xFF);
-            packet[2] = ((u32)(s32)v.vy << 16) + v.vx;
-            packet[3] = 0x3D482040;
-            packet[4] = v.vz;
-            packet[5] = 0x2E205F;
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
+            packet[7] = 0x3f40;
+            packet[9] = 0x3f5f;
+            packet[5] = 0x2e205f;
@@ -1610 +1609,0 @@
-            packet[7] = 0x3F40;
@@ -1612,4 +1611,2 @@
-            packet[9] = 0x3F5F;
-        }
-        if (t == D_801180A4[i].start + 16) {
-            u16 width;
+        }
+        if (phase == D_801180A4[i].start + 16) {
@@ -1617,3 +1614 @@
-            memcpy(&width, (u8 *)r + 0x98 /* PS1-layout */, sizeof(width));
-            width += 8;
-            memcpy((u8 *)r + 0x98 /* PS1-layout */, &width, sizeof(width));
+            ((StgRingRec *)r)->f98 += 8;
```

## P149 · Stg_ring_rows_emit_fade

Source `src/ovl/st19/proximity_actor_shots.c`.

### P149-row-cursor

Walk one typed table row per iteration alongside the counter, replacing repeated base-plus-row-size expressions.

134 lines / 6654 score / 716/764 bytes. Private single-function link 134 lines / 6654 score / 716/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1633,2 +1633,3 @@
-    for (i = 0; i < 24; i++) {
-        if ((u32)r->fCC < (u32)(D_801180A4[i].start + 16)) {
+    StgRingRow *row;
+    for (i = 0, row = D_801180A4; i < 24; i++, row++) {
+        if ((u32)r->fCC < (u32)(row->start + 16)) {
@@ -1637 +1638 @@
-            s32 base = D_801180A4[i].start;
+            s32 base = row->start;
@@ -1646,3 +1647,3 @@
-                angle = D_801180A4[i].angle;
-                height = (D_801180A4[i].rise / 16) * elapsed;
-                radial = (D_801180A4[i].radius / 16) * elapsed;
+                angle = row->angle;
+                height = (row->rise / 16) * elapsed;
+                radial = (row->radius / 16) * elapsed;
@@ -1655,5 +1656,5 @@
-                angle = D_801180A4[i].angle;
-                height = base * (D_801180A4[i].rise / 16);
-                radial = base * (D_801180A4[i].radius / 16);
-                height += delta * (D_801180A4[i].rise / 32);
-                radial += delta * (D_801180A4[i].radius / 32);
+                angle = row->angle;
+                height = base * (row->rise / 16);
+                radial = base * (row->radius / 16);
+                height += delta * (row->rise / 32);
+                radial += delta * (row->radius / 32);
@@ -1674 +1675 @@
-        if (r->fCC == D_801180A4[i].start + 16)
+        if (r->fCC == row->start + 16)
```

### P149-sibling-phase-and-packet

Use the st0a masked-code family’s halfword phase, local vector and packet-store sequence. Translate table subscripts into the receiving overlay’s declared fields and retain its width store.

10 lines / 50 score / 764/764 bytes. Private single-function link 0 lines / 0 score / 764/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1632,0 +1633 @@
+
@@ -1636,2 +1636,0 @@
-            u32 elapsed = r->fCC;
-            s32 base = D_801180A4[i].start;
@@ -1639 +1638,2 @@
-            s32 height, radial;
+            s16 height;
+            s16 radial;
@@ -1641,2 +1641,3 @@
-            SVECTOR v;
-            if (elapsed < (u32)base) {
+            SVECTOR point;
+
+            if ((u32)r->fCC < (u32)D_801180A4[i].start) {
@@ -1644 +1645 @@
-                green = 0xe0;
+                green = 0xE0;
@@ -1647,2 +1648,2 @@
-                height = (D_801180A4[i].rise / 16) * elapsed;
-                radial = (D_801180A4[i].radius / 16) * elapsed;
+                height = (D_801180A4[i].rise / 16) * r->fCC;
+                radial = (D_801180A4[i].radius / 16) * r->fCC;
@@ -1650,4 +1651,4 @@
-                u32 delta = elapsed - base;
-                s16 d = delta;
-                red = 0x60 - d * 6;
-                green = -0x20 - d * 14;
+                s16 phase = r->fCC - D_801180A4[i].start;
+
+                red = 0x60 - phase * 6;
+                green = -0x20 - phase * 14;
@@ -1656,4 +1657,4 @@
-                height = base * (D_801180A4[i].rise / 16);
-                radial = base * (D_801180A4[i].radius / 16);
-                height += delta * (D_801180A4[i].rise / 32);
-                radial += delta * (D_801180A4[i].radius / 32);
+                height = D_801180A4[i].start * (D_801180A4[i].rise / 16);
+                radial = D_801180A4[i].start * (D_801180A4[i].radius / 16);
+                height += phase * (D_801180A4[i].rise / 32);
+                radial += phase * (D_801180A4[i].radius / 32);
@@ -1661,5 +1662,7 @@
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = r->pos.y + height;
-            packet[1] = ((blue & 0xff) << 16) | ((green & 0xff) << 8) | 0x2e000000 | (red & 0xff);
-            packet[2] = ((u32)(u16)v.vy << 16) + v.vx;
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
@@ -1668 +1670,0 @@
-            packet[3] = 0x3d482040;
@@ -1672,3 +1674,2 @@
-            packet[4] = v.vz;
-        }
-        if (r->fCC == D_801180A4[i].start + 16)
+        }
+        if (r->fCC == D_801180A4[i].start + 16) {
@@ -1675,0 +1677 @@
+        }
```

### P149-sibling-unsigned-phase

Use modulo-word arithmetic for the timer products and subtraction after allocation. The timer and signed row coefficients can otherwise overflow signed int before narrowing.

10 lines / 50 score / 764/764 bytes. Private single-function link 0 lines / 0 score / 764/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1632,0 +1633 @@
+
@@ -1636,2 +1636,0 @@
-            u32 elapsed = r->fCC;
-            s32 base = D_801180A4[i].start;
@@ -1639 +1638,2 @@
-            s32 height, radial;
+            s16 height;
+            s16 radial;
@@ -1641,2 +1641,3 @@
-            SVECTOR v;
-            if (elapsed < (u32)base) {
+            SVECTOR point;
+
+            if ((u32)r->fCC < (u32)D_801180A4[i].start) {
@@ -1644 +1645 @@
-                green = 0xe0;
+                green = 0xE0;
@@ -1647,2 +1648,2 @@
-                height = (D_801180A4[i].rise / 16) * elapsed;
-                radial = (D_801180A4[i].radius / 16) * elapsed;
+                height = (D_801180A4[i].rise / 16) * (u32)r->fCC;
+                radial = (D_801180A4[i].radius / 16) * (u32)r->fCC;
@@ -1650,4 +1651,4 @@
-                u32 delta = elapsed - base;
-                s16 d = delta;
-                red = 0x60 - d * 6;
-                green = -0x20 - d * 14;
+                s16 phase = (u32)r->fCC - D_801180A4[i].start;
+
+                red = 0x60 - phase * 6;
+                green = -0x20 - phase * 14;
@@ -1656,4 +1657,4 @@
-                height = base * (D_801180A4[i].rise / 16);
-                radial = base * (D_801180A4[i].radius / 16);
-                height += delta * (D_801180A4[i].rise / 32);
-                radial += delta * (D_801180A4[i].radius / 32);
+                height = D_801180A4[i].start * (D_801180A4[i].rise / 16);
+                radial = D_801180A4[i].start * (D_801180A4[i].radius / 16);
+                height += phase * (D_801180A4[i].rise / 32);
+                radial += phase * (D_801180A4[i].radius / 32);
@@ -1661,5 +1662,7 @@
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = r->pos.y + height;
-            packet[1] = ((blue & 0xff) << 16) | ((green & 0xff) << 8) | 0x2e000000 | (red & 0xff);
-            packet[2] = ((u32)(u16)v.vy << 16) + v.vx;
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
@@ -1668 +1670,0 @@
-            packet[3] = 0x3d482040;
@@ -1672,3 +1674,2 @@
-            packet[4] = v.vz;
-        }
-        if (r->fCC == D_801180A4[i].start + 16)
+        }
+        if (r->fCC == D_801180A4[i].start + 16) {
@@ -1675,0 +1677 @@
+        }
```

### P149-ring-kind-phase

Use the shared, layout-checked ring kind at the expand width update. Preserve signed halfword phase and modulo-word timer arithmetic. Fade needs no width update.

10 lines / 50 score / 764/764 bytes. Private single-function link 0 lines / 0 score / 764/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1632 +1632,2 @@
-    u8 i;
+    u8 i; /* The row subscript and loop bound both use the low byte. */
+
@@ -1636,2 +1636,0 @@
-            u32 elapsed = r->fCC;
-            s32 base = D_801180A4[i].start;
@@ -1639 +1638,2 @@
-            s32 height, radial;
+            s16 height;
+            s16 radial;
@@ -1641,2 +1641,3 @@
-            SVECTOR v;
-            if (elapsed < (u32)base) {
+            SVECTOR point;
+
+            if ((u32)r->fCC < (u32)D_801180A4[i].start) {
@@ -1644 +1645 @@
-                green = 0xe0;
+                green = 0xE0;
@@ -1647,2 +1648,2 @@
-                height = (D_801180A4[i].rise / 16) * elapsed;
-                radial = (D_801180A4[i].radius / 16) * elapsed;
+                height = (D_801180A4[i].rise / 16) * (u32)r->fCC;
+                radial = (D_801180A4[i].radius / 16) * (u32)r->fCC;
@@ -1650,4 +1651,5 @@
-                u32 delta = elapsed - base;
-                s16 d = delta;
-                red = 0x60 - d * 6;
-                green = -0x20 - d * 14;
+                /* The colour ramp uses the signed low half of the elapsed time. */
+                s16 phase = (u32)r->fCC - D_801180A4[i].start;
+
+                red = 0x60 - phase * 6;
+                green = -0x20 - phase * 14;
@@ -1656,4 +1658,4 @@
-                height = base * (D_801180A4[i].rise / 16);
-                radial = base * (D_801180A4[i].radius / 16);
-                height += delta * (D_801180A4[i].rise / 32);
-                radial += delta * (D_801180A4[i].radius / 32);
+                height = D_801180A4[i].start * (D_801180A4[i].rise / 16);
+                radial = D_801180A4[i].start * (D_801180A4[i].radius / 16);
+                height += phase * (D_801180A4[i].rise / 32);
+                radial += phase * (D_801180A4[i].radius / 32);
@@ -1661,5 +1663,7 @@
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = r->pos.y + height;
-            packet[1] = ((blue & 0xff) << 16) | ((green & 0xff) << 8) | 0x2e000000 | (red & 0xff);
-            packet[2] = ((u32)(u16)v.vy << 16) + v.vx;
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
@@ -1668 +1671,0 @@
-            packet[3] = 0x3d482040;
@@ -1672,3 +1675,2 @@
-            packet[4] = v.vz;
-        }
-        if (r->fCC == D_801180A4[i].start + 16)
+        }
+        if (r->fCC == D_801180A4[i].start + 16) {
@@ -1675,0 +1678 @@
+        }
```

## P150 · Stg_route_turn_advance

Source `src/ovl/st19/proximity_actor_shots.c`.

### P150-gap-wide

Evaluate the difference in word precision while keeping the stored heading and facing as halfwords.

25 lines / 1213 score / 428/424 bytes. Private single-function link 24 lines / 1208 score / 428/424 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1972 +1972 @@
-            gap = rec->f56 - heading;
+            gap = (s32)rec->f56 - heading;
@@ -1978 +1978 @@
-            gap = rec->f56 - heading;
+            gap = (s32)rec->f56 - heading;
```

### P150-native-heading

The target loads a signed heading once after each step. Share its sign-extended word between the gap and overshoot comparisons.

41 lines / 1767 score / 404/424 bytes. Private single-function link 42 lines / 1772 score / 404/424 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1965 +1965 @@
-    s16 heading = route->heading;
+    s32 heading = route->heading;
```

### P150-stored-facing

Represent both angles by their signed word values after load. Keep the masked new facing in its real halfword destination.

40 lines / 1945 score / 404/424 bytes. Private single-function link 41 lines / 1950 score / 404/424 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1964,2 +1964,2 @@
-    s16 facing = rec->f56;
-    s16 heading = route->heading;
+    s32 facing = rec->f56;
+    s32 heading = route->heading;
```

### P150-return-through-field

Reload the updated facing once in the wraparound branches and reuse that value at each comparison.

25 lines / 1213 score / 428/424 bytes. Private single-function link 24 lines / 1208 score / 428/424 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1970,0 +1971 @@
+            facing = rec->f56;
@@ -1972 +1973 @@
-            gap = rec->f56 - heading;
+            gap = facing - heading;
@@ -1974 +1975 @@
-            if (gap >= 0x800 || rec->f56 < heading) goto move;
+            if (gap >= 0x800 || facing < heading) goto move;
@@ -1976,0 +1978 @@
+            facing = rec->f56;
@@ -1978 +1980 @@
-            gap = rec->f56 - heading;
+            gap = facing - heading;
@@ -1980 +1982 @@
-            if (gap >= 0x800 || heading < rec->f56) goto move;
+            if (gap >= 0x800 || heading < facing) goto move;
```

### P150-sibling-turn-branches

Use the signed field comparisons and branch-local arrival calls of the st05 masked-code family. Keep the target overlay’s route record and point table.

6 lines / 30 score / 424/424 bytes. Private single-function link 0 lines / 0 score / 424/424 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1963,12 +1963,11 @@
-    /* s16 as the asm's lh/sh show (signed compares, narrow stores back; the 10-23 narrow rule); this gives the original 0x48 frame. */
-    s16 facing = rec->f56;
-    s16 heading = route->heading;
-    s32 gap = facing - heading;
-    gap = abs(gap);
-    if (gap >= 0x800) {
-        if (heading < facing) {
-            rec->f56 = (facing + 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || rec->f56 < heading) goto move;
+    s32 diff;
+
+    diff = rec->f56 - route->heading;
+    if (abs(diff) >= 0x800) {
+        if (route->heading < rec->f56) {
+            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 >= route->heading) {
+                rec->f56 = route->heading;
+                rec->f09 = 3;
+                Stg_route_point_event(rec);
+            }
@@ -1976,10 +1975,14 @@
-            rec->f56 = (facing - 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || heading < rec->f56) goto move;
-        }
-    } else if (heading < facing) {
-        rec->f56 = (facing - 0x14) & 0xFFF;
-        heading = route->heading;
-        if (heading < rec->f56) goto move;
+            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 <= route->heading) {
+                rec->f56 = route->heading;
+                rec->f09 = 3;
+                Stg_route_point_event(rec);
+            }
+        }
+    } else if (route->heading < rec->f56) {
+        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+        if (rec->f56 <= route->heading) {
+            rec->f56 = route->heading;
+            rec->f09 = 3;
+            Stg_route_point_event(rec);
+        }
@@ -1987,8 +1990,7 @@
-        rec->f56 = (facing + 0x14) & 0xFFF;
-        heading = route->heading;
-        if (rec->f56 < heading) goto move;
-    }
-    rec->f56 = heading;
-    rec->f09 = 3;
-    Stg_route_point_event(rec);
-move:
+        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+        if (rec->f56 >= route->heading) {
+            rec->f56 = route->heading;
+            rec->f09 = 3;
+            Stg_route_point_event(rec);
+        }
+    }
```

### P150-sibling-single-arrival

Share the real route arrival action, preserving the sibling’s gap and overshoot predicates and all route-field reloads.

38 lines / 1877 score / 440/424 bytes. Private single-function link 38 lines / 1877 score / 440/424 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1963,12 +1963,9 @@
-    /* s16 as the asm's lh/sh show (signed compares, narrow stores back; the 10-23 narrow rule); this gives the original 0x48 frame. */
-    s16 facing = rec->f56;
-    s16 heading = route->heading;
-    s32 gap = facing - heading;
-    gap = abs(gap);
-    if (gap >= 0x800) {
-        if (heading < facing) {
-            rec->f56 = (facing + 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || rec->f56 < heading) goto move;
+    s32 diff;
+
+    diff = rec->f56 - route->heading;
+    if (abs(diff) >= 0x800) {
+        if (route->heading < rec->f56) {
+            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 >= route->heading) {
+                goto arrived;
+            }
@@ -1976,10 +1973,10 @@
-            rec->f56 = (facing - 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || heading < rec->f56) goto move;
-        }
-    } else if (heading < facing) {
-        rec->f56 = (facing - 0x14) & 0xFFF;
-        heading = route->heading;
-        if (heading < rec->f56) goto move;
+            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 <= route->heading) {
+                goto arrived;
+            }
+        }
+    } else if (route->heading < rec->f56) {
+        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+        if (rec->f56 <= route->heading) {
+            goto arrived;
+        }
@@ -1987,5 +1984,8 @@
-        rec->f56 = (facing + 0x14) & 0xFFF;
-        heading = route->heading;
-        if (rec->f56 < heading) goto move;
-    }
-    rec->f56 = heading;
+        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+        if (rec->f56 >= route->heading) {
+            goto arrived;
+        }
+    }
+    goto move;
+arrived:
+    rec->f56 = route->heading;
```

## P151 · St19_sparks_step_draw

Source `src/ovl/st19/sparks_and_particles.c`.

### P151-advance-counter

Carry the counter address around the 16-slot loop to reduce the lifetime of its index and record base.

77 lines / 4467 score / 376/436 bytes. Private single-function link 77 lines / 4467 score / 376/436 bytes.

```diff
--- src/ovl/st19/sparks_and_particles.c
+++ src/ovl/st19/sparks_and_particles.c
@@ -556,2 +556,3 @@
-    for (spark_index = 0; spark_index < 16; spark_index++) {
-        u8 *spark_counter = (u8 *)rec + 0x28 + spark_index * 2; /* PS1-layout: the counter bytes at +0x28, 2 apart */
+    u8 *spark_counter = (u8 *)rec + 0x28;
+    for (spark_index = 0; spark_index < 16; spark_index++, spark_counter += 2) {
+         /* PS1-layout: the counter bytes at +0x28, 2 apart */
```

### P151-defined-point-pairs

Replace all four wide/narrow alias accesses with a numeric low-half conversion or a registered halfword-pair operation. Keep the proved pad residue and allocation order.

72 lines / 4216 score / 384/436 bytes. Private single-function link 72 lines / 4216 score / 384/436 bytes.

```diff
--- src/ovl/st19/sparks_and_particles.c
+++ src/ovl/st19/sparks_and_particles.c
@@ -560 +560 @@
-        s16 vertex_words[4];
+        SVECTOR point;
@@ -570,3 +570,3 @@
-        vertex_words[0] = rec->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
-        vertex_words[2] = *(u16 *)&rec->f20; /* PS1-layout: the low halfword */
-        vertex_words[1] = *(u16 *)((u8 *)rec + 0x1E) - (*spark_counter << 2); /* PS1-layout */
+        point.vx = rec->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
+        point.vz = (u16)rec->f20; /* PS1-layout: the low halfword */
+        point.vy = PS1_GET_WORD_HI_U16(rec->f1C) - (*spark_counter << 2); /* PS1-layout */
@@ -582,3 +582,3 @@
-        PS1_RESIDUE(vertex_words[3]); /* the word copy below takes vertex_words[3] too; the original leaves it as stack residue */
-        pkt[2] = *(u32 *)&vertex_words[0]; /* PS1-layout */
-        pkt[4] = *(u32 *)&vertex_words[2]; /* PS1-layout */
+        PS1_RESIDUE(point.pad); /* the word copy below takes point.pad too; the original leaves it as stack residue */
+        pkt[2] = PS1_GET_HALF_PAIR_WORD(point.vx, point.vy); /* PS1-layout */
+        pkt[4] = PS1_GET_HALF_PAIR_WORD(point.vz, point.pad); /* PS1-layout */
```

## P152 · Stg_transition_step

Source `src/ovl/st1a/title_sequence.c`.

### P152-slot-zero-source

Follow the newly traced D_8012FF64 title spawn record through its unchecked class-40 allocation. Model the low-RAM point on the failed-allocation path. This control deliberately leaves Phase 2 unresolved.

0 lines / 0 score / 532/532 bytes. Private single-function link 0 lines / 0 score / 532/532 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/title_sequence.c
+++ src/ovl/st1a/title_sequence.c
@@ -69 +69 @@
-                    effect->f38 = *PS1_P(StgPos, source_address + 0x180 + slot * 8);
+                    effect->f38 = *PS1_P_LOW(StgPos, source_address + 0x180 + slot * 8);
```

### P152-slot-zero-release-guard

Separate a failed slot-zero allocation from an allocated owner before calling the class-40 free routine. Diagnostic only: the guard changes PS1 zero-address side effects.

14 lines / 355 score / 544/532 bytes. Private single-function link 14 lines / 355 score / 544/532 bytes.

```diff
--- src/ovl/st1a/title_sequence.c
+++ src/ovl/st1a/title_sequence.c
@@ -48 +48,2 @@
-            Pool_defer_class40_free((u8 *)PS1_P(StgRec, record->f24));
+            if (record->f24 != 0)
+                Pool_defer_class40_free((u8 *)PS1_P(StgRec, record->f24));
@@ -69 +70 @@
-                    effect->f38 = *PS1_P(StgPos, source_address + 0x180 + slot * 8);
+                    effect->f38 = *PS1_P_LOW(StgPos, source_address + 0x180 + slot * 8);
```

## P154 · Stg_actor_init

Source `src/ovl/st1a/ground_actors.c`.

### P154-scale-view

Use the established multi-field scale view so x and y each receive the target halfword store.

20 lines / 1085 score / 288/300 bytes. Private single-function link 18 lines / 1070 score / 288/300 bytes.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -695,3 +695,5 @@
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
```

### P154-life-before-clear

Fetch the descriptor life byte before the byte write that can alias the global table, then store both scaled hit points.

14 lines / 270 score / 300/300 bytes. Private single-function link 10 lines / 250 score / 300/300 bytes.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -694,4 +694,7 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    s32 life;
+
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -709,0 +713 @@
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -711,2 +715,2 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
```

### P154-life-split-fields

Keep the descriptor load before the byte clear and issue each long clear or flag store through the declared field widths.

14 lines / 270 score / 300/300 bytes. Private single-function link 10 lines / 250 score / 300/300 bytes.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -694,4 +694,7 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    s32 life;
+
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -709,0 +713 @@
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -711,2 +715,2 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
@@ -714,4 +718,4 @@
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
@@ -721 +725 @@
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
```

### P154-flags-before-motion

Resolve both descriptor values before zeroing the motion fields so the compiler cannot move unrelated word stores into the table-read sequence.

19 lines / 1030 score / 296/300 bytes. Private single-function link 15 lines / 1010 score / 296/300 bytes.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -694,4 +694,7 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    s32 life;
+
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -709,0 +713 @@
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -711,2 +715,3 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
@@ -714,5 +719,5 @@
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+
@@ -721 +726 @@
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
```

### P154-second-descriptor

Capture the second descriptor before resetting motion and read its flag byte afterwards, matching the split between the pointer and its eventual byte load.

21 lines / 850 score / 296/300 bytes. Private single-function link 17 lines / 830 score / 296/300 bytes.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -694,4 +694,8 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -709,0 +714 @@
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -711,2 +716,3 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
@@ -714,5 +720,5 @@
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    type_flags = descriptor[0xB] | 0x01000000;
@@ -721 +727 @@
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
```

### P154-second-kind

Capture only the kind byte before zeroing the motion fields and resolve its flag descriptor after the clears.

14 lines / 270 score / 300/300 bytes. Private single-function link 10 lines / 250 score / 300/300 bytes.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -694,4 +694,8 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u32 kind;
+    s32 life;
+
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -709,0 +714 @@
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -711,2 +716,3 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    kind = actor->f02;
@@ -714,5 +720,5 @@
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[kind])[0xB] | 0x01000000;
@@ -721 +727 @@
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
```

### P154-table-after-state

Capture the descriptor table after state before the word clears, in the register used for the second indexed lookup.

14 lines / 665 score / 300/300 bytes. Private single-function link 11 lines / 640 score / 300/300 bytes.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -694,4 +694,8 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u32 *kinds;
+    s32 life;
+
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -709,0 +714 @@
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -711,2 +716,3 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    kinds = PS1_P(u32, D_80098844);
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
@@ -714,5 +720,5 @@
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    type_flags = PS1_P(u8, kinds[actor->f02])[0xB] | 0x01000000;
@@ -721 +727 @@
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
```

### P154-table-after-life

Capture the descriptor table after life before the word clears, in the register used for the second indexed lookup.

14 lines / 665 score / 300/300 bytes. Private single-function link 11 lines / 640 score / 300/300 bytes.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -694,4 +694,8 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u32 *kinds;
+    s32 life;
+
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -709,0 +714 @@
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -711,2 +716,3 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    kinds = PS1_P(u32, D_80098844);
@@ -714,5 +720,5 @@
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    type_flags = PS1_P(u8, kinds[actor->f02])[0xB] | 0x01000000;
@@ -721 +727 @@
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
```

### P154-chase-result

Use the same chase subrecord and hit-result word as the next state in this overlay. Chase_init receives the real chase member, and its adjacent result is cleared.

13 lines / 355 score / 300/300 bytes. Private single-function link 9 lines / 335 score / 300/300 bytes.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,0 +693 @@
+    StgChase348 *tail = (StgChase348 *)((u8 *)actor + 0x348);
@@ -694,4 +695,7 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    s32 life;
+
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -708 +712 @@
-    Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
+    Chase_init(tail->chase, 4, -0x60);
@@ -709,0 +714 @@
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -711,2 +716,2 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
@@ -714,4 +719,4 @@
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
+    tail->hit = 0;
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
@@ -721 +726 @@
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
```

### P154-life-descriptor

Name the two distinct byte members of the type descriptor, reloading its address after the actor clears.

14 lines / 270 score / 300/300 bytes. Private single-function link 10 lines / 250 score / 300/300 bytes.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,0 +693 @@
+    typedef struct { u8 header[8]; u8 life; u8 reserved[2]; u8 flags; } TypeRow;
@@ -694,4 +695,7 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    s32 life;
+
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -709,0 +714 @@
+    life = PS1_P(TypeRow, PS1_P(u32, D_80098844)[actor->f02])->life;
@@ -711,2 +716,2 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
@@ -714,5 +719,5 @@
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    type_flags = PS1_P(TypeRow, PS1_P(u32, D_80098844)[actor->f02])->flags | 0x01000000;
@@ -721 +726 @@
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
```

### P154-chase-and-descriptor

Combine the named descriptor fields with the established chase and result view.

13 lines / 355 score / 300/300 bytes. Private single-function link 9 lines / 335 score / 300/300 bytes.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,0 +693,2 @@
+    StgChase348 *tail = (StgChase348 *)((u8 *)actor + 0x348);
+    typedef struct { u8 header[8]; u8 life; u8 reserved[2]; u8 flags; } TypeRow;
@@ -694,4 +696,7 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    s32 life;
+
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -708 +713 @@
-    Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
+    Chase_init(tail->chase, 4, -0x60);
@@ -709,0 +715 @@
+    life = PS1_P(TypeRow, PS1_P(u32, D_80098844)[actor->f02])->life;
@@ -711,2 +717,2 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
@@ -714,5 +720,5 @@
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    tail->hit = 0;
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    type_flags = PS1_P(TypeRow, PS1_P(u32, D_80098844)[actor->f02])->flags | 0x01000000;
@@ -721 +727 @@
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
```

## P156 · St1a_actor_init_with_owner

Source `src/ovl/st1a/actor_chaser.c`.

### P156-dispatch-record

The handler argument is live in a0 before the increment load. Tie the byte increment to delivery of that same argument, unlike fnlstage1’s cast on the assigned value.

1 lines / 5 score / 76/76 bytes. Private single-function link 1 lines / 5 score / 76/76 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2409,2 +2409 @@
-    rec->f08++;
-    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
+    MainGate_step_kind_13_scene_indexed_mode((rec->f08++, rec), owner);
```

## P157 · Stg_draw_radial_bands

Source `src/ovl/st1a/foe_combat.c`.

### P157-row-cursor

Walk one typed table row per iteration alongside the counter, replacing repeated base-plus-row-size expressions.

100 lines / 5975 score / 612/680 bytes. Private single-function link 100 lines / 5975 score / 612/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2193 +2193,2 @@
-    for (band = 0; band < 24; band++) {
+    StgRingBand *row;
+    for (band = 0, row = D_80132DFC; band < 24; band++, row++) {
@@ -2195 +2196 @@
-        if (D_80132DFC[band].start < age && age < D_80132DFC[band].start + 16) {
+        if (row->start < age && age < row->start + 16) {
@@ -2198,4 +2199,4 @@
-            delta = age - (u16)D_80132DFC[band].start;
-            angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
-            height = (s16)(D_80132DFC[band].height - delta * (D_80132DFC[band].height / 16));
-            radius = (s16)(D_80132DFC[band].radius - delta * (D_80132DFC[band].radius / 16));
+            delta = age - (u16)row->start;
+            angle = (row->angle + (s16)delta * 24) & 0xFFF;
+            height = (s16)(row->height - delta * (row->height / 16));
+            radius = (s16)(row->radius - delta * (row->radius / 16));
```

## P158 · St1a_choose_next_state

Source `src/ovl/st1a/foe_combat.c`.

### P158-pick-index

Use independent halfword indices for the two loops to separate their live ranges.

47 lines / 500 score / 480/480 bytes. Private single-function link 35 lines / 580 score / 480/480 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2263,2 +2263,3 @@
-    for (weightIndex = 0; weightIndex < 5; weightIndex++) {
-        prefixWeight += weights[weightIndex];
+    { s16 pickIndex;
+    for (pickIndex = 0; pickIndex < 5; pickIndex++) {
+        prefixWeight += weights[pickIndex];
@@ -2269 +2270 @@
-    rec->f09 = D_80132EDC[weightIndex];
+    rec->f09 = D_80132EDC[pickIndex];
@@ -2280,0 +2282 @@
+}
```

### P158-sum-loaded-weight

Use one byte load for the accepted weight and store it before accumulating the signed halfword total.

36 lines / 445 score / 480/480 bytes. Private single-function link 24 lines / 525 score / 480/480 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2258,2 +2258,3 @@
-            weightSum += weights[weightIndex];
-            D_80132ED4[weightIndex] = weights[weightIndex];
+            u8 weight = weights[weightIndex];
+            D_80132ED4[weightIndex] = weight;
+            weightSum += weight;
```

### P158-conditional-weights

Read the half-life threshold before selecting either table. The reference compares before it materializes the alternate weights.

36 lines / 780 score / 480/480 bytes. Private single-function link 26 lines / 730 score / 480/480 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2241,0 +2242 @@
+    s32 half_life;
@@ -2247,2 +2248,4 @@
-        weights = D_80132ECC;
-        if (rec->f6E >= ((s16)rec->fB0 >> 1)) {
+        half_life = (s16)rec->fB0 >> 1;
+        if (rec->f6E < half_life) {
+            weights = D_80132ECC;
+        } else {
```

### P158-threshold-weights

Choose the default and low-life weight arrays with one conditional value after both threshold loads.

36 lines / 780 score / 480/480 bytes. Private single-function link 26 lines / 730 score / 480/480 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2241,0 +2242 @@
+    s32 half_life;
@@ -2247,4 +2248,2 @@
-        weights = D_80132ECC;
-        if (rec->f6E >= ((s16)rec->fB0 >> 1)) {
-            weights = D_80132EC4;
-        }
+        half_life = (s16)rec->fB0 >> 1;
+        weights = rec->f6E < half_life ? D_80132ECC : D_80132EC4;
```

### P158-choice-roll

Compute the fixed random remainder after the first walk and keep it across the five prefix comparisons.

52 lines / 900 score / 480/480 bytes. Private single-function link 43 lines / 840 score / 480/480 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2241,0 +2242 @@
+    s32 roll;
@@ -2261,0 +2263 @@
+    roll = (s32)choice->random % weightSum;
@@ -2265 +2267 @@
-        if ((s32)choice->random % weightSum < prefixWeight) { /* PS1-layout: random halfword */
+        if (roll < prefixWeight) { /* PS1-layout: random halfword */
```

### P158-threshold-roll

Combine the explicit table selection and one sampled random remainder to separate the selection and traversal live ranges.

52 lines / 1095 score / 480/480 bytes. Private single-function link 43 lines / 1045 score / 480/480 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2241,0 +2242 @@
+    s32 half_life, roll;
@@ -2247,2 +2248,4 @@
-        weights = D_80132ECC;
-        if (rec->f6E >= ((s16)rec->fB0 >> 1)) {
+        half_life = (s16)rec->fB0 >> 1;
+        if (rec->f6E < half_life) {
+            weights = D_80132ECC;
+        } else {
@@ -2261,0 +2265 @@
+    roll = (s32)choice->random % weightSum;
@@ -2265 +2269 @@
-        if ((s32)choice->random % weightSum < prefixWeight) { /* PS1-layout: random halfword */
+        if (roll < prefixWeight) { /* PS1-layout: random halfword */
```

## P160 · Stg_init_scaled_motion

Source `src/ovl/st1a/boss_and_shots.c`.

### P160-matrix-local

Name the matrix shared by rotation and scaling at its first use to test the missing intermediate base formation.

45 lines / 2325 score / 680/684 bytes. Private single-function link 45 lines / 2325 score / 680/684 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2577,0 +2578 @@
+    MATRIX *matrix;
@@ -2599 +2600,2 @@
-        RotMatrixY((u32)record->f09<<8,(MATRIX *)((u8 *)record+0x8C)); /* PS1-layout */
+        matrix = (MATRIX *)((u8 *)record+0x8C);
+        RotMatrixY((u32)record->f09<<8,matrix); /* PS1-layout */
@@ -2601 +2603 @@
-        ScaleMatrix((MATRIX *)((u8 *)record+0x8C),&scale); /* PS1-layout */
+        ScaleMatrix(matrix,&scale); /* PS1-layout */
```

### P160-draw-transform

Use the existing draw record, whose transform begins four bytes after its tag, for both the five initial words and the library matrix arguments.

45 lines / 2325 score / 680/684 bytes. Private single-function link 45 lines / 2325 score / 680/684 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2576,0 +2577 @@
+    St1aSpinDraw *draw = (St1aSpinDraw *)((u8 *)record + 0x88);
@@ -2598,2 +2599,2 @@
-        record->f8C=0x200; record->f90=0; record->f94=0x200; record->f98=0; record->f9C=0x200;
-        RotMatrixY((u32)record->f09<<8,(MATRIX *)((u8 *)record+0x8C)); /* PS1-layout */
+        draw->transform.words[0]=0x200; draw->transform.words[1]=0; draw->transform.words[2]=0x200; draw->transform.words[3]=0; draw->transform.words[4]=0x200;
+        RotMatrixY((u32)record->f09<<8,&draw->transform.matrix); /* PS1-layout */
@@ -2601 +2602 @@
-        ScaleMatrix((MATRIX *)((u8 *)record+0x8C),&scale); /* PS1-layout */
+        ScaleMatrix(&draw->transform.matrix,&scale); /* PS1-layout */
```

### P160-draw-coordinates

Carry the enclosing draw record across the saved coordinate stores and matrix operations.

45 lines / 2325 score / 680/684 bytes. Private single-function link 45 lines / 2325 score / 680/684 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2576,0 +2577 @@
+    St1aSpinDraw *draw = (St1aSpinDraw *)((u8 *)record + 0x88);
@@ -2591,2 +2592,2 @@
-        *(s16 *)((u8 *)record+0xAC)=motion->pos.x; /* PS1-layout: saved x halfword. */
-        record->f50=0; record->fAE=motion->pos.y; record->fB0=motion->pos.z;
+        draw->f24=motion->pos.x; /* PS1-layout: saved x halfword. */
+        record->f50=0; draw->depth=motion->pos.y; record->fB0=motion->pos.z;
@@ -2596 +2597 @@
-        record->fB4=0x02808080; record->f08++;
+        draw->color=0x02808080; record->f08++;
@@ -2598,2 +2599,2 @@
-        record->f8C=0x200; record->f90=0; record->f94=0x200; record->f98=0; record->f9C=0x200;
-        RotMatrixY((u32)record->f09<<8,(MATRIX *)((u8 *)record+0x8C)); /* PS1-layout */
+        draw->transform.words[0]=0x200; draw->transform.words[1]=0; draw->transform.words[2]=0x200; draw->transform.words[3]=0; draw->transform.words[4]=0x200;
+        RotMatrixY((u32)record->f09<<8,&draw->transform.matrix); /* PS1-layout */
@@ -2601 +2602 @@
-        ScaleMatrix((MATRIX *)((u8 *)record+0x8C),&scale); /* PS1-layout */
+        ScaleMatrix(&draw->transform.matrix,&scale); /* PS1-layout */
@@ -2611,2 +2612,2 @@
-        record->fAE=motion->pos.y; record->fB0=motion->pos.z;
-        *(s16 *)((u8 *)record+0xAC)=motion->pos.x; /* PS1-layout */
+        draw->depth=motion->pos.y; record->fB0=motion->pos.z;
+        draw->f24=motion->pos.x; /* PS1-layout */
```

## P161 · Stg_step_scaled_motion

Source `src/ovl/st1a/boss_and_shots.c`.

### P161-direct-position

Use the actual named record position at each access instead of keeping a pointer to it across calls.

55 lines / 2116 score / 704/704 bytes. Private single-function link 50 lines / 2086 score / 704/704 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2631 +2631 @@
-    StgPos *position = &((StgMove *)record)->pos; /* PS1-layout: real position sub-record, used for x/y/z. */
+
@@ -2637,2 +2637,2 @@
-        if (position->y < -2001) { record->state=8; record->f08++; }
-    } else if (position->y >= 0) {
+        if (record->pos.y < -2001) { record->state=8; record->f08++; }
+    } else if (record->pos.y >= 0) {
@@ -2644 +2644 @@
-            effect->f38.x=position->x; effect->f38.y=position->y; effect->f38.z=position->z;
+            effect->f38.x=record->pos.x; effect->f38.y=record->pos.y; effect->f38.z=record->pos.z;
@@ -2653,4 +2653,4 @@
-    position->y=(u32)((StgMove *)record)->fix.y>>16;
-    *(s16 *)((u8 *)record+0xAC)=position->x=(u32)((StgMove *)record)->fix.x>>16; /* PS1-layout: saved coordinate halfword. */
-    record->fB0=position->z=(u32)((StgMove *)record)->fix.z>>16;
-    record->fAE=position->y;
+    record->pos.y=(u32)((StgMove *)record)->fix.y>>16;
+    *(s16 *)((u8 *)record+0xAC)=record->pos.x=(u32)((StgMove *)record)->fix.x>>16; /* PS1-layout: saved coordinate halfword. */
+    record->fB0=record->pos.z=(u32)((StgMove *)record)->fix.z>>16;
+    record->fAE=record->pos.y;
```

### P161-draw-transform

Use the existing draw record, whose transform begins four bytes after its tag, for both the five initial words and the library matrix arguments.

50 lines / 2482 score / 716/704 bytes. Private single-function link 54 lines / 2512 score / 716/704 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2632,0 +2633 @@
+    St1aSpinDraw *draw = (St1aSpinDraw *)((u8 *)record + 0x88);
@@ -2669,2 +2670,2 @@
-    record->f8C=0x200; record->f90=0; record->f94=0x200; record->f98=0; record->f9C=0x200;
-    RotMatrixY((u32)record->f09<<8,(MATRIX *)((u8 *)record+0x8C)); /* PS1-layout */
+    draw->transform.words[0]=0x200; draw->transform.words[1]=0; draw->transform.words[2]=0x200; draw->transform.words[3]=0; draw->transform.words[4]=0x200;
+    RotMatrixY((u32)record->f09<<8,&draw->transform.matrix); /* PS1-layout */
@@ -2672 +2673 @@
-    ScaleMatrix((MATRIX *)((u8 *)record+0x8C),&scale); /* PS1-layout */
+    ScaleMatrix(&draw->transform.matrix,&scale); /* PS1-layout */
```

### P161-draw-coordinates

Carry the enclosing draw record across the saved coordinate stores and matrix operations.

49 lines / 2534 score / 732/704 bytes. Private single-function link 51 lines / 2554 score / 732/704 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2632,0 +2633 @@
+    St1aSpinDraw *draw = (St1aSpinDraw *)((u8 *)record + 0x88);
@@ -2654 +2655 @@
-    *(s16 *)((u8 *)record+0xAC)=position->x=(u32)((StgMove *)record)->fix.x>>16; /* PS1-layout: saved coordinate halfword. */
+    draw->f24=position->x=(u32)((StgMove *)record)->fix.x>>16; /* PS1-layout: saved coordinate halfword. */
@@ -2656 +2657 @@
-    record->fAE=position->y;
+    draw->depth=position->y;
@@ -2669,2 +2670,2 @@
-    record->f8C=0x200; record->f90=0; record->f94=0x200; record->f98=0; record->f9C=0x200;
-    RotMatrixY((u32)record->f09<<8,(MATRIX *)((u8 *)record+0x8C)); /* PS1-layout */
+    draw->transform.words[0]=0x200; draw->transform.words[1]=0; draw->transform.words[2]=0x200; draw->transform.words[3]=0; draw->transform.words[4]=0x200;
+    RotMatrixY((u32)record->f09<<8,&draw->transform.matrix); /* PS1-layout */
@@ -2672 +2673 @@
-    ScaleMatrix((MATRIX *)((u8 *)record+0x8C),&scale); /* PS1-layout */
+    ScaleMatrix(&draw->transform.matrix,&scale); /* PS1-layout */
```

## P162 · St1a_step_spinning_fade

Source `src/ovl/st1a/boss_and_shots.c`.

### P162-size-before-store

Clamp the signed truncated size in one register and store once.

34 lines / 2068 score / 280/300 bytes. Private single-function link 34 lines / 2068 score / 280/300 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2692,3 +2692,6 @@
-    rec->f6E -= 0x200;
-    if (rec->f6E < 0) rec->f6E = 0;
-    else if (rec->f6E > 0x1000) rec->f6E = 0x1000;
+    {
+        s32 size = (s16)(rec->f6E - 0x200);
+        if (size < 0) size = 0;
+        if (size > 0x1000) size = 0x1000;
+        rec->f6E = size;
+    }
```

### P162-clamp-stored-size

Clamp the stored halfword at the upper bound and then at zero, in target load order.

28 lines / 1808 score / 292/300 bytes. Private single-function link 28 lines / 1808 score / 292/300 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2692,0 +2693 @@
+    if (rec->f6E > 0x1000) rec->f6E = 0x1000;
@@ -2694 +2694,0 @@
-    else if (rec->f6E > 0x1000) rec->f6E = 0x1000;
```

### P162-signed-luminance

Compute luminance in the signed domain, then pack unsigned channel bits so the shifts remain defined.

28 lines / 1808 score / 292/300 bytes. Private single-function link 28 lines / 1808 score / 292/300 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2686 +2686 @@
-    u32 shade;
+    s32 shade;
@@ -2692,0 +2693 @@
+    if (rec->f6E > 0x1000) rec->f6E = 0x1000;
@@ -2694 +2694,0 @@
-    else if (rec->f6E > 0x1000) rec->f6E = 0x1000;
@@ -2706 +2706 @@
-    draw->color = 0x02000000 | shade | (shade << 8) | (shade << 16);
+    draw->color = 0x02000000u | (u32)shade | ((u32)shade << 8) | ((u32)shade << 16);
```

### P162-acquire-draw-on-use

Establish the draw record after the independent clamps, where the reference first needs its address.

28 lines / 1808 score / 292/300 bytes. Private single-function link 28 lines / 1808 score / 292/300 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2684 +2684 @@
-    St1aSpinDraw *draw = (St1aSpinDraw *)((u8 *)rec + 0x88); /* PS1-layout */
+    St1aSpinDraw *draw; /* PS1-layout */
@@ -2692,0 +2693 @@
+    if (rec->f6E > 0x1000) rec->f6E = 0x1000;
@@ -2694 +2695 @@
-    else if (rec->f6E > 0x1000) rec->f6E = 0x1000;
+    draw = (St1aSpinDraw *)((u8 *)rec + 0x88);
```

### P162-turn-after-decay

Store the decayed halfword before the byte-sized rotation increment. A subsequent signed reload feeds the upper clamp in the target.

31 lines / 1458 score / 292/300 bytes. Private single-function link 31 lines / 1458 score / 292/300 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2690,0 +2691 @@
+    rec->f6E -= 0x200;
@@ -2692 +2693 @@
-    rec->f6E -= 0x200;
+    if (rec->f6E > 0x1000) rec->f6E = 0x1000;
@@ -2694 +2694,0 @@
-    else if (rec->f6E > 0x1000) rec->f6E = 0x1000;
```

## P165 · Stg_colour_fade_step

Source `src/ovl/st1a/boss_and_shots.c`.

### P165-named-products

Compute the first channel contribution before call argument evaluation to change its product lifetime.

12 lines / 65 score / 436/436 bytes. Private single-function link 12 lines / 65 score / 436/436 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3250 +3250 @@
-    s32 left;
+    s32 left; s32 weighted;
@@ -3254 +3254,2 @@
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
+        weighted = fade->from.x * step;
+        Fog_set_far_color_and_near((fade->to.x * left + weighted) / fade->steps,
```

### P165-channel-accumulators

Accumulate each channel into its eventual call argument, keeping the second product independent of the quotient destination.

23 lines / 120 score / 436/436 bytes. Private single-function link 23 lines / 120 score / 436/436 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3250 +3250 @@
-    s32 left;
+    s32 left; s32 red; s32 green; s32 blue; s32 near;
@@ -3254,4 +3254,13 @@
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        red = fade->to.x * left;
+        red += fade->from.x * step;
+        red /= fade->steps;
+        green = fade->to.y * left;
+        green += fade->from.y * step;
+        green /= fade->steps;
+        blue = fade->to.z * left;
+        blue += fade->from.z * step;
+        blue /= fade->steps;
+        near = fade->to.w * left;
+        near += fade->from.w * step;
+        near /= fade->steps;
+        Fog_set_far_color_and_near(red, green, blue, near);
```

### P165-unsigned-products

Express the low product and sum in the unsigned word domain, retaining signed truncation for the divide.

8 lines / 40 score / 436/436 bytes. Private single-function link 8 lines / 40 score / 436/436 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3254,4 +3254,4 @@
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        Fog_set_far_color_and_near((s32)((u32)(s32)fade->to.x * left + (u32)(s32)fade->from.x * step) / fade->steps,
+                       (s32)((u32)(s32)fade->to.y * left + (u32)(s32)fade->from.y * step) / fade->steps,
+                       (s32)((u32)(s32)fade->to.z * left + (u32)(s32)fade->from.z * step) / fade->steps,
+                       (s32)((u32)(s32)fade->to.w * left + (u32)(s32)fade->from.w * step) / fade->steps);
```

### P165-wide-second-product

Give the second channel term a full product and narrow to the low word before the signed quotient. Test whether LO can go directly to its distinct consumer register.

8 lines / 40 score / 436/436 bytes. Private single-function link 8 lines / 40 score / 436/436 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3254,4 +3254,4 @@
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        Fog_set_far_color_and_near((s32)((u32)(fade->to.x * left) + (u32)((long long)fade->from.x * step)) / fade->steps,
+                       (s32)((u32)(fade->to.y * left) + (u32)((long long)fade->from.y * step)) / fade->steps,
+                       (s32)((u32)(fade->to.z * left) + (u32)((long long)fade->from.z * step)) / fade->steps,
+                       (s32)((u32)(fade->to.w * left) + (u32)((long long)fade->from.w * step)) / fade->steps);
```

### P165-inline-channel

Factor each genuine interpolation into the same typed blend used by all four call arguments. Keep both signed endpoint loads visible to the inliner.

8 lines / 40 score / 436/436 bytes. Private single-function link 8 lines / 40 score / 436/436 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3244,0 +3245,4 @@
+static __inline__ s32 Stg_blend_fog_channel(s16 from, s16 to, s32 step, s32 left, s32 total) {
+    return (to * left + from * step) / total;
+}
+
@@ -3254,4 +3258,4 @@
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        Fog_set_far_color_and_near(Stg_blend_fog_channel(fade->from.x, fade->to.x, step, left, fade->steps),
+                       Stg_blend_fog_channel(fade->from.y, fade->to.y, step, left, fade->steps),
+                       Stg_blend_fog_channel(fade->from.z, fade->to.z, step, left, fade->steps),
+                       Stg_blend_fog_channel(fade->from.w, fade->to.w, step, left, fade->steps));
```

### P165-frame-weights

Hold the duration shared by all four channel divisors along with the elapsed count; preserve the post-call reread for deletion.

8 lines / 40 score / 436/436 bytes. Private single-function link 8 lines / 40 score / 436/436 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3249,0 +3250 @@
+    s32 total = fade->steps;
@@ -3252,6 +3253,6 @@
-    if (fade->steps != 0) {
-        left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+    if (total != 0) {
+        left = total - step;
+        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / total,
+                       (fade->to.y * left + fade->from.y * step) / total,
+                       (fade->to.z * left + fade->from.z * step) / total,
+                       (fade->to.w * left + fade->from.w * step) / total);
```

### P165-final-channels

Bind the four final channel values in register-argument order. Each covers a complete interpolation and signed divide before submission.

8 lines / 40 score / 436/436 bytes. Private single-function link 8 lines / 40 score / 436/436 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3254,4 +3254,7 @@
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        {
+        s32 red = (fade->to.x * left + fade->from.x * step) / fade->steps;
+        s32 green = (fade->to.y * left + fade->from.y * step) / fade->steps;
+        s32 blue = (fade->to.z * left + fade->from.z * step) / fade->steps;
+        s32 near = (fade->to.w * left + fade->from.w * step) / fade->steps;
+        Fog_set_far_color_and_near(red, green, blue, near);
+        }
```

## P166 · Stg_colour_fade_step_alt

Source `src/ovl/st1a/boss_and_shots.c`.

### P166-named-products

Compute the first channel contribution before call argument evaluation to change its product lifetime.

12 lines / 65 score / 436/436 bytes. Private single-function link 12 lines / 65 score / 436/436 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3275 +3275 @@
-    s32 left;
+    s32 left; s32 weighted;
@@ -3279 +3279,2 @@
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
+        weighted = fade->from.x * step;
+        Fog_set_far_color_and_near((fade->to.x * left + weighted) / fade->steps,
```

### P166-channel-accumulators

Accumulate each channel into its eventual call argument, keeping the second product independent of the quotient destination.

23 lines / 120 score / 436/436 bytes. Private single-function link 23 lines / 120 score / 436/436 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3275 +3275 @@
-    s32 left;
+    s32 left; s32 red; s32 green; s32 blue; s32 near;
@@ -3279,4 +3279,13 @@
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        red = fade->to.x * left;
+        red += fade->from.x * step;
+        red /= fade->steps;
+        green = fade->to.y * left;
+        green += fade->from.y * step;
+        green /= fade->steps;
+        blue = fade->to.z * left;
+        blue += fade->from.z * step;
+        blue /= fade->steps;
+        near = fade->to.w * left;
+        near += fade->from.w * step;
+        near /= fade->steps;
+        Fog_set_far_color_and_near(red, green, blue, near);
```

### P166-wide-second-product

Give the second channel term a full product and narrow to the low word before the signed quotient. Test whether LO can go directly to its distinct consumer register.

8 lines / 40 score / 436/436 bytes. Private single-function link 8 lines / 40 score / 436/436 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3279,4 +3279,4 @@
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        Fog_set_far_color_and_near((s32)((u32)(fade->to.x * left) + (u32)((long long)fade->from.x * step)) / fade->steps,
+                       (s32)((u32)(fade->to.y * left) + (u32)((long long)fade->from.y * step)) / fade->steps,
+                       (s32)((u32)(fade->to.z * left) + (u32)((long long)fade->from.z * step)) / fade->steps,
+                       (s32)((u32)(fade->to.w * left) + (u32)((long long)fade->from.w * step)) / fade->steps);
```

### P166-inline-channel

Factor each genuine interpolation into the same typed blend used by all four call arguments. Keep both signed endpoint loads visible to the inliner.

8 lines / 40 score / 436/436 bytes. Private single-function link 8 lines / 40 score / 436/436 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3244,0 +3245,4 @@
+static __inline__ s32 Stg_blend_fog_channel(s16 from, s16 to, s32 step, s32 left, s32 total) {
+    return (to * left + from * step) / total;
+}
+
@@ -3279,4 +3283,4 @@
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        Fog_set_far_color_and_near(Stg_blend_fog_channel(fade->from.x, fade->to.x, step, left, fade->steps),
+                       Stg_blend_fog_channel(fade->from.y, fade->to.y, step, left, fade->steps),
+                       Stg_blend_fog_channel(fade->from.z, fade->to.z, step, left, fade->steps),
+                       Stg_blend_fog_channel(fade->from.w, fade->to.w, step, left, fade->steps));
```

### P166-frame-weights

Hold the duration shared by all four channel divisors along with the elapsed count; preserve the post-call reread for deletion.

8 lines / 40 score / 436/436 bytes. Private single-function link 8 lines / 40 score / 436/436 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3274,0 +3275 @@
+    s32 total = fade->steps;
@@ -3277,6 +3278,6 @@
-    if (fade->steps != 0) {
-        left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+    if (total != 0) {
+        left = total - step;
+        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / total,
+                       (fade->to.y * left + fade->from.y * step) / total,
+                       (fade->to.z * left + fade->from.z * step) / total,
+                       (fade->to.w * left + fade->from.w * step) / total);
```

### P166-final-channels

Bind the four final channel values in register-argument order. Each covers a complete interpolation and signed divide before submission.

8 lines / 40 score / 436/436 bytes. Private single-function link 8 lines / 40 score / 436/436 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3279,4 +3279,7 @@
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        {
+        s32 red = (fade->to.x * left + fade->from.x * step) / fade->steps;
+        s32 green = (fade->to.y * left + fade->from.y * step) / fade->steps;
+        s32 blue = (fade->to.z * left + fade->from.z * step) / fade->steps;
+        s32 near = (fade->to.w * left + fade->from.w * step) / fade->steps;
+        Fog_set_far_color_and_near(red, green, blue, near);
+        }
```

## P167 · Stg_watch_update

Source `src/ovl/st1a/quad_actors_shutters.c`.

### P167-address-only

Use just the segment-preserving address as the entry loop state; translate it at member uses.

82 lines / 3090 score / 1216/1216 bytes. Private single-function link 82 lines / 3090 score / 1216/1216 bytes.

```diff
--- src/ovl/st1a/quad_actors_shutters.c
+++ src/ovl/st1a/quad_actors_shutters.c
@@ -97 +97 @@
-    StgWatch *ent = PS1_P(StgWatch, entry_addr);
+
@@ -100 +100 @@
-    if (ent->end != -1) {
+    if (PS1_P(StgWatch, entry_addr)->end != -1) {
@@ -102,5 +102,5 @@
-            if (ent->key != (s8)((u8 *)watch_fields)[8]) { /* PS1-layout */
-                u32 dx = (D_800B51C4[0] >> 9) - ent->x;
-                u32 dz = (D_800B51C8[0] >> 9) - ent->z;
-
-                if (dx < ent->w && dz < ent->h) {
+            if (PS1_P(StgWatch, entry_addr)->key != (s8)((u8 *)watch_fields)[8]) { /* PS1-layout */
+                u32 dx = (D_800B51C4[0] >> 9) - PS1_P(StgWatch, entry_addr)->x;
+                u32 dz = (D_800B51C8[0] >> 9) - PS1_P(StgWatch, entry_addr)->z;
+
+                if (dx < PS1_P(StgWatch, entry_addr)->w && dz < PS1_P(StgWatch, entry_addr)->h) {
@@ -145 +145 @@
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                    func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14));
@@ -189 +189 @@
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14));
@@ -197,2 +197,2 @@
-            ent = PS1_P(StgWatch, entry_addr);
-        } while (ent->end != -1);
+
+        } while (PS1_P(StgWatch, entry_addr)->end != -1);
```

## P169 · Stg_fx_sparks_update

Source `src/ovl/st1a/effects.c`.

### P169-slot-cursor

Use the real advancing spark-slot pointer for every member and leave the index to count four iterations.

132 lines / 7033 score / 888/864 bytes. Private single-function link 132 lines / 7033 score / 888/864 bytes.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -840,4 +840,4 @@
-    for (i = 0; i < 4; i++) {
-        if (ents[i].b2 == 0) {
-            s32 angle = (s16)((u32)ents[i].b1 << 8);
-            s32 yaw = ents[i].b0 << 7;
+    for (i = 0; i < 4; i++, ents++) {
+        if (ents->b2 == 0) {
+            s32 angle = (s16)((u32)ents->b1 << 8);
+            s32 yaw = ents->b0 << 7;
@@ -846,2 +846,2 @@
-            radial = (rsin(angle) * ents[i].h6) >> 12;
-            height = (rcos(angle) * ents[i].h6) >> 12;
+            radial = (rsin(angle) * ents->h6) >> 12;
+            height = (rcos(angle) * ents->h6) >> 12;
@@ -851,2 +851,2 @@
-            radial = (rsin(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
-            height = (rcos(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
+            radial = (rsin(angle) * (ents->h6 + ents->b3)) >> 12;
+            height = (rcos(angle) * (ents->h6 + ents->b3)) >> 12;
@@ -856 +856 @@
-            brightness = ents[i].h6 >= 24 ? 16 : ents[i].h6 - 8;
+            brightness = ents->h6 >= 24 ? 16 : ents->h6 - 8;
@@ -864,10 +864,10 @@
-            if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents[i].b4 != 2)
-                ents[i].b4--;
-            ents[i].h6 -= ents[i].b4;
-            if (ents[i].h6 < 8) {
-                ents[i].b0 = rand() & 0x1f;
-                ents[i].b1 = rand() & 0x0f;
-                ents[i].b2 = (rand() & 0x3f) + 1;
-                ents[i].b3 = *PS1_P(u8, PS1_A(D_80138D08) + (u32)effect->f03 * 8) + (rand() & 0x1f);
-                ents[i].b4 = *PS1_P(u16, PS1_A(D_80138D0A) + (u32)effect->f03 * 8);
-                ents[i].h6 = *PS1_P(u16, PS1_A(D_80138D0C) + (u32)effect->f03 * 8) + (rand() & 0x3f);
+            if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents->b4 != 2)
+                ents->b4--;
+            ents->h6 -= ents->b4;
+            if (ents->h6 < 8) {
+                ents->b0 = rand() & 0x1f;
+                ents->b1 = rand() & 0x0f;
+                ents->b2 = (rand() & 0x3f) + 1;
+                ents->b3 = *PS1_P(u8, PS1_A(D_80138D08) + (u32)effect->f03 * 8) + (rand() & 0x1f);
+                ents->b4 = *PS1_P(u16, PS1_A(D_80138D0A) + (u32)effect->f03 * 8);
+                ents->h6 = *PS1_P(u16, PS1_A(D_80138D0C) + (u32)effect->f03 * 8) + (rand() & 0x3f);
@@ -876 +876 @@
-            ents[i].b2--;
+            ents->b2--;
```

### P169-coordinate-arguments

Overlay each complete eight-byte coordinate with the by-value argument that consumes it. The caller leaves both pad lanes unwritten on console and the callee ignores them.

91 lines / 3780 score / 808/864 bytes. Private single-function link 91 lines / 3780 score / 808/864 bytes.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -845 +845 @@
-            SVECTOR p0, p1;
+            union { SVECTOR coordinates; StgSparkPt argument; } p0, p1;
@@ -848,3 +848,5 @@
-            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p0.vy = owner->f38.y + height;
+            PS1_RESIDUE(p0.coordinates.pad);
+            PS1_RESIDUE(p1.coordinates.pad);
+            p0.coordinates.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
+            p0.coordinates.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p0.coordinates.vy = owner->f38.y + height;
@@ -853,3 +855,3 @@
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            p1.coordinates.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
+            p1.coordinates.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p1.coordinates.vy = owner->f38.y + height;
@@ -857,7 +859 @@
-            {
-                /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
-                 * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
-                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
-                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
-                Stg_fx_spark_line(end, start, brightness);
-            }
+            Stg_fx_spark_line(p0.argument, p1.argument, brightness);
```

### P169-initialized-arguments

Compare the same two by-value coordinate records with both unused high halfwords initialized to zero on every build.

92 lines / 4035 score / 816/864 bytes. Private single-function link 92 lines / 4035 score / 816/864 bytes.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -845 +845 @@
-            SVECTOR p0, p1;
+            union { SVECTOR coordinates; StgSparkPt argument; } p0, p1;
@@ -848,3 +848,5 @@
-            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p0.vy = owner->f38.y + height;
+            p0.coordinates.pad = 0;
+            p1.coordinates.pad = 0;
+            p0.coordinates.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
+            p0.coordinates.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p0.coordinates.vy = owner->f38.y + height;
@@ -853,3 +855,3 @@
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            p1.coordinates.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
+            p1.coordinates.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p1.coordinates.vy = owner->f38.y + height;
@@ -857,7 +859 @@
-            {
-                /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
-                 * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
-                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
-                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
-                Stg_fx_spark_line(end, start, brightness);
-            }
+            Stg_fx_spark_line(p0.argument, p1.argument, brightness);
```

## P170 · St1a_draw_packet_row

Source `src/ovl/st1a/effects.c`.

### P170-packed-point

Capture packed GPU X/Y in a word and use the literal depth; removes union accesses and changes call-live storage.

57 lines / 3976 score / 200/252 bytes. Private single-function link 57 lines / 3976 score / 200/252 bytes.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1047,5 +1047,5 @@
-        union { s16 half[4]; u32 word[2]; } point;
-        point.half[0] = panelIndex * 50 - 200;
-        point.half[1] = rec->f1E;
-        point.half[2] = 512;
-        point.half[3] = 0;
+        u32 pointXY;
+        pointXY = (u16)(panelIndex * 50 - 200);
+        pointXY |= (u32)(u16)rec->f1E << 16;
+
+
@@ -1059,2 +1059,2 @@
-        packet[2] = point.word[0];
-        packet[4] = point.word[1];
+        packet[2] = pointXY;
+        packet[4] = 512;
```

### P170-vector-residue

The allocated packet receives the captured x/y and z/pad pairs. Keep the original unassigned pad with the registered residue operation and copy each real pair.

40 lines / 2930 score / 200/252 bytes. Private single-function link 40 lines / 2930 score / 200/252 bytes.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1047,5 +1047,5 @@
-        union { s16 half[4]; u32 word[2]; } point;
-        point.half[0] = panelIndex * 50 - 200;
-        point.half[1] = rec->f1E;
-        point.half[2] = 512;
-        point.half[3] = 0;
+        SVECTOR point;
+        point.vx = panelIndex * 50 - 200;
+        point.vy = rec->f1E;
+        point.vz = 512;
+        PS1_RESIDUE(point.pad);
@@ -1059,2 +1059,2 @@
-        packet[2] = point.word[0];
-        packet[4] = point.word[1];
+        packet[2] = PS1_GET_HALF_PAIR_WORD(point.vx, point.vy);
+        packet[4] = PS1_GET_HALF_PAIR_WORD(point.vz, point.pad);
```

### P170-capture-then-submit

Capture depth, then the live panel height before allocation. Complete the packet metadata before copying the captured point.

35 lines / 2605 score / 200/252 bytes. Private single-function link 35 lines / 2605 score / 200/252 bytes.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1047,5 +1047,5 @@
-        union { s16 half[4]; u32 word[2]; } point;
-        point.half[0] = panelIndex * 50 - 200;
-        point.half[1] = rec->f1E;
-        point.half[2] = 512;
-        point.half[3] = 0;
+        SVECTOR point;
+        point.vx = panelIndex * 50 - 200;
+        point.vz = 512;
+        point.vy = rec->f1E;
+        PS1_RESIDUE(point.pad);
@@ -1059,2 +1058,0 @@
-        packet[2] = point.word[0];
-        packet[4] = point.word[1];
@@ -1062,0 +1061,2 @@
+        packet[2] = PS1_GET_HALF_PAIR_WORD(point.vx, point.vy);
+        packet[4] = PS1_GET_HALF_PAIR_WORD(point.vz, point.pad);
```

## P171 · Stg_place_owner_orbit_sprite

Source `src/ovl/st1a/effects.c`.

### P171-late-player

Read player position after copying the three owner coordinates, reducing overlap between the owner and player live ranges.

59 lines / 4603 score / 508/536 bytes. Private single-function link 64 lines / 4628 score / 508/536 bytes.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1271 +1271 @@
-    player = PS1_P(StgRec, Scene_slot_actors[0]);
+
@@ -1274,0 +1275 @@
+    player = PS1_P(StgRec, Scene_slot_actors[0]);
```

### P171-two-scene-reads

The reference reads the two scene bytes again after the first alternate texture store. Use the registered byte-pair read of the owning scene record and preserve both comparisons.

61 lines / 2763 score / 536/536 bytes. Private single-function link 55 lines / 2733 score / 536/536 bytes.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1290,2 +1290,5 @@
-    scene = *(u16 *)(D_800C4C48 + 8); /* PS1-layout: complete scene record halfword. */
-    if ((u16)(scene - 0x1B00) <= 0x100 && (scene & 255) == 0) {
+    scene = PS1_GET_BYTE_PAIR_HALF(Scene_work.f08, Scene_work.f09);
+    if (scene == 0x1B00) {
+        sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);
+    }
+    if (PS1_GET_BYTE_PAIR_HALF(Scene_work.f08, Scene_work.f09) == 0x1C00) {
```

### P171-two-scenes-shade

Keep the two scene reads and compose the high and middle shade lanes with the command word before adding the low lane, as in the matched ring packet writer.

56 lines / 3763 score / 540/536 bytes. Private single-function link 52 lines / 3743 score / 540/536 bytes.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1287 +1287 @@
-    sprite->f18 = 0x2E000000u | shade | (shade << 8) | (shade << 16);
+    sprite->f18 = (shade << 16) | ((shade << 8) | 0x2E000000u) | shade;
@@ -1290,2 +1290,5 @@
-    scene = *(u16 *)(D_800C4C48 + 8); /* PS1-layout: complete scene record halfword. */
-    if ((u16)(scene - 0x1B00) <= 0x100 && (scene & 255) == 0) {
+    scene = PS1_GET_BYTE_PAIR_HALF(Scene_work.f08, Scene_work.f09);
+    if (scene == 0x1B00) {
+        sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);
+    }
+    if (PS1_GET_BYTE_PAIR_HALF(Scene_work.f08, Scene_work.f09) == 0x1C00) {
```

### P171-command-before-shade

Initialize the constant texture command before the variable colour word. Distinct packet fields have independent stores; both remain after the position and UV writes.

55 lines / 2828 score / 536/536 bytes. Private single-function link 46 lines / 2783 score / 536/536 bytes.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1287 +1286,0 @@
-    sprite->f18 = 0x2E000000u | shade | (shade << 8) | (shade << 16);
@@ -1288,0 +1288 @@
+    sprite->f18 = (shade << 16) | ((shade << 8) | 0x2E000000u) | shade;
@@ -1290,2 +1290,5 @@
-    scene = *(u16 *)(D_800C4C48 + 8); /* PS1-layout: complete scene record halfword. */
-    if ((u16)(scene - 0x1B00) <= 0x100 && (scene & 255) == 0) {
+    scene = PS1_GET_BYTE_PAIR_HALF(Scene_work.f08, Scene_work.f09);
+    if (scene == 0x1B00) {
+        sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);
+    }
+    if (PS1_GET_BYTE_PAIR_HALF(Scene_work.f08, Scene_work.f09) == 0x1C00) {
```

## P173 · Stg_player_in_box

Source `src/ovl/st1a/terminal_messages.c`.

### P173-cell-first

Name the signed cell coordinate before loading each rectangle origin.

18 lines / 150 score / 104/104 bytes. Private single-function link 18 lines / 150 score / 104/104 bytes.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -277,2 +277,4 @@
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
+    s32 cell = D_800B51C4[0] >> 9;
+    if ((u16)(cell - (s8)rect->b[0]) < rect->b[2]) {
+        cell = D_800B51C8[0] >> 9;
+        return (u16)(cell - (s8)rect->b[1]) < rect->b[3];
```

### P173-axis-offsets

Keep independent native x and z offsets, subtracting each origin from the register containing the cell.

19 lines / 925 score / 88/104 bytes. Private single-function link 19 lines / 925 score / 88/104 bytes.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -277,2 +277,6 @@
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
+    s32 dx = D_800B51C4[0] >> 9;
+    dx -= (s8)rect->b[0];
+    if ((u16)dx < rect->b[2]) {
+        s32 dz = D_800B51C8[0] >> 9;
+        dz -= (s8)rect->b[1];
+        return (u16)dz < rect->b[3];
```

### P173-early-out

Reject the horizontal miss first to free the return register for the depth-axis comparison.

22 lines / 415 score / 112/104 bytes. Private single-function link 22 lines / 415 score / 112/104 bytes.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -277,4 +277,5 @@
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
-    }
-    return 0;
+    s32 cell = D_800B51C4[0] >> 9;
+    if ((u16)(cell - (s8)rect->b[0]) >= rect->b[2])
+        return 0;
+    cell = D_800B51C8[0] >> 9;
+    return (u16)(cell - (s8)rect->b[1]) < rect->b[3];
```

### P173-axis-result

Keep the eventual result live from its initial false value; the target sets v0 to zero in the horizontal branch delay.

16 lines / 320 score / 104/104 bytes. Private single-function link 16 lines / 320 score / 104/104 bytes.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -277,4 +277,7 @@
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
-    }
-    return 0;
+    s32 inside = 0;
+    s32 cell = D_800B51C4[0] >> 9;
+    if ((u16)(cell - (s8)rect->b[0]) < rect->b[2]) {
+        cell = D_800B51C8[0] >> 9;
+        inside = (u16)(cell - (s8)rect->b[1]) < rect->b[3];
+    }
+    return inside;
```

### P173-signed-coordinates

Load the signed position and unsigned origin in source order before narrowing the difference.

19 lines / 565 score / 104/104 bytes. Private single-function link 19 lines / 565 score / 104/104 bytes.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -277,2 +277,6 @@
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
+    s16 position = D_800B51C4[0];
+    u8 origin = rect->b[0];
+    if ((u16)((position >> 9) - (s8)origin) < rect->b[2]) {
+        position = D_800B51C8[0];
+        origin = rect->b[1];
+        return (u16)((position >> 9) - (s8)origin) < rect->b[3];
```

### P173-unsigned-position

Mirror the two unsigned loads, then consume their signed values in the cell calculation.

19 lines / 565 score / 104/104 bytes. Private single-function link 19 lines / 565 score / 104/104 bytes.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -277,2 +277,6 @@
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
+    u32 position = (u16)D_800B51C4[0];
+    u32 origin = rect->b[0];
+    if ((u16)(((s16)position >> 9) - (s8)origin) < rect->b[2]) {
+        position = (u16)D_800B51C8[0];
+        origin = rect->b[1];
+        return (u16)(((s16)position >> 9) - (s8)origin) < rect->b[3];
```

### P173-boolean-expression

Use a short-circuit rectangle predicate so the compiler can reserve the return register across the horizontal comparison.

24 lines / 770 score / 104/104 bytes. Private single-function link 24 lines / 770 score / 104/104 bytes.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -277,4 +277,3 @@
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
-    }
-    return 0;
+    s32 cell = D_800B51C4[0] >> 9;
+    return (u16)(cell - (s8)rect->b[0]) < rect->b[2] &&
+        (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
```

### P173-axis-load-order

Within each reached axis, take the world position first, then the signed rectangle origin, then scale and subtract. The z read stays inside the x gate.

19 lines / 925 score / 88/104 bytes. Private single-function link 19 lines / 925 score / 88/104 bytes.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -277,2 +277,7 @@
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
+    s32 x = D_800B51C4[0];
+    s32 left = (s8)rect->b[0];
+
+    if ((u16)((x >> 9) - left) < rect->b[2]) {
+        s32 z = D_800B51C8[0];
+        s32 top = (s8)rect->b[1];
+        return (u16)((z >> 9) - top) < rect->b[3];
```

### P173-raw-axis-values

Read the declared halfword position and unsigned rectangle byte before interpreting the origin as signed during subtraction, matching both narrow loads in the reference.

17 lines / 405 score / 104/104 bytes. Private single-function link 17 lines / 405 score / 104/104 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -277,2 +277,7 @@
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
+    s16 x = D_800B51C4[0];
+    u8 left = rect->b[0];
+
+    if ((u16)((x >> 9) - (s8)left) < rect->b[2]) {
+        s16 z = D_800B51C8[0];
+        u8 top = rect->b[1];
+        return (u16)((z >> 9) - (s8)top) < rect->b[3];
```

## P174 · Stg_route_turn_advance

Source `src/ovl/st1b/route_actor.c`.

### P174-gap-wide

Evaluate the difference in word precision while keeping the stored heading and facing as halfwords.

24 lines / 1208 score / 428/424 bytes. Private single-function link 24 lines / 1208 score / 428/424 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1b/route_actor.c
+++ src/ovl/st1b/route_actor.c
@@ -340 +340 @@
-            gap = rec->f56 - heading;
+            gap = (s32)rec->f56 - heading;
@@ -346 +346 @@
-            gap = rec->f56 - heading;
+            gap = (s32)rec->f56 - heading;
```

### P174-native-heading

The target loads a signed heading once after each step. Share its sign-extended word between the gap and overshoot comparisons.

42 lines / 1772 score / 404/424 bytes. Private single-function link 42 lines / 1772 score / 404/424 bytes.

```diff
--- src/ovl/st1b/route_actor.c
+++ src/ovl/st1b/route_actor.c
@@ -333 +333 @@
-    s16 heading = route->heading;
+    s32 heading = route->heading;
```

### P174-stored-facing

Represent both angles by their signed word values after load. Keep the masked new facing in its real halfword destination.

41 lines / 1950 score / 404/424 bytes. Private single-function link 41 lines / 1950 score / 404/424 bytes.

```diff
--- src/ovl/st1b/route_actor.c
+++ src/ovl/st1b/route_actor.c
@@ -332,2 +332,2 @@
-    s16 facing = rec->f56;
-    s16 heading = route->heading;
+    s32 facing = rec->f56;
+    s32 heading = route->heading;
```

### P174-return-through-field

Reload the updated facing once in the wraparound branches and reuse that value at each comparison.

24 lines / 1208 score / 428/424 bytes. Private single-function link 24 lines / 1208 score / 428/424 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1b/route_actor.c
+++ src/ovl/st1b/route_actor.c
@@ -338,0 +339 @@
+            facing = rec->f56;
@@ -340 +341 @@
-            gap = rec->f56 - heading;
+            gap = facing - heading;
@@ -342 +343 @@
-            if (gap >= 0x800 || rec->f56 < heading) goto move;
+            if (gap >= 0x800 || facing < heading) goto move;
@@ -344,0 +346 @@
+            facing = rec->f56;
@@ -346 +348 @@
-            gap = rec->f56 - heading;
+            gap = facing - heading;
@@ -348 +350 @@
-            if (gap >= 0x800 || heading < rec->f56) goto move;
+            if (gap >= 0x800 || heading < facing) goto move;
```

### P174-sibling-turn-branches

Use the signed field comparisons and branch-local arrival calls of the st05 masked-code family. Keep the target overlay’s route record and point table.

0 lines / 0 score / 424/424 bytes. Private single-function link 0 lines / 0 score / 424/424 bytes.

```diff
--- src/ovl/st1b/route_actor.c
+++ src/ovl/st1b/route_actor.c
@@ -331,12 +331,11 @@
-    /* s16 as the asm's lh/sh show (signed compares, narrow stores back; the 10-23 narrow rule); this gives the original 0x48 frame. */
-    s16 facing = rec->f56;
-    s16 heading = route->heading;
-    s32 gap = facing - heading;
-    gap = abs(gap);
-    if (gap >= 0x800) {
-        if (heading < facing) {
-            rec->f56 = (facing + 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || rec->f56 < heading) goto move;
+    s32 diff;
+
+    diff = rec->f56 - route->heading;
+    if (abs(diff) >= 0x800) {
+        if (route->heading < rec->f56) {
+            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 >= route->heading) {
+                rec->f56 = route->heading;
+                rec->f09 = 3;
+                Stg_route_point_event(rec);
+            }
@@ -344,10 +343,14 @@
-            rec->f56 = (facing - 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || heading < rec->f56) goto move;
-        }
-    } else if (heading < facing) {
-        rec->f56 = (facing - 0x14) & 0xFFF;
-        heading = route->heading;
-        if (heading < rec->f56) goto move;
+            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 <= route->heading) {
+                rec->f56 = route->heading;
+                rec->f09 = 3;
+                Stg_route_point_event(rec);
+            }
+        }
+    } else if (route->heading < rec->f56) {
+        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+        if (rec->f56 <= route->heading) {
+            rec->f56 = route->heading;
+            rec->f09 = 3;
+            Stg_route_point_event(rec);
+        }
@@ -355,8 +358,7 @@
-        rec->f56 = (facing + 0x14) & 0xFFF;
-        heading = route->heading;
-        if (rec->f56 < heading) goto move;
-    }
-    rec->f56 = heading;
-    rec->f09 = 3;
-    Stg_route_point_event(rec);
-move:
+        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+        if (rec->f56 >= route->heading) {
+            rec->f56 = route->heading;
+            rec->f09 = 3;
+            Stg_route_point_event(rec);
+        }
+    }
```

### P174-sibling-single-arrival

Share the real route arrival action, preserving the sibling’s gap and overshoot predicates and all route-field reloads.

38 lines / 1877 score / 440/424 bytes. Private single-function link 38 lines / 1877 score / 440/424 bytes.

```diff
--- src/ovl/st1b/route_actor.c
+++ src/ovl/st1b/route_actor.c
@@ -331,12 +331,9 @@
-    /* s16 as the asm's lh/sh show (signed compares, narrow stores back; the 10-23 narrow rule); this gives the original 0x48 frame. */
-    s16 facing = rec->f56;
-    s16 heading = route->heading;
-    s32 gap = facing - heading;
-    gap = abs(gap);
-    if (gap >= 0x800) {
-        if (heading < facing) {
-            rec->f56 = (facing + 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || rec->f56 < heading) goto move;
+    s32 diff;
+
+    diff = rec->f56 - route->heading;
+    if (abs(diff) >= 0x800) {
+        if (route->heading < rec->f56) {
+            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 >= route->heading) {
+                goto arrived;
+            }
@@ -344,10 +341,10 @@
-            rec->f56 = (facing - 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || heading < rec->f56) goto move;
-        }
-    } else if (heading < facing) {
-        rec->f56 = (facing - 0x14) & 0xFFF;
-        heading = route->heading;
-        if (heading < rec->f56) goto move;
+            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 <= route->heading) {
+                goto arrived;
+            }
+        }
+    } else if (route->heading < rec->f56) {
+        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+        if (rec->f56 <= route->heading) {
+            goto arrived;
+        }
@@ -355,5 +352,8 @@
-        rec->f56 = (facing + 0x14) & 0xFFF;
-        heading = route->heading;
-        if (rec->f56 < heading) goto move;
-    }
-    rec->f56 = heading;
+        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+        if (rec->f56 >= route->heading) {
+            goto arrived;
+        }
+    }
+    goto move;
+arrived:
+    rec->f56 = route->heading;
```

## P175 · Stg_entry_setup

Source `src/ovl/st1d/stage_entry_and_path_actor.c`.

### P175-typed-rectangle

Replace the game-address macro and cast word read with a typed eight-byte external row.

49 lines / 2845 score / 364/360 bytes. Private single-function link 49 lines / 2845 score / 364/360 bytes.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -49 +49 @@
-    s32 off;
+    struct Rect { u8 x,y,w,h; u32 word; }; extern struct Rect D_80164004[]; s32 off;
@@ -55,2 +55,2 @@
-    off = D_800C1B61[0] * 8;
-    w = STAGE_RECT_W(off);
+    off = D_800C1B61[0];
+    w = D_80164004[off].w;
@@ -58 +58 @@
-    h = STAGE_RECT_H(off);
+    h = D_80164004[off].h;
@@ -60 +60 @@
-    x = STAGE_RECT_X(off);
+    x = D_80164004[off].x;
@@ -62 +62 @@
-    y = STAGE_RECT_Y(off);
+    y = D_80164004[off].y;
@@ -66 +66 @@
-    off = STAGE_RECT_WORD(off);
+    off = D_80164004[off].word;
```

### P175-named-table-fields

Use named linker byte-column symbols already used in other overlay units. Read the aligned word column through a word declaration, with the same eight-byte stride.

41 lines / 2710 score / 360/360 bytes. Private single-function link 41 lines / 2710 score / 360/360 bytes.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -48,0 +49 @@
+    extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[]; extern u32 D_80164008[];
@@ -56 +57 @@
-    w = STAGE_RECT_W(off);
+    w = D_80164006[off];
@@ -58 +59 @@
-    h = STAGE_RECT_H(off);
+    h = D_80164007[off];
@@ -60 +61 @@
-    x = STAGE_RECT_X(off);
+    x = D_80164004[off];
@@ -62 +63 @@
-    y = STAGE_RECT_Y(off);
+    y = D_80164005[off];
@@ -66 +67 @@
-    off = STAGE_RECT_WORD(off);
+    off = D_80164008[D_800C1B61[0] * 2];
```

### P175-translated-byte-columns

Keep all five extern declarations byte-wide and assemble the aligned word using the registered four-byte operation. Compute the signed displacement in console address space.

5 lines / 50 score / 360/360 bytes. Private single-function link 5 lines / 50 score / 360/360 bytes.

Original full-unit source: `3d38276ce9` (the P175 header comment records the current refusal).

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -48,0 +49,2 @@
+    extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[], D_80164008[];
+    u8 *word;
@@ -56 +58 @@
-    w = STAGE_RECT_W(off);
+    w = *PS1_P(u8, PS1_A(D_80164006) + (u32)off);
@@ -58 +60 @@
-    h = STAGE_RECT_H(off);
+    h = *PS1_P(u8, PS1_A(D_80164007) + (u32)off);
@@ -60 +62 @@
-    x = STAGE_RECT_X(off);
+    x = *PS1_P(u8, PS1_A(D_80164004) + (u32)off);
@@ -62 +64 @@
-    y = STAGE_RECT_Y(off);
+    y = *PS1_P(u8, PS1_A(D_80164005) + (u32)off);
@@ -66 +68,2 @@
-    off = STAGE_RECT_WORD(off);
+    word = PS1_P(u8, PS1_A(D_80164008) + (u32)off);
+    off = PS1_GET_BYTE_QUAD_WORD(word[0], word[1], word[2], word[3]);
```

### P175-offset-before-column

The five address adds commute their register operands. Write the runtime displacement before each translated column address, including the packed word.

5 lines / 50 score / 360/360 bytes. Private single-function link 5 lines / 50 score / 360/360 bytes.

Original full-unit source: `3d38276ce9` (the P175 header comment records the current refusal).

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -48,0 +49,2 @@
+    extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[], D_80164008[];
+    u8 *word;
@@ -56 +58 @@
-    w = STAGE_RECT_W(off);
+    w = *PS1_P(u8, (u32)off + PS1_A(D_80164006));
@@ -58 +60 @@
-    h = STAGE_RECT_H(off);
+    h = *PS1_P(u8, (u32)off + PS1_A(D_80164007));
@@ -60 +62 @@
-    x = STAGE_RECT_X(off);
+    x = *PS1_P(u8, (u32)off + PS1_A(D_80164004));
@@ -62 +64 @@
-    y = STAGE_RECT_Y(off);
+    y = *PS1_P(u8, (u32)off + PS1_A(D_80164005));
@@ -66 +68,2 @@
-    off = STAGE_RECT_WORD(off);
+    word = PS1_P(u8, (u32)off + PS1_A(D_80164008));
+    off = PS1_GET_BYTE_QUAD_WORD(word[0], word[1], word[2], word[3]);
```

### P175-one-row-origin

Use a single named owner for the rectangle and derive its five column addresses within the first eight-byte row before translating the entry displacement.

5 lines / 50 score / 360/360 bytes. Private single-function link 5 lines / 50 score / 360/360 bytes.

Original full-unit source: `3d38276ce9` (the P175 header comment records the current refusal).

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -48,0 +49,2 @@
+    extern u8 D_80164004[];
+    u8 *word;
@@ -56 +58 @@
-    w = STAGE_RECT_W(off);
+    w = *PS1_P(u8, (u32)off + PS1_A(&D_80164004[2]));
@@ -58 +60 @@
-    h = STAGE_RECT_H(off);
+    h = *PS1_P(u8, (u32)off + PS1_A(&D_80164004[3]));
@@ -60 +62 @@
-    x = STAGE_RECT_X(off);
+    x = *PS1_P(u8, (u32)off + PS1_A(&D_80164004[0]));
@@ -62 +64 @@
-    y = STAGE_RECT_Y(off);
+    y = *PS1_P(u8, (u32)off + PS1_A(&D_80164004[1]));
@@ -66 +68,2 @@
-    off = STAGE_RECT_WORD(off);
+    word = PS1_P(u8, (u32)off + PS1_A(&D_80164004[4]));
+    off = PS1_GET_BYTE_QUAD_WORD(word[0], word[1], word[2], word[3]);
```

## P176 · St1d_step_damage_dispatch

Source `src/ovl/st1d/stage_entry_and_path_actor.c`.

### P176-overlap-copy

Express each eight-byte transfer as a single overlap-safe move, eliminating the stack snapshot.

123 lines / 9301 score / 1384/1304 bytes.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -259 +259 @@
-    u8 copy[8];
+
@@ -320,4 +320,2 @@
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        memmove(linked + 0x54, (u8 *)rec + 0x54, 8);
+        memmove(linked + 0x14, (u8 *)rec + 0x14, 8);
```

## P177 · St1d_step_burst_then_fade

Source `src/ovl/st1d/stage_entry_and_path_actor.c`.

### P177-row-pointer

Use a single typed row pointer for the point selector and position copy; target computes both from the same masked index.

52 lines / 1780 score / 484/520 bytes. Private single-function link 51 lines / 1775 score / 484/520 bytes.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1373 +1373 @@
-    u32 row_index;
+    St1dFxRow *row;
@@ -1382,3 +1382,3 @@
-                row_index = sub->f52 & 7;
-                point_index = D_80114B50[row_index].idx;
-                sub->f38 = D_80114B50[row_index].pos;
+                row = &D_80114B50[sub->f52 & 7];
+                point_index = row->idx;
+                sub->f38 = row->pos;
```

## P178 · Stg_init_actor_with_children

Source `src/ovl/st1d/patrol_actors.c`.

### P178-in-array

Use the second slot as the array origin and add the signed index, including -1 on unwind.

0 lines / 0 score / 968/968 bytes. Private single-function link 0 lines / 0 score / 968/968 bytes.

```diff
--- src/ovl/st1d/patrol_actors.c
+++ src/ovl/st1d/patrol_actors.c
@@ -869 +869 @@
-            g->slots[i + 1] = PS1_A(o); /* PS1-layout */
+            (i + &g->slots[1])[0] = PS1_A(o); /* PS1-layout */
@@ -872,3 +872,3 @@
-                PS1_P(u8, g->slots[i + 1])[2] = 0xF; /* PS1-layout */
-                PS1_P(u8, g->slots[i + 1])[3] = 1; /* PS1-layout */
-                PS1_P(u8, g->slots[i + 1])[0xC] = ((u8 *)rec)[3] >> 4; /* PS1-layout */
+                PS1_P(u8, (i + &g->slots[1])[0])[2] = 0xF; /* PS1-layout */
+                PS1_P(u8, (i + &g->slots[1])[0])[3] = 1; /* PS1-layout */
+                PS1_P(u8, (i + &g->slots[1])[0])[0xC] = ((u8 *)rec)[3] >> 4; /* PS1-layout */
@@ -879 +879 @@
-                    func_80031988(PS1_P(u8, g->slots[i + 1])); /* PS1-layout */
+                    func_80031988(PS1_P(u8, (i + &g->slots[1])[0])); /* PS1-layout */
@@ -911 +911 @@
-                func_80031988(PS1_P(u8, g->slots[i + 1])); /* PS1-layout */
+                func_80031988(PS1_P(u8, (i + &g->slots[1])[0])); /* PS1-layout */
```

### P178-ram-descriptor

Translate the signed descriptor displacement inside RAM before forming a host row. Index the real child slots from slot one.

0 lines / 0 score / 968/968 bytes. Private single-function link 0 lines / 0 score / 968/968 bytes.

```diff
--- src/ovl/st1d/patrol_actors.c
+++ src/ovl/st1d/patrol_actors.c
@@ -869 +869 @@
-            g->slots[i + 1] = PS1_A(o); /* PS1-layout */
+            (&g->slots[1])[i] = PS1_A(o); /* PS1-layout */
@@ -872,3 +872,3 @@
-                PS1_P(u8, g->slots[i + 1])[2] = 0xF; /* PS1-layout */
-                PS1_P(u8, g->slots[i + 1])[3] = 1; /* PS1-layout */
-                PS1_P(u8, g->slots[i + 1])[0xC] = ((u8 *)rec)[3] >> 4; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[2] = 0xF; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[3] = 1; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[0xC] = ((u8 *)rec)[3] >> 4; /* PS1-layout */
@@ -879 +879 @@
-                    func_80031988(PS1_P(u8, g->slots[i + 1])); /* PS1-layout */
+                    func_80031988(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
@@ -890 +890 @@
-            row = &((St1dChildSpawnRow *)D_80113FC0)[rec->f0C];
+            row = PS1_P(St1dChildSpawnRow, PS1_A(D_80113FC0) + (u32)(s32)rec->f0C * sizeof(*row));
@@ -911 +911 @@
-                func_80031988(PS1_P(u8, g->slots[i + 1])); /* PS1-layout */
+                func_80031988(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
```

### P178-named-bytes

Read the actual unsigned header members at 1 and 3, preserving descriptor translation and the in-array slot origin.

0 lines / 0 score / 968/968 bytes. Private single-function link 0 lines / 0 score / 968/968 bytes.

```diff
--- src/ovl/st1d/patrol_actors.c
+++ src/ovl/st1d/patrol_actors.c
@@ -869 +869 @@
-            g->slots[i + 1] = PS1_A(o); /* PS1-layout */
+            (&g->slots[1])[i] = PS1_A(o); /* PS1-layout */
@@ -872,3 +872,3 @@
-                PS1_P(u8, g->slots[i + 1])[2] = 0xF; /* PS1-layout */
-                PS1_P(u8, g->slots[i + 1])[3] = 1; /* PS1-layout */
-                PS1_P(u8, g->slots[i + 1])[0xC] = ((u8 *)rec)[3] >> 4; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[2] = 0xF; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[3] = 1; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[0xC] = rec->f03 >> 4; /* PS1-layout */
@@ -879 +879 @@
-                    func_80031988(PS1_P(u8, g->slots[i + 1])); /* PS1-layout */
+                    func_80031988(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
@@ -890 +890 @@
-            row = &((St1dChildSpawnRow *)D_80113FC0)[rec->f0C];
+            row = PS1_P(St1dChildSpawnRow, PS1_A(D_80113FC0) + (u32)(s32)rec->f0C * sizeof(*row));
@@ -906 +906 @@
-            PS1_P(u8, g->slots[0])[0xD] = ((u8 *)rec)[1]; /* PS1-layout */
+            PS1_P(u8, g->slots[0])[0xD] = rec->f01; /* PS1-layout */
@@ -911 +911 @@
-                func_80031988(PS1_P(u8, g->slots[i + 1])); /* PS1-layout */
+                func_80031988(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
```

### P178-plain-bytes

Write the four descriptor bytes to real fields in little-endian order.

21 lines / 1440 score / 1016/968 bytes. Private single-function link 21 lines / 1440 score / 1016/968 bytes.

```diff
--- src/ovl/st1d/patrol_actors.c
+++ src/ovl/st1d/patrol_actors.c
@@ -869 +869 @@
-            g->slots[i + 1] = PS1_A(o); /* PS1-layout */
+            (&g->slots[1])[i] = PS1_A(o); /* PS1-layout */
@@ -872,3 +872,3 @@
-                PS1_P(u8, g->slots[i + 1])[2] = 0xF; /* PS1-layout */
-                PS1_P(u8, g->slots[i + 1])[3] = 1; /* PS1-layout */
-                PS1_P(u8, g->slots[i + 1])[0xC] = ((u8 *)rec)[3] >> 4; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[2] = 0xF; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[3] = 1; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[0xC] = rec->f03 >> 4; /* PS1-layout */
@@ -879 +879 @@
-                    func_80031988(PS1_P(u8, g->slots[i + 1])); /* PS1-layout */
+                    func_80031988(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
@@ -890 +890 @@
-            row = &((St1dChildSpawnRow *)D_80113FC0)[rec->f0C];
+            row = PS1_P(St1dChildSpawnRow, PS1_A(D_80113FC0) + (u32)(s32)rec->f0C * sizeof(*row));
@@ -896 +896,4 @@
-            PS1_SET_BYTE_QUAD_WORD(PS1_P(StgRec, g->slots[0])->f0C, PS1_P(StgRec, g->slots[0])->f0D, PS1_P(StgRec, g->slots[0])->f0E, PS1_P(StgRec, g->slots[0])->f0F, row->f08); /* PS1-layout */
+            PS1_P(StgRec, g->slots[0])->f0C = row->f08 >> 0;
+            PS1_P(StgRec, g->slots[0])->f0D = row->f08 >> 8;
+            PS1_P(StgRec, g->slots[0])->f0E = row->f08 >> 16;
+            PS1_P(StgRec, g->slots[0])->f0F = row->f08 >> 24; /* PS1-layout */
@@ -906 +909 @@
-            PS1_P(u8, g->slots[0])[0xD] = ((u8 *)rec)[1]; /* PS1-layout */
+            PS1_P(u8, g->slots[0])[0xD] = rec->f01; /* PS1-layout */
@@ -911 +914 @@
-                func_80031988(PS1_P(u8, g->slots[i + 1])); /* PS1-layout */
+                func_80031988(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
```

## P180 · St1d_step_countdown_point_fx

Source `src/ovl/st1d/gunner_and_patrol.c`.

### P180-signed-countdown

Hold the signed countdown from the entry read through both entry tests. Preserve the final read after the allocator call.

44 lines / 2886 score / 288/340 bytes. Private single-function link 44 lines / 2886 score / 288/340 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -601,2 +601,3 @@
-
-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
+    s32 remaining = (s8)record_bytes[0x350];
+
+    if (remaining == 0) {
@@ -604 +605 @@
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
+    } else if ((remaining & 3) == 0) {
```

### P180-table-copy

Copy the owned vector, including its pad halfword, from the unaligned table record without an aggregate pointer cast.

44 lines / 3026 score / 288/340 bytes. Private single-function link 44 lines / 3026 score / 288/340 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -607 +607 @@
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+        memcpy(record_bytes + 0x340, &entry->pos, sizeof(entry->pos)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
```

### P180-offset-halfwords

Preserve the stored vector across allocation. Read the unsigned lane contributions with the registered operation instead of hand halfword casts.

44 lines / 3026 score / 288/340 bytes. Private single-function link 44 lines / 3026 score / 288/340 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -607 +607 @@
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+        memcpy(record_bytes + 0x340, &entry->pos, sizeof(entry->pos)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
@@ -615,3 +615,3 @@
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + PS1_GET_BYTES_HALF(record_bytes + 0x340); /* PS1-layout */
+            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + PS1_GET_BYTES_HALF(record_bytes + 0x342); /* PS1-layout */
+            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + PS1_GET_BYTES_HALF(record_bytes + 0x344); /* PS1-layout */
```

## P181 · Stg_init_object_with_children

Source `src/ovl/st1d/gunner_and_patrol.c`.

### P181-second-point-origin

Keep the byte copy including pad. Use the address of the second actual SVECTOR as its origin, preserving the indexed eight-byte stride.

2 lines / 15 score / 404/404 bytes. Private single-function link 1 lines / 10 score / 404/404 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1386,2 +1386 @@
-            memcpy(&child->pos, (const u8 *)parent + ((u32)(s32)child_index << 3) +
-                   STG_OFF(StgRec, f180[1]), sizeof(child->pos)); /* PS1-layout */
+            memcpy(&child->pos, (const u8 *)&parent->f180[1] + (u32)child_index * sizeof(parent->f180[0]), sizeof(child->pos)); /* PS1-layout */
```

### P181-translated-point

As in P178, apply the element stride to the console address, then translate at the point of access. Test ordinary memcpy without a hand-offset intermediate pointer.

2 lines / 15 score / 404/404 bytes. Private single-function link 1 lines / 10 score / 404/404 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1386,2 +1386 @@
-            memcpy(&child->pos, (const u8 *)parent + ((u32)(s32)child_index << 3) +
-                   STG_OFF(StgRec, f180[1]), sizeof(child->pos)); /* PS1-layout */
+            memcpy(&child->pos, PS1_P(u8, PS1_A(parent) + (u32)child_index * sizeof(parent->f180[0]) + STG_OFF(StgRec, f180[1])), sizeof(child->pos)); /* PS1-layout */
```

### P181-point-element-copy

Copy from the indexed SVECTOR with memcpy so all four halfwords are retained. Test the source element alone without a registered copy macro.

2 lines / 15 score / 404/404 bytes. Private single-function link 1 lines / 10 score / 404/404 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1386,2 +1386 @@
-            memcpy(&child->pos, (const u8 *)parent + ((u32)(s32)child_index << 3) +
-                   STG_OFF(StgRec, f180[1]), sizeof(child->pos)); /* PS1-layout */
+            memcpy(&child->pos, &parent->f180[child_index + 1], sizeof(child->pos)); /* PS1-layout */
```

### P181-pair-array

Keep the first child point as the origin of a typed pointer across both allocations.

12 lines / 358 score / 416/404 bytes. Private single-function link 12 lines / 358 score / 416/404 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1353,0 +1354 @@
+    SVECTOR *points;
@@ -1365,0 +1367 @@
+    points = &parent->f180[1];
@@ -1386,2 +1388 @@
-            memcpy(&child->pos, (const u8 *)parent + ((u32)(s32)child_index << 3) +
-                   STG_OFF(StgRec, f180[1]), sizeof(child->pos)); /* PS1-layout */
+            memcpy(&child->pos, &points[child_index], sizeof(child->pos)); /* PS1-layout */
```

### P181-next-vector

Index the owned vector array by child, then advance one vector because element zero belongs to the parent. This preserves the eight-byte copy and uses no raw object offset.

2 lines / 15 score / 404/404 bytes. Private single-function link 1 lines / 10 score / 404/404 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1386,2 +1386 @@
-            memcpy(&child->pos, (const u8 *)parent + ((u32)(s32)child_index << 3) +
-                   STG_OFF(StgRec, f180[1]), sizeof(child->pos)); /* PS1-layout */
+            memcpy(&child->pos, &parent->f180[child_index] + 1, sizeof(child->pos)); /* PS1-layout */
```

## P183 · Stg_watch_update

Source `src/ovl/st1d/key_door.c`.

### P183-address-only

Use just the segment-preserving address as the entry loop state; translate it at member uses.

82 lines / 3090 score / 1216/1216 bytes. Private single-function link 82 lines / 3090 score / 1216/1216 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -88 +88 @@
-    StgWatch *ent = PS1_P(StgWatch, entry_addr);
+
@@ -91 +91 @@
-    if (ent->end != -1) {
+    if (PS1_P(StgWatch, entry_addr)->end != -1) {
@@ -93,5 +93,5 @@
-            if (ent->key != (s8)((u8 *)watch_fields)[8]) { /* PS1-layout */
-                u32 dx = (D_800B51C4[0] >> 9) - ent->x;
-                u32 dz = (D_800B51C8[0] >> 9) - ent->z;
-
-                if (dx < ent->w && dz < ent->h) {
+            if (PS1_P(StgWatch, entry_addr)->key != (s8)((u8 *)watch_fields)[8]) { /* PS1-layout */
+                u32 dx = (D_800B51C4[0] >> 9) - PS1_P(StgWatch, entry_addr)->x;
+                u32 dz = (D_800B51C8[0] >> 9) - PS1_P(StgWatch, entry_addr)->z;
+
+                if (dx < PS1_P(StgWatch, entry_addr)->w && dz < PS1_P(StgWatch, entry_addr)->h) {
@@ -136 +136 @@
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                    func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14));
@@ -180 +180 @@
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14));
@@ -188,2 +188,2 @@
-            ent = PS1_P(StgWatch, entry_addr);
-        } while (ent->end != -1);
+
+        } while (PS1_P(StgWatch, entry_addr)->end != -1);
```

## P184 · Subcity_request_area_reentry

Source `src/ovl/st1d/key_door.c`.

### P184-byte-pair

Use the registered little-endian pair load at each aligned halfword site.

0 lines / 0 score / 304/304 bytes. Private single-function link 0 lines / 0 score / 304/304 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -633,4 +633,4 @@
-        D_800C3560[0] = *(u16 *)(D_80115258 + row_offset);
-        D_800C3562[0] = *(u16 *)(D_8011525A + row_offset);
-        D_800C3564[0] = *(u16 *)(D_8011525C + row_offset);
-        D_800C356A[0] = *(u16 *)(D_8011525E + row_offset);
+        D_800C3560[0] = PS1_GET_BYTE_PAIR_HALF(D_80115258[row_offset], D_80115258[row_offset+1]);
+        D_800C3562[0] = PS1_GET_BYTE_PAIR_HALF(D_8011525A[row_offset], D_8011525A[row_offset+1]);
+        D_800C3564[0] = PS1_GET_BYTE_PAIR_HALF(D_8011525C[row_offset], D_8011525C[row_offset+1]);
+        D_800C356A[0] = PS1_GET_BYTE_PAIR_HALF(D_8011525E[row_offset], D_8011525E[row_offset+1]);
```

### P184-ram-half

Translate each aligned halfword and the byte after doing signed displacement in the PS1 address space; no C subarray indexing.

0 lines / 0 score / 304/304 bytes. Private single-function link 0 lines / 0 score / 304/304 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -633,5 +633,5 @@
-        D_800C3560[0] = *(u16 *)(D_80115258 + row_offset);
-        D_800C3562[0] = *(u16 *)(D_8011525A + row_offset);
-        D_800C3564[0] = *(u16 *)(D_8011525C + row_offset);
-        D_800C356A[0] = *(u16 *)(D_8011525E + row_offset);
-        Stage_request_entry = D_80115260[row_offset];
+        D_800C3560[0] = *PS1_P(u16, PS1_A(D_80115258) + (u32)row_offset);
+        D_800C3562[0] = *PS1_P(u16, PS1_A(D_8011525A) + (u32)row_offset);
+        D_800C3564[0] = *PS1_P(u16, PS1_A(D_8011525C) + (u32)row_offset);
+        D_800C356A[0] = *PS1_P(u16, PS1_A(D_8011525E) + (u32)row_offset);
+        Stage_request_entry = *PS1_P(u8, PS1_A(D_80115260) + (u32)row_offset);
```

### P184-ram-bytes

Read the translated address as little-endian bytes on PC, lhu on PS1; the entire signed selector range stays in RAM.

0 lines / 0 score / 304/304 bytes. Private single-function link 0 lines / 0 score / 304/304 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -633,5 +633,5 @@
-        D_800C3560[0] = *(u16 *)(D_80115258 + row_offset);
-        D_800C3562[0] = *(u16 *)(D_8011525A + row_offset);
-        D_800C3564[0] = *(u16 *)(D_8011525C + row_offset);
-        D_800C356A[0] = *(u16 *)(D_8011525E + row_offset);
-        Stage_request_entry = D_80115260[row_offset];
+        D_800C3560[0] = PS1_GET_BYTES_HALF(PS1_P(u8, PS1_A(D_80115258) + (u32)row_offset));
+        D_800C3562[0] = PS1_GET_BYTES_HALF(PS1_P(u8, PS1_A(D_8011525A) + (u32)row_offset));
+        D_800C3564[0] = PS1_GET_BYTES_HALF(PS1_P(u8, PS1_A(D_8011525C) + (u32)row_offset));
+        D_800C356A[0] = PS1_GET_BYTES_HALF(PS1_P(u8, PS1_A(D_8011525E) + (u32)row_offset));
+        Stage_request_entry = *PS1_P(u8, PS1_A(D_80115260) + (u32)row_offset);
```

## P185 · Stg_spawn_pass_nodes

Source `src/ovl/st1d/key_door.c`.

### P185-group-index

Initialize the group index at the guard that first uses it instead of at loop entry.

8 lines / 870 score / 1248/1248 bytes. Private single-function link 8 lines / 870 score / 1248/1248 bytes.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,2 +748,2 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
+                    i = 1;
+                    if (done1 == 0 && (list[i].head == D_8011A758 || list[i].key == D_8011A758)) {
```

### P185-guard-continue

Finish the current tile immediately once group one is filled. Otherwise seed the odd list index before testing its row.

6 lines / 515 score / 1252/1248 bytes. Private single-function link 6 lines / 515 score / 1252/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,2 +748,3 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
+                    if (done1 != 0) continue;
+                    i = 1;
+                    if (list[i].head == D_8011A758 || list[i].key == D_8011A758) {
```

### P185-bounded-cursor

Seed the odd cursor at the second real row. Advance only on the first iteration so the pointer remains in the four-row array.

107 lines / 2185 score / 1292/1248 bytes. Private single-function link 107 lines / 2185 score / 1292/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,2 +748,3 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
+                    if (done1 != 0) continue;
+                    i = 1;
+                    if (list[i].head == D_8011A758 || list[i].key == D_8011A758) {
@@ -751,0 +753 @@
+                        row = &list[1];
@@ -753 +754,0 @@
-                            row = &list[i];
@@ -782,0 +784 @@
+                            if (i == 1) row += 2;
```

### P185-last-odd-row

Terminate after processing odd row three and advance the pointer only when a further row exists.

68 lines / 1958 score / 1264/1248 bytes. Private single-function link 68 lines / 1958 score / 1264/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,2 +748,3 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
+                    if (done1 != 0) continue;
+                    i = 1;
+                    if (list[i].head == D_8011A758 || list[i].key == D_8011A758) {
@@ -752,2 +753,2 @@
-                        for (; i < 4; i += 2) {
-                            row = &list[i];
+                        row = &list[1];
+                        for (;;) {
@@ -782,0 +784,3 @@
+                            i += 2;
+                            if (i >= 4) break;
+                            row += 2;
```

### P185-row-address

Advance the PS1 byte address by the row stride and translate only the two accessed odd rows, so the unused final increment constructs no out-of-array C pointer.

59 lines / 1708 score / 1256/1248 bytes. Private single-function link 59 lines / 1708 score / 1256/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,2 +748,4 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
+                    if (done1 != 0) continue;
+                    i = 1;
+                    if (list[i].head == D_8011A758 || list[i].key == D_8011A758) {
+                        u32 row_address = PS1_A(&list[1]);
@@ -752,2 +754,2 @@
-                        for (; i < 4; i += 2) {
-                            row = &list[i];
+                        for (; i < 4; i += 2, row_address += 2 * sizeof(*row)) {
+                            row = PS1_P(StgSpawnRow, row_address);
```

### P185-keep-head-test

Carry the head comparison through the guard to its use in the odd-row loop and seed its row index before testing the alternate key.

35 lines / 1473 score / 1256/1248 bytes. Private single-function link 35 lines / 1473 score / 1256/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,3 +748,4 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
-                        match = list[1].head == D_8011A758;
+                    if (done1 != 0) continue;
+                    match = list[1].head == D_8011A758;
+                    i = 1;
+                    if (match || list[i].key == D_8011A758) {
```

### P185-odd-key-fallback

Use the start index in the odd-row eligibility test before its spawn loop. The target makes this index available in the head-comparison delay slot.

6 lines / 515 score / 1252/1248 bytes. Private single-function link 6 lines / 515 score / 1252/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748 +748 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
+                    if (done1 == 0) {
@@ -749,0 +750 @@
+                        if (list[i].head != D_8011A758 && list[i].key != D_8011A758) continue;
```

### P185-odd-first-row

Use the start index in the odd-row eligibility test before its spawn loop. The target makes this index available in the head-comparison delay slot.

8 lines / 870 score / 1248/1248 bytes. Private single-function link 8 lines / 870 score / 1248/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,2 +748,2 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
+                    i = 1;
+                    if (done1 == 0 && (list[i].head == D_8011A758 || list[i].key == D_8011A758)) {
```

### P185-odd-second-test

Use the start index in the odd-row eligibility test before its spawn loop. The target makes this index available in the head-comparison delay slot.

5 lines / 175 score / 1252/1248 bytes. Private single-function link 5 lines / 175 score / 1252/1248 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748 +748 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
+                    if (done1 == 0 && (list[1].head == D_8011A758 || (i = 1, list[i].key == D_8011A758))) {
```

### P185-odd-key-row

Separate the head and key entrances so both select row one before the shared odd-row traversal.

31 lines / 2000 score / 1284/1248 bytes. Private single-function link 31 lines / 2000 score / 1284/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,2 +748,7 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
+                    if (done1 == 0) {
+                        if (list[1].head == D_8011A758) {
+                            i = 1;
+                        } else {
+                            i = 1;
+                            if (list[i].key != D_8011A758) continue;
+                        }
```

### P185-odd-row-search

Select the first odd row explicitly and test both keys through the same descriptor that the loop consumes.

6 lines / 515 score / 1252/1248 bytes. Private single-function link 6 lines / 515 score / 1252/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748 +748 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
+                    if (done1 == 0) {
@@ -749,0 +750,2 @@
+                        row = list + i;
+                        if (row->head != D_8011A758 && row->key != D_8011A758) continue;
```

### P185-odd-loop-postcheck

Use a post-tested odd-row traversal. Its first row always exists after a key match.

5 lines / 175 score / 1252/1248 bytes. Private single-function link 5 lines / 175 score / 1252/1248 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -752 +752 @@
-                        for (; i < 4; i += 2) {
+                        do {
@@ -783 +783,2 @@
-                        }
+                            i += 2;
+                        } while (i < 4);
```

## P188 · Stg_scroll_sprite_list

Source `src/ovl/st1e/sprite_scroll_textures.c`.

### P188-signed-line

Sign extend each row height on load and retain its signed word value across both draw calls.

57 lines / 1192 score / 516/512 bytes. Private single-function link 57 lines / 1192 score / 516/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -312 +312 @@
-    u16 line_in_row = scroll->h;
+    s32 line_in_row = (s16)scroll->h;
@@ -321 +321 @@
-            row_y = y - (s16)line_in_row * 18;
+            row_y = y - line_in_row * 18;
@@ -326 +326 @@
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+                line_in_row = (s16)Stg_scroll_sprite_data.list[row - 1][3];
```

### P188-enclosing-object

Read the object representation of the whole declared sprite-and-list aggregate. At row zero the preceding byte belongs to sprite 194, and the result dies at loop exit.

51 lines / 778 score / 492/512 bytes. Private single-function link 51 lines / 778 score / 492/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -325,2 +325 @@
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = ((const u8 *)&Stg_scroll_sprite_data)[sizeof(Stg_scroll_sprite_data.sprites) + (row - 1) * 4 + 3];
```

### P188-translated-row

Address the preceding height byte in the shared RAM image from the named fourth column. Row zero translates to the preceding real sprite byte.

51 lines / 778 score / 492/512 bytes. Private single-function link 51 lines / 778 score / 492/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -325,2 +325 @@
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data.list[0][3]) + (u32)(row - 1) * 4);
```

### P188-decremented-row

Decrement the signed row once and use the resulting row for both the height lookup in the whole object and the loop test.

50 lines / 1083 score / 512/512 bytes. Private single-function link 50 lines / 1083 score / 512/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -325,2 +324,0 @@
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
@@ -327,0 +326 @@
+            line_in_row = ((const u8 *)&Stg_scroll_sprite_data)[sizeof(Stg_scroll_sprite_data.sprites) + (s32)row * 4 + 3];
```

### P188-whole-row-view

Inspect the previously proposed 363-by-four byte view in a private union. The row preceding the list is inside the same array and contains sprite 194.

51 lines / 778 score / 492/512 bytes. Private single-function link 51 lines / 778 score / 492/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -284,3 +284,3 @@
-typedef struct {
-    St1eSprite sprites[195];
-    u8 list[168][4];
+typedef union {
+    struct { St1eSprite sprites[195]; u8 list[168][4]; } layout;
+    u8 rows[363][4];
@@ -322,5 +322,4 @@
-            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.list[row][0], row_y);
-            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.list[row][1], row_y);
-            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.layout.list[row][0], row_y);
+            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.layout.list[row][1], row_y);
+            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.layout.list[row][2], row_y);
+            line_in_row = (&Stg_scroll_sprite_data.rows[195])[row - 1][3];
@@ -333 +332 @@
-        if (Stg_scroll_sprite_data.list[scroll->row][3] == 0) {
+        if (Stg_scroll_sprite_data.layout.list[scroll->row][3] == 0) {
@@ -338 +337 @@
-            if ((s16)scroll->h == Stg_scroll_sprite_data.list[(s16)scroll->row][3] + 1) {
+            if ((s16)scroll->h == Stg_scroll_sprite_data.layout.list[(s16)scroll->row][3] + 1) {
@@ -389,3 +388,3 @@
-        u0 = Stg_scroll_sprite_data.sprites[sprite_index].u0;
-        v0 = Stg_scroll_sprite_data.sprites[sprite_index].v0;
-        u1 = Stg_scroll_sprite_data.sprites[sprite_index].u1;
+        u0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u0;
+        v0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].v0;
+        u1 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u1;
@@ -398 +397 @@
-        quad->tpage = Stg_scroll_sprite_data.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
+        quad->tpage = Stg_scroll_sprite_data.layout.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
```

### P188-sprite-row-index

Use an index relative to the beginning of the union’s complete row array.

3 lines / 15 score / 512/512 bytes. Private single-function link 3 lines / 15 score / 512/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -284,3 +284,3 @@
-typedef struct {
-    St1eSprite sprites[195];
-    u8 list[168][4];
+typedef union {
+    struct { St1eSprite sprites[195]; u8 list[168][4]; } layout;
+    u8 rows[363][4];
@@ -322,5 +322,4 @@
-            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.list[row][0], row_y);
-            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.list[row][1], row_y);
-            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.layout.list[row][0], row_y);
+            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.layout.list[row][1], row_y);
+            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.layout.list[row][2], row_y);
+            line_in_row = Stg_scroll_sprite_data.rows[(row - 1) + 195][3];
@@ -333 +332 @@
-        if (Stg_scroll_sprite_data.list[scroll->row][3] == 0) {
+        if (Stg_scroll_sprite_data.layout.list[scroll->row][3] == 0) {
@@ -338 +337 @@
-            if ((s16)scroll->h == Stg_scroll_sprite_data.list[(s16)scroll->row][3] + 1) {
+            if ((s16)scroll->h == Stg_scroll_sprite_data.layout.list[(s16)scroll->row][3] + 1) {
@@ -389,3 +388,3 @@
-        u0 = Stg_scroll_sprite_data.sprites[sprite_index].u0;
-        v0 = Stg_scroll_sprite_data.sprites[sprite_index].v0;
-        u1 = Stg_scroll_sprite_data.sprites[sprite_index].u1;
+        u0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u0;
+        v0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].v0;
+        u1 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u1;
@@ -398 +397 @@
-        quad->tpage = Stg_scroll_sprite_data.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
+        quad->tpage = Stg_scroll_sprite_data.layout.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
```

### P188-unguarded-control

Historical negative control only. Subscript minus one leaves the list subarray when row is zero, even though the preceding sprite occupies the same aggregate.

0 lines / 0 score / 512/512 bytes. Private single-function link 0 lines / 0 score / 512/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -325,2 +325 @@
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
```

### P188-named-predecessor

Name the byte belonging to the last sprite explicitly when the first list row is reached.

41 lines / 890 score / 532/512 bytes. Private single-function link 41 lines / 890 score / 532/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -325,2 +325 @@
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = row ? Stg_scroll_sprite_data.list[row - 1][3] : Stg_scroll_sprite_data.sprites[194].tpage;
```

### P188-whole-byte-index

Compute the signed displacement before adding the enclosing object’s list offset, with byte indexing throughout.

51 lines / 778 score / 492/512 bytes. Private single-function link 51 lines / 778 score / 492/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -325,2 +325 @@
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = ((const u8 *)&Stg_scroll_sprite_data)[(row - 1) * 4 + 3 + (s32)sizeof(Stg_scroll_sprite_data.sprites)];
```

### P188-row-address-column

Translate the previous row start in RAM and select its real fourth byte, including the last sprite at row zero.

51 lines / 778 score / 492/512 bytes. Private single-function link 51 lines / 778 score / 492/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -325,2 +325 @@
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = PS1_P(u8, PS1_A(Stg_scroll_sprite_data.list) + (u32)((row - 1) * 4))[3];
```

### P188-reversed-row-address

Add the row displacement to the console list address before selecting the fourth byte.

51 lines / 778 score / 492/512 bytes. Private single-function link 51 lines / 778 score / 492/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -325,2 +325 @@
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = PS1_P(u8, (u32)((row - 1) * 4) + PS1_A(Stg_scroll_sprite_data.list))[3];
```

### P188-preceding-sprite

Diagnostic four-byte sprite interpretation of the preceding row. Only the boundary record is an actual sprite; compare against the byte-level repair.

51 lines / 778 score / 492/512 bytes. Private single-function link 51 lines / 778 score / 492/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -325,2 +325 @@
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = PS1_P(St1eSprite, PS1_A(Stg_scroll_sprite_data.list) + (u32)((row - 1) * sizeof(St1eSprite)))->tpage;
```

### P188-height-member

Use the fourth byte as a real member of the complete row and keep the list origin at element 195.

51 lines / 778 score / 492/512 bytes. Private single-function link 51 lines / 778 score / 492/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -284,3 +284,4 @@
-typedef struct {
-    St1eSprite sprites[195];
-    u8 list[168][4];
+typedef struct { u8 image[3]; u8 height; } St1eListRow;
+typedef union {
+    struct { St1eSprite sprites[195]; u8 list[168][4]; } layout;
+    St1eListRow rows[363];
@@ -322,5 +323,4 @@
-            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.list[row][0], row_y);
-            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.list[row][1], row_y);
-            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.layout.list[row][0], row_y);
+            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.layout.list[row][1], row_y);
+            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.layout.list[row][2], row_y);
+            line_in_row = (&Stg_scroll_sprite_data.rows[195])[row - 1].height;
@@ -333 +333 @@
-        if (Stg_scroll_sprite_data.list[scroll->row][3] == 0) {
+        if (Stg_scroll_sprite_data.layout.list[scroll->row][3] == 0) {
@@ -338 +338 @@
-            if ((s16)scroll->h == Stg_scroll_sprite_data.list[(s16)scroll->row][3] + 1) {
+            if ((s16)scroll->h == Stg_scroll_sprite_data.layout.list[(s16)scroll->row][3] + 1) {
@@ -389,3 +389,3 @@
-        u0 = Stg_scroll_sprite_data.sprites[sprite_index].u0;
-        v0 = Stg_scroll_sprite_data.sprites[sprite_index].v0;
-        u1 = Stg_scroll_sprite_data.sprites[sprite_index].u1;
+        u0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u0;
+        v0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].v0;
+        u1 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u1;
@@ -398 +398 @@
-        quad->tpage = Stg_scroll_sprite_data.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
+        quad->tpage = Stg_scroll_sprite_data.layout.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
```

### P188-prior-row-pointer

Form the element pointer in the complete row array before reading its fourth member.

51 lines / 778 score / 492/512 bytes. Private single-function link 51 lines / 778 score / 492/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -284,3 +284,4 @@
-typedef struct {
-    St1eSprite sprites[195];
-    u8 list[168][4];
+typedef struct { u8 image[3]; u8 height; } St1eListRow;
+typedef union {
+    struct { St1eSprite sprites[195]; u8 list[168][4]; } layout;
+    St1eListRow rows[363];
@@ -322,5 +323,4 @@
-            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.list[row][0], row_y);
-            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.list[row][1], row_y);
-            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.layout.list[row][0], row_y);
+            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.layout.list[row][1], row_y);
+            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.layout.list[row][2], row_y);
+            line_in_row = (Stg_scroll_sprite_data.rows + (row - 1 + 195))->height;
@@ -333 +333 @@
-        if (Stg_scroll_sprite_data.list[scroll->row][3] == 0) {
+        if (Stg_scroll_sprite_data.layout.list[scroll->row][3] == 0) {
@@ -338 +338 @@
-            if ((s16)scroll->h == Stg_scroll_sprite_data.list[(s16)scroll->row][3] + 1) {
+            if ((s16)scroll->h == Stg_scroll_sprite_data.layout.list[(s16)scroll->row][3] + 1) {
@@ -389,3 +389,3 @@
-        u0 = Stg_scroll_sprite_data.sprites[sprite_index].u0;
-        v0 = Stg_scroll_sprite_data.sprites[sprite_index].v0;
-        u1 = Stg_scroll_sprite_data.sprites[sprite_index].u1;
+        u0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u0;
+        v0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].v0;
+        u1 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u1;
@@ -398 +398 @@
-        quad->tpage = Stg_scroll_sprite_data.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
+        quad->tpage = Stg_scroll_sprite_data.layout.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
```

### P188-shared-row-base

Draw and read the height from one pointer into the complete row array. The preceding row belongs to that array.

47 lines / 1613 score / 480/512 bytes. Private single-function link 47 lines / 1613 score / 480/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -284,3 +284,4 @@
-typedef struct {
-    St1eSprite sprites[195];
-    u8 list[168][4];
+typedef struct { u8 image[3]; u8 height; } St1eListRow;
+typedef union {
+    struct { St1eSprite sprites[195]; u8 list[168][4]; } layout;
+    St1eListRow rows[363];
@@ -310,0 +312 @@
+    const St1eListRow *rows = &Stg_scroll_sprite_data.rows[195];
@@ -322,5 +324,4 @@
-            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.list[row][0], row_y);
-            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.list[row][1], row_y);
-            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            Stg_draw_scroll_sprite(0, rows[row].image[0], row_y);
+            Stg_draw_scroll_sprite(1, rows[row].image[1], row_y);
+            Stg_draw_scroll_sprite(2, rows[row].image[2], row_y);
+            line_in_row = rows[row - 1].height;
@@ -333 +334 @@
-        if (Stg_scroll_sprite_data.list[scroll->row][3] == 0) {
+        if (Stg_scroll_sprite_data.layout.list[scroll->row][3] == 0) {
@@ -338 +339 @@
-            if ((s16)scroll->h == Stg_scroll_sprite_data.list[(s16)scroll->row][3] + 1) {
+            if ((s16)scroll->h == Stg_scroll_sprite_data.layout.list[(s16)scroll->row][3] + 1) {
@@ -389,3 +390,3 @@
-        u0 = Stg_scroll_sprite_data.sprites[sprite_index].u0;
-        v0 = Stg_scroll_sprite_data.sprites[sprite_index].v0;
-        u1 = Stg_scroll_sprite_data.sprites[sprite_index].u1;
+        u0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u0;
+        v0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].v0;
+        u1 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u1;
@@ -398 +399 @@
-        quad->tpage = Stg_scroll_sprite_data.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
+        quad->tpage = Stg_scroll_sprite_data.layout.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
```

### P188-prior-index-half

Treat the preceding index as the signed halfword also used by the outer loop. The enclosing array covers the minus-one case.

63 lines / 958 score / 504/512 bytes. Private single-function link 63 lines / 958 score / 504/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -284,3 +284,4 @@
-typedef struct {
-    St1eSprite sprites[195];
-    u8 list[168][4];
+typedef struct { u8 image[3]; u8 height; } St1eListRow;
+typedef union {
+    struct { St1eSprite sprites[195]; u8 list[168][4]; } layout;
+    St1eListRow rows[363];
@@ -322,5 +323,4 @@
-            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.list[row][0], row_y);
-            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.list[row][1], row_y);
-            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.layout.list[row][0], row_y);
+            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.layout.list[row][1], row_y);
+            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.layout.list[row][2], row_y);
+            line_in_row = Stg_scroll_sprite_data.rows[195 + (s16)(row - 1)].height;
@@ -333 +333 @@
-        if (Stg_scroll_sprite_data.list[scroll->row][3] == 0) {
+        if (Stg_scroll_sprite_data.layout.list[scroll->row][3] == 0) {
@@ -338 +338 @@
-            if ((s16)scroll->h == Stg_scroll_sprite_data.list[(s16)scroll->row][3] + 1) {
+            if ((s16)scroll->h == Stg_scroll_sprite_data.layout.list[(s16)scroll->row][3] + 1) {
@@ -389,3 +389,3 @@
-        u0 = Stg_scroll_sprite_data.sprites[sprite_index].u0;
-        v0 = Stg_scroll_sprite_data.sprites[sprite_index].v0;
-        u1 = Stg_scroll_sprite_data.sprites[sprite_index].u1;
+        u0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u0;
+        v0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].v0;
+        u1 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u1;
@@ -398 +398 @@
-        quad->tpage = Stg_scroll_sprite_data.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
+        quad->tpage = Stg_scroll_sprite_data.layout.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
```

### P188-shared-tail-element

The declared tail includes sprite 194 and all 168 list rows. Read the preceding fourth byte within that array while keeping the list’s ordinary draw loads.

51 lines / 778 score / 492/512 bytes. Private single-function link 51 lines / 778 score / 492/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -284,3 +284,3 @@
-typedef struct {
-    St1eSprite sprites[195];
-    u8 list[168][4];
+typedef union {
+    struct { St1eSprite sprites[195]; u8 list[168][4]; } layout;
+    struct { St1eSprite prefix[194]; u8 rows[169][4]; } tail;
@@ -322,5 +322,4 @@
-            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.list[row][0], row_y);
-            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.list[row][1], row_y);
-            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.layout.list[row][0], row_y);
+            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.layout.list[row][1], row_y);
+            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.layout.list[row][2], row_y);
+            line_in_row = Stg_scroll_sprite_data.tail.rows[row][3];
@@ -333 +332 @@
-        if (Stg_scroll_sprite_data.list[scroll->row][3] == 0) {
+        if (Stg_scroll_sprite_data.layout.list[scroll->row][3] == 0) {
@@ -338 +337 @@
-            if ((s16)scroll->h == Stg_scroll_sprite_data.list[(s16)scroll->row][3] + 1) {
+            if ((s16)scroll->h == Stg_scroll_sprite_data.layout.list[(s16)scroll->row][3] + 1) {
@@ -389,3 +388,3 @@
-        u0 = Stg_scroll_sprite_data.sprites[sprite_index].u0;
-        v0 = Stg_scroll_sprite_data.sprites[sprite_index].v0;
-        u1 = Stg_scroll_sprite_data.sprites[sprite_index].u1;
+        u0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u0;
+        v0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].v0;
+        u1 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u1;
@@ -398 +397 @@
-        quad->tpage = Stg_scroll_sprite_data.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
+        quad->tpage = Stg_scroll_sprite_data.layout.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
```

### P188-tail-list-origin

The declared tail includes sprite 194 and all 168 list rows. Read the preceding fourth byte within that array while keeping the list’s ordinary draw loads.

51 lines / 778 score / 492/512 bytes. Private single-function link 51 lines / 778 score / 492/512 bytes.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -284,3 +284,3 @@
-typedef struct {
-    St1eSprite sprites[195];
-    u8 list[168][4];
+typedef union {
+    struct { St1eSprite sprites[195]; u8 list[168][4]; } layout;
+    struct { St1eSprite prefix[194]; u8 rows[169][4]; } tail;
@@ -322,5 +322,4 @@
-            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.list[row][0], row_y);
-            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.list[row][1], row_y);
-            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.layout.list[row][0], row_y);
+            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.layout.list[row][1], row_y);
+            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.layout.list[row][2], row_y);
+            line_in_row = (&Stg_scroll_sprite_data.tail.rows[1])[row - 1][3];
@@ -333 +332 @@
-        if (Stg_scroll_sprite_data.list[scroll->row][3] == 0) {
+        if (Stg_scroll_sprite_data.layout.list[scroll->row][3] == 0) {
@@ -338 +337 @@
-            if ((s16)scroll->h == Stg_scroll_sprite_data.list[(s16)scroll->row][3] + 1) {
+            if ((s16)scroll->h == Stg_scroll_sprite_data.layout.list[(s16)scroll->row][3] + 1) {
@@ -389,3 +388,3 @@
-        u0 = Stg_scroll_sprite_data.sprites[sprite_index].u0;
-        v0 = Stg_scroll_sprite_data.sprites[sprite_index].v0;
-        u1 = Stg_scroll_sprite_data.sprites[sprite_index].u1;
+        u0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u0;
+        v0 = Stg_scroll_sprite_data.layout.sprites[sprite_index].v0;
+        u1 = Stg_scroll_sprite_data.layout.sprites[sprite_index].u1;
@@ -398 +397 @@
-        quad->tpage = Stg_scroll_sprite_data.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
+        quad->tpage = Stg_scroll_sprite_data.layout.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
```

## Unedited normal-link controls

P123, P124, P152, P175, P181 and P184 each matched with its unedited FUNCTIONAL definition enabled in the normal link. Each control has no codegen change vs BASE. The P188 unguarded control above also matched in a private normal link.

## Synthetic fixture controls

The two scratch-only fixture edits exercise the complete signed or unsigned selector domain.
### st1d_Stg_init_actor_with_children

```diff
--- src/pc/functest/st1d_Stg_init_actor_with_children.c
+++ src/pc/functest/st1d_Stg_init_actor_with_children.c
@@ -82 +82 @@
-    static const u8 indices[]={0,1,0x7F,0x80,0xFF};
+
@@ -95 +95 @@
-    for(a=0;a<7;a++) for(b=0;b<5;b++) for(c=0;c<6;c++) for(fail_at=0;fail_at<5;fail_at++) for(effect_ok=0;effect_ok<2;effect_ok++) for(mode=0;mode<2;mode++) {
+    for(a=0;a<7;a++) for(b=0;b<256;b++) for(c=0;c<6;c++) for(fail_at=0;fail_at<5;fail_at++) for(effect_ok=0;effect_ok<2;effect_ok++) for(mode=0;mode<2;mode++) {
@@ -97 +97 @@
-        ram=expected; expected[15]=masks[a]; expected[12]=indices[b]; expected[2]=(u8)(b*63); kind=(b*63+1)&255;
+        ram=expected; expected[15]=masks[a]; expected[12]=(u8)b; expected[2]=(u8)(b*63); kind=(b*63+1)&255;
```

### st1d_Subcity_request_area_reentry

```diff
--- src/pc/functest/st1d_Subcity_request_area_reentry.c
+++ src/pc/functest/st1d_Subcity_request_area_reentry.c
@@ -130 +130 @@
-        for (k = -40; k < 200; k++) { /* the table rows idx -4..19: noise */
+        for (k = -1280; k < 1280; k++) { /* the table rows idx -128..127: noise */
@@ -143 +143 @@
-        ps1ram[REC + 9] = f9s[(s >> 8) % sizeof f9s];
+        ps1ram[REC + 9] = c < 256 ? 0 : f9s[(s >> 8) % sizeof f9s];
@@ -145 +145 @@
-        ps1ram[O_1B61] = (u8)(s8)((s32)((s >> 20) % 24u) - 4);
+        ps1ram[O_1B61] = (u8)c;
```

### Ring timer and allocator edge cases

Scratch-only sanitizer fixtures exercise st17 and st19 at signed phase and word-timer boundaries, including timer replacement during allocation. Expand passed 273 checks and fade passed 305.

### st0a_Stg_ring_rows_emit_expand

```diff
--- src/pc/functest/st0a_Stg_ring_rows_emit_expand.c
+++ src/pc/functest/st0a_Stg_ring_rows_emit_expand.c
@@ -16,0 +17 @@
+static u32 after;
@@ -18 +19 @@
-    (void)a; (void)b; (void)c; FT_CHECK(kind==FTG_D464); return (long long)(intptr_t)(ps1ram+PACKETS+STRIDE*calls++);
+    (void)a; (void)b; (void)c; FT_CHECK(kind==FTG_D464); if (!calls) memcpy(ps1ram+REC+0xcc,&after,4); return (long long)(intptr_t)(ps1ram+PACKETS+STRIDE*calls++);
@@ -34 +35,2 @@
-    for(n=0;n<4;n++) for(k=0;k<sizeof(times)/sizeof(times[0]);k++) {
+    for(n=2;n<4;n++) for(k=0;k<sizeof(times)/sizeof(times[0]);k++) {
+        u32 timer=(u32)times[k]; const u32 edges[]={0x7fffffffu,0x80000000u,0x80000001u,0xffffffefu}; after=edges[k%4];
@@ -41 +43 @@
-            s16 base=i<4?entries[i][0]:2000; s16 t=(s16)times[k];
+            s16 base=i<4?entries[i][0]:2000; s16 t=(s16)timer;
@@ -43 +45,2 @@
-                u32 delta=(u32)times[k]-(u16)base; s16 d=(s16)delta;
+                if(!count) { timer=after; w32(r+0xcc,timer); }
+                u32 delta=(u32)timer-(u16)base; s16 d=(s16)delta;
```

### st0a_Stg_ring_rows_emit_fade

```diff
--- src/pc/functest/st0a_Stg_ring_rows_emit_fade.c
+++ src/pc/functest/st0a_Stg_ring_rows_emit_fade.c
@@ -16,0 +17 @@
+static u32 after;
@@ -18 +19 @@
-    (void)a; (void)b; (void)c; FT_CHECK(kind==FTG_D464); return (long long)(intptr_t)(ps1ram+PACKETS+STRIDE*calls++);
+    (void)a; (void)b; (void)c; FT_CHECK(kind==FTG_D464); if (!calls) memcpy(ps1ram+REC+0xcc,&after,4); return (long long)(intptr_t)(ps1ram+PACKETS+STRIDE*calls++);
@@ -31 +32 @@
-    const s16 entries[4][4]={{0,64,0,48},{0,-48,100,-32},{10,80,200,64},{-8,-48,10,32}};
+    const s16 entries[4][4]={{0,64,0,48},{0,-48,100,-32},{10,80,200,64},{-32,-32768,10,32767}};
@@ -34 +35,2 @@
-    for(n=0;n<4;n++) for(k=0;k<sizeof(times)/sizeof(times[0]);k++) {
+    for(n=2;n<4;n++) for(k=0;k<sizeof(times)/sizeof(times[0]);k++) {
+        u32 timer=(u32)times[k]; const u32 edges[]={0x7fffffffu,0x80000000u,0x80000001u,0xffffffefu}; after=edges[k%4];
@@ -42 +44,2 @@
-            if(times[k]<(u32)(base+16)) {
+            if(timer<(u32)(base+16)) {
+                if(!count) { timer=after; w32(r+0xcc,timer); }
@@ -46,2 +49,2 @@
-                if(times[k]<(u32)(s32)base) {
-                    rise=(u32)(height/16)*times[k]; radial=(u32)(radius/16)*times[k];
+                if(timer<(u32)(s32)base) {
+                    rise=(u32)(height/16)*timer; radial=(u32)(radius/16)*timer;
@@ -49 +52 @@
-                    u32 elapsed=times[k]-(u32)(s32)base;
+                    u32 elapsed=timer-(u32)(s32)base;
@@ -60 +63 @@
-            if(times[k]==(u32)(base+16)) r[0x0b]--;
+            if(timer==(u32)(base+16)) r[0x0b]--;
```

## Returned P154 farm candidates

The search started from P154-life-split-fields. Each diff is relative to the same imported, macro-expanded C body. The farm score refers to the imported function. The linked figure below comes from compiling the returned function in the full overlay unit, resolving its relocations and comparing against the reference. Omitted iterations were internal search steps. The runner retained the following 46 C outputs.

### Imported hand form

Transform the P154-life-split-fields body to the imported representation using this project-C delta. The returned search hunks below reference that representation.

```diff
--- P154-life-split-fields
+++ imported-hand-form
@@ -1,39 +1,39 @@
-void Stg_actor_init(StgRec *actor) {
-    u32 type_flags;
-    s32 life;
-
-    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
-    scale->x = 0x200;
-    scale->y = 0x200;
-    scale->z = 0x200;
-    scale->colour = 0x4210;
-    actor->f54 = 0;
-    actor->f58 = 0;
-    actor->f48 = 0;
-    actor->f46 = 0;
-    actor->f44 = 0;
-    actor->f50 = 0;
-    actor->f4E = 0;
-    actor->f4C = 0;
-    actor->f00 |= 2;
-    func_8002F9C4((u8 *)actor, 0);
-    Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
-    actor->f78 = PS1_A(D_80131E50);
-    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
-    actor->f74 = 0;
-    actor->fB0 = life << 4;
-    actor->f6E = life << 4;
-    actor->fB2 = 0;
-    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
-    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
-    actor->f37C = 0x100;
-    actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
-    func_800322A8((u8 *)actor, 0, 0);
-    actor->f08 = 1;
-    actor->f09 = 0;
-    actor->state = 0;
-    actor->f0B = 0;
+void Stg_actor_init(StgRec *actor)
+{
+  u32 type_flags;
+  s32 life;
+  StgScale *scale = (StgScale *) (((u8 *) actor) + 0x158);
+  scale->x = 0x200;
+  scale->y = 0x200;
+  scale->z = 0x200;
+  scale->colour = 0x4210;
+  actor->f54 = 0;
+  actor->f58 = 0;
+  actor->f48 = 0;
+  actor->f46 = 0;
+  actor->f44 = 0;
+  actor->f50 = 0;
+  actor->f4E = 0;
+  actor->f4C = 0;
+  actor->f00 |= 2;
+  func_8002F9C4((u8 *) actor, 0);
+  Chase_init(((u8 *) actor) + 0x348, 4, -0x60);
+  actor->f78 = (u32) D_80131E50;
+  life = ((u8 *) ((u32 *) D_80098844)[actor->f02])[8];
+  actor->f74 = 0;
+  actor->fB0 = life << 4;
+  actor->f6E = life << 4;
+  actor->fB2 = 0;
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
+  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
+  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
+  actor->f37C = 0x100;
+  actor->f37E = 0x40;
+  *((u32 *) (&actor->f378)) = (u32) type_flags;
+  func_800322A8((u8 *) actor, 0, 0);
+  actor->f08 = 1;
+  actor->f09 = 0;
+  actor->state = 0;
+  actor->f0B = 0;
```

### output-205-1

Imported score 205. Full unit 14 lines / 225 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-205-1
@@ -3,3 +3,2 @@
-  u32 type_flags;
-  s32 life;
-  StgScale *scale = (StgScale *) (((u8 *) actor) + 0x158);
+  StgScale *scale = ((u8 *) actor) + 0x158;
+  int new_var;
@@ -15,0 +15 @@
+  new_var = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -22 +22 @@
-  life = ((u8 *) ((u32 *) D_80098844)[actor->f02])[8];
+  new_var = ((u8 *) ((u32 *) D_80098844)[actor->f02])[8];
@@ -24,2 +24,2 @@
-  actor->fB0 = life << 4;
-  actor->f6E = life << 4;
+  actor->fB0 = new_var << 4;
+  actor->f6E = new_var << 4;
@@ -29 +29 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+  *((u32 *) (&actor->f368)) = new_var;
@@ -31 +31 @@
-  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
+  new_var = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
@@ -34 +34 @@
-  *((u32 *) (&actor->f378)) = (u32) type_flags;
+  *((u32 *) (&actor->f378)) = (u32) new_var;
```

### output-215-1

Imported score 215. Full unit 16 lines / 235 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-215-1
@@ -4 +4 @@
-  s32 life;
+  int new_var;
@@ -14,0 +15 @@
+  new_var = 0;
@@ -22 +23 @@
-  life = ((u8 *) ((u32 *) D_80098844)[actor->f02])[8];
+  new_var = ((u8 *) ((u32 *) D_80098844)[actor->f02])[8];
@@ -24,2 +25,2 @@
-  actor->fB0 = life << 4;
-  actor->f6E = life << 4;
+  actor->fB0 = new_var << 4;
+  actor->f6E = new_var << 4;
@@ -27 +28 @@
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
+  *((u32 *) (&actor->f354.z)) = ((u32) new_var) | (((u32) 0) << 16);
```

### output-240-1

Imported score 240. Full unit 12 lines / 260 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-1
@@ -2,0 +3 @@
+  u8 new_var;
@@ -27,0 +29 @@
+  new_var = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB];
@@ -31 +33 @@
-  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
+  type_flags = new_var | 0x01000000;
```

### output-240-2

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-2
@@ -27 +26,0 @@
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
@@ -31,0 +31 @@
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-3

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-3
@@ -29,0 +30 @@
+  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
@@ -31 +31,0 @@
-  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
```

### output-240-4

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-4
@@ -28,0 +29 @@
+  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -30 +30,0 @@
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-5

Imported score 240. Full unit 12 lines / 260 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-5
@@ -3,0 +4 @@
+  u8 *new_var;
@@ -27,0 +29 @@
+  new_var = (u8 *) ((u32 *) D_80098844)[actor->f02];
@@ -31 +33 @@
-  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
+  type_flags = new_var[0xB] | 0x01000000;
```

### output-240-6

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-6
@@ -20 +20 @@
-  Chase_init(((u8 *) actor) + 0x348, 4, -0x60);
+  Chase_init(((u8 *) actor) - -0x348, 4, -0x60);
@@ -27 +26,0 @@
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
@@ -35,0 +35 @@
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-7

Imported score 240. Full unit 13 lines / 265 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-7
@@ -3,0 +4 @@
+  int new_var;
@@ -26,0 +28 @@
+  new_var = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
@@ -31 +33 @@
-  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
+  type_flags = new_var;
```

### output-240-8

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-8
@@ -3,0 +4 @@
+  u8 *new_var2;
@@ -5,0 +7,2 @@
+  int new_var;
+  new_var = 0x4210;
@@ -9 +12 @@
-  scale->colour = 0x4210;
+  scale->colour = new_var;
@@ -20 +23,2 @@
-  Chase_init(((u8 *) actor) + 0x348, 4, -0x60);
+  Chase_init(((u8 *) actor) - -0x348, 4, -0x60);
+  new_var = 0;
@@ -26,6 +30,8 @@
-  actor->fB2 = 0;
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
-  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
-  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
+  actor->fB2 = new_var;
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) new_var) << 16);
+  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) new_var) << 16);
+  life = (u16) new_var;
+  *((u32 *) (&actor->f368)) = (((u32) ((u16) new_var)) | (((u32) ((u8) new_var)) << 16)) | (((u32) ((u8) 0)) << 24);
+  new_var2 = &((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB];
+  *((u32 *) (&actor->f36C)) = (((u32) life) | (((u32) ((u8) new_var)) << 16)) | (((u32) ((u8) new_var)) << 24);
+  type_flags = (*new_var2) | 0x01000000;
@@ -35 +41 @@
-  func_800322A8((u8 *) actor, 0, 0);
+  func_800322A8((u8 *) actor, new_var, new_var);
@@ -39 +45 @@
-  actor->f0B = 0;
+  actor->f0B = new_var;
```

### output-240-9

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-9
@@ -17,0 +18 @@
+  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -20 +21 @@
-  Chase_init(((u8 *) actor) + 0x348, 4, -0x60);
+  Chase_init(((u8 *) actor) + 0x348, (float) 4, -0x60);
@@ -30 +30,0 @@
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-10

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-10
@@ -2,0 +3 @@
+  int new_var;
@@ -17,0 +19 @@
+  type_flags = ((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16);
@@ -25,0 +28 @@
+  new_var = ((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16);
@@ -27,0 +31,2 @@
+  *((u32 *) (&actor->f368)) = new_var | (((u32) ((u8) 0)) << 24);
+  *((u32 *) (&actor->f36C)) = type_flags | (((u32) ((u8) 0)) << 24);
@@ -29,2 +33,0 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-11

Imported score 240. Full unit 13 lines / 265 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-11
@@ -2,0 +3 @@
+  u8 *new_var2;
@@ -5,0 +7 @@
+  u8 new_var;
@@ -29 +31,3 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+  new_var2 = (u8 *) ((u32 *) D_80098844)[actor->f02];
+  new_var = (u8) 0;
+  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) new_var) << 16)) | (((u32) new_var) << 24);
@@ -31 +35 @@
-  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
+  type_flags = new_var2[0xB] | 0x01000000;
```

### output-240-12

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-12
@@ -3,0 +4 @@
+  StgScale *scale = (StgScale *) (((u8 *) actor) + 0x158);
@@ -5 +5,0 @@
-  StgScale *scale = (StgScale *) (((u8 *) actor) + 0x158);
@@ -26,0 +27 @@
+  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
@@ -28 +28,0 @@
-  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-13

Imported score 240. Full unit 13 lines / 265 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-13
@@ -3,0 +4 @@
+  u8 *new_var;
@@ -26,0 +28 @@
+  new_var = (u8 *) ((u32 *) D_80098844)[actor->f02];
@@ -31 +33 @@
-  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
+  type_flags = new_var[0xB] | 0x01000000;
```

### output-240-14

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-14
@@ -18,0 +19 @@
+  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -29 +29,0 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-15

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-15
@@ -22,0 +23 @@
+  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -29 +29,0 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-16

Imported score 240. Full unit 13 lines / 265 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-16
@@ -4,0 +5 @@
+  int new_var;
@@ -28,0 +30 @@
+  new_var = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
@@ -31 +33 @@
-  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
+  type_flags = new_var;
```

### output-240-17

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-17
@@ -20,0 +21 @@
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
@@ -27 +27,0 @@
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-18

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-18
@@ -15,0 +16 @@
+  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -27 +28,2 @@
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) << 16;
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (*((u32 *) (&actor->f354.z)));
@@ -29 +30,0 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-19

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-19
@@ -4,0 +5 @@
+  int new_var;
@@ -6,25 +7,29 @@
-  scale->x = 0x200;
-  scale->y = 0x200;
-  scale->z = 0x200;
-  scale->colour = 0x4210;
-  actor->f54 = 0;
-  actor->f58 = 0;
-  actor->f48 = 0;
-  actor->f46 = 0;
-  actor->f44 = 0;
-  actor->f50 = 0;
-  actor->f4E = 0;
-  actor->f4C = 0;
-  actor->f00 |= 2;
-  func_8002F9C4((u8 *) actor, 0);
-  Chase_init(((u8 *) actor) + 0x348, 4, -0x60);
-  actor->f78 = (u32) D_80131E50;
-  life = ((u8 *) ((u32 *) D_80098844)[actor->f02])[8];
-  actor->f74 = 0;
-  actor->fB0 = life << 4;
-  actor->f6E = life << 4;
-  actor->fB2 = 0;
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
-  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+  if (1)
+  {
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
+    actor->f54 = 0;
+    actor->f58 = 0;
+    actor->f48 = 0;
+    actor->f46 = 0;
+    actor->f44 = 0;
+    actor->f50 = 0;
+    actor->f4E = 0;
+    actor->f4C = 0;
+    actor->f00 |= 2;
+    func_8002F9C4((u8 *) actor, 0);
+    new_var = -0x60;
+    Chase_init(((u8 *) actor) + 0x348, 4, new_var);
+    actor->f78 = (u32) D_80131E50;
+    life = ((u8 *) ((u32 *) D_80098844)[actor->f02])[8];
+    actor->f74 = 0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    actor->fB2 = 0;
+    *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+    *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
+    *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
+    *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+  }
```

### output-240-20

Imported score 240. Full unit 16 lines / 745 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-20
@@ -26,12 +26 @@
-  actor->fB2 = 0;
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
-  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
-  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
-  actor->f37C = 0x100;
-  actor->f37E = 0x40;
-  *((u32 *) (&actor->f378)) = (u32) type_flags;
-  func_800322A8((u8 *) actor, 0, 0);
-  actor->f08 = 1;
-  actor->f09 = 0;
+ do { actor->fB2 = 0; *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16); *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16); *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24); *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24); type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000; actor->f37C = 0x100; actor->f37E = 0x40; *((u32 *) (&actor->f378)) = (u32) type_flags; func_800322A8((u8 *) actor, 0, 0); actor->f08 = 1; actor->f09 = 0; } while (0);
```

### output-240-21

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-21
@@ -27 +26,0 @@
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
@@ -29,0 +29 @@
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-22

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-22
@@ -5,0 +6 @@
+  u32 new_var;
@@ -28 +29,3 @@
-  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
+  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+  new_var = ((u32) 0) << 16;
+  *((u32 *) (&actor->f35C)) = ((u32) 0) | new_var;
@@ -30 +32,0 @@
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-23

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-23
@@ -23 +22,0 @@
-  actor->f74 = 0;
@@ -28,0 +28 @@
+  actor->f74 = 0;
```

### output-240-24

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-24
@@ -16,0 +17 @@
+  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -29 +29,0 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-25

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-25
@@ -8,0 +9 @@
+  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -29 +29,0 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-26

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-26
@@ -30 +29,0 @@
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -38,0 +38 @@
+  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-27

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-27
@@ -22,0 +23 @@
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
@@ -27 +27,0 @@
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-28

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-28
@@ -27,0 +28 @@
+  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -29 +29,0 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-29

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-29
@@ -4,0 +5 @@
+  int new_var;
@@ -16,0 +18 @@
+  new_var = ((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16);
@@ -23 +24,0 @@
-  actor->f74 = 0;
@@ -29,2 +30,3 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+  *((u32 *) (&actor->f368)) = new_var | (((u32) ((u8) 0)) << 24);
+  *((u32 *) (&actor->f36C)) = new_var | (((u32) ((u8) 0)) << 24);
+  actor->f74 = 0;
```

### output-240-30

Imported score 240. Full unit 13 lines / 265 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-30
@@ -6,3 +6,3 @@
-  scale->x = 0x200;
-  scale->y = 0x200;
-  scale->z = 0x200;
+  int new_var;
+  u8 *new_var2;
+  scale->z = (scale->y = (scale->x = 0x200));
@@ -20 +20 @@
-  Chase_init(((u8 *) actor) + 0x348, 4, -0x60);
+  Chase_init(((u8 *) actor) + (new_var = 0x348), 4, -0x60);
@@ -27 +27,2 @@
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
+  *((u32 *) (&actor->f354.z)) = 16;
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << (*((u32 *) (&actor->f354.z))));
@@ -29,3 +30,3 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
-  type_flags = ((u8 *) ((u32 *) D_80098844)[actor->f02])[0xB] | 0x01000000;
+  new_var2 = (u8 *) ((u32 *) D_80098844)[actor->f02];
+  *((u32 *) (&actor->f368)) = (*((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24));
+  type_flags = new_var2[0xB] | 0x01000000;
```

### output-240-31

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-31
@@ -28 +27,0 @@
-  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
@@ -31,0 +31 @@
+  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-32

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-32
@@ -22,0 +23 @@
+  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -30 +30,0 @@
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-33

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-33
@@ -29 +28,0 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -31,0 +31 @@
+  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-34

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-34
@@ -7,0 +8 @@
+  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
@@ -28 +28,0 @@
-  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-35

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-35
@@ -28 +27,0 @@
-  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
@@ -35,0 +35 @@
+  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-36

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-36
@@ -16,0 +17 @@
+  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -30 +30,0 @@
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-37

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-37
@@ -27 +26,0 @@
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
@@ -39,0 +39 @@
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-38

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-38
@@ -11,0 +12 @@
+  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
@@ -28 +28,0 @@
-  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-39

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-39
@@ -12,0 +13 @@
+  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
@@ -28 +28,0 @@
-  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-40

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-40
@@ -17,0 +18 @@
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
@@ -27 +27,0 @@
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-41

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-41
@@ -24,0 +25 @@
+  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -30 +30,0 @@
-  *((u32 *) (&actor->f36C)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

### output-240-42

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-42
@@ -12,0 +13 @@
+  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
@@ -27 +27,0 @@
-  *((u32 *) (&actor->f354.z)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-43

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-43
@@ -18,0 +19 @@
+  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
@@ -28 +28,0 @@
-  *((u32 *) (&actor->f35C)) = ((u32) 0) | (((u32) 0) << 16);
```

### output-240-44

Imported score 240. Full unit 14 lines / 270 score / 300/300 bytes.

```diff
--- imported-hand-form
+++ output-240-44
@@ -20,0 +21 @@
+  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -29 +29,0 @@
-  *((u32 *) (&actor->f368)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
```

## Plain-form checks on the promoted definitions

Each hunk below applies independently to the committed promotion, including its measurement comments. Each figure is a normal overlay link against the reference.

### P137 · plain form 1

64 lines / 2785 score / 652/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2841 +2841 @@
-    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 64 lines, size 668 to 652 B, u8 to s32: 64 lines, size 668 to 652 B. */
+    u32 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 64 lines, size 668 to 652 B, u8 to s32: 64 lines, size 668 to 652 B. */
```

### P137 · plain form 2

64 lines / 2785 score / 652/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2841 +2841 @@
-    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 64 lines, size 668 to 652 B, u8 to s32: 64 lines, size 668 to 652 B. */
+    s32 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 64 lines, size 668 to 652 B, u8 to s32: 64 lines, size 668 to 652 B. */
```

### P137 · plain form 3

79 lines / 2411 score / 648/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2846 +2846 @@
-        s16 phase = r->fCC; /* The saved phase is a signed halfword before and after allocation. */ /* NEEDED (formlint): s16 to s32: 79 lines, size 668 to 648 B. */
+        s32 phase = r->fCC; /* The saved phase is a signed halfword before and after allocation. */ /* NEEDED (formlint): s16 to s32: 79 lines, size 668 to 648 B. */
```

### P137 · plain form 4

46 lines / 975 score / 668/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2851 +2851 @@
-            s16 height; /* NEEDED (formlint): s16 to s32: 46 lines. */
+            s32 height; /* NEEDED (formlint): s16 to s32: 46 lines. */
```

### P137 · plain form 5

72 lines / 1455 score / 664/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2852 +2852 @@
-            s16 radial; /* NEEDED (formlint): s16 to s32: 72 lines, size 668 to 664 B. */
+            s32 radial; /* NEEDED (formlint): s16 to s32: 72 lines, size 668 to 664 B. */
```

### P137 · plain form 6

57 lines / 348 score / 668/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2853 +2853 @@
-            s16 angle; /* NEEDED (formlint): s16 to s32: 57 lines. */
+            s32 angle; /* NEEDED (formlint): s16 to s32: 57 lines. */
```

### P137 · plain form 7

4 lines / 115 score / 664/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2872 +2872 @@
-            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[1] = ((blue  ) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
```

### P137 · plain form 8

13 lines / 760 score / 664/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2872 +2872 @@
-            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green  ) << 8) | (red & 0xff);
```

### P137 · plain form 9

11 lines / 745 score / 664/668 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2872 +2872 @@
-            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red  );
```

### P138 · plain form 1

85 lines / 3132 score / 748/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2893 +2893 @@
-    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 85 lines, size 764 to 748 B, u8 to s32: 85 lines, size 764 to 748 B. */
+    u32 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 85 lines, size 764 to 748 B, u8 to s32: 85 lines, size 764 to 748 B. */
```

### P138 · plain form 2

85 lines / 3132 score / 748/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2893 +2893 @@
-    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 85 lines, size 764 to 748 B, u8 to s32: 85 lines, size 764 to 748 B. */
+    s32 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 85 lines, size 764 to 748 B, u8 to s32: 85 lines, size 764 to 748 B. */
```

### P138 · plain form 3

45 lines / 533 score / 768/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2899 +2899 @@
-            s16 height; /* NEEDED (formlint): s16 to s32: 45 lines, size 764 to 768 B. */
+            s32 height; /* NEEDED (formlint): s16 to s32: 45 lines, size 764 to 768 B. */
```

### P138 · plain form 4

49 lines / 745 score / 760/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2900 +2900 @@
-            s16 radial; /* NEEDED (formlint): s16 to s32: 49 lines, size 764 to 760 B. */
+            s32 radial; /* NEEDED (formlint): s16 to s32: 49 lines, size 764 to 760 B. */
```

### P138 · plain form 5

34 lines / 565 score / 756/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2901 +2901 @@
-            s16 angle; /* NEEDED (formlint): s16 to s32: 34 lines, size 764 to 756 B. */
+            s32 angle; /* NEEDED (formlint): s16 to s32: 34 lines, size 764 to 756 B. */
```

### P138 · plain form 6

30 lines / 635 score / 760/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2913 +2913 @@
-                s16 phase = (u32)r->fCC - D_8011C138[i].start; /* NEEDED (formlint): s16 to s32: 30 lines, size 764 to 760 B. */
+                s32 phase = (u32)r->fCC - D_8011C138[i].start; /* NEEDED (formlint): s16 to s32: 30 lines, size 764 to 760 B. */
```

### P138 · plain form 7

4 lines / 115 score / 760/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2927 +2927 @@
-            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[1] = ((blue  ) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
```

### P138 · plain form 8

13 lines / 760 score / 760/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2927 +2927 @@
-            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green  ) << 8) | (red & 0xff);
```

### P138 · plain form 9

11 lines / 745 score / 760/764 bytes.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2927 +2927 @@
-            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red  );
```

### P148 · plain form 1

64 lines / 2785 score / 652/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1570 +1570 @@
-    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 64 lines, size 668 to 652 B, u8 to s32: 64 lines, size 668 to 652 B. */
+    u32 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 64 lines, size 668 to 652 B, u8 to s32: 64 lines, size 668 to 652 B. */
```

### P148 · plain form 2

64 lines / 2785 score / 652/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1570 +1570 @@
-    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 64 lines, size 668 to 652 B, u8 to s32: 64 lines, size 668 to 652 B. */
+    s32 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 64 lines, size 668 to 652 B, u8 to s32: 64 lines, size 668 to 652 B. */
```

### P148 · plain form 3

79 lines / 2411 score / 648/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1575 +1575 @@
-        s16 phase = r->fCC; /* The saved phase is a signed halfword before and after allocation. */ /* NEEDED (formlint): s16 to s32: 79 lines, size 668 to 648 B. */
+        s32 phase = r->fCC; /* The saved phase is a signed halfword before and after allocation. */ /* NEEDED (formlint): s16 to s32: 79 lines, size 668 to 648 B. */
```

### P148 · plain form 4

46 lines / 975 score / 668/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1580 +1580 @@
-            s16 height; /* NEEDED (formlint): s16 to s32: 46 lines. */
+            s32 height; /* NEEDED (formlint): s16 to s32: 46 lines. */
```

### P148 · plain form 5

72 lines / 1455 score / 664/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1581 +1581 @@
-            s16 radial; /* NEEDED (formlint): s16 to s32: 72 lines, size 668 to 664 B. */
+            s32 radial; /* NEEDED (formlint): s16 to s32: 72 lines, size 668 to 664 B. */
```

### P148 · plain form 6

57 lines / 348 score / 668/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1582 +1582 @@
-            s16 angle; /* NEEDED (formlint): s16 to s32: 57 lines. */
+            s32 angle; /* NEEDED (formlint): s16 to s32: 57 lines. */
```

### P148 · plain form 7

4 lines / 115 score / 664/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1601 +1601 @@
-            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[1] = ((blue  ) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
```

### P148 · plain form 8

13 lines / 760 score / 664/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1601 +1601 @@
-            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green  ) << 8) | (red & 0xff);
```

### P148 · plain form 9

11 lines / 745 score / 664/668 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1601 +1601 @@
-            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red  );
```

### P149 · plain form 1

85 lines / 3132 score / 748/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1622 +1622 @@
-    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 85 lines, size 764 to 748 B, u8 to s32: 85 lines, size 764 to 748 B. */
+    u32 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 85 lines, size 764 to 748 B, u8 to s32: 85 lines, size 764 to 748 B. */
```

### P149 · plain form 2

85 lines / 3132 score / 748/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1622 +1622 @@
-    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 85 lines, size 764 to 748 B, u8 to s32: 85 lines, size 764 to 748 B. */
+    s32 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 85 lines, size 764 to 748 B, u8 to s32: 85 lines, size 764 to 748 B. */
```

### P149 · plain form 3

45 lines / 533 score / 768/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1628 +1628 @@
-            s16 height; /* NEEDED (formlint): s16 to s32: 45 lines, size 764 to 768 B. */
+            s32 height; /* NEEDED (formlint): s16 to s32: 45 lines, size 764 to 768 B. */
```

### P149 · plain form 4

49 lines / 745 score / 760/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1629 +1629 @@
-            s16 radial; /* NEEDED (formlint): s16 to s32: 49 lines, size 764 to 760 B. */
+            s32 radial; /* NEEDED (formlint): s16 to s32: 49 lines, size 764 to 760 B. */
```

### P149 · plain form 5

34 lines / 565 score / 756/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1630 +1630 @@
-            s16 angle; /* NEEDED (formlint): s16 to s32: 34 lines, size 764 to 756 B. */
+            s32 angle; /* NEEDED (formlint): s16 to s32: 34 lines, size 764 to 756 B. */
```

### P149 · plain form 6

30 lines / 635 score / 760/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1642 +1642 @@
-                s16 phase = (u32)r->fCC - D_801180A4[i].start; /* NEEDED (formlint): s16 to s32: 30 lines, size 764 to 760 B. */
+                s32 phase = (u32)r->fCC - D_801180A4[i].start; /* NEEDED (formlint): s16 to s32: 30 lines, size 764 to 760 B. */
```

### P149 · plain form 7

4 lines / 115 score / 760/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1656 +1656 @@
-            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[1] = ((blue  ) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
```

### P149 · plain form 8

13 lines / 760 score / 760/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1656 +1656 @@
-            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green  ) << 8) | (red & 0xff);
```

### P149 · plain form 9

11 lines / 745 score / 760/764 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1656 +1656 @@
-            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red  );
```

### P150 · plain form 1

7 lines / 185 score / 420/424 bytes.

```diff
--- src/ovl/st19/proximity_actor_shots.c
+++ src/ovl/st19/proximity_actor_shots.c
@@ -1952 +1952 @@
-    s32 diff;
+    s32 diff; __typeof__(rec->f4C) _fl6;
@@ -1987,2 +1987,2 @@
-    if (route->f1A > route->f1C) {
-        rec->f44 = rec->f44 - rec->f4C;
+    _fl6 = rec->f4C; if (route->f1A > route->f1C) {
+        rec->f44 = rec->f44 - _fl6;
@@ -1990 +1990 @@
-        rec->f44 = rec->f44 + rec->f4C;
+        rec->f44 = rec->f44 + _fl6;
```

### P174 · plain form 1

7 lines / 185 score / 420/424 bytes.

```diff
--- src/ovl/st1b/route_actor.c
+++ src/ovl/st1b/route_actor.c
@@ -330 +330 @@
-    s32 diff;
+    s32 diff; __typeof__(rec->f4C) _fl6;
@@ -365,2 +365,2 @@
-    if (route->f1A > route->f1C) {
-        rec->f44 = rec->f44 - rec->f4C;
+    _fl6 = rec->f4C; if (route->f1A > route->f1C) {
+        rec->f44 = rec->f44 - _fl6;
@@ -368 +368 @@
-        rec->f44 = rec->f44 + rec->f4C;
+        rec->f44 = rec->f44 + _fl6;
```

### P178 · plain form 1

49 lines / 3205 score / 912/968 bytes.

```diff
--- src/ovl/st1d/patrol_actors.c
+++ src/ovl/st1d/patrol_actors.c
@@ -858 +858 @@
-    s16 i; /* s16: an s32 counter makes the loops 56 B smaller (formlint); asm: `sll v0,s1,16; sra s0,v0,16` narrows the counter (s1/s0) that an addiu steps */
+    s32 i; /* s16: an s32 counter makes the loops 56 B smaller (formlint); asm: `sll v0,s1,16; sra s0,v0,16` narrows the counter (s1/s0) that an addiu steps */
```
### Route turn heading domain

The st19 sanitizer fixture covers every pair of 12-bit headings and 15 target offsets from each signed halfword. Point-event and contact doubles change fields before their next reads. It checks the record and call log for every case, alongside the registered full-RAM fixture.

```diff
--- src/pc/functest/st19_Stg_route_turn_advance.c
+++ src/pc/functest/st19_Stg_route_turn_advance.c
@@ -50,0 +51 @@
+static int contact_changes;
@@ -85,0 +87,4 @@
+        if (contact_changes) {
+            wr16(ps1ram + REC + 0x44, 0x7fff);
+            wr16(ps1ram + REC + 0x4c, 17);
+        }
@@ -87,0 +93 @@
+        if (contact_changes) ps1ram[REC + 0xec] ^= 255;
@@ -146,0 +153,4 @@
+            if (contact_changes) {
+                wr16(r + 0x44, 32767);
+                wr16(r + 0x4c, 17);
+            }
@@ -168,0 +179 @@
+    if (contact_changes) r[0xec] ^= 255;
@@ -207 +218 @@
-    for (c = 0; c < 700; c++) {
+    for (c = 0; c < 700 + 65536 * 15 + 4096 * 4096; c++) {
@@ -251,0 +263,11 @@
+        contact_changes = c >= 700;
+        if (c >= 700 + 65536 * 15) {
+            int pair = c - 700 - 65536 * 15;
+            f56 = pair / 4096;
+            tgt = pair % 4096;
+        } else if (c >= 700) {
+            static const int offsets[] = {0, 1, -1, 19, -19, 20, -20, 21, -21,
+                                          2047, -2047, 2048, -2048, 2049, -2049};
+            f56 = (c - 700) % 65536 - 32768;
+            tgt = f56 + offsets[(c - 700) / 65536];
+        }
@@ -263 +285 @@
-        memcpy(exp, ps1ram, PS1_RAM_SIZE);
+        memcpy(exp + REC, ps1ram + REC, 0x100);
@@ -266,2 +288,2 @@
-        for (f = 1; f <= NFLAW; f++) {
-            memcpy(alt, ps1ram, PS1_RAM_SIZE);
+        for (f = 1; c < 700 && f <= NFLAW; f++) {
+            memcpy(alt + REC, ps1ram + REC, 0x100);
@@ -278,2 +300,2 @@
-        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
-        memcpy(ps1ram, saved, PS1_RAM_SIZE);
+        FT_CHECK(memcmp(ps1ram + REC, exp + REC, 0x100) == 0);
+        memcpy(ps1ram + REC, saved + REC, 0x100);
```

## Additional hand trials

## P122 · Stg_watch_update

Source `src/ovl/st14/stage_objects.c`.

### P122-signed-cell-distances

Keep the signed projected cell differences as native integers and convert at their unsigned extent comparisons, targeting the extra early width load.

82 lines / 3090 score / 1216/1216 bytes. Private single-function link 82 lines / 3090 score / 1216/1216 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -134,4 +134,4 @@
-                u32 dx = (D_800B51C4[0] >> 9) - PS1_P(StgWatch, entry_addr)->x;
-                u32 dz = (D_800B51C8[0] >> 9) - PS1_P(StgWatch, entry_addr)->z;
-
-                if (dx < PS1_P(StgWatch, entry_addr)->w && dz < PS1_P(StgWatch, entry_addr)->h) {
+                s32 dx = (D_800B51C4[0] >> 9) - PS1_P(StgWatch, entry_addr)->x;
+                s32 dz = (D_800B51C8[0] >> 9) - PS1_P(StgWatch, entry_addr)->z;
+
+                if ((u32)dx < PS1_P(StgWatch, entry_addr)->w && (u32)dz < PS1_P(StgWatch, entry_addr)->h) {
```

### P122-sample-both-coordinates

Read both player coordinates before the entry corner and extents, matching the original load group before the horizontal branch.

87 lines / 3215 score / 1216/1216 bytes. Private single-function link 87 lines / 3215 score / 1216/1216 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -134,2 +134,4 @@
-                u32 dx = (D_800B51C4[0] >> 9) - PS1_P(StgWatch, entry_addr)->x;
-                u32 dz = (D_800B51C8[0] >> 9) - PS1_P(StgWatch, entry_addr)->z;
+                s32 x = D_800B51C4[0];
+                s32 z = D_800B51C8[0];
+                u32 dx = (x >> 9) - PS1_P(StgWatch, entry_addr)->x;
+                u32 dz = (z >> 9) - PS1_P(StgWatch, entry_addr)->z;
```

### P122-watch-index-from-origin

Derive the tagged console entry address from the original stored address and a typed row index. The source preserves its KSEG alias across callbacks.

86 lines / 3470 score / 1216/1216 bytes. Private single-function link 86 lines / 3470 score / 1216/1216 bytes.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -128 +128,3 @@
-    u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
+    u32 first_entry = watch_fields[0];
+    u32 index = 0;
+    u32 entry_addr = first_entry; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
@@ -227 +229,2 @@
-            entry_addr += 0xC;
+            index++;
+            entry_addr = first_entry + index * sizeof(StgWatch);
```

## P156 · St1a_actor_init_with_owner

Source `src/ovl/st1a/actor_chaser.c`.

### P156-phase-member

Form the phase-member address after the initializer changes the record, and use that address for the read and write.

1 lines / 5 score / 76/76 bytes. Private single-function link 1 lines / 5 score / 76/76 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2406 +2406,2 @@
-    StgRec *rec = (StgRec *)record;
+    StgRec *rec = record;
+    u8 *phase;
@@ -2409 +2410,2 @@
-    rec->f08++;
+    phase = &rec->f08;
+    *phase = *phase + 1;
```

### P156-phase-in-handler-argument

Finish the phase transition during evaluation of the record argument. The helper has returned and the increment precedes dispatch.

1 lines / 5 score / 76/76 bytes. Private single-function link 1 lines / 5 score / 76/76 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2409,2 +2409 @@
-    rec->f08++;
-    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
+    MainGate_step_kind_13_scene_indexed_mode((rec->f08++, rec), owner);
```

### P156-read-as-dispatch-argument

Take the read from the incoming dispatch argument and use the retained record only for the store.

1 lines / 5 score / 76/76 bytes. Private single-function link 1 lines / 5 score / 76/76 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2407,0 +2408 @@
+    u8 phase;
@@ -2409 +2410,2 @@
-    rec->f08++;
+    phase = ((StgRec *)record)->f08;
+    rec->f08 = phase + 1;
```

## P157 · Stg_draw_radial_bands

Source `src/ovl/st1a/foe_combat.c`.

### P157-work-tail

Use the caller’s existing work-tail layout for both the live slot table and the two ages. Reload the table and age after their respective helper calls.

108 lines / 4775 score / 632/680 bytes. Private single-function link 108 lines / 4775 score / 632/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2182,0 +2183 @@
+    StgFoeInit *work = (StgFoeInit *)((u8 *)record + STG_OFF(StgRec, f440));
@@ -2194 +2195 @@
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2197 +2198 @@
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2204 +2205 @@
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            position.x = *PS1_P(u16, work->f60 + slot * 0x10C + 0x14) + offset;
@@ -2206,2 +2207,2 @@
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
+            position.z = *PS1_P(u16, work->f60 + slot * 0x10C + 0x18) + offset;
+            position.y = *PS1_P(u16, work->f60 + slot * 0x10C + 0x16) + height;
```

### P157-work-tail-byte

Keep the first age comparison signed and explicitly convert the byte reloaded after allocation. The listing uses a signed load before and an unsigned load plus sign extension after the call.

108 lines / 4775 score / 632/680 bytes. Private single-function link 108 lines / 4775 score / 632/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2182,0 +2183 @@
+    StgFoeInit *work = (StgFoeInit *)((u8 *)record + STG_OFF(StgRec, f440));
@@ -2194 +2195 @@
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2197 +2198 @@
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = (s8)*PS1_P(u8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2204 +2205 @@
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            position.x = *PS1_P(u16, work->f60 + slot * 0x10C + 0x14) + offset;
@@ -2206,2 +2207,2 @@
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
+            position.z = *PS1_P(u16, work->f60 + slot * 0x10C + 0x18) + offset;
+            position.y = *PS1_P(u16, work->f60 + slot * 0x10C + 0x16) + height;
```

### P157-work-tail-channels

Keep the three primitive colour channels explicit across both trig calls. The listing assigns each ramp endpoint to three saved registers.

103 lines / 3878 score / 676/680 bytes. Private single-function link 103 lines / 3878 score / 676/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2182,0 +2183 @@
+    StgFoeInit *work = (StgFoeInit *)((u8 *)record + STG_OFF(StgRec, f440));
@@ -2191 +2192 @@
-    u32 shade;
+    u32 red, green, blue;
@@ -2194 +2195 @@
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2197 +2198 @@
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2202 +2203,5 @@
-            shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
+            if ((s16)delta < 16) {
+                red = green = blue = ((s16)delta + 1) * 8;
+            } else {
+                red = green = blue = 128;
+            }
@@ -2204 +2209 @@
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            position.x = *PS1_P(u16, work->f60 + slot * 0x10C + 0x14) + offset;
@@ -2206,3 +2211,3 @@
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
-            packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
+            position.z = *PS1_P(u16, work->f60 + slot * 0x10C + 0x18) + offset;
+            position.y = *PS1_P(u16, work->f60 + slot * 0x10C + 0x16) + height;
+            packet[1] = 0x2E000000u | ((blue & 255) << 16) | ((green & 255) << 8) | (red & 255);
```

## P167 · Stg_watch_update

Source `src/ovl/st1a/quad_actors_shutters.c`.

### P167-signed-cell-distances

Keep the signed projected cell differences as native integers and convert at their unsigned extent comparisons, targeting the extra early width load.

105 lines / 3746 score / 1216/1216 bytes. Private single-function link 105 lines / 3746 score / 1216/1216 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/quad_actors_shutters.c
+++ src/ovl/st1a/quad_actors_shutters.c
@@ -103,4 +103,4 @@
-                u32 dx = (D_800B51C4[0] >> 9) - ent->x;
-                u32 dz = (D_800B51C8[0] >> 9) - ent->z;
-
-                if (dx < ent->w && dz < ent->h) {
+                s32 dx = (D_800B51C4[0] >> 9) - ent->x;
+                s32 dz = (D_800B51C8[0] >> 9) - ent->z;
+
+                if ((u32)dx < ent->w && (u32)dz < ent->h) {
```

### P167-sample-both-coordinates

Read both player coordinates before the entry corner and extents, matching the original load group before the horizontal branch.

109 lines / 4006 score / 1216/1216 bytes. Private single-function link 109 lines / 4006 score / 1216/1216 bytes.

```diff
--- src/ovl/st1a/quad_actors_shutters.c
+++ src/ovl/st1a/quad_actors_shutters.c
@@ -103,2 +103,4 @@
-                u32 dx = (D_800B51C4[0] >> 9) - ent->x;
-                u32 dz = (D_800B51C8[0] >> 9) - ent->z;
+                s32 x = D_800B51C4[0];
+                s32 z = D_800B51C8[0];
+                u32 dx = (x >> 9) - ent->x;
+                u32 dz = (z >> 9) - ent->z;
```

### P167-watch-index-from-origin

Derive the tagged console entry address from the original stored address and a typed row index. The source preserves its KSEG alias across callbacks.

135 lines / 4620 score / 1228/1216 bytes. Private single-function link 135 lines / 4620 score / 1228/1216 bytes.

```diff
--- src/ovl/st1a/quad_actors_shutters.c
+++ src/ovl/st1a/quad_actors_shutters.c
@@ -96 +96,3 @@
-    u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
+    u32 first_entry = watch_fields[0];
+    u32 index = 0;
+    u32 entry_addr = first_entry; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
@@ -196 +198,2 @@
-            entry_addr += 0xC;
+            index++;
+            entry_addr = first_entry + index * sizeof(StgWatch);
```

## P173 · Stg_player_in_box

Source `src/ovl/st1a/terminal_messages.c`.

### P173-axis-helper

Inline the shared axis test with explicit input cell and rectangle fields. Its result goes directly to the outer horizontal branch or the vertical return.

17 lines / 405 score / 104/104 bytes. Private single-function link 17 lines / 405 score / 104/104 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -275,0 +276,4 @@
+static inline s32 St1a_cell_within_span(s32 cell, u8 origin, u8 extent) {
+    return (u16)(cell - (s8)origin) < extent;
+}
+
@@ -277,3 +281,2 @@
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
-    }
+    if (St1a_cell_within_span(D_800B51C4[0] >> 9, rect->b[0], rect->b[2]))
+        return St1a_cell_within_span(D_800B51C8[0] >> 9, rect->b[1], rect->b[3]);
```

### P173-axis-sample-helper

Pass the player’s declared coordinate into the shared axis calculation and reduce to a signed cell there.

17 lines / 405 score / 104/104 bytes. Private single-function link 17 lines / 405 score / 104/104 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -275,0 +276,5 @@
+static inline s32 St1a_cell_within_span(s16 position, u8 origin, u8 extent) {
+    s32 cell = position >> 9;
+    return (u16)(cell - (s8)origin) < extent;
+}
+
@@ -277,3 +282,2 @@
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
-    }
+    if (St1a_cell_within_span(D_800B51C4[0], rect->b[0], rect->b[2]))
+        return St1a_cell_within_span(D_800B51C8[0], rect->b[1], rect->b[3]);
```

### P173-axis-origin-first

Expose the rectangle origin first and the signed player sample second at the inline call. The two loads and their extensions have independent lifetimes.

17 lines / 405 score / 104/104 bytes. Private single-function link 17 lines / 405 score / 104/104 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -275,0 +276,5 @@
+static inline s32 St1a_cell_within_span(u8 origin, s16 position, u8 extent) {
+    s32 cell = position >> 9;
+    return (u16)(cell - (s8)origin) < extent;
+}
+
@@ -277,3 +282,2 @@
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
-    }
+    if (St1a_cell_within_span(rect->b[0], D_800B51C4[0], rect->b[2]))
+        return St1a_cell_within_span(rect->b[1], D_800B51C8[0], rect->b[3]);
```

## P177 · St1d_step_burst_then_fade

Source `src/ovl/st1d/stage_entry_and_path_actor.c`.

### P177-joint-origin-last

Form the shared dynamic joint displacement first and add the owned point-array offset last, to allow each load to carry its field displacement.

38 lines / 510 score / 508/520 bytes. Private single-function link 30 lines / 470 score / 508/520 bytes.

Original full-unit source: `3d38276ce9` (the P175 header comment records the current refusal).

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1391 +1391 @@
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
+                    point = PS1_P(SVECTOR, PS1_A(rec) + (u32)point_index * sizeof(SVECTOR) + STG_OFF(StgRec, f180)); /* PS1-layout: point_index is a full unsigned byte (lbu). */
```

### P177-separate-row-index

Address the selector through its nonnegative unsigned index and the position through the signed array subscript. The original computes two ten-byte displacements.

48 lines / 675 score / 512/520 bytes. Private single-function link 40 lines / 635 score / 512/520 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

Original full-unit source: `3d38276ce9` (the P175 header comment records the current refusal).

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1373 +1373 @@
-    u32 row_index;
+    s32 row_index;
@@ -1383 +1383 @@
-                point_index = D_80114B50[row_index].idx;
+                point_index = D_80114B50[(u32)row_index].idx;
```

### P177-position-snapshot

Snapshot the two complete unaligned position words in the row’s declared StgPos type before the store.

70 lines / 1589 score / 544/520 bytes. Private single-function link 61 lines / 1544 score / 544/520 bytes.

Original full-unit source: `3d38276ce9` (the P175 header comment records the current refusal).

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1384 +1384,4 @@
-                sub->f38 = D_80114B50[row_index].pos;
+                {
+                    StgPos position = D_80114B50[row_index].pos;
+                    sub->f38 = position;
+                }
```

### P177-selector-byte-address

Read the byte index from its named column in translated address space while retaining the typed aggregate position copy and joint member displacement.

48 lines / 584 score / 508/520 bytes. Private single-function link 40 lines / 544 score / 508/520 bytes.

Original full-unit source: `3d38276ce9` (the P175 header comment records the current refusal).

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1383 +1383 @@
-                point_index = D_80114B50[row_index].idx;
+                point_index = *PS1_P(u8, PS1_A(&D_80114B50[0].idx) + row_index * sizeof(St1dFxRow));
@@ -1391 +1391 @@
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
+                    point = PS1_P(SVECTOR, PS1_A(rec) + (u32)point_index * sizeof(SVECTOR) + STG_OFF(StgRec, f180)); /* PS1-layout: point_index is a full unsigned byte (lbu). */
```

### P177-offset-row-copy

Keep the selector in the typed row and address the unaligned position as a complete object from the first row’s position column.

38 lines / 510 score / 508/520 bytes. Private single-function link 30 lines / 470 score / 508/520 bytes.

Original full-unit source: `3d38276ce9` (the P175 header comment records the current refusal).

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1384 +1384 @@
-                sub->f38 = D_80114B50[row_index].pos;
+                sub->f38 = *PS1_P(StgPos, PS1_A(&D_80114B50[0].pos) + row_index * sizeof(St1dFxRow));
@@ -1391 +1391 @@
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
+                    point = PS1_P(SVECTOR, PS1_A(rec) + (u32)point_index * sizeof(SVECTOR) + STG_OFF(StgRec, f180)); /* PS1-layout: point_index is a full unsigned byte (lbu). */
```

### P177-header-and-position

Give the header lookup its own selector and retain the existing masked index for the position path. Both are taken before the allocator may change the record.

38 lines / 510 score / 508/520 bytes. Private single-function link 30 lines / 470 score / 508/520 bytes.

Original full-unit source: `3d38276ce9` (the P175 header comment records the current refusal).

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1383 +1383 @@
-                point_index = D_80114B50[row_index].idx;
+                point_index = D_80114B50[sub->f52 & 7].idx;
@@ -1391 +1391 @@
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
+                    point = PS1_P(SVECTOR, PS1_A(rec) + (u32)point_index * sizeof(SVECTOR) + STG_OFF(StgRec, f180)); /* PS1-layout: point_index is a full unsigned byte (lbu). */
```

### P177-row-end-to-position

Read the position as the final eight bytes of a ten-byte row. The final row ends at the array’s legal one-past address. This is a layout experiment only.

38 lines / 510 score / 508/520 bytes. Private single-function link 30 lines / 470 score / 508/520 bytes.

Original full-unit source: `3d38276ce9` (the P175 header comment records the current refusal).

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1384 +1384 @@
-                sub->f38 = D_80114B50[row_index].pos;
+                sub->f38 = *(const StgPos *)((const u8 *)(D_80114B50 + (row_index + 1)) - sizeof(StgPos));
@@ -1391 +1391 @@
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
+                    point = PS1_P(SVECTOR, PS1_A(rec) + (u32)point_index * sizeof(SVECTOR) + STG_OFF(StgRec, f180)); /* PS1-layout: point_index is a full unsigned byte (lbu). */
```

## P180 · St1d_step_countdown_point_fx

Source `src/ovl/st1d/gunner_and_patrol.c`.

### P180-point-work-tail

Give the offset vector, selector and signed countdown one owned work-record view rooted at +0x308. Reload the countdown through that view after the allocator.

30 lines / 2030 score / 300/340 bytes. Private single-function link 30 lines / 2030 score / 300/340 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -595,0 +596,9 @@
+typedef struct {
+    u8 pad00[0x38];
+    StgPos offset;
+    u8 pad40[0x6];
+    u8 selector;
+    u8 pad47;
+    s8 countdown;
+} St1dPointWork;
+
@@ -597 +606 @@
-    u8 *record_bytes = (u8 *)rec;
+    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + STG_OFF(StgRec, f308));
@@ -602 +611 @@
-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
+    if (work->countdown == 0) {
@@ -604,2 +613,2 @@
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &D_80114D70[record_bytes[0x34E] /* PS1-layout */ & 7];
+    } else if ((work->countdown & 3) == 0) {
+        entry = &D_80114D70[work->selector /* PS1-layout */ & 7];
@@ -607 +616 @@
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+        work->offset = entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
@@ -613 +622 @@
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector /* PS1-layout */ & 3; /* PS1-layout */
@@ -615,6 +624,6 @@
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + (u16)work->offset.z; /* PS1-layout */
+        }
+    }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
```

### P180-nonzero-work-first

Place the zero-count transition after the spawn path, retaining the shared post-allocation countdown. The listing branches forward for the zero-count case.

24 lines / 1515 score / 300/340 bytes. Private single-function link 24 lines / 1515 score / 300/340 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -595,0 +596,9 @@
+typedef struct {
+    u8 pad00[0x38];
+    StgPos offset;
+    u8 pad40[0x6];
+    u8 selector;
+    u8 pad47;
+    s8 countdown;
+} St1dPointWork;
+
@@ -597 +606 @@
-    u8 *record_bytes = (u8 *)rec;
+    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + STG_OFF(StgRec, f308));
@@ -602,4 +611,3 @@
-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &D_80114D70[record_bytes[0x34E] /* PS1-layout */ & 7];
+    if (work->countdown != 0) {
+        if ((work->countdown & 3) == 0) {
+        entry = &D_80114D70[work->selector /* PS1-layout */ & 7];
@@ -607 +615 @@
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+        work->offset = entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
@@ -613 +621 @@
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector /* PS1-layout */ & 3; /* PS1-layout */
@@ -615,6 +623,9 @@
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + (u16)work->offset.z; /* PS1-layout */
+        }
+        }
+    } else {
+        rec->f08 = 2;
+    }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
```

### P180-selected-table-fields

Index the two table fields directly from the masked selector, allowing the linker’s column displacements to reach each load.

15 lines / 385 score / 328/340 bytes. Private single-function link 12 lines / 370 score / 328/340 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -595,0 +596,9 @@
+typedef struct {
+    u8 pad00[0x38];
+    StgPos offset;
+    u8 pad40[0x6];
+    u8 selector;
+    u8 pad47;
+    s8 countdown;
+} St1dPointWork;
+
@@ -597,2 +606,2 @@
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + STG_OFF(StgRec, f308));
+    s32 selected;
@@ -602,6 +611,5 @@
-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &D_80114D70[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+        if ((work->countdown & 3) == 0) {
+        selected = work->selector & 7;
+        slot = D_80114D70[selected].idx;
+        work->offset = D_80114D70[selected].pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
@@ -613 +621 @@
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector /* PS1-layout */ & 3; /* PS1-layout */
@@ -615,6 +623,9 @@
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + (u16)work->offset.z; /* PS1-layout */
+        }
+        }
+    } else {
+        rec->f08 = 2;
+    }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
```

### P180-position-column-address

Use the address of the first owned position field with the complete table stride, independently of the byte lookup in the header column.

15 lines / 385 score / 328/340 bytes. Private single-function link 12 lines / 370 score / 328/340 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -595,0 +596,9 @@
+typedef struct {
+    u8 pad00[0x38];
+    StgPos offset;
+    u8 pad40[0x6];
+    u8 selector;
+    u8 pad47;
+    s8 countdown;
+} St1dPointWork;
+
@@ -597,2 +606,2 @@
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + STG_OFF(StgRec, f308));
+    s32 selected;
@@ -602,6 +611,5 @@
-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &D_80114D70[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+        if ((work->countdown & 3) == 0) {
+        selected = work->selector & 7;
+        slot = D_80114D70[selected].idx;
+        work->offset = *PS1_P(StgPos, PS1_A(&D_80114D70[0].pos) + (u32)selected * sizeof(StgOfsEnt)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
@@ -613 +621 @@
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector /* PS1-layout */ & 3; /* PS1-layout */
@@ -615,6 +623,9 @@
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + (u16)work->offset.z; /* PS1-layout */
+        }
+        }
+    } else {
+        rec->f08 = 2;
+    }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
```

### P180-header-column-address

Retain a typed row position and address the selector as the header column of the eight-row table.

25 lines / 459 score / 328/340 bytes. Private single-function link 22 lines / 444 score / 328/340 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -595,0 +596,9 @@
+typedef struct {
+    u8 pad00[0x38];
+    StgPos offset;
+    u8 pad40[0x6];
+    u8 selector;
+    u8 pad47;
+    s8 countdown;
+} St1dPointWork;
+
@@ -597,2 +606,2 @@
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + STG_OFF(StgRec, f308));
+    s32 selected;
@@ -602,6 +611,5 @@
-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &D_80114D70[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+        if ((work->countdown & 3) == 0) {
+        selected = work->selector & 7;
+        slot = *PS1_P(u8, PS1_A(&D_80114D70[0].idx) + (u32)selected * sizeof(StgOfsEnt));
+        work->offset = D_80114D70[selected].pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
@@ -613 +621 @@
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector /* PS1-layout */ & 3; /* PS1-layout */
@@ -615,6 +623,9 @@
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + (u16)work->offset.z; /* PS1-layout */
+        }
+        }
+    } else {
+        rec->f08 = 2;
+    }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
```

### P180-row-copy-helper

Copy the owned eight-byte position with its alignment and padding while keeping the header read separate.

15 lines / 385 score / 328/340 bytes. Private single-function link 12 lines / 370 score / 328/340 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -595,0 +596,9 @@
+typedef struct {
+    u8 pad00[0x38];
+    StgPos offset;
+    u8 pad40[0x6];
+    u8 selector;
+    u8 pad47;
+    s8 countdown;
+} St1dPointWork;
+
@@ -597,2 +606,2 @@
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + STG_OFF(StgRec, f308));
+    s32 selected;
@@ -602,6 +611,5 @@
-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &D_80114D70[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+        if ((work->countdown & 3) == 0) {
+        selected = work->selector & 7;
+        slot = D_80114D70[selected].idx;
+        memcpy(&work->offset, &D_80114D70[selected].pos, sizeof(work->offset)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
@@ -613 +621 @@
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector /* PS1-layout */ & 3; /* PS1-layout */
@@ -615,6 +623,9 @@
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + (u16)work->offset.z; /* PS1-layout */
+        }
+        }
+    } else {
+        rec->f08 = 2;
+    }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
```

### P180-signed-byte-position

Interpret the position subscript as the signed low byte used by the countdown record while the header retains the native masked index. The eight legal input rows give both the same value.

14 lines / 95 score / 340/340 bytes. Private single-function link 8 lines / 65 score / 340/340 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -595,0 +596,9 @@
+typedef struct {
+    u8 pad00[0x38];
+    StgPos offset;
+    u8 pad40[0x6];
+    u8 selector;
+    u8 pad47;
+    s8 countdown;
+} St1dPointWork;
+
@@ -597,2 +606,2 @@
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + STG_OFF(StgRec, f308));
+    s32 selected;
@@ -602,6 +611,5 @@
-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &D_80114D70[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+        if ((work->countdown & 3) == 0) {
+        selected = work->selector & 7;
+        slot = D_80114D70[selected].idx;
+        work->offset = D_80114D70[(s8)selected].pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
@@ -613 +621 @@
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector /* PS1-layout */ & 3; /* PS1-layout */
@@ -615,6 +623,9 @@
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + (u16)work->offset.z; /* PS1-layout */
+        }
+        }
+    } else {
+        rec->f08 = 2;
+    }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
```

### P180-offset-in-halfwords

Compute the header address in units of a table row and the packed position address in units of its five halfwords. The position is halfword-aligned.

15 lines / 385 score / 328/340 bytes. Private single-function link 12 lines / 370 score / 328/340 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -595,0 +596,9 @@
+typedef struct {
+    u8 pad00[0x38];
+    StgPos offset;
+    u8 pad40[0x6];
+    u8 selector;
+    u8 pad47;
+    s8 countdown;
+} St1dPointWork;
+
@@ -597,2 +606,2 @@
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + STG_OFF(StgRec, f308));
+    s32 selected;
@@ -602,6 +611,5 @@
-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &D_80114D70[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+        if ((work->countdown & 3) == 0) {
+        selected = work->selector & 7;
+        slot = D_80114D70[selected].idx;
+        work->offset = *PS1_P(StgPos, PS1_A(&D_80114D70[0].pos) + (selected * (s32)(sizeof(StgOfsEnt) / sizeof(s16))) * (s32)sizeof(s16)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
@@ -613 +621 @@
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector /* PS1-layout */ & 3; /* PS1-layout */
@@ -615,6 +623,9 @@
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + (u16)work->offset.z; /* PS1-layout */
+        }
+        }
+    } else {
+        rec->f08 = 2;
+    }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
```

### P180-read-selector-at-position

Resample the selector for the position after reading the header. The two reads have no intervening store or call.

15 lines / 385 score / 328/340 bytes. Private single-function link 12 lines / 370 score / 328/340 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -595,0 +596,9 @@
+typedef struct {
+    u8 pad00[0x38];
+    StgPos offset;
+    u8 pad40[0x6];
+    u8 selector;
+    u8 pad47;
+    s8 countdown;
+} St1dPointWork;
+
@@ -597,2 +606,2 @@
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + STG_OFF(StgRec, f308));
+    s32 selected;
@@ -602,6 +611,5 @@
-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &D_80114D70[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+        if ((work->countdown & 3) == 0) {
+        selected = work->selector & 7;
+        slot = D_80114D70[selected].idx;
+        work->offset = D_80114D70[work->selector & 7].pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
@@ -613 +621 @@
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector /* PS1-layout */ & 3; /* PS1-layout */
@@ -615,6 +623,9 @@
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + (u16)work->offset.z; /* PS1-layout */
+        }
+        }
+    } else {
+        rec->f08 = 2;
+    }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
```

### P180-position-through-row-end

Locate the position at the last eight bytes of the selected row using the legal following-row address, including the one-past end of the table.

15 lines / 385 score / 328/340 bytes. Private single-function link 12 lines / 370 score / 328/340 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -595,0 +596,9 @@
+typedef struct {
+    u8 pad00[0x38];
+    StgPos offset;
+    u8 pad40[0x6];
+    u8 selector;
+    u8 pad47;
+    s8 countdown;
+} St1dPointWork;
+
@@ -597,2 +606,2 @@
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + STG_OFF(StgRec, f308));
+    s32 selected;
@@ -602,6 +611,5 @@
-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &D_80114D70[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+        if ((work->countdown & 3) == 0) {
+        selected = work->selector & 7;
+        slot = D_80114D70[selected].idx;
+        work->offset = *(const StgPos *)((const u8 *)&D_80114D70[selected + 1] - sizeof(StgPos)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
@@ -613 +621 @@
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector /* PS1-layout */ & 3; /* PS1-layout */
@@ -615,6 +623,9 @@
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + (u16)work->offset.z; /* PS1-layout */
+        }
+        }
+    } else {
+        rec->f08 = 2;
+    }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
```

## P181 · Stg_init_object_with_children

Source `src/ovl/st1d/gunner_and_patrol.c`.

### P181-array-object-bytes

Index the object representation of the complete owned point array. Add the one-point header displacement after the variable stride.

2 lines / 15 score / 404/404 bytes. Private single-function link 1 lines / 10 score / 404/404 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1386,2 +1386 @@
-            memcpy(&child->pos, (const u8 *)parent + ((u32)(s32)child_index << 3) +
-                   STG_OFF(StgRec, f180[1]), sizeof(child->pos)); /* PS1-layout */
+            memcpy(&child->pos, (const u8 *)&parent->f180 + (u32)child_index * sizeof(parent->f180[0]) + sizeof(parent->f180[0]), sizeof(child->pos)); /* PS1-layout */
```

### P181-point-after-index

Select the indexed point before advancing to the following element. Both selected points are in the declared array.

2 lines / 15 score / 404/404 bytes. Private single-function link 1 lines / 10 score / 404/404 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1386,2 +1386 @@
-            memcpy(&child->pos, (const u8 *)parent + ((u32)(s32)child_index << 3) +
-                   STG_OFF(StgRec, f180[1]), sizeof(child->pos)); /* PS1-layout */
+            memcpy(&child->pos, &parent->f180[child_index] + 1, sizeof(child->pos)); /* PS1-layout */
```

### P181-offset-local

Hold the displacement from the owned array in bytes, including the one-element skip.

7 lines / 135 score / 408/404 bytes. Private single-function link 6 lines / 130 score / 408/404 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1386,2 +1386,4 @@
-            memcpy(&child->pos, (const u8 *)parent + ((u32)(s32)child_index << 3) +
-                   STG_OFF(StgRec, f180[1]), sizeof(child->pos)); /* PS1-layout */
+            {
+                u32 point_offset = ((u32)child_index + 1) * sizeof(parent->f180[0]);
+            memcpy(&child->pos, (const u8 *)&parent->f180 + point_offset, sizeof(child->pos));
+            }
```

### P181-copy-selected-point

Name the selected element before the whole-object copy so the compiler can allocate its address separately.

6 lines / 125 score / 408/404 bytes. Private single-function link 5 lines / 120 score / 408/404 bytes.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1386,2 +1386,4 @@
-            memcpy(&child->pos, (const u8 *)parent + ((u32)(s32)child_index << 3) +
-                   STG_OFF(StgRec, f180[1]), sizeof(child->pos)); /* PS1-layout */
+            {
+                const SVECTOR *selected_point = parent->f180 + (child_index + 1);
+            memcpy(&child->pos, selected_point, sizeof(child->pos));
+            }
```

## P183 · Stg_watch_update

Source `src/ovl/st1d/key_door.c`.

### P183-signed-cell-distances

Keep the signed projected cell differences as native integers and convert at their unsigned extent comparisons, targeting the extra early width load.

105 lines / 3746 score / 1216/1216 bytes. Private single-function link 105 lines / 3746 score / 1216/1216 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -94,4 +94,4 @@
-                u32 dx = (D_800B51C4[0] >> 9) - ent->x;
-                u32 dz = (D_800B51C8[0] >> 9) - ent->z;
-
-                if (dx < ent->w && dz < ent->h) {
+                s32 dx = (D_800B51C4[0] >> 9) - ent->x;
+                s32 dz = (D_800B51C8[0] >> 9) - ent->z;
+
+                if ((u32)dx < ent->w && (u32)dz < ent->h) {
```

### P183-sample-both-coordinates

Read both player coordinates before the entry corner and extents, matching the original load group before the horizontal branch.

109 lines / 4006 score / 1216/1216 bytes. Private single-function link 109 lines / 4006 score / 1216/1216 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -94,2 +94,4 @@
-                u32 dx = (D_800B51C4[0] >> 9) - ent->x;
-                u32 dz = (D_800B51C8[0] >> 9) - ent->z;
+                s32 x = D_800B51C4[0];
+                s32 z = D_800B51C8[0];
+                u32 dx = (x >> 9) - ent->x;
+                u32 dz = (z >> 9) - ent->z;
```

### P183-watch-index-from-origin

Derive the tagged console entry address from the original stored address and a typed row index. The source preserves its KSEG alias across callbacks.

135 lines / 4620 score / 1228/1216 bytes. Private single-function link 135 lines / 4620 score / 1228/1216 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -87 +87,3 @@
-    u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
+    u32 first_entry = watch_fields[0];
+    u32 index = 0;
+    u32 entry_addr = first_entry; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
@@ -187 +189,2 @@
-            entry_addr += 0xC;
+            index++;
+            entry_addr = first_entry + index * sizeof(StgWatch);
```

## Packet, countdown, velocity and spawn-row trials

## P139 · St17_init_random_drift_motion

Source `src/ovl/st17/point_actors_shots.c`.

### P139-linear-initializer

Give the linear mode its own inline initializer with an explicit random sample.

23 lines / 210 score / 664/668 bytes. Private single-function link 23 lines / 210 score / 664/668 bytes.

Full unit with BASE neighbors: 24 lines / 215 score / 664/668 bytes. With the two promoted ring definitions: 23 lines / 210 score / 664/668 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

Original full-unit source: `8c9d5d50d6` (the two ring functions use their promoted definitions).

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2995,0 +2996,16 @@
+static inline void set_linear_drift(StgRec *rec, StgSlotAB *slot, u32 r) {
+    if (rec->f0C == 0) {
+        slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
+        rec->f44 = -0x50 - (s32)((r >> 2) & 3);
+    } else {
+        slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
+        rec->f44 = ((r >> 2) & 3) + 0x50;
+    }
+    rec->f46 = 0;
+    rec->f48 = 0;
+    rec->f88 = 0x3D08000E;
+    rec->f8C = 0x2C808080;
+    PS1_SET_WORD_BYTE(rec->f94, 2, D_8011C210[0]);
+    PS1_SET_WORD_BYTE(rec->f94, 3, D_8011C211[0]);
+}
+
@@ -3011,13 +3027 @@
-        if (rec->f0C == 0) {
-            slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
-            rec->f44 = -0x50 - (s32)((r >> 2) & 3);
-        } else {
-            slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
-            rec->f44 = ((r >> 2) & 3) + 0x50;
-        }
-        rec->f46 = 0;
-        rec->f48 = 0;
-        rec->f88 = 0x3D08000E;
-        rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        set_linear_drift(rec, slot, r);
@@ -3054,2 +3058,2 @@
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        PS1_SET_WORD_BYTE(rec->f94, 2, D_8011C21C[0]);
+        PS1_SET_WORD_BYTE(rec->f94, 3, D_8011C21D[0]);
@@ -3059,2 +3063,2 @@
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    STG_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
@@ -3063 +3067 @@
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
@@ -3068,3 +3072,3 @@
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    PS1_SET_WORD_HALF(rec->f90, 0, rec->pos.x);
+    PS1_SET_WORD_HALF(rec->f90, 1, rec->pos.y); /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f94, 0, rec->pos.z);
```

### P139-angular-initializer

Give the angular mode its own inline initializer with an explicit random sample.

23 lines / 210 score / 664/668 bytes. Private single-function link 23 lines / 210 score / 664/668 bytes.

Full unit with BASE neighbors: 24 lines / 215 score / 664/668 bytes. With the two promoted ring definitions: 23 lines / 210 score / 664/668 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

Original full-unit source: `8c9d5d50d6` (the two ring functions use their promoted definitions).

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2995,0 +2996,33 @@
+static inline void set_angular_drift(StgRec *rec, StgSlotAB *slot, u32 r) {
+    switch (rec->f0C) {
+    case 0:
+    case 7:
+        rec->f4C = -0x20 - (s32)(r & 0xF);
+        break;
+    case 1:
+    case 6:
+        rec->f4C = -0x10 - (s32)(r & 7);
+        break;
+    case 2:
+    case 5:
+        rec->f4C = (r & 7) + 0x10;
+        break;
+    case 3:
+    case 4:
+        rec->f4C = (r & 0xF) + 0x20;
+        break;
+    }
+    if (!(rec->f0C & 1)) {
+        rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+        rec->f50 = -0x10;
+    } else {
+        rec->f4E = ((r >> 3) & 0xF) + 0x20;
+        rec->f50 = -0x10;
+    }
+    slot->fE = (r >> 6) & 0xF;
+    rec->f88 = 0x3C48000E;
+    rec->f8C = 0x2C808080;
+    PS1_SET_WORD_BYTE(rec->f94, 2, D_8011C21C[0]);
+    PS1_SET_WORD_BYTE(rec->f94, 3, D_8011C21D[0]);
+}
+
@@ -3022,2 +3055,2 @@
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        PS1_SET_WORD_BYTE(rec->f94, 2, D_8011C210[0]);
+        PS1_SET_WORD_BYTE(rec->f94, 3, D_8011C211[0]);
@@ -3026,30 +3059 @@
-        switch (rec->f0C) {
-        case 0:
-        case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
-            break;
-        case 1:
-        case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
-            break;
-        case 2:
-        case 5:
-            rec->f4C = (r & 7) + 0x10;
-            break;
-        case 3:
-        case 4:
-            rec->f4C = (r & 0xF) + 0x20;
-            break;
-        }
-        if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
-            rec->f50 = -0x10;
-        } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
-            rec->f50 = -0x10;
-        }
-        slot->fE = (r >> 6) & 0xF;
-        rec->f88 = 0x3C48000E;
-        rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        set_angular_drift(rec, slot, r);
@@ -3059,2 +3063,2 @@
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    STG_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
@@ -3063 +3067 @@
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
@@ -3068,3 +3072,3 @@
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    PS1_SET_WORD_HALF(rec->f90, 0, rec->pos.x);
+    PS1_SET_WORD_HALF(rec->f90, 1, rec->pos.y); /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f94, 0, rec->pos.z);
```

### P139-mode-initializers

Factor each mode into the inline setup routine that consumes its own copy of the sample.

23 lines / 210 score / 664/668 bytes. Private single-function link 23 lines / 210 score / 664/668 bytes.

Full unit with BASE neighbors: 24 lines / 215 score / 664/668 bytes. With the two promoted ring definitions: 23 lines / 210 score / 664/668 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

Original full-unit source: `8c9d5d50d6` (the two ring functions use their promoted definitions).

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2995,0 +2996,49 @@
+static inline void set_linear_drift(StgRec *rec, StgSlotAB *slot, u32 r) {
+    if (rec->f0C == 0) {
+        slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
+        rec->f44 = -0x50 - (s32)((r >> 2) & 3);
+    } else {
+        slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
+        rec->f44 = ((r >> 2) & 3) + 0x50;
+    }
+    rec->f46 = 0;
+    rec->f48 = 0;
+    rec->f88 = 0x3D08000E;
+    rec->f8C = 0x2C808080;
+    PS1_SET_WORD_BYTE(rec->f94, 2, D_8011C210[0]);
+    PS1_SET_WORD_BYTE(rec->f94, 3, D_8011C211[0]);
+}
+
+static inline void set_angular_drift(StgRec *rec, StgSlotAB *slot, u32 r) {
+    switch (rec->f0C) {
+    case 0:
+    case 7:
+        rec->f4C = -0x20 - (s32)(r & 0xF);
+        break;
+    case 1:
+    case 6:
+        rec->f4C = -0x10 - (s32)(r & 7);
+        break;
+    case 2:
+    case 5:
+        rec->f4C = (r & 7) + 0x10;
+        break;
+    case 3:
+    case 4:
+        rec->f4C = (r & 0xF) + 0x20;
+        break;
+    }
+    if (!(rec->f0C & 1)) {
+        rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+        rec->f50 = -0x10;
+    } else {
+        rec->f4E = ((r >> 3) & 0xF) + 0x20;
+        rec->f50 = -0x10;
+    }
+    slot->fE = (r >> 6) & 0xF;
+    rec->f88 = 0x3C48000E;
+    rec->f8C = 0x2C808080;
+    PS1_SET_WORD_BYTE(rec->f94, 2, D_8011C21C[0]);
+    PS1_SET_WORD_BYTE(rec->f94, 3, D_8011C21D[0]);
+}
+
@@ -3011,13 +3060 @@
-        if (rec->f0C == 0) {
-            slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
-            rec->f44 = -0x50 - (s32)((r >> 2) & 3);
-        } else {
-            slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
-            rec->f44 = ((r >> 2) & 3) + 0x50;
-        }
-        rec->f46 = 0;
-        rec->f48 = 0;
-        rec->f88 = 0x3D08000E;
-        rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        set_linear_drift(rec, slot, r);
@@ -3026,30 +3063 @@
-        switch (rec->f0C) {
-        case 0:
-        case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
-            break;
-        case 1:
-        case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
-            break;
-        case 2:
-        case 5:
-            rec->f4C = (r & 7) + 0x10;
-            break;
-        case 3:
-        case 4:
-            rec->f4C = (r & 0xF) + 0x20;
-            break;
-        }
-        if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
-            rec->f50 = -0x10;
-        } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
-            rec->f50 = -0x10;
-        }
-        slot->fE = (r >> 6) & 0xF;
-        rec->f88 = 0x3C48000E;
-        rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        set_angular_drift(rec, slot, r);
@@ -3059,2 +3067,2 @@
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    STG_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
@@ -3063 +3071 @@
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
@@ -3068,3 +3076,3 @@
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    PS1_SET_WORD_HALF(rec->f90, 0, rec->pos.x);
+    PS1_SET_WORD_HALF(rec->f90, 1, rec->pos.y); /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f94, 0, rec->pos.z);
```

## P140 · St17_draw_sphere_quads

Source `src/ovl/st17/point_actors_shots.c`.

### P140-primitive-colour

Build the whole primitive command once from the initial shade, as all twelve packets use that sample.

67 lines / 3906 score / 464/496 bytes. Private single-function link 68 lines / 3911 score / 464/496 bytes.

Full unit with BASE neighbors: 68 lines / 3911 score / 464/496 bytes. With the two promoted ring definitions: 67 lines / 3906 score / 464/496 bytes.

Original full-unit source: `8c9d5d50d6` (the two ring functions use their promoted definitions).

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -4161 +4161 @@
-    u32 c;
+    u32 colour_command;
@@ -4170 +4170,4 @@
-    c = (u8)(fx->f0F * 6);
+    {
+        u32 channel = (u8)(fx->f0F * 6);
+        colour_command = 0x2E000000u | (channel << 16) | (channel << 8) | channel;
+    }
@@ -4182 +4185 @@
-        packet[1] = (c << 16) | (c << 8 | 0x2E000000) | c;
+        packet[1] = colour_command;
```

## P146 · St19_step_point_fx_then_flag

Source `src/ovl/st19/near_actors_and_gun_foes.c`.

### P146-countdown-work

The actor state preceding this step starts the same countdown. Model its work from +0x2e8, including the selector and sound latch used in this step.

17 lines / 395 score / 428/440 bytes. Private single-function link 13 lines / 375 score / 428/440 bytes.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3685,0 +3686,11 @@
+    typedef struct {
+        u8 head[0x24];
+        StgPos point;
+        u8 middle[0x76 - 0x24 - sizeof(StgPos)];
+        s16 countdown;
+        u8 selector;
+        u8 rest[9];
+        u8 sound_played;
+    } PointEffectWork;
+    PS1_LAYOUT(PointEffectWork, 0x84);
+    PointEffectWork *work = (PointEffectWork *)((u8 *)r + 0x2E8);
@@ -3690 +3701 @@
-        if (*(u8 *)&r->f36A == 0) {
+        if (work->sound_played == 0) {
@@ -3692,6 +3703,6 @@
-            *(u8 *)&r->f36A = 1;
-        }
-        if (r->f35E != 0) {
-            if ((r->f35E & 3) == 0) {
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+            work->sound_played = 1;
+        }
+        if (work->countdown != 0) {
+            if ((work->countdown & 3) == 0) {
+                slot = D_80117B84[(work->selector & 7) * 10];
+                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(work->selector & 7) * 10];
@@ -3703 +3714 @@
-                    fx->f0D = r->f360 & 3;
+                    fx->f0D = work->selector & 3;
@@ -3709 +3720 @@
-            r->f35E--;
+            work->countdown--;
@@ -3715 +3726 @@
-            r->f35E = 0x78;
+            work->countdown = 0x78;
```

### P146-work-point-coordinates

Use the point in the same work record for both the full eight-byte copy and its later coordinate loads.

17 lines / 395 score / 428/440 bytes. Private single-function link 13 lines / 375 score / 428/440 bytes.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3685,0 +3686,11 @@
+    typedef struct {
+        u8 head[0x24];
+        StgPos point;
+        u8 middle[0x76 - 0x24 - sizeof(StgPos)];
+        s16 countdown;
+        u8 selector;
+        u8 rest[9];
+        u8 sound_played;
+    } PointEffectWork;
+    PS1_LAYOUT(PointEffectWork, 0x84);
+    PointEffectWork *work = (PointEffectWork *)((u8 *)r + 0x2E8);
@@ -3690 +3701 @@
-        if (*(u8 *)&r->f36A == 0) {
+        if (work->sound_played == 0) {
@@ -3692,6 +3703,6 @@
-            *(u8 *)&r->f36A = 1;
-        }
-        if (r->f35E != 0) {
-            if ((r->f35E & 3) == 0) {
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+            work->sound_played = 1;
+        }
+        if (work->countdown != 0) {
+            if ((work->countdown & 3) == 0) {
+                slot = D_80117B84[(work->selector & 7) * 10];
+                *(Bytes8 *)&work->point /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(work->selector & 7) * 10];
@@ -3703,4 +3714,4 @@
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->point.x;
+                    fx->f38.y = r->f180[slot].vy + work->point.y;
+                    fx->f38.z = r->f180[slot].vz + work->point.z;
@@ -3709 +3720 @@
-            r->f35E--;
+            work->countdown--;
@@ -3715 +3726 @@
-            r->f35E = 0x78;
+            work->countdown = 0x78;
```

### P146-work-indexed-columns

Read the selector once. Use its bounded index for the slot column and a signed byte displacement for the position column.

17 lines / 395 score / 428/440 bytes. Private single-function link 13 lines / 375 score / 428/440 bytes.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3685,0 +3686,11 @@
+    typedef struct {
+        u8 head[0x24];
+        StgPos point;
+        u8 middle[0x76 - 0x24 - sizeof(StgPos)];
+        s16 countdown;
+        u8 selector;
+        u8 rest[9];
+        u8 sound_played;
+    } PointEffectWork;
+    PS1_LAYOUT(PointEffectWork, 0x84);
+    PointEffectWork *work = (PointEffectWork *)((u8 *)r + 0x2E8);
@@ -3690 +3701 @@
-        if (*(u8 *)&r->f36A == 0) {
+        if (work->sound_played == 0) {
@@ -3692,6 +3703,7 @@
-            *(u8 *)&r->f36A = 1;
-        }
-        if (r->f35E != 0) {
-            if ((r->f35E & 3) == 0) {
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+            work->sound_played = 1;
+        }
+        if (work->countdown != 0) {
+            if ((work->countdown & 3) == 0) {
+                u32 row_index = (work->selector & 7);
+                slot = D_80117B84[row_index * 10];
+                *(Bytes8 *)&work->point /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(s32)row_index * 10];
@@ -3703,4 +3715,4 @@
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->point.x;
+                    fx->f38.y = r->f180[slot].vy + work->point.y;
+                    fx->f38.z = r->f180[slot].vz + work->point.z;
@@ -3709 +3721 @@
-            r->f35E--;
+            work->countdown--;
@@ -3715 +3727 @@
-            r->f35E = 0x78;
+            work->countdown = 0x78;
```

### P146-signed-position-column

Test whether the signed-byte position-column index that recovered the st1d stride also recovers the two separate multiplies here. The prior mask limits the index to seven.

14 lines / 95 score / 440/440 bytes. Private single-function link 8 lines / 65 score / 440/440 bytes.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3685,0 +3686,11 @@
+    typedef struct {
+        u8 head[0x24];
+        StgPos point;
+        u8 middle[0x76 - 0x24 - sizeof(StgPos)];
+        s16 countdown;
+        u8 selector;
+        u8 rest[9];
+        u8 sound_played;
+    } PointEffectWork;
+    PS1_LAYOUT(PointEffectWork, 0x84);
+    PointEffectWork *work = (PointEffectWork *)((u8 *)r + 0x2E8);
@@ -3690 +3701 @@
-        if (*(u8 *)&r->f36A == 0) {
+        if (work->sound_played == 0) {
@@ -3692,6 +3703,7 @@
-            *(u8 *)&r->f36A = 1;
-        }
-        if (r->f35E != 0) {
-            if ((r->f35E & 3) == 0) {
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+            work->sound_played = 1;
+        }
+        if (work->countdown != 0) {
+            if ((work->countdown & 3) == 0) {
+                u32 row_index = (work->selector & 7);
+                slot = D_80117B84[row_index * 10];
+                *(Bytes8 *)&work->point /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(s8)row_index * 10];
@@ -3703,4 +3715,4 @@
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->point.x;
+                    fx->f38.y = r->f180[slot].vy + work->point.y;
+                    fx->f38.z = r->f180[slot].vz + work->point.z;
@@ -3709 +3721 @@
-            r->f35E--;
+            work->countdown--;
@@ -3715 +3727 @@
-            r->f35E = 0x78;
+            work->countdown = 0x78;
```

### P146-signed-slot-column

Apply the same signed-column hypothesis to the slot load and compare the use order in the two table accesses.

14 lines / 95 score / 440/440 bytes. Private single-function link 8 lines / 65 score / 440/440 bytes.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3685,0 +3686,11 @@
+    typedef struct {
+        u8 head[0x24];
+        StgPos point;
+        u8 middle[0x76 - 0x24 - sizeof(StgPos)];
+        s16 countdown;
+        u8 selector;
+        u8 rest[9];
+        u8 sound_played;
+    } PointEffectWork;
+    PS1_LAYOUT(PointEffectWork, 0x84);
+    PointEffectWork *work = (PointEffectWork *)((u8 *)r + 0x2E8);
@@ -3690 +3701 @@
-        if (*(u8 *)&r->f36A == 0) {
+        if (work->sound_played == 0) {
@@ -3692,6 +3703,7 @@
-            *(u8 *)&r->f36A = 1;
-        }
-        if (r->f35E != 0) {
-            if ((r->f35E & 3) == 0) {
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+            work->sound_played = 1;
+        }
+        if (work->countdown != 0) {
+            if ((work->countdown & 3) == 0) {
+                u32 row_index = (work->selector & 7);
+                slot = D_80117B84[(s8)row_index * 10];
+                *(Bytes8 *)&work->point /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(s32)row_index * 10];
@@ -3703,4 +3715,4 @@
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->point.x;
+                    fx->f38.y = r->f180[slot].vy + work->point.y;
+                    fx->f38.z = r->f180[slot].vz + work->point.z;
@@ -3709 +3721 @@
-            r->f35E--;
+            work->countdown--;
@@ -3715 +3727 @@
-            r->f35E = 0x78;
+            work->countdown = 0x78;
```

### P146-point-column-origin

Express the ten-byte row as a two-byte header and an eight-byte payload, using the position column as the copy origin.

17 lines / 395 score / 428/440 bytes. Private single-function link 13 lines / 375 score / 428/440 bytes.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3685,0 +3686,11 @@
+    typedef struct {
+        u8 head[0x24];
+        StgPos point;
+        u8 middle[0x76 - 0x24 - sizeof(StgPos)];
+        s16 countdown;
+        u8 selector;
+        u8 rest[9];
+        u8 sound_played;
+    } PointEffectWork;
+    PS1_LAYOUT(PointEffectWork, 0x84);
+    PointEffectWork *work = (PointEffectWork *)((u8 *)r + 0x2E8);
@@ -3690 +3701 @@
-        if (*(u8 *)&r->f36A == 0) {
+        if (work->sound_played == 0) {
@@ -3692,6 +3703,8 @@
-            *(u8 *)&r->f36A = 1;
-        }
-        if (r->f35E != 0) {
-            if ((r->f35E & 3) == 0) {
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+            work->sound_played = 1;
+        }
+        if (work->countdown != 0) {
+            if ((work->countdown & 3) == 0) {
+                u32 row_index = (work->selector & 7);
+                const Bytes8 *point_column = (const Bytes8 *)D_80117B86;
+                slot = D_80117B84[row_index * 10];
+                *(Bytes8 *)&work->point /* PS1-layout */ = *(const Bytes8 *)((const u8 *)point_column + row_index * (sizeof(Bytes8) + 2));
@@ -3703,4 +3716,4 @@
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->point.x;
+                    fx->f38.y = r->f180[slot].vy + work->point.y;
+                    fx->f38.z = r->f180[slot].vz + work->point.z;
@@ -3709 +3722 @@
-            r->f35E--;
+            work->countdown--;
@@ -3715 +3728 @@
-            r->f35E = 0x78;
+            work->countdown = 0x78;
```

## P157 · Stg_draw_radial_bands

Source `src/ovl/st1a/foe_combat.c`.

### P157-slot-position

Use the three position members of an entry of the work record’s 0x10c-byte slot table. Reload the table after the trigonometry calls.

103 lines / 3878 score / 676/680 bytes. Private single-function link 103 lines / 3878 score / 676/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2182,0 +2183 @@
+    StgFoeInit *work = (StgFoeInit *)((u8 *)record + STG_OFF(StgRec, f440));
@@ -2189,0 +2191,6 @@
+    typedef struct {
+        u8 head[0x14];
+        StgPos pos;
+        u8 tail[0x10C - 0x14 - sizeof(StgPos)];
+    } BandSlot;
+    PS1_LAYOUT(BandSlot, 0x10C);
@@ -2191 +2198 @@
-    u32 shade;
+    u32 red, green, blue;
@@ -2194 +2201 @@
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2197 +2204 @@
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2202 +2209,5 @@
-            shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
+            if ((s16)delta < 16) {
+                red = green = blue = ((s16)delta + 1) * 8;
+            } else {
+                red = green = blue = 128;
+            }
@@ -2204 +2215 @@
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            position.x = (u16)PS1_P(BandSlot, work->f60)[slot].pos.x + offset;
@@ -2206,3 +2217,3 @@
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
-            packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
+            position.z = (u16)PS1_P(BandSlot, work->f60)[slot].pos.z + offset;
+            position.y = (u16)PS1_P(BandSlot, work->f60)[slot].pos.y + height;
+            packet[1] = 0x2E000000u | ((blue & 255) << 16) | ((green & 255) << 8) | (red & 255);
```

### P157-slot-fade-step

Keep the full delta for the two products and a signed halfword for the angle, shade and final size.

112 lines / 4240 score / 676/680 bytes. Private single-function link 112 lines / 4240 score / 676/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2182,0 +2183 @@
+    StgFoeInit *work = (StgFoeInit *)((u8 *)record + STG_OFF(StgRec, f440));
@@ -2188,0 +2190 @@
+    s16 fade_step;
@@ -2189,0 +2192,6 @@
+    typedef struct {
+        u8 head[0x14];
+        StgPos pos;
+        u8 tail[0x10C - 0x14 - sizeof(StgPos)];
+    } BandSlot;
+    PS1_LAYOUT(BandSlot, 0x10C);
@@ -2191 +2199 @@
-    u32 shade;
+    u32 red, green, blue;
@@ -2194 +2202 @@
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2197 +2205 @@
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2199 +2207,2 @@
-            angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
+            fade_step = delta;
+            angle = (D_80132DFC[band].angle + fade_step * 24) & 0xFFF;
@@ -2202 +2211,5 @@
-            shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
+            if (fade_step < 16) {
+                red = green = blue = (fade_step + 1) * 8;
+            } else {
+                red = green = blue = 128;
+            }
@@ -2204 +2217 @@
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            position.x = (u16)PS1_P(BandSlot, work->f60)[slot].pos.x + offset;
@@ -2206,3 +2219,3 @@
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
-            packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
+            position.z = (u16)PS1_P(BandSlot, work->f60)[slot].pos.z + offset;
+            position.y = (u16)PS1_P(BandSlot, work->f60)[slot].pos.y + height;
+            packet[1] = 0x2E000000u | ((blue & 255) << 16) | ((green & 255) << 8) | (red & 255);
@@ -2214 +2227 @@
-            packet[6] = (s16)delta + 8;
+            packet[6] = fade_step + 8;
```

### P157-halfword-fade-step

Separate the signed fade step used by the colour and angle from the full-width projection products.

112 lines / 4240 score / 676/680 bytes. Private single-function link 112 lines / 4240 score / 676/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2182,0 +2183 @@
+    StgFoeInit *work = (StgFoeInit *)((u8 *)record + STG_OFF(StgRec, f440));
@@ -2188,0 +2190 @@
+    s16 fade_step;
@@ -2191 +2193 @@
-    u32 shade;
+    u32 red, green, blue;
@@ -2194 +2196 @@
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2197 +2199 @@
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2199 +2201,2 @@
-            angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
+            fade_step = delta;
+            angle = (D_80132DFC[band].angle + fade_step * 24) & 0xFFF;
@@ -2202 +2205,5 @@
-            shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
+            if (fade_step < 16) {
+                red = green = blue = (fade_step + 1) * 8;
+            } else {
+                red = green = blue = 128;
+            }
@@ -2204 +2211 @@
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            position.x = *PS1_P(u16, work->f60 + slot * 0x10C + 0x14) + offset;
@@ -2206,3 +2213,3 @@
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
-            packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
+            position.z = *PS1_P(u16, work->f60 + slot * 0x10C + 0x18) + offset;
+            position.y = *PS1_P(u16, work->f60 + slot * 0x10C + 0x16) + height;
+            packet[1] = 0x2E000000u | ((blue & 255) << 16) | ((green & 255) << 8) | (red & 255);
@@ -2214 +2221 @@
-            packet[6] = (s16)delta + 8;
+            packet[6] = fade_step + 8;
```

### P157-row-phase-values

Name the radius and height samples from the selected band after allocation, as in the two signed divide-and-scale paths.

87 lines / 4555 score / 680/680 bytes. Private single-function link 87 lines / 4555 score / 680/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2182,0 +2183 @@
+    StgFoeInit *work = (StgFoeInit *)((u8 *)record + STG_OFF(StgRec, f440));
@@ -2188,0 +2190 @@
+    s16 fade_step;
@@ -2189,0 +2192,6 @@
+    typedef struct {
+        u8 head[0x14];
+        StgPos pos;
+        u8 tail[0x10C - 0x14 - sizeof(StgPos)];
+    } BandSlot;
+    PS1_LAYOUT(BandSlot, 0x10C);
@@ -2191 +2199 @@
-    u32 shade;
+    u32 red, green, blue;
@@ -2194 +2202 @@
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2195,0 +2204 @@
+            s16 band_height, band_radius;
@@ -2197 +2206,3 @@
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
+            band_height = D_80132DFC[band].height;
+            band_radius = D_80132DFC[band].radius;
@@ -2199,4 +2210,9 @@
-            angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
-            height = (s16)(D_80132DFC[band].height - delta * (D_80132DFC[band].height / 16));
-            radius = (s16)(D_80132DFC[band].radius - delta * (D_80132DFC[band].radius / 16));
-            shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
+            fade_step = delta;
+            angle = (D_80132DFC[band].angle + fade_step * 24) & 0xFFF;
+            height = (s16)(band_height - delta * (band_height / 16));
+            radius = (s16)(band_radius - delta * (band_radius / 16));
+            if (fade_step < 16) {
+                red = green = blue = (fade_step + 1) * 8;
+            } else {
+                red = green = blue = 128;
+            }
@@ -2204 +2220 @@
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            position.x = (u16)PS1_P(BandSlot, work->f60)[slot].pos.x + offset;
@@ -2206,3 +2222,3 @@
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
-            packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
+            position.z = (u16)PS1_P(BandSlot, work->f60)[slot].pos.z + offset;
+            position.y = (u16)PS1_P(BandSlot, work->f60)[slot].pos.y + height;
+            packet[1] = 0x2E000000u | ((blue & 255) << 16) | ((green & 255) << 8) | (red & 255);
@@ -2214 +2230 @@
-            packet[6] = (s16)delta + 8;
+            packet[6] = fade_step + 8;
```

### P157-byte-colour

Use one byte per primitive colour channel, as consumed by the packet.

112 lines / 4240 score / 676/680 bytes. Private single-function link 112 lines / 4240 score / 676/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2182,0 +2183 @@
+    StgFoeInit *work = (StgFoeInit *)((u8 *)record + STG_OFF(StgRec, f440));
@@ -2188,0 +2190 @@
+    s16 fade_step;
@@ -2189,0 +2192,6 @@
+    typedef struct {
+        u8 head[0x14];
+        StgPos pos;
+        u8 tail[0x10C - 0x14 - sizeof(StgPos)];
+    } BandSlot;
+    PS1_LAYOUT(BandSlot, 0x10C);
@@ -2191 +2199 @@
-    u32 shade;
+    u8 red, green, blue;
@@ -2194 +2202 @@
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2197 +2205 @@
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2199 +2207,2 @@
-            angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
+            fade_step = delta;
+            angle = (D_80132DFC[band].angle + fade_step * 24) & 0xFFF;
@@ -2202 +2211,5 @@
-            shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
+            if (fade_step < 16) {
+                red = green = blue = (fade_step + 1) * 8;
+            } else {
+                red = green = blue = 128;
+            }
@@ -2204 +2217 @@
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            position.x = (u16)PS1_P(BandSlot, work->f60)[slot].pos.x + offset;
@@ -2206,3 +2219,3 @@
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
-            packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
+            position.z = (u16)PS1_P(BandSlot, work->f60)[slot].pos.z + offset;
+            position.y = (u16)PS1_P(BandSlot, work->f60)[slot].pos.y + height;
+            packet[1] = 0x2E000000u | ((blue & 255) << 16) | ((green & 255) << 8) | (red & 255);
@@ -2214 +2227 @@
-            packet[6] = (s16)delta + 8;
+            packet[6] = fade_step + 8;
```

### P157-slot-byte-offset

Compute the displacement after sine and reuse it after cosine. The slot table pointer is still fetched at each use.

91 lines / 4595 score / 680/680 bytes. Private single-function link 91 lines / 4595 score / 680/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2182,0 +2183 @@
+    StgFoeInit *work = (StgFoeInit *)((u8 *)record + STG_OFF(StgRec, f440));
@@ -2187,0 +2189 @@
+    u32 slot_offset;
@@ -2188,0 +2191 @@
+    s16 fade_step;
@@ -2189,0 +2193,6 @@
+    typedef struct {
+        u8 head[0x14];
+        StgPos pos;
+        u8 tail[0x10C - 0x14 - sizeof(StgPos)];
+    } BandSlot;
+    PS1_LAYOUT(BandSlot, 0x10C);
@@ -2191 +2200 @@
-    u32 shade;
+    u32 red, green, blue;
@@ -2194 +2203 @@
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2195,0 +2205 @@
+            s16 band_height, band_radius;
@@ -2197 +2207,3 @@
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
+            band_height = D_80132DFC[band].height;
+            band_radius = D_80132DFC[band].radius;
@@ -2199,4 +2211,9 @@
-            angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
-            height = (s16)(D_80132DFC[band].height - delta * (D_80132DFC[band].height / 16));
-            radius = (s16)(D_80132DFC[band].radius - delta * (D_80132DFC[band].radius / 16));
-            shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
+            fade_step = delta;
+            angle = (D_80132DFC[band].angle + fade_step * 24) & 0xFFF;
+            height = (s16)(band_height - delta * (band_height / 16));
+            radius = (s16)(band_radius - delta * (band_radius / 16));
+            if (fade_step < 16) {
+                red = green = blue = (fade_step + 1) * 8;
+            } else {
+                red = green = blue = 128;
+            }
@@ -2204 +2221,2 @@
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            slot_offset = slot * sizeof(BandSlot);
+            position.x = (u16)PS1_P(BandSlot, work->f60 + slot_offset)->pos.x + offset;
@@ -2206,3 +2224,3 @@
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
-            packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
+            position.z = (u16)PS1_P(BandSlot, work->f60 + slot_offset)->pos.z + offset;
+            position.y = (u16)PS1_P(BandSlot, work->f60 + slot_offset)->pos.y + height;
+            packet[1] = 0x2E000000u | ((blue & 255) << 16) | ((green & 255) << 8) | (red & 255);
@@ -2214 +2232 @@
-            packet[6] = (s16)delta + 8;
+            packet[6] = fade_step + 8;
```

### P157-radius-at-scale

Load the radius after the height calculation so each projection consumes its own signed halfword.

112 lines / 4240 score / 676/680 bytes. Private single-function link 112 lines / 4240 score / 676/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2182,0 +2183 @@
+    StgFoeInit *work = (StgFoeInit *)((u8 *)record + STG_OFF(StgRec, f440));
@@ -2188,0 +2190 @@
+    s16 fade_step;
@@ -2189,0 +2192,6 @@
+    typedef struct {
+        u8 head[0x14];
+        StgPos pos;
+        u8 tail[0x10C - 0x14 - sizeof(StgPos)];
+    } BandSlot;
+    PS1_LAYOUT(BandSlot, 0x10C);
@@ -2191 +2199 @@
-    u32 shade;
+    u32 red, green, blue;
@@ -2194 +2202 @@
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2195,0 +2204 @@
+            s16 band_height, band_radius;
@@ -2197 +2206,2 @@
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
+            band_height = D_80132DFC[band].height;
@@ -2199,4 +2209,10 @@
-            angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
-            height = (s16)(D_80132DFC[band].height - delta * (D_80132DFC[band].height / 16));
-            radius = (s16)(D_80132DFC[band].radius - delta * (D_80132DFC[band].radius / 16));
-            shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
+            fade_step = delta;
+            angle = (D_80132DFC[band].angle + fade_step * 24) & 0xFFF;
+            height = (s16)(band_height - delta * (band_height / 16));
+            band_radius = D_80132DFC[band].radius;
+            radius = (s16)(band_radius - delta * (band_radius / 16));
+            if (fade_step < 16) {
+                red = green = blue = (fade_step + 1) * 8;
+            } else {
+                red = green = blue = 128;
+            }
@@ -2204 +2220 @@
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            position.x = (u16)PS1_P(BandSlot, work->f60)[slot].pos.x + offset;
@@ -2206,3 +2222,3 @@
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
-            packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
+            position.z = (u16)PS1_P(BandSlot, work->f60)[slot].pos.z + offset;
+            position.y = (u16)PS1_P(BandSlot, work->f60)[slot].pos.y + height;
+            packet[1] = 0x2E000000u | ((blue & 255) << 16) | ((green & 255) << 8) | (red & 255);
@@ -2214 +2230 @@
-            packet[6] = (s16)delta + 8;
+            packet[6] = fade_step + 8;
```

### P157-offset-at-scale

Combine the reusable slot displacement with separate height and radius sampling.

116 lines / 4280 score / 676/680 bytes. Private single-function link 116 lines / 4280 score / 676/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2182,0 +2183 @@
+    StgFoeInit *work = (StgFoeInit *)((u8 *)record + STG_OFF(StgRec, f440));
@@ -2187,0 +2189 @@
+    u32 slot_offset;
@@ -2188,0 +2191 @@
+    s16 fade_step;
@@ -2189,0 +2193,6 @@
+    typedef struct {
+        u8 head[0x14];
+        StgPos pos;
+        u8 tail[0x10C - 0x14 - sizeof(StgPos)];
+    } BandSlot;
+    PS1_LAYOUT(BandSlot, 0x10C);
@@ -2191 +2200 @@
-    u32 shade;
+    u32 red, green, blue;
@@ -2194 +2203 @@
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2195,0 +2205 @@
+            s16 band_height, band_radius;
@@ -2197 +2207,2 @@
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
+            band_height = D_80132DFC[band].height;
@@ -2199,4 +2210,10 @@
-            angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
-            height = (s16)(D_80132DFC[band].height - delta * (D_80132DFC[band].height / 16));
-            radius = (s16)(D_80132DFC[band].radius - delta * (D_80132DFC[band].radius / 16));
-            shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
+            fade_step = delta;
+            angle = (D_80132DFC[band].angle + fade_step * 24) & 0xFFF;
+            height = (s16)(band_height - delta * (band_height / 16));
+            band_radius = D_80132DFC[band].radius;
+            radius = (s16)(band_radius - delta * (band_radius / 16));
+            if (fade_step < 16) {
+                red = green = blue = (fade_step + 1) * 8;
+            } else {
+                red = green = blue = 128;
+            }
@@ -2204 +2221,2 @@
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            slot_offset = slot * sizeof(BandSlot);
+            position.x = (u16)PS1_P(BandSlot, work->f60 + slot_offset)->pos.x + offset;
@@ -2206,3 +2224,3 @@
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
-            packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
+            position.z = (u16)PS1_P(BandSlot, work->f60 + slot_offset)->pos.z + offset;
+            position.y = (u16)PS1_P(BandSlot, work->f60 + slot_offset)->pos.y + height;
+            packet[1] = 0x2E000000u | ((blue & 255) << 16) | ((green & 255) << 8) | (red & 255);
@@ -2214 +2232 @@
-            packet[6] = (s16)delta + 8;
+            packet[6] = fade_step + 8;
```

### P157-signed-scale-inputs

Promote each signed table member on load and keep its full-width value through divide and multiply.

112 lines / 4687 score / 680/680 bytes. Private single-function link 112 lines / 4687 score / 680/680 bytes.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2182,0 +2183 @@
+    StgFoeInit *work = (StgFoeInit *)((u8 *)record + STG_OFF(StgRec, f440));
@@ -2188,0 +2190 @@
+    s16 fade_step;
@@ -2189,0 +2192,6 @@
+    typedef struct {
+        u8 head[0x14];
+        StgPos pos;
+        u8 tail[0x10C - 0x14 - sizeof(StgPos)];
+    } BandSlot;
+    PS1_LAYOUT(BandSlot, 0x10C);
@@ -2191 +2199 @@
-    u32 shade;
+    u32 red, green, blue;
@@ -2194 +2202 @@
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
@@ -2195,0 +2204 @@
+            s32 band_height, band_radius;
@@ -2197 +2206,2 @@
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, PS1_A(work) + slot + STG_OFF(StgFoeInit, f72));
+            band_height = D_80132DFC[band].height;
@@ -2199,4 +2209,10 @@
-            angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
-            height = (s16)(D_80132DFC[band].height - delta * (D_80132DFC[band].height / 16));
-            radius = (s16)(D_80132DFC[band].radius - delta * (D_80132DFC[band].radius / 16));
-            shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
+            fade_step = delta;
+            angle = (D_80132DFC[band].angle + fade_step * 24) & 0xFFF;
+            height = (s16)(band_height - delta * (band_height / 16));
+            band_radius = D_80132DFC[band].radius;
+            radius = (s16)(band_radius - delta * (band_radius / 16));
+            if (fade_step < 16) {
+                red = green = blue = (fade_step + 1) * 8;
+            } else {
+                red = green = blue = 128;
+            }
@@ -2204 +2220 @@
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            position.x = (u16)PS1_P(BandSlot, work->f60)[slot].pos.x + offset;
@@ -2206,3 +2222,3 @@
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
-            packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
+            position.z = (u16)PS1_P(BandSlot, work->f60)[slot].pos.z + offset;
+            position.y = (u16)PS1_P(BandSlot, work->f60)[slot].pos.y + height;
+            packet[1] = 0x2E000000u | ((blue & 255) << 16) | ((green & 255) << 8) | (red & 255);
@@ -2214 +2230 @@
-            packet[6] = (s16)delta + 8;
+            packet[6] = fade_step + 8;
```

## P160 · Stg_init_scaled_motion

Source `src/ovl/st1a/boss_and_shots.c`.

### P160-early-x-product

Sample the signed X velocity and its scale before clearing the intervening Y component, where the first multiply begins.

44 lines / 2065 score / 680/684 bytes. Private single-function link 44 lines / 2065 score / 680/684 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2603,0 +2604 @@
+        s32 scaled_x = (s32)((u32)(s32)record->f44*(u32)(s32)D_801330F4[0])>>8;
@@ -2605 +2606 @@
-        record->f44=(s32)((u32)(s32)record->f44*(u32)(s32)D_801330F4[0])>>8;
+        record->f44=scaled_x;
```

### P160-two-velocity-products

Keep the two separately loaded scale products in logical X and Z temporaries while the record positions are initialized.

35 lines / 1665 score / 680/684 bytes. Private single-function link 35 lines / 1665 score / 680/684 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2603,0 +2604,2 @@
+        s32 scaled_z;
+        s32 scaled_x = (s32)((u32)(s32)record->f44*(u32)(s32)D_801330F4[0])>>8;
@@ -2605 +2607,2 @@
-        record->f44=(s32)((u32)(s32)record->f44*(u32)(s32)D_801330F4[0])>>8;
+        record->f44=scaled_x;
+        scaled_z = (s32)((u32)(s32)record->f48*(u32)(s32)D_801330F4[0])>>8;
@@ -2615 +2618 @@
-        record->f48=(s32)((u32)(s32)record->f48*(u32)(s32)D_801330F4[0])>>8;
+        record->f48=scaled_z;
```

### P160-velocity-and-position-samples

Read the Y and Z samples for the saved position before the velocity stores, preserving the separate later fixed-position reads.

36 lines / 1665 score / 680/684 bytes. Private single-function link 36 lines / 1665 score / 680/684 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2603,0 +2604,4 @@
+        s16 saved_y = motion->pos.y;
+        s16 saved_z = motion->pos.z;
+        s32 scaled_z;
+        s32 scaled_x = (s32)((u32)(s32)record->f44*(u32)(s32)D_801330F4[0])>>8;
@@ -2605 +2609,2 @@
-        record->f44=(s32)((u32)(s32)record->f44*(u32)(s32)D_801330F4[0])>>8;
+        record->f44=scaled_x;
+        scaled_z = (s32)((u32)(s32)record->f48*(u32)(s32)D_801330F4[0])>>8;
@@ -2611 +2616 @@
-        record->fAE=motion->pos.y; record->fB0=motion->pos.z;
+        record->fAE=saved_y; record->fB0=saved_z;
@@ -2615 +2620 @@
-        record->f48=(s32)((u32)(s32)record->f48*(u32)(s32)D_801330F4[0])>>8;
+        record->f48=scaled_z;
```

## P161 · Stg_step_scaled_motion

Source `src/ovl/st1a/boss_and_shots.c`.

### P161-signed-velocity-limit

Keep the signed, post-add velocity used for the store and both clamp comparisons.

52 lines / 2336 score / 704/704 bytes. Private single-function link 47 lines / 2306 score / 704/704 bytes.

Codegen comparison: no codegen change vs BASE (full unit with BASE neighbors and private normal link).

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2648,3 +2648,5 @@
-    record->f46=(u16)record->f46+(u16)record->f4E;
-    if(record->f03 == 0) { lower=record->f46; upper=limit=D_80133100[0]; }
-    else { lower=limit=*PS1_P(s16,PS1_A(D_80133100)+record->f03*2); upper=record->f46; }
+    {
+    s16 velocity = (u16)record->f46+(u16)record->f4E;
+    record->f46 = velocity;
+    if(record->f03 == 0) { lower=velocity; upper=limit=D_80133100[0]; }
+    else { lower=limit=*PS1_P(s16,PS1_A(D_80133100)+record->f03*2); upper=velocity; }
@@ -2651,0 +2654 @@
+    }
```

### P161-branch-local-limits

Express the rising and falling velocity bounds within their respective branches.

56 lines / 2646 score / 700/704 bytes. Private single-function link 52 lines / 2621 score / 700/704 bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2635 +2635 @@
-    s32 limit, lower, upper;
+    s32 limit;
@@ -2649,3 +2649,7 @@
-    if(record->f03 == 0) { lower=record->f46; upper=limit=D_80133100[0]; }
-    else { lower=limit=*PS1_P(s16,PS1_A(D_80133100)+record->f03*2); upper=record->f46; }
-    if(lower<upper) record->f46=limit;
+    if(record->f03 == 0) {
+        limit = D_80133100[0];
+        if(record->f46 < limit) record->f46 = limit;
+    } else {
+        limit = *PS1_P(s16,PS1_A(D_80133100)+record->f03*2);
+        if(limit < record->f46) record->f46 = limit;
+    }
```

## P185 · Stg_spawn_pass_nodes

Source `src/ovl/st1d/key_door.c`.

### P185-head-first-key-search

Compare the odd head once and only try its key on failure. The selected row supplies the flag and both comparisons.

35 lines / 1473 score / 1256/1248 bytes. Private single-function link 35 lines / 1473 score / 1256/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748 +748 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
+                    if (done1 == 0) {
@@ -750 +750,2 @@
-                        match = list[1].head == D_8011A758;
+                        match = list[i].head == D_8011A758;
+                        if (!match && list[i].key != D_8011A758) continue;
```

### P185-key-through-index

Initialize the odd row independently on both short-circuit paths, so the key fallback consumes the index.

34 lines / 2165 score / 1296/1248 bytes. Private single-function link 34 lines / 2165 score / 1296/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,3 +748,8 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
-                        match = list[1].head == D_8011A758;
+                    if (done1 == 0) {
+                        if (list[1].head != D_8011A758) {
+                            i = 1;
+                            if (list[i].key != D_8011A758) continue;
+                        } else {
+                            i = 1;
+                        }
+                        match = list[i].head == D_8011A758;
```

### P185-paired-eligibility

Name the odd header that feeds both key tests and the optional stage index update.

31 lines / 1243 score / 1256/1248 bytes. Private single-function link 31 lines / 1243 score / 1256/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748 +748,4 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
+                    if (!done1) {
+                        row = &list[1];
+                        match = row->head == D_8011A758;
+                        if (!match && row->key != D_8011A758) continue;
@@ -750 +752,0 @@
-                        match = list[1].head == D_8011A758;
```

### P185-odd-origin-row

Address both odd rows from their first entry with a bounded index. The event kind still uses the original row number.

46 lines / 1135 score / 1264/1248 bytes. Private single-function link 46 lines / 1135 score / 1264/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,3 +748,4 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
-                        match = list[1].head == D_8011A758;
+                    i = 1;
+                    if (done1 == 0 && (list[i].head == D_8011A758 || list[i].key == D_8011A758)) {
+                        StgSpawnRow *odd = &list[1];
+                        match = odd->head == D_8011A758;
@@ -753 +754 @@
-                            row = &list[i];
+                            row = odd + (i - 1);
```

### P185-odd-pair-index

Address both odd rows from their first entry with a bounded index. The event kind still uses the original row number.

47 lines / 1515 score / 1272/1248 bytes. Private single-function link 47 lines / 1515 score / 1272/1248 bytes.

Original full-unit source: `dc8f94a4aa` (P184 uses its promoted ram-bytes definition).

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,3 +748,4 @@
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
-                        match = list[1].head == D_8011A758;
+                    i = 1;
+                    if (done1 == 0 && (list[i].head == D_8011A758 || list[i].key == D_8011A758)) {
+                        StgSpawnRow *odd = &list[1];
+                        match = odd->head == D_8011A758;
@@ -753 +754 @@
-                            row = &list[i];
+                            row = odd + 2 * (i / 2);
```

### Shared st17 ring definitions

For those six st17 entries, apply this common hunk to a separate copy of the BASE file. Copy the added include and the two updated ring function definitions into the candidate unit. The private single-function comparisons use the ordinary linked neighbors.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -6,0 +7 @@
+#include "ovl/stgring.h"
@@ -2841,11 +2842,4 @@
-    u32 *packet;
-    u8 i;
-    s16 t;
-    s16 d;
-    u32 delta;
-    s32 angle;
-    s32 rise;
-    s32 radial;
-    s32 red, green, blue;
-    SVECTOR v;
-
+    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 64 lines, size 668 to 652 B, u8 to s32: 64 lines, size 668 to 652 B. */
+
+    (void)unused_z;
+    (void)unused_count;
@@ -2853,13 +2847,17 @@
-        t = r->fCC;
-        if (D_8011C138[i].start < t && t < D_8011C138[i].start + 16) {
-            packet = Effect_take_sprite_primitive();
-            /* PS1 word arithmetic: unsigned (modular) delta, products and differences, converted to the signed word afterward. */
-            delta = (u32)r->fCC - (u16)D_8011C138[i].start;
-            t = (s16)delta;
-            d = (s16)delta;
-            angle = ((u16)D_8011C138[i].angle + d * 24) & 0xFFF;
-            rise = (s32)((u32)D_8011C138[i].rise - delta * (u32)(D_8011C138[i].rise / 16));
-            radial = (s32)((u32)D_8011C138[i].radius - delta * (u32)(D_8011C138[i].radius / 16));
-            if (d < 8) {
-                red = (d + 1) * 12;
-                green = (d + 1) * 28;
+        s16 phase = r->fCC; /* The saved phase is a signed halfword before and after allocation. */ /* NEEDED (formlint): s16 to s32: 79 lines, size 668 to 648 B. */
+
+        if (D_8011C138[i].start < phase && phase < D_8011C138[i].start + 16) {
+            u32 *packet = Effect_take_sprite_primitive();
+            s32 red, green, blue;
+            s16 height; /* NEEDED (formlint): s16 to s32: 46 lines. */
+            s16 radial; /* NEEDED (formlint): s16 to s32: 72 lines, size 668 to 664 B. */
+            s16 angle; /* NEEDED (formlint): s16 to s32: 57 lines. */
+            SVECTOR point;
+
+            phase = (u32)r->fCC - D_8011C138[i].start;
+            angle = (D_8011C138[i].angle + phase * 24) & 0xFFF;
+            height = D_8011C138[i].rise - phase * (D_8011C138[i].rise / 16);
+            radial = D_8011C138[i].radius - phase * (D_8011C138[i].radius / 16);
+            if (phase < 8) {
+                red = (phase + 1) * 12;
+                green = (phase + 1) * 28;
@@ -2872,8 +2870,10 @@
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = (u16)r->pos.y + (u32)rise;
-            packet[1] = ((blue & 0xFF) << 16) | 0x2E000000 | ((green & 0xFF) << 8) | (red & 0xFF);
-            packet[2] = ((u32)(s32)v.vy << 16) + v.vx;
-            packet[3] = 0x3D482040;
-            packet[4] = v.vz;
-            packet[5] = 0x2E205F;
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
+            packet[7] = 0x3f40;
+            packet[9] = 0x3f5f;
+            packet[5] = 0x2e205f;
@@ -2881 +2880,0 @@
-            packet[7] = 0x3F40;
@@ -2883,4 +2882,2 @@
-            packet[9] = 0x3F5F;
-        }
-        if (t == D_8011C138[i].start + 16) {
-            u16 width;
+        }
+        if (phase == D_8011C138[i].start + 16) {
@@ -2888,3 +2885 @@
-            memcpy(&width, (u8 *)r + 0x98 /* PS1-layout */, sizeof(width));
-            width += 8;
-            memcpy((u8 *)r + 0x98 /* PS1-layout */, &width, sizeof(width));
+            ((StgRingRec *)r)->f98 += 8;
@@ -2903 +2898,2 @@
-    u8 i;
+    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 85 lines, size 764 to 748 B, u8 to s32: 85 lines, size 764 to 748 B. */
+
@@ -2907,2 +2902,0 @@
-            u32 elapsed = r->fCC;
-            s32 base = D_8011C138[i].start;
@@ -2910,6 +2904,6 @@
-            s32 height, radial;
-            s16 angle;
-            SVECTOR v;
-            s32 unused[2]; /* Original sibling: func_801144B4 (same file) leaves sp+0x10..0x27 unused, covering this
-                            * function's sp+0x18..0x1F above v. */
-            if (elapsed < (u32)base) {
+            s16 height; /* NEEDED (formlint): s16 to s32: 45 lines, size 764 to 768 B. */
+            s16 radial; /* NEEDED (formlint): s16 to s32: 49 lines, size 764 to 760 B. */
+            s16 angle; /* NEEDED (formlint): s16 to s32: 34 lines, size 764 to 756 B. */
+            SVECTOR point;
+
+            if ((u32)r->fCC < (u32)D_8011C138[i].start) {
@@ -2917 +2911 @@
-                green = 0xe0;
+                green = 0xE0;
@@ -2920,2 +2914,2 @@
-                height = (D_8011C138[i].rise / 16) * elapsed;
-                radial = (D_8011C138[i].radius / 16) * elapsed;
+                height = (D_8011C138[i].rise / 16) * (u32)r->fCC;
+                radial = (D_8011C138[i].radius / 16) * (u32)r->fCC;
@@ -2923,4 +2917,5 @@
-                u32 delta = elapsed - base;
-                s16 d = delta;
-                red = 0x60 - d * 6;
-                green = -0x20 - d * 14;
+                /* The colour ramp uses the signed low half of the elapsed time. */
+                s16 phase = (u32)r->fCC - D_8011C138[i].start; /* NEEDED (formlint): s16 to s32: 30 lines, size 764 to 760 B. */
+
+                red = 0x60 - phase * 6;
+                green = -0x20 - phase * 14;
@@ -2929,10 +2924,12 @@
-                height = base * (D_8011C138[i].rise / 16);
-                radial = base * (D_8011C138[i].radius / 16);
-                height += delta * (D_8011C138[i].rise / 32);
-                radial += delta * (D_8011C138[i].radius / 32);
-            }
-            v.vx = r->pos.x + ((rsin(angle) * (s16)radial) >> 12);
-            v.vz = r->pos.z + ((rcos(angle) * (s16)radial) >> 12);
-            v.vy = r->pos.y + height;
-            packet[1] = ((blue & 0xff) << 16) | ((green & 0xff) << 8) | 0x2e000000 | (red & 0xff);
-            packet[2] = ((u32)(u16)v.vy << 16) + v.vx;
+                height = D_8011C138[i].start * (D_8011C138[i].rise / 16);
+                radial = D_8011C138[i].start * (D_8011C138[i].radius / 16);
+                height += phase * (D_8011C138[i].rise / 32);
+                radial += phase * (D_8011C138[i].radius / 32);
+            }
+            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
+            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
+            point.vy = r->pos.y + height;
+            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
+            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
+            packet[4] = point.vz;
+            packet[3] = 0x3d482040;
@@ -2941 +2937,0 @@
-            packet[3] = 0x3d482040;
@@ -2945,3 +2941,2 @@
-            packet[4] = v.vz;
-        }
-        if (r->fCC == D_8011C138[i].start + 16)
+        }
+        if (r->fCC == D_8011C138[i].start + 16) {
@@ -2948,0 +2944 @@
+        }
```
