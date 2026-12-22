# Stage FUNCTIONAL pass 8, measured C variants

Figures give differing linked lines, score and built/expected bytes. Full compares the entire NON_MATCHING unit. Normal enables only the target in its ordinary unit. Default patches are against the working source at trial time. A patch naming a predecessor applies to that preceding variant of the same function. All patches are our C source.

## logo/main_80011A64 / Logo_fade_setup

### fade-byte-pair

Coalesce only two named adjacent bytes at the aligned scene or fade address. The two higher bytes of each original word still lack an object. Full 8/620, 488/480 B. Normal 8/620, 488/480 B.

Patch from working source.

```diff
--- src/logo/main_80011A64.c
+++ src/logo/main_80011A64.c
@@ -3,2 +3,3 @@
 #include "common.h"
+#include "ps1ops.h"
 #include "memmap.h"
@@ -189,4 +190,3 @@
     Logo_scene_step = 0;
-    Logo_fade_level = 0;
-    Logo_fade_hold = 0;
+    PS1_SET_BYTE_PAIR(Logo_fade_level, Logo_fade_hold, 0, 0);
     rect.x = 0;
```

### scene-byte-pair

Coalesce only two named adjacent bytes at the aligned scene or fade address. The two higher bytes of each original word still lack an object. Full 7/615, 488/480 B. Normal 7/615, 488/480 B.

Patch from working source.

```diff
--- src/logo/main_80011A64.c
+++ src/logo/main_80011A64.c
@@ -3,2 +3,3 @@
 #include "common.h"
+#include "ps1ops.h"
 #include "memmap.h"
@@ -187,4 +188,3 @@

-    Logo_scene = 2;
-    Logo_scene_step = 0;
+    PS1_SET_BYTE_PAIR(Logo_scene, Logo_scene_step, 2, 0);
     Logo_fade_level = 0;
```

### two-byte-pairs

Coalesce only two named adjacent bytes at the aligned scene or fade address. The two higher bytes of each original word still lack an object. Full 2/400, 480/480 B. Normal 2/400, 480/480 B.

Patch from scene-byte-pair.

```diff
--- src/logo/main_80011A64.c
+++ src/logo/main_80011A64.c
@@ -189,4 +189,3 @@
     PS1_SET_BYTE_PAIR(Logo_scene, Logo_scene_step, 2, 0);
-    Logo_fade_level = 0;
-    Logo_fade_hold = 0;
+    PS1_SET_BYTE_PAIR(Logo_fade_level, Logo_fade_hold, 0, 0);
     rect.x = 0;
```

## shl_05/text / Shl05_initialize_shot

### argument-helper

Preserve the signed selector and translate the displaced address; examine the GCC frame and the scale load across x/y/z stores. Full 44/1835, 620/616 B. Normal 44/1835, 620/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -80,2 +80,5 @@
 PS1_LAYOUT(Shl05Motion, 0x44);
+static inline s16 Shl05_shot_scale(s32 level) {
+    return *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + level * 8);
+}
 void Shl05_initialize_shot(StgRec *shot) {
@@ -108,5 +111,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * Shl05_shot_scale(((s8 *)(PL_WORK *)D_800B51B0)[0x51E])) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * Shl05_shot_scale(((s8 *)(PL_WORK *)D_800B51B0)[0x51E])) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * Shl05_shot_scale(((s8 *)(PL_WORK *)D_800B51B0)[0x51E])) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### axis-address

Read a translated tuning row via its declared stride. Vary the lifetime of the selector, address or sampled scale and inspect whether it removes the excess 16 frame bytes. Full 30/1172, 616/616 B. Normal 30/1172, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,2 +85,3 @@
     VECTOR velocity;
+    u32 row;
     MATRIX matrix;
@@ -109,5 +110,8 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    row = PS1_A(D_80089C6C) + D_800B56CE[0] * (s32)sizeof(Shl05Tuning);
+    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, row)->scale) >> 4; /* PS1-layout: signed player index */
+    row = PS1_A(D_80089C6C) + D_800B56CE[0] * (s32)sizeof(Shl05Tuning);
+    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, row)->scale) >> 4; /* PS1-layout: signed player index */
+    row = PS1_A(D_80089C6C) + D_800B56CE[0] * (s32)sizeof(Shl05Tuning);
+    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, row)->scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### axis-offset

Read a translated tuning row via its declared stride. Vary the lifetime of the selector, address or sampled scale and inspect whether it removes the excess 16 frame bytes. Full 22/1114, 616/616 B. Normal 22/1114, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,2 +85,3 @@
     VECTOR velocity;
+    s32 row;
     MATRIX matrix;
@@ -109,5 +110,8 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    row = D_800B56CE[0] * (s32)sizeof(Shl05Tuning);
+    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + row)->scale) >> 4; /* PS1-layout: signed player index */
+    row = D_800B56CE[0] * (s32)sizeof(Shl05Tuning);
+    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + row)->scale) >> 4; /* PS1-layout: signed player index */
+    row = D_800B56CE[0] * (s32)sizeof(Shl05Tuning);
+    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + row)->scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### axis-selector

Read a translated tuning row via its declared stride. Vary the lifetime of the selector, address or sampled scale and inspect whether it removes the excess 16 frame bytes. Full 31/1528, 616/616 B. Normal 31/1528, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,2 +85,3 @@
     VECTOR velocity;
+    s32 row;
     MATRIX matrix;
@@ -109,5 +110,8 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    row = D_800B56CE[0];
+    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + row * (s32)sizeof(Shl05Tuning))->scale) >> 4; /* PS1-layout: signed player index */
+    row = D_800B56CE[0];
+    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + row * (s32)sizeof(Shl05Tuning))->scale) >> 4; /* PS1-layout: signed player index */
+    row = D_800B56CE[0];
+    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + row * (s32)sizeof(Shl05Tuning))->scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### column-window

Address the full signed-selector window in RAM or change the lifetime of the scale product and geometry workspace to test the sixteen unused save-area bytes. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -80,2 +80,4 @@
 PS1_LAYOUT(Shl05Motion, 0x44);
+extern s8 D_800B56CE[];
+typedef struct { s16 scale; s16 tail[3]; } Shl05ScaleRow;
 void Shl05_initialize_shot(StgRec *shot) {
@@ -108,5 +110,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * PS1_P(Shl05ScaleRow, PS1_A(&D_80089C6C[0].scale) - 128 * sizeof(Shl05ScaleRow))[D_800B56CE[0] + 128].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * PS1_P(Shl05ScaleRow, PS1_A(&D_80089C6C[0].scale) - 128 * sizeof(Shl05ScaleRow))[D_800B56CE[0] + 128].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * PS1_P(Shl05ScaleRow, PS1_A(&D_80089C6C[0].scale) - 128 * sizeof(Shl05ScaleRow))[D_800B56CE[0] + 128].scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### direct-size

Read a translated tuning row via its declared stride. Vary the lifetime of the selector, address or sampled scale and inspect whether it removes the excess 16 frame bytes. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -109,5 +109,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * (s32)sizeof(Shl05Tuning))->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * (s32)sizeof(Shl05Tuning))->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * (s32)sizeof(Shl05Tuning))->scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### field-signed-offset

Preserve the signed selector and translate the displaced address; examine the GCC frame and the scale load across x/y/z stores. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -108,5 +108,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * *PS1_P(s16, PS1_A(D_80089C6C) + ((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * sizeof(Shl05Tuning) + 4)) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * *PS1_P(s16, PS1_A(D_80089C6C) + ((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * sizeof(Shl05Tuning) + 4)) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * *PS1_P(s16, PS1_A(D_80089C6C) + ((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * sizeof(Shl05Tuning) + 4)) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### input-control

Preserve the signed selector and translate the displaced address; examine the GCC frame and the scale load across x/y/z stores. Full 0/0, 616/616 B. Normal 0/0, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -108,5 +108,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale /* control */) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale /* control */) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale /* control */) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### load-helper

Preserve the signed selector and translate the displaced address; examine the GCC frame and the scale load across x/y/z stores. Full 46/1700, 624/616 B. Normal 46/1700, 624/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -80,2 +80,5 @@
 PS1_LAYOUT(Shl05Motion, 0x44);
+static inline s16 Shl05_shot_scale(void) {
+    return *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + ((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * 8);
+}
 void Shl05_initialize_shot(StgRec *shot) {
@@ -108,5 +111,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * Shl05_shot_scale()) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * Shl05_shot_scale()) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * Shl05_shot_scale()) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### matrix-work

Address the full signed-selector window in RAM or change the lifetime of the scale product and geometry workspace to test the sixteen unused save-area bytes. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -80,10 +80,8 @@
 PS1_LAYOUT(Shl05Motion, 0x44);
+extern s8 D_800B56CE[];
 void Shl05_initialize_shot(StgRec *shot) {
-    SVECTOR direction;
-    SVECTOR rotation;
-    VECTOR velocity;
-    MATRIX matrix;
-
-    PS1_RESIDUE(rotation.pad);
-    PS1_RESIDUE(direction.pad);
+    struct { SVECTOR direction, rotation; VECTOR velocity; MATRIX matrix; } work;
+
+    PS1_RESIDUE(work.rotation.pad);
+    PS1_RESIDUE(work.direction.pad);
     Nearobj_mask_clear(shot->f0C);
@@ -97,16 +95,16 @@
     shot->f06 |= 0x20;
-    rotation.vx = Camera_get_shot_pitch();
-    rotation.vy = shot->f64 & 0xFFF;
-    rotation.vz = 0;
-    RotMatrixYXZ(&rotation, &matrix);
-    direction.vx = 0;
-    direction.vy = 0;
-    direction.vz = -0x1000;
-    ApplyMatrix(&matrix, &direction, &velocity);
-    direction.vx = velocity.vx;
-    direction.vy = velocity.vy;
-    direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    work.rotation.vx = Camera_get_shot_pitch();
+    work.rotation.vy = shot->f64 & 0xFFF;
+    work.rotation.vz = 0;
+    RotMatrixYXZ(&work.rotation, &work.matrix);
+    work.direction.vx = 0;
+    work.direction.vy = 0;
+    work.direction.vz = -0x1000;
+    ApplyMatrix(&work.matrix, &work.direction, &work.velocity);
+    work.direction.vx = work.velocity.vx;
+    work.direction.vy = work.velocity.vy;
+    work.direction.vz = work.velocity.vz;
+    shot->f44 = (work.direction.vx * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8)) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (work.direction.vy * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8)) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (work.direction.vz * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8)) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### named-player-byte

Preserve the signed selector and translate the displaced address; examine the GCC frame and the scale load across x/y/z stores. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -80,2 +80,3 @@
 PS1_LAYOUT(Shl05Motion, 0x44);
+extern s8 D_800B56CE[];
 void Shl05_initialize_shot(StgRec *shot) {
@@ -108,5 +109,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8)) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8)) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8)) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### named-table-row

Preserve the signed selector and translate the displaced address; examine the GCC frame and the scale load across x/y/z stores. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from named-player-byte.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -109,5 +109,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8)) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8)) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8)) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### offset

Read a translated tuning row via its declared stride. Vary the lifetime of the selector, address or sampled scale and inspect whether it removes the excess 16 frame bytes. Full 36/1449, 596/616 B. Normal 36/1449, 596/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,2 +85,3 @@
     VECTOR velocity;
+    s32 row_offset;
     MATRIX matrix;
@@ -109,5 +110,6 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    row_offset = D_800B56CE[0] * (s32)sizeof(Shl05Tuning);
+    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + row_offset)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + row_offset)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + row_offset)->scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### output-120-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 15/90, 616/616 B. Normal 15/90, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -81,63 +81,68 @@
 extern s8 D_800B56CE[];
-void Shl05_initialize_shot(StgRec *shot) {
-    SVECTOR direction;
-    SVECTOR rotation;
-    VECTOR velocity;
-    MATRIX matrix;
-
-    PS1_RESIDUE(rotation.pad);
-    PS1_RESIDUE(direction.pad);
-    Nearobj_mask_clear(shot->f0C);
-    STG_REWRITE_FLAGS(shot->f00);
-    shot->f09 = 0;
-    shot->f0B = 0;
-    shot->state = 0;
-    shot->f0E = 0;
-    shot->fC4 = 0;
-    PS1_SET_HALF_BYTE_BYTE(shot->fC8, shot->fCA, shot->fCB, 0, 0, 0);
-    shot->f06 |= 0x20;
-    rotation.vx = Camera_get_shot_pitch();
-    rotation.vy = shot->f64 & 0xFFF;
-    rotation.vz = 0;
-    RotMatrixYXZ(&rotation, &matrix);
-    direction.vx = 0;
-    direction.vy = 0;
-    direction.vz = -0x1000;
-    ApplyMatrix(&matrix, &direction, &velocity);
-    direction.vx = velocity.vx;
-    direction.vy = velocity.vy;
-    direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f4C = 0;
-    shot->f50 = 0;
-    shot->f7C = 0;
-    shot->f88 = 0x3D48000E;
-    shot->f8C = 0x2C808080;
-    shot->f4E = 0x200;
-    func_80030150(((Shl05Motion *)shot)->fix.values, ((Shl05Motion *)shot)->pos.values);
-    ((Shl05Motion *)shot)->previous_fix.point.x = (s32)((u32)((Shl05Motion *)shot)->fix.point.x - ((u32)(s32)shot->f44 << 10));
-    ((Shl05Motion *)shot)->previous_fix.point.y = ((Shl05Motion *)shot)->fix.point.y;
-    ((Shl05Motion *)shot)->previous_fix.point.z = (s32)((u32)((Shl05Motion *)shot)->fix.point.z - ((u32)(s32)shot->f48 << 10));
-    func_80030150(((Shl05Motion *)shot)->previous_fix.values, ((Shl05Motion *)shot)->previous_pos.values);
-    shot->f78 = (s32)PS1_A(D_800D95B0);
-    ((StgDisp *)shot)->f96 = Shl05_display_size_pairs[0]; /* PS1-layout */
-    ((StgDisp *)shot)->f97 = Shl05_display_heights[0]; /* PS1-layout */
-    ((StgDisp *)shot)->f98 = 0x18;
-    shot->f00 |= 2;
-    shot->f74 = 1;
-    Shl05_update_distance_value(shot);
-    ((StgDisp *)shot)->f90 = shot->pos.x;
-    ((StgDisp *)shot)->f92 = shot->pos.y - 8;
-    ((StgDisp *)shot)->f94 = shot->pos.z;
-    shot->f0E &= 0xFB;
-    shot->f08++;
-    func_8001A050(0x127, &shot->pos);
-    /* NEEDED: the asm tests only the low halfword of the result (sll 16); without the (s16): 3 differing lines, 616 -> 612 B (formlint) */
-    if ((s16)Shl05_resolve_shot_contact(shot) != 0) {
-        shot->f08 = 3;
-        shot->f0D = 0;
-    }
-}
+void Shl05_initialize_shot(StgRec *shot)
+{
+  SVECTOR direction;
+  SVECTOR rotation;
+  VECTOR velocity;
+  int new_var;
+  MATRIX matrix;
+  (void) 0;
+  (void) 0;
+  Nearobj_mask_clear(shot->f0C);
+  shot->f00 = shot->f00;
+  shot->f09 = 0;
+  shot->f0B = 0;
+  shot->state = 0;
+  shot->f0E = 0;
+  shot->fC4 = 0;
+  *((u32 *) (&shot->fC8)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+  shot->f06 |= 0x20;
+  rotation.vx = Camera_get_shot_pitch();
+  rotation.vy = shot->f64 & 0xFFF;
+  rotation.vz = 0;
+  RotMatrixYXZ(&rotation, &matrix);
+  direction.vx = 0;
+  direction.vy = 0;
+  direction.vz = -0x1000;
+  ApplyMatrix(&matrix, &direction, &velocity);
+  direction.vx = velocity.vx;
+  direction.vy = velocity.vy;
+  direction.vz = velocity.vz;
+  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  new_var = 8;
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
+  shot->f4C = 0;
+  shot->f50 = 0;
+  shot->f7C = 0;
+  shot->f88 = 0x3D48000E;
+  shot->f8C = 0x2C808080;
+  shot->f4E = 0x200;
+  func_80030150(((Shl05Motion *) shot)->fix.values, ((Shl05Motion *) shot)->pos.values);
+  ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
+  ((Shl05Motion *) shot)->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
+  ((Shl05Motion *) shot)->previous_fix.point.z = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.z) - (((u32) ((s32) shot->f48)) << 10));
+  func_80030150(((Shl05Motion *) shot)->previous_fix.values, ((Shl05Motion *) shot)->previous_pos.values);
+  shot->f78 = (s32) ((u32) D_800D95B0);
+  ((StgDisp *) shot)->f96 = Shl05_display_size_pairs[0];
+  ((StgDisp *) shot)->f97 = Shl05_display_heights[0];
+  ((StgDisp *) shot)->f98 = 0x18;
+  shot->f00 |= 2;
+  shot->f74 = 1;
+  Shl05_update_distance_value(shot);
+  ((StgDisp *) shot)->f90 = shot->pos.x;
+  ((StgDisp *) shot)->f92 = shot->pos.y - new_var;
+  (*((StgDisp *) shot)).f94 = shot->pos.z;
+  shot->f0E &= 0xFB;
+  shot->f08++;
+  func_8001A050(0x127, &shot->pos);
+  if (((s16) Shl05_resolve_shot_contact(shot)) != 0)
+  {
+    shot->f08 = 3;
+    shot->f0D = 0;
+  }
+}
+
+s32 Shl05_resolve_shot_contact(StgRec *rec);
+void Shl05_update_distance_value(StgRec *rec);
 #else
```

### output-122-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 13/92, 616/616 B. Normal 13/92, 616/616 B.

Patch from output-120-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -84,6 +84,5 @@
   SVECTOR direction;
-  SVECTOR rotation;
+  SVECTOR new_var2[2];
   VECTOR velocity;
-  int new_var;
-  MATRIX matrix;
+  MATRIX *new_var;
   (void) 0;
@@ -99,6 +98,6 @@
   shot->f06 |= 0x20;
-  rotation.vx = Camera_get_shot_pitch();
-  rotation.vy = shot->f64 & 0xFFF;
-  rotation.vz = 0;
-  RotMatrixYXZ(&rotation, &matrix);
+  new_var2[0].vx = Camera_get_shot_pitch();
+  new_var2[0].vy = shot->f64 & 0xFFF;
+  new_var2[0].vz = 0;
+  RotMatrixYXZ(&new_var2[0], &new_var2[1]);
   direction.vx = 0;
@@ -106,3 +105,3 @@
   direction.vz = -0x1000;
-  ApplyMatrix(&matrix, &direction, &velocity);
+  ApplyMatrix(new_var = &new_var2[1], &direction, &velocity);
   direction.vx = velocity.vx;
@@ -110,6 +109,5 @@
   direction.vz = velocity.vz;
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
   shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  new_var = 8;
-  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
   shot->f4C = 0;
@@ -122,3 +120,3 @@
   ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
-  ((Shl05Motion *) shot)->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
+  (&((Shl05Motion *) shot)->previous_fix)->point.y = ((Shl05Motion *) shot)->fix.point.y;
   ((Shl05Motion *) shot)->previous_fix.point.z = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.z) - (((u32) ((s32) shot->f48)) << 10));
@@ -133,4 +131,4 @@
   ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y - new_var;
-  (*((StgDisp *) shot)).f94 = shot->pos.z;
+  ((StgDisp *) shot)->f92 = shot->pos.y - 8;
+  ((StgDisp *) shot)->f94 = shot->pos.z;
   shot->f0E &= 0xFB;
```

### output-128-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 13/98, 616/616 B. Normal 13/98, 616/616 B.

Patch from output-122-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -83,6 +83,4 @@
 {
-  SVECTOR direction;
-  SVECTOR new_var2[2];
-  VECTOR velocity;
-  MATRIX *new_var;
+  SVECTOR new_var[2];
+  VECTOR new_var2[2];
   (void) 0;
@@ -98,16 +96,16 @@
   shot->f06 |= 0x20;
-  new_var2[0].vx = Camera_get_shot_pitch();
-  new_var2[0].vy = shot->f64 & 0xFFF;
-  new_var2[0].vz = 0;
-  RotMatrixYXZ(&new_var2[0], &new_var2[1]);
-  direction.vx = 0;
-  direction.vy = 0;
-  direction.vz = -0x1000;
-  ApplyMatrix(new_var = &new_var2[1], &direction, &velocity);
-  direction.vx = velocity.vx;
-  direction.vy = velocity.vy;
-  direction.vz = velocity.vz;
-  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  new_var[0].vx = Camera_get_shot_pitch();
+  new_var[0].vy = shot->f64 & 0xFFF;
+  new_var[0].vz = 0;
+  RotMatrixYXZ(&new_var[0], &new_var2[1]);
+  new_var[1].vx = 0;
+  new_var[1].vy = 0;
+  new_var[1].vz = -0x1000;
+  ApplyMatrix(&new_var2[1], &new_var[1], &new_var2[0]);
+  new_var[1].vx = new_var2[0].vx;
+  new_var[1].vy = new_var2[0].vy;
+  new_var[1].vz = new_var2[0].vz;
+  shot->f44 = (new_var[1].vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f46 = (new_var[1].vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f48 = (new_var[1].vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
   shot->f4C = 0;
@@ -120,3 +118,3 @@
   ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
-  (&((Shl05Motion *) shot)->previous_fix)->point.y = ((Shl05Motion *) shot)->fix.point.y;
+  ((Shl05Motion *) shot)->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
   ((Shl05Motion *) shot)->previous_fix.point.z = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.z) - (((u32) ((s32) shot->f48)) << 10));
```

### output-136-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 17/106, 616/616 B. Normal 17/106, 616/616 B.

Patch from output-128-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -83,4 +83,6 @@
 {
-  SVECTOR new_var[2];
-  VECTOR new_var2[2];
+  SVECTOR direction;
+  SVECTOR new_var2[2];
+  VECTOR velocity;
+  s16 (*new_var)[4];
   (void) 0;
@@ -96,16 +98,16 @@
   shot->f06 |= 0x20;
-  new_var[0].vx = Camera_get_shot_pitch();
-  new_var[0].vy = shot->f64 & 0xFFF;
-  new_var[0].vz = 0;
-  RotMatrixYXZ(&new_var[0], &new_var2[1]);
-  new_var[1].vx = 0;
-  new_var[1].vy = 0;
-  new_var[1].vz = -0x1000;
-  ApplyMatrix(&new_var2[1], &new_var[1], &new_var2[0]);
-  new_var[1].vx = new_var2[0].vx;
-  new_var[1].vy = new_var2[0].vy;
-  new_var[1].vz = new_var2[0].vz;
-  shot->f44 = (new_var[1].vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f46 = (new_var[1].vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f48 = (new_var[1].vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  new_var2[0].vx = Camera_get_shot_pitch();
+  new_var2[0].vy = shot->f64 & 0xFFF;
+  new_var2[0].vz = 0;
+  RotMatrixYXZ(&new_var2[0], &new_var2[1]);
+  direction.vx = 0;
+  direction.vy = 0;
+  direction.vz = -0x1000;
+  ApplyMatrix(&new_var2[1], &direction, &velocity);
+  direction.vx = velocity.vx;
+  direction.vy = velocity.vy;
+  direction.vz = velocity.vz;
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
   shot->f4C = 0;
@@ -116,3 +118,4 @@
   shot->f4E = 0x200;
-  func_80030150(((Shl05Motion *) shot)->fix.values, ((Shl05Motion *) shot)->pos.values);
+  new_var = &((Shl05Motion *) shot)->pos.values;
+  func_80030150(((Shl05Motion *) shot)->fix.values, *new_var);
   ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
```

### output-136-2

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 5/106, 616/616 B. Normal 5/106, 616/616 B.

Patch from output-136-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -83,6 +83,8 @@
 {
+  Shl05Motion *new_var;
+  int new_var2;
   SVECTOR direction;
-  SVECTOR new_var2[2];
+  SVECTOR rotation;
+  MATRIX matrix;
   VECTOR velocity;
-  s16 (*new_var)[4];
   (void) 0;
@@ -98,6 +100,6 @@
   shot->f06 |= 0x20;
-  new_var2[0].vx = Camera_get_shot_pitch();
-  new_var2[0].vy = shot->f64 & 0xFFF;
-  new_var2[0].vz = 0;
-  RotMatrixYXZ(&new_var2[0], &new_var2[1]);
+  rotation.vx = Camera_get_shot_pitch();
+  rotation.vy = shot->f64 & 0xFFF;
+  rotation.vz = 0;
+  RotMatrixYXZ(&rotation, &matrix);
   direction.vx = 0;
@@ -105,9 +107,10 @@
   direction.vz = -0x1000;
-  ApplyMatrix(&new_var2[1], &direction, &velocity);
+  ApplyMatrix(&matrix, &direction, &velocity);
   direction.vx = velocity.vx;
   direction.vy = velocity.vy;
+  new_var2 = 8;
   direction.vz = velocity.vz;
-  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var2)))->scale) >> 4;
+  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var2)))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var2)))->scale) >> 4;
   shot->f4C = 0;
@@ -117,9 +120,9 @@
   shot->f8C = 0x2C808080;
+  new_var = (Shl05Motion *) shot;
   shot->f4E = 0x200;
-  new_var = &((Shl05Motion *) shot)->pos.values;
-  func_80030150(((Shl05Motion *) shot)->fix.values, *new_var);
-  ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
-  ((Shl05Motion *) shot)->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
-  ((Shl05Motion *) shot)->previous_fix.point.z = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.z) - (((u32) ((s32) shot->f48)) << 10));
-  func_80030150(((Shl05Motion *) shot)->previous_fix.values, ((Shl05Motion *) shot)->previous_pos.values);
+  func_80030150(((Shl05Motion *) shot)->fix.values, new_var->pos.values);
+  new_var->previous_fix.point.x = (s32) (((u32) new_var->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
+  new_var->previous_fix.point.y = new_var->fix.point.y;
+  new_var->previous_fix.point.z = (s32) (((u32) new_var->fix.point.z) - (((u32) ((s32) shot->f48)) << 10));
+  func_80030150(new_var->previous_fix.values, new_var->previous_pos.values);
   shot->f78 = (s32) ((u32) D_800D95B0);
@@ -132,3 +135,3 @@
   ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y - 8;
+  ((StgDisp *) shot)->f92 = shot->pos.y - new_var2;
   ((StgDisp *) shot)->f94 = shot->pos.z;
```

### output-30-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 0/0, 616/616 B. Normal 0/0, 616/616 B.

Patch from output-136-2.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -83,8 +83,7 @@
 {
-  Shl05Motion *new_var;
-  int new_var2;
   SVECTOR direction;
   SVECTOR rotation;
+  VECTOR velocity;
+  short new_var;
   MATRIX matrix;
-  VECTOR velocity;
   (void) 0;
@@ -110,7 +109,7 @@
   direction.vy = velocity.vy;
-  new_var2 = 8;
   direction.vz = velocity.vz;
-  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var2)))->scale) >> 4;
-  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var2)))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var2)))->scale) >> 4;
+  new_var = 8;
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
+  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
   shot->f4C = 0;
@@ -120,9 +119,8 @@
   shot->f8C = 0x2C808080;
-  new_var = (Shl05Motion *) shot;
   shot->f4E = 0x200;
-  func_80030150(((Shl05Motion *) shot)->fix.values, new_var->pos.values);
-  new_var->previous_fix.point.x = (s32) (((u32) new_var->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
-  new_var->previous_fix.point.y = new_var->fix.point.y;
-  new_var->previous_fix.point.z = (s32) (((u32) new_var->fix.point.z) - (((u32) ((s32) shot->f48)) << 10));
-  func_80030150(new_var->previous_fix.values, new_var->previous_pos.values);
+  func_80030150(((Shl05Motion *) shot)->fix.values, ((Shl05Motion *) shot)->pos.values);
+  ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
+  ((Shl05Motion *) shot)->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
+  ((Shl05Motion *) shot)->previous_fix.point.z = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.z) - (((u32) ((s32) shot->f48)) << 10));
+  func_80030150(((Shl05Motion *) shot)->previous_fix.values, ((Shl05Motion *) shot)->previous_pos.values);
   shot->f78 = (s32) ((u32) D_800D95B0);
@@ -135,3 +133,3 @@
   ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y - new_var2;
+  ((StgDisp *) shot)->f92 = shot->pos.y - 8;
   ((StgDisp *) shot)->f94 = shot->pos.z;
```

### output-35-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 1/5, 616/616 B. Normal 1/5, 616/616 B.

Patch from output-30-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -86,3 +86,3 @@
   VECTOR velocity;
-  short new_var;
+  int new_var;
   MATRIX matrix;
@@ -109,7 +109,7 @@
   direction.vy = velocity.vy;
+  new_var = 8;
   direction.vz = velocity.vz;
-  new_var = 8;
   shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
   shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (D_80089C6C + (D_800B56CE[0] * new_var)))->scale) >> 4;
   shot->f4C = 0;
@@ -133,3 +133,3 @@
   ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y - 8;
+  ((StgDisp *) shot)->f92 = shot->pos.y - new_var;
   ((StgDisp *) shot)->f94 = shot->pos.z;
```

### output-40-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 2/10, 616/616 B. Normal 2/10, 616/616 B.

Patch from output-35-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,4 +85,5 @@
   SVECTOR rotation;
+  int new_var;
   VECTOR velocity;
-  int new_var;
+  int new_var2;
   MATRIX matrix;
@@ -98,2 +99,3 @@
   *((u32 *) (&shot->fC8)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+  new_var2 = 8;
   shot->f06 |= 0x20;
@@ -109,10 +111,9 @@
   direction.vy = velocity.vy;
-  new_var = 8;
+  new_var = 0;
   direction.vz = velocity.vz;
-  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
-  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (D_80089C6C + (D_800B56CE[0] * new_var)))->scale) >> 4;
-  shot->f4C = 0;
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var2)))->scale) >> 4;
+  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var2)))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f7C = (shot->f4C = 0);
   shot->f50 = 0;
-  shot->f7C = 0;
   shot->f88 = 0x3D48000E;
@@ -121,3 +122,3 @@
   func_80030150(((Shl05Motion *) shot)->fix.values, ((Shl05Motion *) shot)->pos.values);
-  ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
+  ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - ((((u32) ((s32) shot->f44)) << 5) << 5));
   ((Shl05Motion *) shot)->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
@@ -133,3 +134,3 @@
   ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y - new_var;
+  ((StgDisp *) shot)->f92 = shot->pos.y - 8;
   ((StgDisp *) shot)->f94 = shot->pos.z;
@@ -138,3 +139,3 @@
   func_8001A050(0x127, &shot->pos);
-  if (((s16) Shl05_resolve_shot_contact(shot)) != 0)
+  if (((s16) Shl05_resolve_shot_contact(shot)) != new_var)
   {
```

### output-44-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 4/14, 616/616 B. Normal 4/14, 616/616 B.

Patch from output-40-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -83,8 +83,9 @@
 {
+  VECTOR *new_var2;
   SVECTOR direction;
   SVECTOR rotation;
-  int new_var;
+  int new_var3;
   VECTOR velocity;
-  int new_var2;
   MATRIX matrix;
+  MATRIX *new_var;
   (void) 0;
@@ -99,3 +100,3 @@
   *((u32 *) (&shot->fC8)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
-  new_var2 = 8;
+  new_var = &matrix;
   shot->f06 |= 0x20;
@@ -104,3 +105,4 @@
   rotation.vz = 0;
-  RotMatrixYXZ(&rotation, &matrix);
+  RotMatrixYXZ(&rotation, new_var);
+  new_var2 = &velocity;
   direction.vx = 0;
@@ -108,12 +110,13 @@
   direction.vz = -0x1000;
-  ApplyMatrix(&matrix, &direction, &velocity);
+  ApplyMatrix(new_var, &direction, new_var2);
   direction.vx = velocity.vx;
+  new_var3 = 8;
   direction.vy = velocity.vy;
-  new_var = 0;
   direction.vz = velocity.vz;
-  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var2)))->scale) >> 4;
-  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var2)))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f7C = (shot->f4C = 0);
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var3)))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var3)))->scale) >> 4;
+  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var3)))->scale) >> 4;
+  shot->f4C = 0;
   shot->f50 = 0;
+  shot->f7C = 0;
   shot->f88 = 0x3D48000E;
@@ -122,3 +125,3 @@
   func_80030150(((Shl05Motion *) shot)->fix.values, ((Shl05Motion *) shot)->pos.values);
-  ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - ((((u32) ((s32) shot->f44)) << 5) << 5));
+  ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
   ((Shl05Motion *) shot)->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
@@ -130,3 +133,3 @@
   ((StgDisp *) shot)->f98 = 0x18;
-  shot->f00 |= 2;
+  shot->f00 = shot->f00 | 2;
   shot->f74 = 1;
@@ -134,3 +137,3 @@
   ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y - 8;
+  ((StgDisp *) shot)->f92 = shot->pos.y - new_var3;
   ((StgDisp *) shot)->f94 = shot->pos.z;
@@ -139,3 +142,3 @@
   func_8001A050(0x127, &shot->pos);
-  if (((s16) Shl05_resolve_shot_contact(shot)) != new_var)
+  if (((s16) Shl05_resolve_shot_contact(shot)) != 0)
   {
```

### output-45-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 3/15, 616/616 B. Normal 3/15, 616/616 B.

Patch from output-44-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -83,9 +83,7 @@
 {
-  VECTOR *new_var2;
+  int new_var;
   SVECTOR direction;
   SVECTOR rotation;
-  int new_var3;
   VECTOR velocity;
   MATRIX matrix;
-  MATRIX *new_var;
   (void) 0;
@@ -94,5 +92,4 @@
   shot->f00 = shot->f00;
-  shot->f09 = 0;
+  shot->f09 = (shot->state = 0);
   shot->f0B = 0;
-  shot->state = 0;
   shot->f0E = 0;
@@ -100,3 +97,2 @@
   *((u32 *) (&shot->fC8)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
-  new_var = &matrix;
   shot->f06 |= 0x20;
@@ -105,4 +101,3 @@
   rotation.vz = 0;
-  RotMatrixYXZ(&rotation, new_var);
-  new_var2 = &velocity;
+  RotMatrixYXZ(&rotation, &matrix);
   direction.vx = 0;
@@ -110,10 +105,10 @@
   direction.vz = -0x1000;
-  ApplyMatrix(new_var, &direction, new_var2);
+  ApplyMatrix(&matrix, &direction, &velocity);
   direction.vx = velocity.vx;
-  new_var3 = 8;
   direction.vy = velocity.vy;
   direction.vz = velocity.vz;
-  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var3)))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var3)))->scale) >> 4;
-  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var3)))->scale) >> 4;
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  new_var = 8;
+  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
   shot->f4C = 0;
@@ -133,3 +128,3 @@
   ((StgDisp *) shot)->f98 = 0x18;
-  shot->f00 = shot->f00 | 2;
+  shot->f00 |= 2;
   shot->f74 = 1;
@@ -137,3 +132,4 @@
   ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y - new_var3;
+  ((StgDisp *) shot)->f92 = shot->pos.y;
+  ((StgDisp *) shot)->f92 = ((StgDisp *) shot)->f92 - 8;
   ((StgDisp *) shot)->f94 = shot->pos.z;
```

### output-45-2

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 3/15, 616/616 B. Normal 3/15, 616/616 B.

Patch from output-45-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -83,4 +83,5 @@
 {
+  SVECTOR direction;
   int new_var;
-  SVECTOR direction;
+  s32 *new_var2;
   SVECTOR rotation;
@@ -88,2 +89,3 @@
   MATRIX matrix;
+  Shl05Motion *new_var3;
   (void) 0;
@@ -92,4 +94,5 @@
   shot->f00 = shot->f00;
-  shot->f09 = (shot->state = 0);
+  shot->f09 = 0;
   shot->f0B = 0;
+  shot->state = 0;
   shot->f0E = 0;
@@ -109,17 +112,17 @@
   direction.vz = velocity.vz;
-  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
   new_var = 8;
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
   shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
-  shot->f4C = 0;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f4C = (shot->f7C = 0);
   shot->f50 = 0;
-  shot->f7C = 0;
   shot->f88 = 0x3D48000E;
+  new_var2 = ((Shl05Motion *) shot)->previous_fix.values;
   shot->f8C = 0x2C808080;
   shot->f4E = 0x200;
-  func_80030150(((Shl05Motion *) shot)->fix.values, ((Shl05Motion *) shot)->pos.values);
-  ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
-  ((Shl05Motion *) shot)->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
+  func_80030150(((Shl05Motion *) shot)->fix.values, (new_var3 = (Shl05Motion *) shot)->pos.values);
+  new_var3->previous_fix.point.x = (s32) (((u32) new_var3->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
+  new_var3->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
   ((Shl05Motion *) shot)->previous_fix.point.z = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.z) - (((u32) ((s32) shot->f48)) << 10));
-  func_80030150(((Shl05Motion *) shot)->previous_fix.values, ((Shl05Motion *) shot)->previous_pos.values);
+  func_80030150(new_var2, ((Shl05Motion *) shot)->previous_pos.values);
   shot->f78 = (s32) ((u32) D_800D95B0);
@@ -132,4 +135,3 @@
   ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y;
-  ((StgDisp *) shot)->f92 = ((StgDisp *) shot)->f92 - 8;
+  ((StgDisp *) shot)->f92 = shot->pos.y - new_var;
   ((StgDisp *) shot)->f94 = shot->pos.z;
```

### output-60-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 6/30, 616/616 B. Normal 6/30, 616/616 B.

Patch from output-45-2.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -84,8 +84,7 @@
   SVECTOR direction;
-  int new_var;
-  s32 *new_var2;
   SVECTOR rotation;
   VECTOR velocity;
+  int new_var;
   MATRIX matrix;
-  Shl05Motion *new_var3;
+  int new_var2;
   (void) 0;
@@ -101,2 +100,3 @@
   shot->f06 |= 0x20;
+  new_var2 = 0x2C808080;
   rotation.vx = Camera_get_shot_pitch();
@@ -115,14 +115,14 @@
   shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f4C = (shot->f7C = 0);
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
+  shot->f4C = 0;
   shot->f50 = 0;
+  shot->f7C = 0;
   shot->f88 = 0x3D48000E;
-  new_var2 = ((Shl05Motion *) shot)->previous_fix.values;
-  shot->f8C = 0x2C808080;
+  shot->f8C = new_var2;
   shot->f4E = 0x200;
-  func_80030150(((Shl05Motion *) shot)->fix.values, (new_var3 = (Shl05Motion *) shot)->pos.values);
-  new_var3->previous_fix.point.x = (s32) (((u32) new_var3->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
-  new_var3->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
+  func_80030150(((Shl05Motion *) shot)->fix.values, ((Shl05Motion *) shot)->pos.values);
+  ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
+  ((Shl05Motion *) shot)->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
   ((Shl05Motion *) shot)->previous_fix.point.z = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.z) - (((u32) ((s32) shot->f48)) << 10));
-  func_80030150(new_var2, ((Shl05Motion *) shot)->previous_pos.values);
+  func_80030150(((Shl05Motion *) shot)->previous_fix.values, ((Shl05Motion *) shot)->previous_pos.values);
   shot->f78 = (s32) ((u32) D_800D95B0);
@@ -140,3 +140,3 @@
   func_8001A050(0x127, &shot->pos);
-  if (((s16) Shl05_resolve_shot_contact(shot)) != 0)
+  if ((s16) Shl05_resolve_shot_contact(shot))
   {
```

### output-88-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 8/58, 616/616 B. Normal 8/58, 616/616 B.

Patch from output-60-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,6 +85,5 @@
   SVECTOR rotation;
+  int new_var;
   VECTOR velocity;
-  int new_var;
   MATRIX matrix;
-  int new_var2;
   (void) 0;
@@ -100,3 +99,2 @@
   shot->f06 |= 0x20;
-  new_var2 = 0x2C808080;
   rotation.vx = Camera_get_shot_pitch();
@@ -105,2 +103,3 @@
   RotMatrixYXZ(&rotation, &matrix);
+  new_var = 8;
   direction.vx = 0;
@@ -112,6 +111,5 @@
   direction.vz = velocity.vz;
-  new_var = 8;
   shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
-  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
+  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (8 * D_800B56CE[0])))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
   shot->f4C = 0;
@@ -120,3 +118,3 @@
   shot->f88 = 0x3D48000E;
-  shot->f8C = new_var2;
+  shot->f8C = 0x2C808080;
   shot->f4E = 0x200;
@@ -135,3 +133,3 @@
   ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y - new_var;
+  ((StgDisp *) shot)->f92 = shot->pos.y - 8;
   ((StgDisp *) shot)->f94 = shot->pos.z;
@@ -140,3 +138,3 @@
   func_8001A050(0x127, &shot->pos);
-  if ((s16) Shl05_resolve_shot_contact(shot))
+  if (((s16) Shl05_resolve_shot_contact(shot)) != 0)
   {
```

### output-90-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 2/60, 616/616 B. Normal 2/60, 616/616 B.

Patch from output-88-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,5 +85,5 @@
   SVECTOR rotation;
-  int new_var;
   VECTOR velocity;
   MATRIX matrix;
+  int new_var;
   (void) 0;
@@ -92,3 +92,3 @@
   shot->f00 = shot->f00;
-  shot->f09 = 0;
+  shot->fC4 = (shot->f09 = 0);
   shot->f0B = 0;
@@ -96,3 +96,2 @@
   shot->f0E = 0;
-  shot->fC4 = 0;
   *((u32 *) (&shot->fC8)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -103,3 +102,2 @@
   RotMatrixYXZ(&rotation, &matrix);
-  new_var = 8;
   direction.vx = 0;
@@ -110,5 +108,6 @@
   direction.vy = velocity.vy;
+  new_var = 8;
   direction.vz = velocity.vz;
   shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
-  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (8 * D_800B56CE[0])))->scale) >> 4;
+  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
   shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
```

### output-92-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 10/62, 616/616 B. Normal 10/62, 616/616 B.

Patch from output-90-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -83,2 +83,3 @@
 {
+  StgDisp *new_var;
   SVECTOR direction;
@@ -86,4 +87,4 @@
   VECTOR velocity;
+  int new_var2;
   MATRIX matrix;
-  int new_var;
   (void) 0;
@@ -92,3 +93,3 @@
   shot->f00 = shot->f00;
-  shot->fC4 = (shot->f09 = 0);
+  shot->f09 = 0;
   shot->f0B = 0;
@@ -96,2 +97,3 @@
   shot->f0E = 0;
+  shot->fC4 = 0;
   *((u32 *) (&shot->fC8)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
@@ -102,4 +104,4 @@
   RotMatrixYXZ(&rotation, &matrix);
+  direction.vy = 0;
   direction.vx = 0;
-  direction.vy = 0;
   direction.vz = -0x1000;
@@ -108,6 +110,5 @@
   direction.vy = velocity.vy;
-  new_var = 8;
   direction.vz = velocity.vz;
-  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
-  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * (new_var2 = 8))))->scale) >> 4;
   shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
@@ -128,2 +129,3 @@
   ((StgDisp *) shot)->f98 = 0x18;
+  new_var = (StgDisp *) shot;
   shot->f00 |= 2;
@@ -131,5 +133,5 @@
   Shl05_update_distance_value(shot);
-  ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y - 8;
-  ((StgDisp *) shot)->f94 = shot->pos.z;
+  new_var->f90 = shot->pos.x;
+  new_var->f92 = shot->pos.y - 8;
+  new_var->f94 = shot->pos.z;
   shot->f0E &= 0xFB;
```

### output-93-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 9/63, 616/616 B. Normal 9/63, 616/616 B.

Patch from output-92-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -83,7 +83,5 @@
 {
-  StgDisp *new_var;
-  SVECTOR direction;
   SVECTOR rotation;
   VECTOR velocity;
-  int new_var2;
+  int new_var;
   MATRIX matrix;
@@ -94,4 +92,3 @@
   shot->f09 = 0;
-  shot->f0B = 0;
-  shot->state = 0;
+  shot->state = (shot->f0B = 0);
   shot->f0E = 0;
@@ -104,12 +101,13 @@
   RotMatrixYXZ(&rotation, &matrix);
-  direction.vy = 0;
-  direction.vx = 0;
-  direction.vz = -0x1000;
-  ApplyMatrix(&matrix, &direction, &velocity);
-  direction.vx = velocity.vx;
-  direction.vy = velocity.vy;
-  direction.vz = velocity.vz;
-  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * (new_var2 = 8))))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  new_var = 8;
+  rotation.vx = 0;
+  rotation.vy = 0;
+  rotation.vz = -0x1000;
+  ApplyMatrix(&matrix, &rotation, &velocity);
+  rotation.vx = velocity.vx;
+  rotation.vy = velocity.vy;
+  rotation.vz = velocity.vz;
+  shot->f44 = (rotation.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f46 = (rotation.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f48 = (rotation.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
   shot->f4C = 0;
@@ -129,3 +127,2 @@
   ((StgDisp *) shot)->f98 = 0x18;
-  new_var = (StgDisp *) shot;
   shot->f00 |= 2;
@@ -133,5 +130,5 @@
   Shl05_update_distance_value(shot);
-  new_var->f90 = shot->pos.x;
-  new_var->f92 = shot->pos.y - 8;
-  new_var->f94 = shot->pos.z;
+  ((StgDisp *) shot)->f90 = shot->pos.x;
+  ((StgDisp *) shot)->f92 = shot->pos.y - 8;
+  ((StgDisp *) shot)->f94 = shot->pos.z;
   shot->f0E &= 0xFB;
```

### output-98-1

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 10/68, 616/616 B. Normal 10/68, 616/616 B.

Patch from output-93-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -83,2 +83,3 @@
 {
+  SVECTOR direction;
   SVECTOR rotation;
@@ -92,4 +93,4 @@
   shot->f09 = 0;
-  shot->state = (shot->f0B = 0);
-  shot->f0E = 0;
+  shot->f0E = (shot->f0B = 0);
+  shot->state = 0;
   shot->fC4 = 0;
@@ -101,13 +102,13 @@
   RotMatrixYXZ(&rotation, &matrix);
+  direction.vx = 0;
+  direction.vy = 0;
+  direction.vz = -0x1000;
+  ApplyMatrix(&matrix, &direction, &velocity);
+  direction.vx = velocity.vx;
+  direction.vy = velocity.vy;
+  direction.vz = velocity.vz;
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
   new_var = 8;
-  rotation.vx = 0;
-  rotation.vy = 0;
-  rotation.vz = -0x1000;
-  ApplyMatrix(&matrix, &rotation, &velocity);
-  rotation.vx = velocity.vx;
-  rotation.vy = velocity.vy;
-  rotation.vz = velocity.vz;
-  shot->f44 = (rotation.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f46 = (rotation.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f48 = (rotation.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
   shot->f4C = 0;
@@ -131,5 +132,5 @@
   ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y - 8;
+  ((StgDisp *) shot)->f92 = shot->pos.y - new_var;
   ((StgDisp *) shot)->f94 = shot->pos.z;
-  shot->f0E &= 0xFB;
+  (*shot).f0E &= 0xFB;
   shot->f08++;
```

### output-98-2

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 10/68, 616/616 B. Normal 10/68, 616/616 B.

Patch from output-98-1.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -86,4 +86,6 @@
   VECTOR velocity;
+  Shl05Fix *new_var2;
+  MATRIX matrix;
   int new_var;
-  MATRIX matrix;
+  int new_var3;
   (void) 0;
@@ -92,7 +94,9 @@
   shot->f00 = shot->f00;
+  shot->f0B = 0;
   shot->f09 = 0;
-  shot->f0E = (shot->f0B = 0);
   shot->state = 0;
+  shot->f0E = 0;
   shot->fC4 = 0;
-  *((u32 *) (&shot->fC8)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+  new_var3 = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
+  *((u32 *) (&shot->fC8)) = new_var3;
   shot->f06 |= 0x20;
@@ -109,6 +113,5 @@
   direction.vz = velocity.vz;
-  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (new_var = D_800B56CE[0] * 8)))->scale) >> 4;
   shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  new_var = 8;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * new_var)))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
   shot->f4C = 0;
@@ -121,5 +124,6 @@
   ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
+  new_var2 = &((Shl05Motion *) shot)->previous_fix;
   ((Shl05Motion *) shot)->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
   ((Shl05Motion *) shot)->previous_fix.point.z = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.z) - (((u32) ((s32) shot->f48)) << 10));
-  func_80030150(((Shl05Motion *) shot)->previous_fix.values, ((Shl05Motion *) shot)->previous_pos.values);
+  func_80030150((*new_var2).values, ((Shl05Motion *) shot)->previous_pos.values);
   shot->f78 = (s32) ((u32) D_800D95B0);
@@ -132,5 +136,5 @@
   ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y - new_var;
+  ((StgDisp *) shot)->f92 = shot->pos.y - 8;
   ((StgDisp *) shot)->f94 = shot->pos.z;
-  (*shot).f0E &= 0xFB;
+  shot->f0E &= 0xFB;
   shot->f08++;
@@ -139,3 +143,3 @@
   {
-    shot->f08 = 3;
+    shot->f08 = (new_var = 3);
     shot->f0D = 0;
```

### output-98-3

Farm candidate in the full unit at the hand-edited input. Preprocessing expands the PS1-only macros in the diagnostic body. Full 10/68, 616/616 B. Normal 10/68, 616/616 B.

Patch from output-98-2.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,7 +85,7 @@
   SVECTOR rotation;
+  Shl05Motion *new_var;
+  int new_var3;
+  unsigned long new_var2;
   VECTOR velocity;
-  Shl05Fix *new_var2;
   MATRIX matrix;
-  int new_var;
-  int new_var3;
   (void) 0;
@@ -94,9 +94,7 @@
   shot->f00 = shot->f00;
-  shot->f0B = 0;
   shot->f09 = 0;
-  shot->state = 0;
+  shot->f0B = (shot->state = 0);
   shot->f0E = 0;
   shot->fC4 = 0;
-  new_var3 = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
-  *((u32 *) (&shot->fC8)) = new_var3;
+  *((u32 *) (&shot->fC8)) = (((u32) ((u16) 0)) | (((u32) ((u8) 0)) << 16)) | (((u32) ((u8) 0)) << 24);
   shot->f06 |= 0x20;
@@ -113,6 +111,7 @@
   direction.vz = velocity.vz;
-  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (new_var = D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
-  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f44 = (direction.vx * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * 8)))->scale) >> 4;
+  shot->f46 = (direction.vy * ((Shl05Tuning *) (((u32) D_80089C6C) + (D_800B56CE[0] * (new_var3 = 8))))->scale) >> 4;
+  shot->f48 = (direction.vz * ((Shl05Tuning *) (((u32) D_80089C6C) + (4 * (2 * D_800B56CE[0]))))->scale) >> 4;
   shot->f4C = 0;
+  new_var = (Shl05Motion *) shot;
   shot->f50 = 0;
@@ -122,8 +121,8 @@
   shot->f4E = 0x200;
-  func_80030150(((Shl05Motion *) shot)->fix.values, ((Shl05Motion *) shot)->pos.values);
-  ((Shl05Motion *) shot)->previous_fix.point.x = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
-  new_var2 = &((Shl05Motion *) shot)->previous_fix;
-  ((Shl05Motion *) shot)->previous_fix.point.y = ((Shl05Motion *) shot)->fix.point.y;
-  ((Shl05Motion *) shot)->previous_fix.point.z = (s32) (((u32) ((Shl05Motion *) shot)->fix.point.z) - (((u32) ((s32) shot->f48)) << 10));
-  func_80030150((*new_var2).values, ((Shl05Motion *) shot)->previous_pos.values);
+  func_80030150(new_var->fix.values, new_var->pos.values);
+  new_var->previous_fix.point.x = (s32) (((u32) new_var->fix.point.x) - (((u32) ((s32) shot->f44)) << 10));
+  new_var->previous_fix.point.y = new_var->fix.point.y;
+  new_var2 = new_var->fix.point.z;
+  new_var->previous_fix.point.z = (s32) (((u32) new_var2) - (((u32) ((s32) shot->f48)) << 10));
+  func_80030150(new_var->previous_fix.values, new_var->previous_pos.values);
   shot->f78 = (s32) ((u32) D_800D95B0);
@@ -136,3 +135,3 @@
   ((StgDisp *) shot)->f90 = shot->pos.x;
-  ((StgDisp *) shot)->f92 = shot->pos.y - 8;
+  ((StgDisp *) shot)->f92 = shot->pos.y - new_var3;
   ((StgDisp *) shot)->f94 = shot->pos.z;
@@ -143,3 +142,3 @@
   {
-    shot->f08 = (new_var = 3);
+    shot->f08 = 3;
     shot->f0D = 0;
```

### player-field-stride

Read a translated tuning row via its declared stride. Vary the lifetime of the selector, address or sampled scale and inspect whether it removes the excess 16 frame bytes. Full 23/817, 620/616 B. Normal 23/817, 620/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,2 +85,3 @@
     VECTOR velocity;
+    s32 row_stride;
     MATRIX matrix;
@@ -109,5 +110,6 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    row_stride = sizeof(Shl05Tuning);
+    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + (s8)((PL_WORK *)D_800B51B0)->f4F4.pad500[0x1e] * row_stride)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + (s8)((PL_WORK *)D_800B51B0)->f4F4.pad500[0x1e] * row_stride)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + (s8)((PL_WORK *)D_800B51B0)->f4F4.pad500[0x1e] * row_stride)->scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### pointer-array

Read a translated tuning row via its declared stride. Vary the lifetime of the selector, address or sampled scale and inspect whether it removes the excess 16 frame bytes. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -109,5 +109,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * (*PS1_P(Shl05Tuning, D_800B56CE[0] * (s32)sizeof(Shl05Tuning) + PS1_A(D_80089C6C))).scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * (*PS1_P(Shl05Tuning, D_800B56CE[0] * (s32)sizeof(Shl05Tuning) + PS1_A(D_80089C6C))).scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * (*PS1_P(Shl05Tuning, D_800B56CE[0] * (s32)sizeof(Shl05Tuning) + PS1_A(D_80089C6C))).scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### preadd-field

Preserve the signed selector and translate the displaced address; examine the GCC frame and the scale load across x/y/z stores. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -108,5 +108,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * *PS1_P(s16, (((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * 8 + PS1_A(D_80089C6C)) + 4)) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * *PS1_P(s16, (((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * 8 + PS1_A(D_80089C6C)) + 4)) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * *PS1_P(s16, (((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * 8 + PS1_A(D_80089C6C)) + 4)) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### row

Read a translated tuning row via its declared stride. Vary the lifetime of the selector, address or sampled scale and inspect whether it removes the excess 16 frame bytes. Full 49/2585, 584/616 B. Normal 49/2585, 584/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,2 +85,3 @@
     VECTOR velocity;
+    Shl05Tuning *tuning;
     MATRIX matrix;
@@ -109,5 +110,6 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    tuning = PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * (s32)sizeof(Shl05Tuning));
+    shot->f44 = (direction.vx * tuning->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * tuning->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * tuning->scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### row-address

Use the named table plus a signed row displacement in PS1 address space. This tests whether the load can avoid out-of-array C pointer arithmetic. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -108,5 +108,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + (u32)(((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * 8))->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + (u32)(((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * 8))->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + (u32)(((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * 8))->scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### safe-helper

Read a translated tuning row via its declared stride. Vary the lifetime of the selector, address or sampled scale and inspect whether it removes the excess 16 frame bytes. Full 30/1220, 616/616 B. Normal 30/1220, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -81,2 +81,5 @@
 extern s8 D_800B56CE[];
+static inline Shl05Tuning *Shl05_tuning_row(s32 level) {
+    return PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + level * (s32)sizeof(Shl05Tuning));
+}
 void Shl05_initialize_shot(StgRec *shot) {
@@ -109,5 +112,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * Shl05_tuning_row(D_800B56CE[0])->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * Shl05_tuning_row(D_800B56CE[0])->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * Shl05_tuning_row(D_800B56CE[0])->scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### scale

Read a translated tuning row via its declared stride. Vary the lifetime of the selector, address or sampled scale and inspect whether it removes the excess 16 frame bytes. Full 49/2174, 572/616 B. Normal 49/2174, 572/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,2 +85,3 @@
     VECTOR velocity;
+    s16 scale;
     MATRIX matrix;
@@ -109,5 +110,6 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    scale = PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * (s32)sizeof(Shl05Tuning))->scale;
+    shot->f44 = (direction.vx * scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### scale-address

Use the named table plus a signed row displacement in PS1 address space. This tests whether the load can avoid out-of-array C pointer arithmetic. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -108,5 +108,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + (u32)(((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * 8))) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + (u32)(((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * 8))) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + (u32)(((s8 *)(PL_WORK *)D_800B51B0)[0x51E] * 8))) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### separate-axis

Address the full signed-selector window in RAM or change the lifetime of the scale product and geometry workspace to test the sixteen unused save-area bytes. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -80,2 +80,3 @@
 PS1_LAYOUT(Shl05Motion, 0x44);
+extern s8 D_800B56CE[];
 void Shl05_initialize_shot(StgRec *shot) {
@@ -108,5 +109,14 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    {
+        s32 product = direction.vx * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8);
+        shot->f44 = product >> 4;
+    } /* PS1-layout: signed player index */
+    {
+        s32 product = direction.vy * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8);
+        shot->f46 = product >> 4;
+    } /* PS1-layout: signed player index */
+    {
+        s32 product = direction.vz * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8);
+        shot->f48 = product >> 4;
+    } /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### signed-window

Address the full signed-selector window in RAM or change the lifetime of the scale product and geometry workspace to test the sixteen unused save-area bytes. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -80,2 +80,3 @@
 PS1_LAYOUT(Shl05Motion, 0x44);
+extern s8 D_800B56CE[];
 void Shl05_initialize_shot(StgRec *shot) {
@@ -108,5 +109,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) - 128 * sizeof(Shl05Tuning))[D_800B56CE[0] + 128].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) - 128 * sizeof(Shl05Tuning))[D_800B56CE[0] + 128].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) - 128 * sizeof(Shl05Tuning))[D_800B56CE[0] + 128].scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### signed-window-array

Address the full signed-selector window in RAM or change the lifetime of the scale product and geometry workspace to test the sixteen unused save-area bytes. Full 8/106, 616/616 B. Normal 8/106, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -80,2 +80,4 @@
 PS1_LAYOUT(Shl05Motion, 0x44);
+extern s8 D_800B56CE[];
+typedef Shl05Tuning Shl05SelectorWindow[256];
 void Shl05_initialize_shot(StgRec *shot) {
@@ -108,5 +110,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = (direction.vx * (*PS1_P(Shl05SelectorWindow, PS1_A(D_80089C6C) - 128 * sizeof(Shl05Tuning)))[D_800B56CE[0] + 128].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * (*PS1_P(Shl05SelectorWindow, PS1_A(D_80089C6C) - 128 * sizeof(Shl05Tuning)))[D_800B56CE[0] + 128].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * (*PS1_P(Shl05SelectorWindow, PS1_A(D_80089C6C) - 128 * sizeof(Shl05Tuning)))[D_800B56CE[0] + 128].scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### stride-s16

Restore the macros and use the declared tuning-row size for all three signed address translations. Full 0/0, 616/616 B. Normal 0/0, 616/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,2 +85,3 @@
     VECTOR velocity;
+    s16 row_stride;
     MATRIX matrix;
@@ -109,5 +110,6 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * 8)->scale) >> 4; /* PS1-layout: signed player index */
+    row_stride = sizeof(Shl05Tuning);
+    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * row_stride)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * row_stride)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * row_stride)->scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
```

### stride-s32

Restore the macros and use the declared tuning-row size for all three signed address translations. Full 0/0, 616/616 B. Normal 0/0, 616/616 B.

Patch from stride-s16.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,3 +85,3 @@
     VECTOR velocity;
-    s16 row_stride;
+    s32 row_stride;
     MATRIX matrix;
```

### stride-u16

Restore the macros and use the declared tuning-row size for all three signed address translations. Full 0/0, 616/616 B. Normal 0/0, 616/616 B.

Patch from stride-s32.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,3 +85,3 @@
     VECTOR velocity;
-    s32 row_stride;
+    u16 row_stride;
     MATRIX matrix;
```

### stride-u32

Restore the macros and use the declared tuning-row size for all three signed address translations. Full 0/0, 616/616 B. Normal 0/0, 616/616 B.

Patch from stride-u16.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -85,3 +85,3 @@
     VECTOR velocity;
-    u16 row_stride;
+    u32 row_stride;
     MATRIX matrix;
```

### velocity-scale

Address the full signed-selector window in RAM or change the lifetime of the scale product and geometry workspace to test the sixteen unused save-area bytes. Full 34/1523, 620/616 B. Normal 34/1523, 620/616 B.

Patch from working source.

```diff
--- src/ovl/shl_05/text.c
+++ src/ovl/shl_05/text.c
@@ -80,2 +80,6 @@
 PS1_LAYOUT(Shl05Motion, 0x44);
+extern s8 D_800B56CE[];
+static inline s16 Shl05_apply_scale(s16 component) {
+    return (component * *PS1_P(s16, PS1_A(&D_80089C6C[0].scale) + D_800B56CE[0] * 8)) >> 4;
+}
 void Shl05_initialize_shot(StgRec *shot) {
@@ -108,5 +112,5 @@
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    shot->f44 = Shl05_apply_scale(direction.vx); /* PS1-layout: signed player index */
+    shot->f46 = Shl05_apply_scale(direction.vy); /* PS1-layout: signed player index */
+    shot->f48 = Shl05_apply_scale(direction.vz); /* PS1-layout: signed player index */
     shot->f4C = 0;
```

## shl_06/text / Shl06_initialize_spread_shots

### allocate-copy-launch

Factor the entire successful-allocation path and read the signed level through the same RAM symbol as the main actor code. Full 0/0, 536/536 B. Normal 0/0, 536/536 B.

Patch from working source.

```diff
--- src/ovl/shl_06/text.c
+++ src/ovl/shl_06/text.c
@@ -40,11 +40,19 @@

-/* Aims the shot, then allocates two to six copies with random spread.
- * The player level enables each extra pair; failed allocations consume
- * no random draw. Queues the firing sound after all launch attempts. */
-/* Aims the original shot, then attempts two extra shots and up to two additional pairs.
- * The player level enables each extra pair; failed allocations consume no random draw.
- * Queues the firing sound after all launch attempts; runs as state 0. */
 #ifdef NON_MATCHING
-/* FUNCTIONAL: 370 (the frame and the aim slot match); each of the six spread draws sets a0 after the mask instead
- * of before it, and the inline draw folds K into f64 (docs/hard/hard-m7-retry23a.md). */
+extern s8 D_800B56D8[];
+
+static inline void Shl06_spawn_spread_shot(const SVECTOR *rotation, StgRec *shot, s32 bias) {
+    StgRec *child = (StgRec *)Pool_take_child_effect_slot();
+    s32 sample;
+
+    if (child == NULL) {
+        return;
+    }
+    Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
+    sample = rand();
+    Shl06_launch_shot(child, rotation->vx, shot->f64 + ((sample & 0x1F) + bias));
+}
+
+/* Aims the original shot, then attempts one pair plus the pairs enabled by the
+ * signed player level. Each successful allocation consumes one random draw. */
 void Shl06_initialize_spread_shots(StgHdlRec *header) {
@@ -57,4 +65,2 @@
     MATRIX matrix;
-    s32 spread;
-    u8 *child;

@@ -63,41 +69,11 @@
     Shl06_launch_shot(shot, rotation.vx, shot->f64);
-    child = Pool_take_child_effect_slot();
-    if (child != NULL) {
-        Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-        spread = (rand() & 0x1F) + 0x80;
-        Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
-    }
-    child = Pool_take_child_effect_slot();
-    if (child != NULL) {
-        Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-        spread = (rand() & 0x1F) - 0x80;
-        Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
-    }
-    if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) > 0) { /* PS1-layout: the player's signed level byte +0x528 */
-        child = Pool_take_child_effect_slot();
-        if (child != NULL) {
-            Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-            spread = (rand() & 0x1F) + 0x100;
-            Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+    Shl06_spawn_spread_shot(&rotation, shot, 0x80);
+    Shl06_spawn_spread_shot(&rotation, shot, -0x80);
+    if (D_800B56D8[0] > 0) { /* PS1-layout: the player's signed level byte +0x528 */
+        Shl06_spawn_spread_shot(&rotation, shot, 0x100);
+        Shl06_spawn_spread_shot(&rotation, shot, -0x100);
+        if (D_800B56D8[0] >= 2) { /* PS1-layout */
+            Shl06_spawn_spread_shot(&rotation, shot, 0x180);
+            Shl06_spawn_spread_shot(&rotation, shot, -0x180);
         }
-        child = Pool_take_child_effect_slot();
-        if (child != NULL) {
-            Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-            spread = (rand() & 0x1F) - 0x100;
-            Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
-        }
-        if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) >= 2) { /* PS1-layout */
-            child = Pool_take_child_effect_slot();
-            if (child != NULL) {
-                Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-                spread = (rand() & 0x1F) + 0x180;
-                Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
-            }
-            child = Pool_take_child_effect_slot();
-            if (child != NULL) {
-                Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-                spread = (rand() & 0x1F) - 0x180;
-                Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
-            }
-        }
     }
@@ -105,2 +81,3 @@
 }
+
 #else
```

### copy-and-draw

Put the masked draw and signed bias in a typed launch helper and test the child-argument lifetime. Full 0/0, 536/536 B. Normal 0/0, 536/536 B.

Patch from working source.

```diff
--- src/ovl/shl_06/text.c
+++ src/ovl/shl_06/text.c
@@ -49,2 +49,8 @@
  * of before it, and the inline draw folds K into f64 (docs/hard/hard-m7-retry23a.md). */
+static inline void launch_spread(StgRec *child, SVECTOR *rotation, StgRec *shot, s32 bias) {
+    s32 sample;
+    Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
+    sample = rand();
+    Shl06_launch_shot(child, rotation->vx, shot->f64 + ((sample & 0x1F) + bias));
+}
 void Shl06_initialize_spread_shots(StgHdlRec *header) {
@@ -65,5 +71,3 @@
     if (child != NULL) {
-        Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-        spread = (rand() & 0x1F) + 0x80;
-        Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+        launch_spread((StgRec *)child, &rotation, shot, 0x80);
     }
@@ -71,5 +75,3 @@
     if (child != NULL) {
-        Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-        spread = (rand() & 0x1F) - 0x80;
-        Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+        launch_spread((StgRec *)child, &rotation, shot, -0x80);
     }
@@ -78,5 +80,3 @@
         if (child != NULL) {
-            Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-            spread = (rand() & 0x1F) + 0x100;
-            Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+            launch_spread((StgRec *)child, &rotation, shot, 0x100);
         }
@@ -84,5 +84,3 @@
         if (child != NULL) {
-            Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-            spread = (rand() & 0x1F) - 0x100;
-            Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+            launch_spread((StgRec *)child, &rotation, shot, -0x100);
         }
@@ -91,5 +89,3 @@
             if (child != NULL) {
-                Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-                spread = (rand() & 0x1F) + 0x180;
-                Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+                launch_spread((StgRec *)child, &rotation, shot, 0x180);
             }
@@ -97,5 +93,3 @@
             if (child != NULL) {
-                Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-                spread = (rand() & 0x1F) - 0x180;
-                Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+                launch_spread((StgRec *)child, &rotation, shot, -0x180);
             }
```

### extern

Keep each signed player-level read after the corresponding callbacks, use a copy-and-launch helper for each accepted allocation, and remove the obsolete spread temporary. Full 0/0, 536/536 B. Normal 0/0, 536/536 B.

Patch from copy-and-draw.

```diff
--- src/ovl/shl_06/text.c
+++ src/ovl/shl_06/text.c
@@ -49,3 +49,5 @@
  * of before it, and the inline draw folds K into f64 (docs/hard/hard-m7-retry23a.md). */
-static inline void launch_spread(StgRec *child, SVECTOR *rotation, StgRec *shot, s32 bias) {
+extern s8 D_800B56D8[];
+
+static inline void Shl06_copy_and_launch(StgRec *child, const SVECTOR *rotation, StgRec *shot, s32 bias) {
     s32 sample;
@@ -63,3 +65,2 @@
     MATRIX matrix;
-    s32 spread;
     u8 *child;
@@ -71,3 +72,3 @@
     if (child != NULL) {
-        launch_spread((StgRec *)child, &rotation, shot, 0x80);
+        Shl06_copy_and_launch((StgRec *)child, &rotation, shot, 0x80);
     }
@@ -75,8 +76,8 @@
     if (child != NULL) {
-        launch_spread((StgRec *)child, &rotation, shot, -0x80);
-    }
-    if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) > 0) { /* PS1-layout: the player's signed level byte +0x528 */
+        Shl06_copy_and_launch((StgRec *)child, &rotation, shot, -0x80);
+    }
+    if (D_800B56D8[0] > 0) { /* PS1-layout: the player's signed level byte +0x528 */
         child = Pool_take_child_effect_slot();
         if (child != NULL) {
-            launch_spread((StgRec *)child, &rotation, shot, 0x100);
+            Shl06_copy_and_launch((StgRec *)child, &rotation, shot, 0x100);
         }
@@ -84,8 +85,8 @@
         if (child != NULL) {
-            launch_spread((StgRec *)child, &rotation, shot, -0x100);
+            Shl06_copy_and_launch((StgRec *)child, &rotation, shot, -0x100);
         }
-        if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) >= 2) { /* PS1-layout */
+        if (D_800B56D8[0] >= 2) { /* PS1-layout */
             child = Pool_take_child_effect_slot();
             if (child != NULL) {
-                launch_spread((StgRec *)child, &rotation, shot, 0x180);
+                Shl06_copy_and_launch((StgRec *)child, &rotation, shot, 0x180);
             }
@@ -93,3 +94,3 @@
             if (child != NULL) {
-                launch_spread((StgRec *)child, &rotation, shot, -0x180);
+                Shl06_copy_and_launch((StgRec *)child, &rotation, shot, -0x180);
             }
```

### sample-first

Put the masked draw and signed bias in a typed launch helper and test the child-argument lifetime. Full 0/0, 536/536 B. Normal 0/0, 536/536 B.

Patch from working source.

```diff
--- src/ovl/shl_06/text.c
+++ src/ovl/shl_06/text.c
@@ -49,2 +49,5 @@
  * of before it, and the inline draw folds K into f64 (docs/hard/hard-m7-retry23a.md). */
+static inline void launch_spread(s32 sample, s32 bias, StgRec *shot, SVECTOR *rotation, StgRec *child) {
+    Shl06_launch_shot(child, rotation->vx, shot->f64 + ((sample & 0x1F) + bias));
+}
 void Shl06_initialize_spread_shots(StgHdlRec *header) {
@@ -66,4 +69,4 @@
         Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-        spread = (rand() & 0x1F) + 0x80;
-        Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+        spread = rand();
+        launch_spread(spread, 0x80, shot, &rotation, (StgRec *)child);
     }
@@ -72,4 +75,4 @@
         Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-        spread = (rand() & 0x1F) - 0x80;
-        Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+        spread = rand();
+        launch_spread(spread, -0x80, shot, &rotation, (StgRec *)child);
     }
@@ -79,4 +82,4 @@
             Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-            spread = (rand() & 0x1F) + 0x100;
-            Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+            spread = rand();
+            launch_spread(spread, 0x100, shot, &rotation, (StgRec *)child);
         }
@@ -85,4 +88,4 @@
             Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-            spread = (rand() & 0x1F) - 0x100;
-            Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+            spread = rand();
+            launch_spread(spread, -0x100, shot, &rotation, (StgRec *)child);
         }
@@ -92,4 +95,4 @@
                 Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-                spread = (rand() & 0x1F) + 0x180;
-                Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+                spread = rand();
+                launch_spread(spread, 0x180, shot, &rotation, (StgRec *)child);
             }
@@ -98,4 +101,4 @@
                 Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-                spread = (rand() & 0x1F) - 0x180;
-                Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
+                spread = rand();
+                launch_spread(spread, -0x180, shot, &rotation, (StgRec *)child);
             }
```

### shot-first

Put the masked draw and signed bias in a typed launch helper and test the child-argument lifetime. Full 0/0, 536/536 B. Normal 0/0, 536/536 B.

Patch from sample-first.

```diff
--- src/ovl/shl_06/text.c
+++ src/ovl/shl_06/text.c
@@ -49,3 +49,3 @@
  * of before it, and the inline draw folds K into f64 (docs/hard/hard-m7-retry23a.md). */
-static inline void launch_spread(s32 sample, s32 bias, StgRec *shot, SVECTOR *rotation, StgRec *child) {
+static inline void launch_spread(StgRec *child, SVECTOR *rotation, StgRec *shot, s32 bias, s32 sample) {
     Shl06_launch_shot(child, rotation->vx, shot->f64 + ((sample & 0x1F) + bias));
@@ -70,3 +70,3 @@
         spread = rand();
-        launch_spread(spread, 0x80, shot, &rotation, (StgRec *)child);
+        launch_spread((StgRec *)child, &rotation, shot, 0x80, spread);
     }
@@ -76,3 +76,3 @@
         spread = rand();
-        launch_spread(spread, -0x80, shot, &rotation, (StgRec *)child);
+        launch_spread((StgRec *)child, &rotation, shot, -0x80, spread);
     }
@@ -83,3 +83,3 @@
             spread = rand();
-            launch_spread(spread, 0x100, shot, &rotation, (StgRec *)child);
+            launch_spread((StgRec *)child, &rotation, shot, 0x100, spread);
         }
@@ -89,3 +89,3 @@
             spread = rand();
-            launch_spread(spread, -0x100, shot, &rotation, (StgRec *)child);
+            launch_spread((StgRec *)child, &rotation, shot, -0x100, spread);
         }
@@ -96,3 +96,3 @@
                 spread = rand();
-                launch_spread(spread, 0x180, shot, &rotation, (StgRec *)child);
+                launch_spread((StgRec *)child, &rotation, shot, 0x180, spread);
             }
@@ -102,3 +102,3 @@
                 spread = rand();
-                launch_spread(spread, -0x180, shot, &rotation, (StgRec *)child);
+                launch_spread((StgRec *)child, &rotation, shot, -0x180, spread);
             }
```

### tail-field

Keep each signed player-level read after the corresponding callbacks, use a copy-and-launch helper for each accepted allocation, and remove the obsolete spread temporary. Full 24/517, 528/536 B. Normal 24/517, 528/536 B.

Patch from shot-first.

```diff
--- src/ovl/shl_06/text.c
+++ src/ovl/shl_06/text.c
@@ -49,3 +49,6 @@
  * of before it, and the inline draw folds K into f64 (docs/hard/hard-m7-retry23a.md). */
-static inline void launch_spread(StgRec *child, SVECTOR *rotation, StgRec *shot, s32 bias, s32 sample) {
+static inline void Shl06_copy_and_launch(StgRec *child, const SVECTOR *rotation, StgRec *shot, s32 bias) {
+    s32 sample;
+    Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
+    sample = rand();
     Shl06_launch_shot(child, rotation->vx, shot->f64 + ((sample & 0x1F) + bias));
@@ -60,3 +63,2 @@
     MATRIX matrix;
-    s32 spread;
     u8 *child;
@@ -68,5 +70,3 @@
     if (child != NULL) {
-        Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-        spread = rand();
-        launch_spread((StgRec *)child, &rotation, shot, 0x80, spread);
+        Shl06_copy_and_launch((StgRec *)child, &rotation, shot, 0x80);
     }
@@ -74,12 +74,8 @@
     if (child != NULL) {
-        Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-        spread = rand();
-        launch_spread((StgRec *)child, &rotation, shot, -0x80, spread);
-    }
-    if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) > 0) { /* PS1-layout: the player's signed level byte +0x528 */
+        Shl06_copy_and_launch((StgRec *)child, &rotation, shot, -0x80);
+    }
+    if ((s8)((PL_WORK *)D_800B51B0)->f4F4.pad500[0x28] > 0) { /* PS1-layout: the player's signed level byte +0x528 */
         child = Pool_take_child_effect_slot();
         if (child != NULL) {
-            Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-            spread = rand();
-            launch_spread((StgRec *)child, &rotation, shot, 0x100, spread);
+            Shl06_copy_and_launch((StgRec *)child, &rotation, shot, 0x100);
         }
@@ -87,12 +83,8 @@
         if (child != NULL) {
-            Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-            spread = rand();
-            launch_spread((StgRec *)child, &rotation, shot, -0x100, spread);
+            Shl06_copy_and_launch((StgRec *)child, &rotation, shot, -0x100);
         }
-        if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) >= 2) { /* PS1-layout */
+        if ((s8)((PL_WORK *)D_800B51B0)->f4F4.pad500[0x28] >= 2) { /* PS1-layout */
             child = Pool_take_child_effect_slot();
             if (child != NULL) {
-                Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-                spread = rand();
-                launch_spread((StgRec *)child, &rotation, shot, 0x180, spread);
+                Shl06_copy_and_launch((StgRec *)child, &rotation, shot, 0x180);
             }
@@ -100,5 +92,3 @@
             if (child != NULL) {
-                Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-                spread = rand();
-                launch_spread((StgRec *)child, &rotation, shot, -0x180, spread);
+                Shl06_copy_and_launch((StgRec *)child, &rotation, shot, -0x180);
             }
```

### take-and-launch

Keep each signed player-level read after the corresponding callbacks, use a copy-and-launch helper for each accepted allocation, and remove the obsolete spread temporary. Full 24/517, 528/536 B. Normal 24/517, 528/536 B.

Patch from tail-field.

```diff
--- src/ovl/shl_06/text.c
+++ src/ovl/shl_06/text.c
@@ -49,4 +49,9 @@
  * of before it, and the inline draw folds K into f64 (docs/hard/hard-m7-retry23a.md). */
-static inline void Shl06_copy_and_launch(StgRec *child, const SVECTOR *rotation, StgRec *shot, s32 bias) {
+typedef struct { u8 pad00[0x528]; s8 level; } Shl06PlayerLevel;
+PS1_LAYOUT(Shl06PlayerLevel, 0x529);
+
+static inline void Shl06_copy_and_launch(const SVECTOR *rotation, StgRec *shot, s32 bias) {
+    StgRec *child = (StgRec *)Pool_take_child_effect_slot();
     s32 sample;
+    if (child == NULL) return;
     Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
@@ -63,3 +68,2 @@
     MATRIX matrix;
-    u8 *child;

@@ -68,28 +72,10 @@
     Shl06_launch_shot(shot, rotation.vx, shot->f64);
-    child = Pool_take_child_effect_slot();
-    if (child != NULL) {
-        Shl06_copy_and_launch((StgRec *)child, &rotation, shot, 0x80);
-    }
-    child = Pool_take_child_effect_slot();
-    if (child != NULL) {
-        Shl06_copy_and_launch((StgRec *)child, &rotation, shot, -0x80);
-    }
-    if ((s8)((PL_WORK *)D_800B51B0)->f4F4.pad500[0x28] > 0) { /* PS1-layout: the player's signed level byte +0x528 */
-        child = Pool_take_child_effect_slot();
-        if (child != NULL) {
-            Shl06_copy_and_launch((StgRec *)child, &rotation, shot, 0x100);
-        }
-        child = Pool_take_child_effect_slot();
-        if (child != NULL) {
-            Shl06_copy_and_launch((StgRec *)child, &rotation, shot, -0x100);
-        }
-        if ((s8)((PL_WORK *)D_800B51B0)->f4F4.pad500[0x28] >= 2) { /* PS1-layout */
-            child = Pool_take_child_effect_slot();
-            if (child != NULL) {
-                Shl06_copy_and_launch((StgRec *)child, &rotation, shot, 0x180);
-            }
-            child = Pool_take_child_effect_slot();
-            if (child != NULL) {
-                Shl06_copy_and_launch((StgRec *)child, &rotation, shot, -0x180);
-            }
+    Shl06_copy_and_launch(&rotation, shot, 0x80);
+    Shl06_copy_and_launch(&rotation, shot, -0x80);
+    if (((Shl06PlayerLevel *)D_800B51B0)->level > 0) { /* PS1-layout: the player's signed level byte +0x528 */
+        Shl06_copy_and_launch(&rotation, shot, 0x100);
+        Shl06_copy_and_launch(&rotation, shot, -0x100);
+        if (((Shl06PlayerLevel *)D_800B51B0)->level >= 2) { /* PS1-layout */
+            Shl06_copy_and_launch(&rotation, shot, 0x180);
+            Shl06_copy_and_launch(&rotation, shot, -0x180);
         }
```

### typed-level

Keep each signed player-level read after the corresponding callbacks, use a copy-and-launch helper for each accepted allocation, and remove the obsolete spread temporary. Full 24/517, 528/536 B. Normal 24/517, 528/536 B.

Patch from take-and-launch.

```diff
--- src/ovl/shl_06/text.c
+++ src/ovl/shl_06/text.c
@@ -52,6 +52,4 @@

-static inline void Shl06_copy_and_launch(const SVECTOR *rotation, StgRec *shot, s32 bias) {
-    StgRec *child = (StgRec *)Pool_take_child_effect_slot();
+static inline void Shl06_copy_and_launch(StgRec *child, const SVECTOR *rotation, StgRec *shot, s32 bias) {
     s32 sample;
-    if (child == NULL) return;
     Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
@@ -68,2 +66,3 @@
     MATRIX matrix;
+    u8 *child;

@@ -72,10 +71,28 @@
     Shl06_launch_shot(shot, rotation.vx, shot->f64);
-    Shl06_copy_and_launch(&rotation, shot, 0x80);
-    Shl06_copy_and_launch(&rotation, shot, -0x80);
+    child = Pool_take_child_effect_slot();
+    if (child != NULL) {
+        Shl06_copy_and_launch((StgRec *)child, &rotation, shot, 0x80);
+    }
+    child = Pool_take_child_effect_slot();
+    if (child != NULL) {
+        Shl06_copy_and_launch((StgRec *)child, &rotation, shot, -0x80);
+    }
     if (((Shl06PlayerLevel *)D_800B51B0)->level > 0) { /* PS1-layout: the player's signed level byte +0x528 */
-        Shl06_copy_and_launch(&rotation, shot, 0x100);
-        Shl06_copy_and_launch(&rotation, shot, -0x100);
+        child = Pool_take_child_effect_slot();
+        if (child != NULL) {
+            Shl06_copy_and_launch((StgRec *)child, &rotation, shot, 0x100);
+        }
+        child = Pool_take_child_effect_slot();
+        if (child != NULL) {
+            Shl06_copy_and_launch((StgRec *)child, &rotation, shot, -0x100);
+        }
         if (((Shl06PlayerLevel *)D_800B51B0)->level >= 2) { /* PS1-layout */
-            Shl06_copy_and_launch(&rotation, shot, 0x180);
-            Shl06_copy_and_launch(&rotation, shot, -0x180);
+            child = Pool_take_child_effect_slot();
+            if (child != NULL) {
+                Shl06_copy_and_launch((StgRec *)child, &rotation, shot, 0x180);
+            }
+            child = Pool_take_child_effect_slot();
+            if (child != NULL) {
+                Shl06_copy_and_launch((StgRec *)child, &rotation, shot, -0x180);
+            }
         }
```

## shl_09/text / Shl09_update_attachment_matrix

### all-helpers

Name the selected offset and radius at their original sampling phases, after ApplyMatrix and the second ScaleMatrix respectively; check whether the three scale loads still use indexed relocations. Full 27/1624, 720/732 B. Normal 27/1624, 720/732 B.

Patch from working source.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -331,2 +331,6 @@
  * shl_09_Shl09_update_attachment_matrix. */
+static inline s32 Shl09_table_value(s32 *table, s32 level) {
+    return *PS1_P(s32, PS1_A(table) + level * sizeof(*table));
+}
+static inline ShlScaleRow *Shl09_scale_row(s32 level, s32 stride) { return PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * stride); }
 void Shl09_update_attachment_matrix(StgRec *rec) {
@@ -338,2 +342,3 @@
     s32 level;
+    s32 scale_stride;
     s32 contact_value;
@@ -371,5 +376,5 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * Shl09_attachment_offsets[level];
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * Shl09_attachment_offsets[level];
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * Shl09_attachment_offsets[level];
+    vector.vx = ((u32)attachment_pos.x << 16) + ((u32)offset.vx << 8) * Shl09_table_value(Shl09_attachment_offsets, level);
+    vector.vy = ((u32)attachment_pos.y << 16) + ((u32)offset.vy << 8) * Shl09_table_value(Shl09_attachment_offsets, level);
+    vector.vz = ((u32)attachment_pos.z << 16) + ((u32)offset.vz << 8) * Shl09_table_value(Shl09_attachment_offsets, level);
     offset.vx = vector.vx >> 16;
@@ -377,7 +382,8 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vz = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vy = Shl09_attachment_scales[level].y + 0x1000;
+    scale_stride = sizeof(ShlScaleRow);
+    vector.vx = (u32)Shl09_scale_row(level, scale_stride)->xz + 0x1000;
+    vector.vz = (u32)Shl09_scale_row(level, scale_stride)->xz + 0x1000;
+    vector.vy = (u32)Shl09_scale_row(level, scale_stride)->y + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
-    Nearobj_append_pair((u8 *)&offset, Shl09_attachment_radii[level], (u8 *)&rec->pos, Shl09_attachment_radii[level], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    Nearobj_append_pair((u8 *)&offset, Shl09_table_value(Shl09_attachment_radii, level), (u8 *)&rec->pos, Shl09_table_value(Shl09_attachment_radii, level), 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
```

### column

Preserve the signed RAM address for all three tables. Test full-row and separate scale-column relocations at the repeated XZ loads (0x954 and 0x96c), the row stride and wrapped lane arithmetic. Full 17/874, 728/732 B. Normal 17/874, 728/732 B.

Patch from working source.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -331,2 +331,3 @@
  * shl_09_Shl09_update_attachment_matrix. */
+extern s32 D_800D979C[];
 void Shl09_update_attachment_matrix(StgRec *rec) {
@@ -371,5 +372,5 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * Shl09_attachment_offsets[level];
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * Shl09_attachment_offsets[level];
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * Shl09_attachment_offsets[level];
+    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
     offset.vx = vector.vx >> 16;
@@ -377,7 +378,7 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vz = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vy = Shl09_attachment_scales[level].y + 0x1000;
+    vector.vx = *PS1_P(s32, PS1_A(D_800D979C) + level * (s32)sizeof(ShlScaleRow)) + 0x1000;
+    vector.vz = *PS1_P(s32, PS1_A(D_800D979C) + level * (s32)sizeof(ShlScaleRow)) + 0x1000;
+    vector.vy = *PS1_P(s32, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow)) + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
-    Nearobj_append_pair((u8 *)&offset, Shl09_attachment_radii[level], (u8 *)&rec->pos, Shl09_attachment_radii[level], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    Nearobj_append_pair((u8 *)&offset, *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32)), (u8 *)&rec->pos, *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32)), 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
```

### column-helper

Preserve the signed RAM address for all three tables. Test full-row and separate scale-column relocations at the repeated XZ loads (0x954 and 0x96c), the row stride and wrapped lane arithmetic. Full 17/874, 728/732 B. Normal 17/874, 728/732 B.

Patch from column.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -332,2 +332,4 @@
 extern s32 D_800D979C[];
+static inline s32 Shl09_scale_xz(s32 level) { return *PS1_P(s32, PS1_A(D_800D979C) + level * (s32)sizeof(ShlScaleRow)); }
+static inline s32 Shl09_scale_y(s32 level) { return *PS1_P(s32, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow)); }
 void Shl09_update_attachment_matrix(StgRec *rec) {
@@ -378,5 +380,5 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = *PS1_P(s32, PS1_A(D_800D979C) + level * (s32)sizeof(ShlScaleRow)) + 0x1000;
-    vector.vz = *PS1_P(s32, PS1_A(D_800D979C) + level * (s32)sizeof(ShlScaleRow)) + 0x1000;
-    vector.vy = *PS1_P(s32, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow)) + 0x1000;
+    vector.vx = Shl09_scale_xz(level) + 0x1000;
+    vector.vz = Shl09_scale_xz(level) + 0x1000;
+    vector.vy = Shl09_scale_y(level) + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
```

### column-stride

Preserve the signed RAM address for all three tables. Test full-row and separate scale-column relocations at the repeated XZ loads (0x954 and 0x96c), the row stride and wrapped lane arithmetic. Full 0/0, 732/732 B. Normal 0/0, 732/732 B.

Patch from column-helper.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -332,4 +332,2 @@
 extern s32 D_800D979C[];
-static inline s32 Shl09_scale_xz(s32 level) { return *PS1_P(s32, PS1_A(D_800D979C) + level * (s32)sizeof(ShlScaleRow)); }
-static inline s32 Shl09_scale_y(s32 level) { return *PS1_P(s32, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow)); }
 void Shl09_update_attachment_matrix(StgRec *rec) {
@@ -341,2 +339,3 @@
     s32 level;
+    s32 scale_stride;
     s32 contact_value;
@@ -380,5 +379,6 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_scale_xz(level) + 0x1000;
-    vector.vz = Shl09_scale_xz(level) + 0x1000;
-    vector.vy = Shl09_scale_y(level) + 0x1000;
+    scale_stride = sizeof(ShlScaleRow);
+    vector.vx = *PS1_P(s32, PS1_A(D_800D979C) + level * scale_stride) + 0x1000;
+    vector.vz = *PS1_P(s32, PS1_A(D_800D979C) + level * scale_stride) + 0x1000;
+    vector.vy = *PS1_P(s32, PS1_A(Shl09_attachment_scales) + level * scale_stride) + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
```

### column-stride-wrap

Preserve the signed RAM address for all three tables. Test full-row and separate scale-column relocations at the repeated XZ loads (0x954 and 0x96c), the row stride and wrapped lane arithmetic. Full 0/0, 732/732 B. Normal 0/0, 732/732 B.

Patch from column-stride.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -373,5 +373,5 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vx = ((u32)attachment_pos.x << 16) + ((u32)offset.vx << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vy = ((u32)attachment_pos.y << 16) + ((u32)offset.vy << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vz = ((u32)attachment_pos.z << 16) + ((u32)offset.vz << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
     offset.vx = vector.vx >> 16;
@@ -380,5 +380,5 @@
     scale_stride = sizeof(ShlScaleRow);
-    vector.vx = *PS1_P(s32, PS1_A(D_800D979C) + level * scale_stride) + 0x1000;
-    vector.vz = *PS1_P(s32, PS1_A(D_800D979C) + level * scale_stride) + 0x1000;
-    vector.vy = *PS1_P(s32, PS1_A(Shl09_attachment_scales) + level * scale_stride) + 0x1000;
+    vector.vx = (u32)*PS1_P(s32, PS1_A(D_800D979C) + level * scale_stride) + 0x1000;
+    vector.vz = (u32)*PS1_P(s32, PS1_A(D_800D979C) + level * scale_stride) + 0x1000;
+    vector.vy = (u32)*PS1_P(s32, PS1_A(Shl09_attachment_scales) + level * scale_stride) + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
```

### column-wrap

Preserve the signed RAM address for all three tables. Test full-row and separate scale-column relocations at the repeated XZ loads (0x954 and 0x96c), the row stride and wrapped lane arithmetic. Full 17/874, 728/732 B. Normal 17/874, 728/732 B.

Patch from column-stride-wrap.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -339,3 +339,2 @@
     s32 level;
-    s32 scale_stride;
     s32 contact_value;
@@ -379,6 +378,5 @@
     offset.vz = vector.vz >> 16;
-    scale_stride = sizeof(ShlScaleRow);
-    vector.vx = (u32)*PS1_P(s32, PS1_A(D_800D979C) + level * scale_stride) + 0x1000;
-    vector.vz = (u32)*PS1_P(s32, PS1_A(D_800D979C) + level * scale_stride) + 0x1000;
-    vector.vy = (u32)*PS1_P(s32, PS1_A(Shl09_attachment_scales) + level * scale_stride) + 0x1000;
+    vector.vx = (u32)*PS1_P(s32, PS1_A(D_800D979C) + level * (s32)sizeof(ShlScaleRow)) + 0x1000;
+    vector.vz = (u32)*PS1_P(s32, PS1_A(D_800D979C) + level * (s32)sizeof(ShlScaleRow)) + 0x1000;
+    vector.vy = (u32)*PS1_P(s32, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow)) + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
```

### named-fields

Translate each selected table address through PS1 RAM. Keep the selector signed and preserve reads beyond the nominal eight rows. Full 17/1160, 720/732 B. Normal 17/1160, 720/732 B.

Patch from working source.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -299,5 +299,5 @@
 /* Builds the record's matrix +0x8C: the identity scaled by 0x1000, times the player's matrix (Player_work +0x248); the vector (0, 0x1000, 0) turned by it,
- * times 0x50 / 16, then (as 8.8) times Shl09_attachment_offsets[level] and added to the base position D_800B5578 as 16.16, gives the near-object position (its upper
+ * times 0x50 / 16, then (as 8.8) times *PS1_P(__typeof__(Shl09_attachment_offsets[0]), PS1_A(&Shl09_attachment_offsets[0]) + (u32)level * sizeof(Shl09_attachment_offsets[0])) and added to the base position D_800B5578 as 16.16, gives the near-object position (its upper
  * halves); the matrix is then scaled by the row Shl09_attachment_scales[level] + 0x1000, and the record is registered in the near-object table (Nearobj_append_pair) with
- * that position and its own (+0x14), the radius Shl09_attachment_radii[level], the flag 0x4000 and the player's table value (slot 9) | 0x28000000; the words
+ * that position and its own (+0x14), the radius *PS1_P(__typeof__(Shl09_attachment_radii[0]), PS1_A(&Shl09_attachment_radii[0]) + (u32)level * sizeof(Shl09_attachment_radii[0])), the flag 0x4000 and the player's table value (slot 9) | 0x28000000; the words
  * +0xBC/+0xC0 are cleared. sel is the player's signed byte +0x53C. */
@@ -371,5 +371,5 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * Shl09_attachment_offsets[level];
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * Shl09_attachment_offsets[level];
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * Shl09_attachment_offsets[level];
+    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * *PS1_P(__typeof__(Shl09_attachment_offsets[0]), PS1_A(&Shl09_attachment_offsets[0]) + (u32)level * sizeof(Shl09_attachment_offsets[0]));
+    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * *PS1_P(__typeof__(Shl09_attachment_offsets[0]), PS1_A(&Shl09_attachment_offsets[0]) + (u32)level * sizeof(Shl09_attachment_offsets[0]));
+    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * *PS1_P(__typeof__(Shl09_attachment_offsets[0]), PS1_A(&Shl09_attachment_offsets[0]) + (u32)level * sizeof(Shl09_attachment_offsets[0]));
     offset.vx = vector.vx >> 16;
@@ -377,7 +377,7 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vz = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vy = Shl09_attachment_scales[level].y + 0x1000;
+    vector.vx = *PS1_P(__typeof__(Shl09_attachment_scales[0].xz), PS1_A(&Shl09_attachment_scales[0].xz) + (u32)level * sizeof(Shl09_attachment_scales[0])) + 0x1000;
+    vector.vz = *PS1_P(__typeof__(Shl09_attachment_scales[0].xz), PS1_A(&Shl09_attachment_scales[0].xz) + (u32)level * sizeof(Shl09_attachment_scales[0])) + 0x1000;
+    vector.vy = *PS1_P(__typeof__(Shl09_attachment_scales[0].y), PS1_A(&Shl09_attachment_scales[0].y) + (u32)level * sizeof(Shl09_attachment_scales[0])) + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
-    Nearobj_append_pair((u8 *)&offset, Shl09_attachment_radii[level], (u8 *)&rec->pos, Shl09_attachment_radii[level], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    Nearobj_append_pair((u8 *)&offset, *PS1_P(__typeof__(Shl09_attachment_radii[0]), PS1_A(&Shl09_attachment_radii[0]) + (u32)level * sizeof(Shl09_attachment_radii[0])), (u8 *)&rec->pos, *PS1_P(__typeof__(Shl09_attachment_radii[0]), PS1_A(&Shl09_attachment_radii[0]) + (u32)level * sizeof(Shl09_attachment_radii[0])), 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
```

### offset-radius-values

Name the selected offset and radius at their original sampling phases, after ApplyMatrix and the second ScaleMatrix respectively; check whether the three scale loads still use indexed relocations. Full 69/4406, 720/732 B. Normal 69/4406, 720/732 B.

Patch from working source.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -337,3 +337,6 @@
     MATRIX *effect_matrix;
+    s32 distance;
+    s32 radius;
     s32 level;
+    s32 scale_stride;
     s32 contact_value;
@@ -371,5 +374,6 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * Shl09_attachment_offsets[level];
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * Shl09_attachment_offsets[level];
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * Shl09_attachment_offsets[level];
+    distance = *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vx = ((u32)attachment_pos.x << 16) + ((u32)offset.vx << 8) * distance;
+    vector.vy = ((u32)attachment_pos.y << 16) + ((u32)offset.vy << 8) * distance;
+    vector.vz = ((u32)attachment_pos.z << 16) + ((u32)offset.vz << 8) * distance;
     offset.vx = vector.vx >> 16;
@@ -377,7 +381,9 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vz = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vy = Shl09_attachment_scales[level].y + 0x1000;
+    scale_stride = sizeof(ShlScaleRow);
+    vector.vx = (u32)PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->xz + 0x1000;
+    vector.vz = (u32)PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->xz + 0x1000;
+    vector.vy = (u32)PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->y + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
-    Nearobj_append_pair((u8 *)&offset, Shl09_attachment_radii[level], (u8 *)&rec->pos, Shl09_attachment_radii[level], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    radius = *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32));
+    Nearobj_append_pair((u8 *)&offset, radius, (u8 *)&rec->pos, radius, 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
```

### offset-value

Name the selected offset and radius at their original sampling phases, after ApplyMatrix and the second ScaleMatrix respectively; check whether the three scale loads still use indexed relocations. Full 61/3776, 720/732 B. Normal 61/3776, 720/732 B.

Patch from offset-radius-values.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -338,3 +338,2 @@
     s32 distance;
-    s32 radius;
     s32 level;
@@ -386,4 +385,3 @@
     ScaleMatrix(effect_matrix, &vector);
-    radius = *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32));
-    Nearobj_append_pair((u8 *)&offset, radius, (u8 *)&rec->pos, radius, 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    Nearobj_append_pair((u8 *)&offset, *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32)), (u8 *)&rec->pos, *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32)), 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
```

### radius-value

Name the selected offset and radius at their original sampling phases, after ApplyMatrix and the second ScaleMatrix respectively; check whether the three scale loads still use indexed relocations. Full 10/640, 732/732 B. Normal 10/640, 732/732 B.

Patch from offset-value.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -337,3 +337,3 @@
     MATRIX *effect_matrix;
-    s32 distance;
+    s32 radius;
     s32 level;
@@ -373,6 +373,5 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    distance = *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
-    vector.vx = ((u32)attachment_pos.x << 16) + ((u32)offset.vx << 8) * distance;
-    vector.vy = ((u32)attachment_pos.y << 16) + ((u32)offset.vy << 8) * distance;
-    vector.vz = ((u32)attachment_pos.z << 16) + ((u32)offset.vz << 8) * distance;
+    vector.vx = ((u32)attachment_pos.x << 16) + ((u32)offset.vx << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vy = ((u32)attachment_pos.y << 16) + ((u32)offset.vy << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vz = ((u32)attachment_pos.z << 16) + ((u32)offset.vz << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
     offset.vx = vector.vx >> 16;
@@ -385,3 +384,4 @@
     ScaleMatrix(effect_matrix, &vector);
-    Nearobj_append_pair((u8 *)&offset, *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32)), (u8 *)&rec->pos, *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32)), 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    radius = *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32));
+    Nearobj_append_pair((u8 *)&offset, radius, (u8 *)&rec->pos, radius, 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
```

### row

Preserve the signed RAM address for all three tables. Test full-row and separate scale-column relocations at the repeated XZ loads (0x954 and 0x96c), the row stride and wrapped lane arithmetic. Full 12/565, 720/732 B. Normal 12/565, 720/732 B.

Patch from working source.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -371,5 +371,5 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * Shl09_attachment_offsets[level];
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * Shl09_attachment_offsets[level];
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * Shl09_attachment_offsets[level];
+    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
     offset.vx = vector.vx >> 16;
@@ -377,7 +377,7 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vz = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vy = Shl09_attachment_scales[level].y + 0x1000;
+    vector.vx = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow))->xz + 0x1000;
+    vector.vz = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow))->xz + 0x1000;
+    vector.vy = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow))->y + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
-    Nearobj_append_pair((u8 *)&offset, Shl09_attachment_radii[level], (u8 *)&rec->pos, Shl09_attachment_radii[level], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    Nearobj_append_pair((u8 *)&offset, *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32)), (u8 *)&rec->pos, *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32)), 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
```

### row-helper

Preserve the signed RAM address for all three tables. Test full-row and separate scale-column relocations at the repeated XZ loads (0x954 and 0x96c), the row stride and wrapped lane arithmetic. Full 12/565, 720/732 B. Normal 12/565, 720/732 B.

Patch from row.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -331,2 +331,4 @@
  * shl_09_Shl09_update_attachment_matrix. */
+static inline s32 Shl09_scale_xz(s32 level) { return PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow))->xz; }
+static inline s32 Shl09_scale_y(s32 level) { return PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow))->y; }
 void Shl09_update_attachment_matrix(StgRec *rec) {
@@ -377,5 +379,5 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow))->xz + 0x1000;
-    vector.vz = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow))->xz + 0x1000;
-    vector.vy = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow))->y + 0x1000;
+    vector.vx = Shl09_scale_xz(level) + 0x1000;
+    vector.vz = Shl09_scale_xz(level) + 0x1000;
+    vector.vy = Shl09_scale_y(level) + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
```

### row-stride

Preserve the signed RAM address for all three tables. Test full-row and separate scale-column relocations at the repeated XZ loads (0x954 and 0x96c), the row stride and wrapped lane arithmetic. Full 0/0, 732/732 B. Normal 0/0, 732/732 B.

Patch from row-helper.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -331,4 +331,2 @@
  * shl_09_Shl09_update_attachment_matrix. */
-static inline s32 Shl09_scale_xz(s32 level) { return PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow))->xz; }
-static inline s32 Shl09_scale_y(s32 level) { return PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * (s32)sizeof(ShlScaleRow))->y; }
 void Shl09_update_attachment_matrix(StgRec *rec) {
@@ -340,2 +338,3 @@
     s32 level;
+    s32 scale_stride;
     s32 contact_value;
@@ -379,5 +378,6 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_scale_xz(level) + 0x1000;
-    vector.vz = Shl09_scale_xz(level) + 0x1000;
-    vector.vy = Shl09_scale_y(level) + 0x1000;
+    scale_stride = sizeof(ShlScaleRow);
+    vector.vx = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->xz + 0x1000;
+    vector.vz = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->xz + 0x1000;
+    vector.vy = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->y + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
```

### row-stride-wrap

Preserve the signed RAM address for all three tables. Test full-row and separate scale-column relocations at the repeated XZ loads (0x954 and 0x96c), the row stride and wrapped lane arithmetic. Full 0/0, 732/732 B. Normal 0/0, 732/732 B.

Patch from row-stride.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -372,5 +372,5 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vx = ((u32)attachment_pos.x << 16) + ((u32)offset.vx << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vy = ((u32)attachment_pos.y << 16) + ((u32)offset.vy << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vz = ((u32)attachment_pos.z << 16) + ((u32)offset.vz << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
     offset.vx = vector.vx >> 16;
@@ -379,5 +379,5 @@
     scale_stride = sizeof(ShlScaleRow);
-    vector.vx = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->xz + 0x1000;
-    vector.vz = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->xz + 0x1000;
-    vector.vy = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->y + 0x1000;
+    vector.vx = (u32)PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->xz + 0x1000;
+    vector.vz = (u32)PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->xz + 0x1000;
+    vector.vy = (u32)PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->y + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
```

### row-strides

Translate each selected table address through PS1 RAM. Keep the selector signed and preserve reads beyond the nominal eight rows. Full 17/1160, 720/732 B. Normal 17/1160, 720/732 B.

Patch from working source.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -299,5 +299,5 @@
 /* Builds the record's matrix +0x8C: the identity scaled by 0x1000, times the player's matrix (Player_work +0x248); the vector (0, 0x1000, 0) turned by it,
- * times 0x50 / 16, then (as 8.8) times Shl09_attachment_offsets[level] and added to the base position D_800B5578 as 16.16, gives the near-object position (its upper
+ * times 0x50 / 16, then (as 8.8) times *PS1_P(__typeof__(Shl09_attachment_offsets[0]), PS1_A(Shl09_attachment_offsets) + (u32)level * sizeof(Shl09_attachment_offsets[0])) and added to the base position D_800B5578 as 16.16, gives the near-object position (its upper
  * halves); the matrix is then scaled by the row Shl09_attachment_scales[level] + 0x1000, and the record is registered in the near-object table (Nearobj_append_pair) with
- * that position and its own (+0x14), the radius Shl09_attachment_radii[level], the flag 0x4000 and the player's table value (slot 9) | 0x28000000; the words
+ * that position and its own (+0x14), the radius *PS1_P(__typeof__(Shl09_attachment_radii[0]), PS1_A(Shl09_attachment_radii) + (u32)level * sizeof(Shl09_attachment_radii[0])), the flag 0x4000 and the player's table value (slot 9) | 0x28000000; the words
  * +0xBC/+0xC0 are cleared. sel is the player's signed byte +0x53C. */
@@ -371,5 +371,5 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * Shl09_attachment_offsets[level];
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * Shl09_attachment_offsets[level];
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * Shl09_attachment_offsets[level];
+    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * *PS1_P(__typeof__(Shl09_attachment_offsets[0]), PS1_A(Shl09_attachment_offsets) + (u32)level * sizeof(Shl09_attachment_offsets[0]));
+    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * *PS1_P(__typeof__(Shl09_attachment_offsets[0]), PS1_A(Shl09_attachment_offsets) + (u32)level * sizeof(Shl09_attachment_offsets[0]));
+    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * *PS1_P(__typeof__(Shl09_attachment_offsets[0]), PS1_A(Shl09_attachment_offsets) + (u32)level * sizeof(Shl09_attachment_offsets[0]));
     offset.vx = vector.vx >> 16;
@@ -377,7 +377,7 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vz = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vy = Shl09_attachment_scales[level].y + 0x1000;
+    vector.vx = *PS1_P(__typeof__(Shl09_attachment_scales[0].xz), PS1_A(Shl09_attachment_scales) + (u32)((u8 *)&Shl09_attachment_scales[0].xz - (u8 *)Shl09_attachment_scales) + (u32)level * sizeof(Shl09_attachment_scales[0])) + 0x1000;
+    vector.vz = *PS1_P(__typeof__(Shl09_attachment_scales[0].xz), PS1_A(Shl09_attachment_scales) + (u32)((u8 *)&Shl09_attachment_scales[0].xz - (u8 *)Shl09_attachment_scales) + (u32)level * sizeof(Shl09_attachment_scales[0])) + 0x1000;
+    vector.vy = *PS1_P(__typeof__(Shl09_attachment_scales[0].y), PS1_A(Shl09_attachment_scales) + (u32)((u8 *)&Shl09_attachment_scales[0].y - (u8 *)Shl09_attachment_scales) + (u32)level * sizeof(Shl09_attachment_scales[0])) + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
-    Nearobj_append_pair((u8 *)&offset, Shl09_attachment_radii[level], (u8 *)&rec->pos, Shl09_attachment_radii[level], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    Nearobj_append_pair((u8 *)&offset, *PS1_P(__typeof__(Shl09_attachment_radii[0]), PS1_A(Shl09_attachment_radii) + (u32)level * sizeof(Shl09_attachment_radii[0])), (u8 *)&rec->pos, *PS1_P(__typeof__(Shl09_attachment_radii[0]), PS1_A(Shl09_attachment_radii) + (u32)level * sizeof(Shl09_attachment_radii[0])), 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
```

### scale-row

Name the selected offset and radius at their original sampling phases, after ApplyMatrix and the second ScaleMatrix respectively; check whether the three scale loads still use indexed relocations. Full 12/565, 720/732 B. Normal 12/565, 720/732 B.

Patch from working source.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -337,3 +337,5 @@
     MATRIX *effect_matrix;
+    ShlScaleRow *scale;
     s32 level;
+    s32 scale_stride;
     s32 contact_value;
@@ -371,5 +373,5 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * Shl09_attachment_offsets[level];
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * Shl09_attachment_offsets[level];
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * Shl09_attachment_offsets[level];
+    vector.vx = ((u32)attachment_pos.x << 16) + ((u32)offset.vx << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vy = ((u32)attachment_pos.y << 16) + ((u32)offset.vy << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vz = ((u32)attachment_pos.z << 16) + ((u32)offset.vz << 8) * *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
     offset.vx = vector.vx >> 16;
@@ -377,7 +379,9 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vz = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vy = Shl09_attachment_scales[level].y + 0x1000;
+    scale_stride = sizeof(ShlScaleRow);
+    scale = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride);
+    vector.vx = (u32)scale->xz + 0x1000;
+    vector.vz = (u32)scale->xz + 0x1000;
+    vector.vy = (u32)scale->y + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
-    Nearobj_append_pair((u8 *)&offset, Shl09_attachment_radii[level], (u8 *)&rec->pos, Shl09_attachment_radii[level], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    Nearobj_append_pair((u8 *)&offset, *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32)), (u8 *)&rec->pos, *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32)), 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
```

### typed-lookup

Name the selected offset and radius at their original sampling phases, after ApplyMatrix and the second ScaleMatrix respectively; check whether the three scale loads still use indexed relocations. Full 17/1069, 732/732 B. Normal 17/1069, 732/732 B.

Patch from working source.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -331,2 +331,5 @@
  * shl_09_Shl09_update_attachment_matrix. */
+static inline s32 Shl09_table_value(s32 *table, s32 level) {
+    return *PS1_P(s32, PS1_A(table) + level * sizeof(*table));
+}
 void Shl09_update_attachment_matrix(StgRec *rec) {
@@ -338,2 +341,3 @@
     s32 level;
+    s32 scale_stride;
     s32 contact_value;
@@ -371,5 +375,5 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * Shl09_attachment_offsets[level];
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * Shl09_attachment_offsets[level];
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * Shl09_attachment_offsets[level];
+    vector.vx = ((u32)attachment_pos.x << 16) + ((u32)offset.vx << 8) * Shl09_table_value(Shl09_attachment_offsets, level);
+    vector.vy = ((u32)attachment_pos.y << 16) + ((u32)offset.vy << 8) * Shl09_table_value(Shl09_attachment_offsets, level);
+    vector.vz = ((u32)attachment_pos.z << 16) + ((u32)offset.vz << 8) * Shl09_table_value(Shl09_attachment_offsets, level);
     offset.vx = vector.vx >> 16;
@@ -377,7 +381,8 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vz = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vy = Shl09_attachment_scales[level].y + 0x1000;
+    scale_stride = sizeof(ShlScaleRow);
+    vector.vx = (u32)PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->xz + 0x1000;
+    vector.vz = (u32)PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->xz + 0x1000;
+    vector.vy = (u32)PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->y + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
-    Nearobj_append_pair((u8 *)&offset, Shl09_attachment_radii[level], (u8 *)&rec->pos, Shl09_attachment_radii[level], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    Nearobj_append_pair((u8 *)&offset, Shl09_table_value(Shl09_attachment_radii, level), (u8 *)&rec->pos, Shl09_table_value(Shl09_attachment_radii, level), 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
```

### values-and-row

Name the selected offset and radius at their original sampling phases, after ApplyMatrix and the second ScaleMatrix respectively; check whether the three scale loads still use indexed relocations. Full 74/4936, 708/732 B. Normal 74/4936, 708/732 B.

Patch from working source.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -337,3 +337,7 @@
     MATRIX *effect_matrix;
+    s32 distance;
+    s32 radius;
+    ShlScaleRow *scale;
     s32 level;
+    s32 scale_stride;
     s32 contact_value;
@@ -371,5 +375,6 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * Shl09_attachment_offsets[level];
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * Shl09_attachment_offsets[level];
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * Shl09_attachment_offsets[level];
+    distance = *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * (s32)sizeof(s32));
+    vector.vx = ((u32)attachment_pos.x << 16) + ((u32)offset.vx << 8) * distance;
+    vector.vy = ((u32)attachment_pos.y << 16) + ((u32)offset.vy << 8) * distance;
+    vector.vz = ((u32)attachment_pos.z << 16) + ((u32)offset.vz << 8) * distance;
     offset.vx = vector.vx >> 16;
@@ -377,7 +382,10 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vz = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vy = Shl09_attachment_scales[level].y + 0x1000;
+    scale_stride = sizeof(ShlScaleRow);
+    scale = PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride);
+    vector.vx = (u32)scale->xz + 0x1000;
+    vector.vz = (u32)scale->xz + 0x1000;
+    vector.vy = (u32)scale->y + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
-    Nearobj_append_pair((u8 *)&offset, Shl09_attachment_radii[level], (u8 *)&rec->pos, Shl09_attachment_radii[level], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    radius = *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * (s32)sizeof(s32));
+    Nearobj_append_pair((u8 *)&offset, radius, (u8 *)&rec->pos, radius, 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
```

### window

Preserve the signed RAM address for all three tables. Test full-row and separate scale-column relocations at the repeated XZ loads (0x954 and 0x96c), the row stride and wrapped lane arithmetic. Full 12/565, 720/732 B. Normal 12/565, 720/732 B.

Patch from working source.

```diff
--- src/ovl/shl_09/text.c
+++ src/ovl/shl_09/text.c
@@ -331,2 +331,4 @@
  * shl_09_Shl09_update_attachment_matrix. */
+typedef s32 s32Window[256];
+typedef ShlScaleRow ShlScaleRowWindow[256];
 void Shl09_update_attachment_matrix(StgRec *rec) {
@@ -371,5 +373,5 @@
     offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * Shl09_attachment_offsets[level];
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * Shl09_attachment_offsets[level];
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * Shl09_attachment_offsets[level];
+    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * (*PS1_P(s32Window, PS1_A(Shl09_attachment_offsets) - 128 * sizeof(s32)))[level + 128];
+    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * (*PS1_P(s32Window, PS1_A(Shl09_attachment_offsets) - 128 * sizeof(s32)))[level + 128];
+    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * (*PS1_P(s32Window, PS1_A(Shl09_attachment_offsets) - 128 * sizeof(s32)))[level + 128];
     offset.vx = vector.vx >> 16;
@@ -377,7 +379,7 @@
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vz = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vy = Shl09_attachment_scales[level].y + 0x1000;
+    vector.vx = (*PS1_P(ShlScaleRowWindow, PS1_A(Shl09_attachment_scales) - 128 * sizeof(ShlScaleRow)))[level + 128].xz + 0x1000;
+    vector.vz = (*PS1_P(ShlScaleRowWindow, PS1_A(Shl09_attachment_scales) - 128 * sizeof(ShlScaleRow)))[level + 128].xz + 0x1000;
+    vector.vy = (*PS1_P(ShlScaleRowWindow, PS1_A(Shl09_attachment_scales) - 128 * sizeof(ShlScaleRow)))[level + 128].y + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
-    Nearobj_append_pair((u8 *)&offset, Shl09_attachment_radii[level], (u8 *)&rec->pos, Shl09_attachment_radii[level], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    Nearobj_append_pair((u8 *)&offset, (*PS1_P(s32Window, PS1_A(Shl09_attachment_radii) - 128 * sizeof(s32)))[level + 128], (u8 *)&rec->pos, (*PS1_P(s32Window, PS1_A(Shl09_attachment_radii) - 128 * sizeof(s32)))[level + 128], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
```

## shl_0d/text / Shl_append_beam_segments

### axis-pair

At 0x5a0 the start-step computation uses v1 instead of v0. The full and tail phases each miss a hazard nop after the first start product (0x5b4/0x70c). Change the lifetimes of the two endpoint phases. Full 75/1990, 776/776 B. Normal 75/1990, 776/776 B.

Patch from working source.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -238,6 +238,6 @@
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
@@ -253,6 +253,6 @@
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
```

### endpoint-helper

At 0x5a0 the start-step computation uses v1 instead of v0. The full and tail phases each miss a hazard nop after the first start product (0x5b4/0x70c). Change the lifetimes of the two endpoint phases. Full 4/210, 768/776 B. Normal 4/210, 768/776 B.

Patch from working source.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -216,2 +216,8 @@
  * nops (the 8 B) and one v0/v1 choice for start_step. The PS1 build retains the assembly. */
+static inline void Shl0d_place_endpoint(SVECTOR *point, StgRec *rec, VECTOR *step, u8 scale) {
+    point->vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step->vx * scale) >> 16;
+    point->vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step->vy * scale) >> 16;
+    point->vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step->vz * scale) >> 16;
+}
+
 void Shl_append_beam_segments(StgRec *rec) {
@@ -237,8 +243,4 @@
         start_step = segment_offset | 1;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        Shl0d_place_endpoint(&end_pos, rec, &step, end_step);
+        Shl0d_place_endpoint(&start_pos, rec, &step, start_step);
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
@@ -252,8 +254,4 @@
         start_step = tail_offset;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        Shl0d_place_endpoint(&end_pos, rec, &step, end_step);
+        Shl0d_place_endpoint(&start_pos, rec, &step, start_step);
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
```

### late-start

At 0x5a0 the start-step computation uses v1 instead of v0. The full and tail phases each miss a hazard nop after the first start product (0x5b4/0x70c). Change the lifetimes of the two endpoint phases. Full 4/210, 768/776 B. Normal 4/210, 768/776 B.

Patch from working source.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -236,3 +236,2 @@
         end_step = segment_offset | 6;
-        start_step = segment_offset | 1;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
@@ -240,2 +239,3 @@
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
+        start_step = segment_offset | 1;
         start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
@@ -251,3 +251,2 @@
         end_step = tail_offset | tail_steps;
-        start_step = tail_offset;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
@@ -255,2 +254,3 @@
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
+        start_step = tail_offset;
         start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
```

### products-x

Isolate the start-point product before the end-point stores to expose the multiply latency on the x axis. Full 55/1863, 764/776 B. Normal 55/1863, 764/776 B.

Patch from working source.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -237,2 +237,3 @@
         start_step = segment_offset | 1;
+        { u32 start_delta = (u32)step.vx * start_step;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
@@ -240,5 +241,6 @@
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + start_delta) >> 16;
         start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        }
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
@@ -252,2 +254,3 @@
         start_step = tail_offset;
+        { u32 start_delta = (u32)step.vx * start_step;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
@@ -255,5 +258,6 @@
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + start_delta) >> 16;
         start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        }
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
```

### products-y

Isolate the start-point product before the end-point stores to expose the multiply latency on the y axis. Full 50/1746, 772/776 B. Normal 50/1746, 772/776 B.

Patch from working source.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -237,2 +237,3 @@
         start_step = segment_offset | 1;
+        { u32 start_delta = (u32)step.vy * start_step;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
@@ -241,4 +242,5 @@
         start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + start_delta) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        }
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
@@ -252,2 +254,3 @@
         start_step = tail_offset;
+        { u32 start_delta = (u32)step.vy * start_step;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
@@ -256,4 +259,5 @@
         start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + start_delta) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        }
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
```

### products-z

Isolate the start-point product before the end-point stores to expose the multiply latency on the z axis. Full 4/210, 768/776 B. Normal 4/210, 768/776 B.

Patch from working source.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -237,2 +237,3 @@
         start_step = segment_offset | 1;
+        { u32 start_delta = (u32)step.vz * start_step;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
@@ -242,3 +243,4 @@
         start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + start_delta) >> 16;
+        }
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
@@ -252,2 +254,3 @@
         start_step = tail_offset;
+        { u32 start_delta = (u32)step.vz * start_step;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
@@ -257,3 +260,4 @@
         start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + start_delta) >> 16;
+        }
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
```

### sample-axis-origin

Test whether the segment step representation or a fixed origin shared by its two endpoints restores the first multiplier register at 0x5a0 and the two load-delay slots at 0x5b4 and 0x70c. Full 67/2245, 784/776 B. Normal 67/2245, 784/776 B.

Patch from products-z.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -218,2 +218,3 @@
     VECTOR step;
+    StgMove *motion = (StgMove *)rec;
     SVECTOR end_pos;
@@ -237,9 +238,10 @@
         start_step = segment_offset | 1;
-        { u32 start_delta = (u32)step.vz * start_step;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
+        {
+        s32 origin_x = motion->fix.x;
+        end_pos.vx = (s32)((u32)origin_x + (u32)step.vx * end_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
+        start_pos.vx = (s32)((u32)origin_x + (u32)step.vx * start_step) >> 16;
         start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + start_delta) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         }
@@ -254,9 +256,10 @@
         start_step = tail_offset;
-        { u32 start_delta = (u32)step.vz * start_step;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
+        {
+        s32 origin_x = motion->fix.x;
+        end_pos.vx = (s32)((u32)origin_x + (u32)step.vx * end_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
+        start_pos.vx = (s32)((u32)origin_x + (u32)step.vx * start_step) >> 16;
         start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + start_delta) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         }
```

### sample-fixed-origin

Test whether the segment step representation or a fixed origin shared by its two endpoints restores the first multiplier register at 0x5a0 and the two load-delay slots at 0x5b4 and 0x70c. Full 112/4354, 756/776 B. Normal 112/4354, 756/776 B.

Patch from sample-axis-origin.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -240,8 +240,14 @@
         s32 origin_x = motion->fix.x;
+        {
+        s32 origin_y = motion->fix.y;
+        {
+        s32 origin_z = motion->fix.z;
         end_pos.vx = (s32)((u32)origin_x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
+        end_pos.vy = (s32)((u32)origin_y + (u32)step.vy * end_step) >> 16;
+        end_pos.vz = (s32)((u32)origin_z + (u32)step.vz * end_step) >> 16;
         start_pos.vx = (s32)((u32)origin_x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        start_pos.vy = (s32)((u32)origin_y + (u32)step.vy * start_step) >> 16;
+        start_pos.vz = (s32)((u32)origin_z + (u32)step.vz * start_step) >> 16;
+        }
+        }
         }
@@ -258,8 +264,14 @@
         s32 origin_x = motion->fix.x;
+        {
+        s32 origin_y = motion->fix.y;
+        {
+        s32 origin_z = motion->fix.z;
         end_pos.vx = (s32)((u32)origin_x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
+        end_pos.vy = (s32)((u32)origin_y + (u32)step.vy * end_step) >> 16;
+        end_pos.vz = (s32)((u32)origin_z + (u32)step.vz * end_step) >> 16;
         start_pos.vx = (s32)((u32)origin_x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        start_pos.vy = (s32)((u32)origin_y + (u32)step.vy * start_step) >> 16;
+        start_pos.vz = (s32)((u32)origin_z + (u32)step.vz * start_step) >> 16;
+        }
+        }
         }
```

### second-endpoint-last

At 0x5a0 the start-step computation uses v1 instead of v0. The full and tail phases each miss a hazard nop after the first start product (0x5b4/0x70c). Change the lifetimes of the two endpoint phases. Full 22/636, 764/776 B. Normal 22/636, 764/776 B.

Patch from working source.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -237,2 +237,5 @@
         start_step = segment_offset | 1;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
@@ -240,5 +243,2 @@
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
@@ -252,2 +252,5 @@
         start_step = tail_offset;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
@@ -255,5 +258,2 @@
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
```

### segment-step-pair

Test whether the segment step representation or a fixed origin shared by its two endpoints restores the first multiplier register at 0x5a0 and the two load-delay slots at 0x5b4 and 0x70c. Full 79/1325, 784/776 B. Normal 79/1325, 784/776 B.

Patch from working source.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -223,4 +223,3 @@
     s32 segment_offset;
-    u8 end_step;
-    u8 start_step;
+    struct { u8 start, end; } steps;
     s32 tail_steps;
@@ -235,10 +234,10 @@
         segment_offset = segment * 8;
-        end_step = segment_offset | 6;
-        start_step = segment_offset | 1;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        steps.end = segment_offset | 6;
+        steps.start = segment_offset | 1;
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * steps.end) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * steps.end) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * steps.end) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * steps.start) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * steps.start) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * steps.start) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
@@ -250,10 +249,10 @@
         s32 tail_offset = segment * 8;
-        end_step = tail_offset | tail_steps;
-        start_step = tail_offset;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        steps.end = tail_offset | tail_steps;
+        steps.start = tail_offset;
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * steps.end) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * steps.end) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * steps.end) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * steps.start) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * steps.start) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * steps.start) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
```

### signed-fixed-components

Test whether the segment step representation or a fixed origin shared by its two endpoints restores the first multiplier register at 0x5a0 and the two load-delay slots at 0x5b4 and 0x70c. Full 102/2772, 764/776 B. Normal 102/2772, 764/776 B.

Patch from working source.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -217,3 +217,3 @@
 void Shl_append_beam_segments(StgRec *rec) {
-    VECTOR step;
+    s32 step_x, step_y, step_z;
     SVECTOR end_pos;
@@ -229,5 +229,5 @@
     PS1_RESIDUE(start_pos.pad);
-    step.vx = rec->f44 * 256;
-    step.vy = rec->f46 * 256;
-    step.vz = rec->f48 * 256;
+    step_x = rec->f44 * 256;
+    step_y = rec->f46 * 256;
+    step_z = rec->f48 * 256;
     beam = (Shl0dBeam *)((u8 *)rec + 0xBC); /* PS1-layout */
@@ -237,8 +237,8 @@
         start_step = segment_offset | 1;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step_x * end_step) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step_y * end_step) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step_z * end_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step_x * start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step_y * start_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step_z * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
@@ -252,8 +252,8 @@
         start_step = tail_offset;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step_x * end_step) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step_y * end_step) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step_z * end_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step_x * start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step_y * start_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step_z * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
```

### step-pair-at-use

Test whether the segment step representation or a fixed origin shared by its two endpoints restores the first multiplier register at 0x5a0 and the two load-delay slots at 0x5b4 and 0x70c. Full 82/1745, 788/776 B. Normal 82/1745, 788/776 B.

Patch from working source.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -223,4 +223,3 @@
     s32 segment_offset;
-    u8 end_step;
-    u8 start_step;
+    struct { u8 start, end; } steps;
     s32 tail_steps;
@@ -235,10 +234,11 @@
         segment_offset = segment * 8;
-        end_step = segment_offset | 6;
-        start_step = segment_offset | 1;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        steps.end = segment_offset | 6;
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * steps.end) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * steps.end) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * steps.end) >> 16;
+
+        steps.start = segment_offset | 1;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * steps.start) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * steps.start) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * steps.start) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
@@ -250,10 +250,11 @@
         s32 tail_offset = segment * 8;
-        end_step = tail_offset | tail_steps;
-        start_step = tail_offset;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        steps.end = tail_offset | tail_steps;
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * steps.end) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * steps.end) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * steps.end) >> 16;
+
+        steps.start = tail_offset;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * steps.start) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * steps.start) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * steps.start) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
```

### unsigned-step-vector

Test whether the segment step representation or a fixed origin shared by its two endpoints restores the first multiplier register at 0x5a0 and the two load-delay slots at 0x5b4 and 0x70c. Full 4/210, 768/776 B. Normal 4/210, 768/776 B.

Patch from working source.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -217,3 +217,3 @@
 void Shl_append_beam_segments(StgRec *rec) {
-    VECTOR step;
+    struct { u32 vx, vy, vz; } step;
     SVECTOR end_pos;
@@ -237,8 +237,8 @@
         start_step = segment_offset | 1;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + step.vx * end_step) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + step.vy * end_step) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + step.vz * end_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + step.vx * start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + step.vy * start_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
@@ -252,8 +252,8 @@
         start_step = tail_offset;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + step.vx * end_step) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + step.vy * end_step) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + step.vz * end_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + step.vx * start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + step.vy * start_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
```

## st14/interactive_and_patrol_actors / Stg_actor_init

### aggregate-pairs

Group each adjacent pair of reset words and vary the lifetime of the second table base against these writes. Full 17/344, 300/300 B. Normal 17/344, 300/300 B.

Patch from working source.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,6 +1903,13 @@
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    typedef struct { u32 first, second; } ResetPair;
+    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
+    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
@@ -1919,11 +1926,12 @@
     actor->f78 = PS1_A(D_80115BE0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    *chase_reset = (ResetPair){0, 0};
+    *motion_reset = (ResetPair){0, 0};
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
```

### builtin-tail-clear

Clear the actual heading aggregate at +36c and keep all three member widths. Check whether assignment or an object-sized clear yields the final word store. Full 16/1370, 308/300 B. Normal 16/1370, 308/300 B.

Patch from aggregate-pairs.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,6 +1902,8 @@
 void Stg_actor_init(StgRec *actor) {
+
+    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
+
     u32 type_flags;
-    typedef struct { u32 first, second; } ResetPair;
-    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
-    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
     u8 *descriptor;
@@ -1932,4 +1934,6 @@
     actor->fB2 = 0;
-    *chase_reset = (ResetPair){0, 0};
-    *motion_reset = (ResetPair){0, 0};
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    __builtin_memset(&hit->heading, 0, sizeof(hit->heading));
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### chase-result-and-flags

Use the two actual chase/ground words and the hit-position/flag fields confirmed by the sibling handlers. Keep the +0x36c split lanes at their declared widths. Full 8/420, 300/300 B. Normal 8/420, 300/300 B.

Patch from builtin-tail-clear.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,6 +1903,4 @@

-    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
     ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
-
     u32 type_flags;
@@ -1936,4 +1934,4 @@
     hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    __builtin_memset(&hit->heading, 0, sizeof(hit->heading));
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### chase-status-declared-lanes

Use only the two chase-status words consumed by the update and walk handlers. Set the two remaining words through their parent halfword and byte members with the computed-word operation (literal-zero use withheld). Full 0/0, 300/300 B. Normal 0/0, 300/300 B.

Patch from chase-result-and-flags.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1898,2 +1898,10 @@
  * Runs bank/model setup and the animation helper, then enters state 1. */
+/* The update stores the chase result at +0x358. The ground check updates flags
+ * at +0x35C, and the walk step tests bits 0 and 2 of that word. */
+typedef struct {
+    s32 chase_result;
+    u32 ground_flags;
+} StgActorChaseStatus;
+PS1_LAYOUT(StgActorChaseStatus, 8);
+
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
@@ -1902,5 +1910,3 @@
 void Stg_actor_init(StgRec *actor) {
-
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
+    StgActorChaseStatus *status;
     u32 type_flags;
@@ -1908,3 +1914,3 @@
     s32 life;
-    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */

@@ -1932,6 +1938,7 @@
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    status = (StgActorChaseStatus *)((u8 *)actor + 0x358); /* PS1-layout */
+    status->chase_result = 0;
+    status->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
+    PS1_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
@@ -1940,3 +1947,3 @@
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
```

### clear-word-both-chase-result-and-flags

Use the computed-word assignment operation on the declared half/byte/byte members. Its PS1 arm is a member store; the component macro casts a scalar and moves the heading store ahead of the descriptor load. Full 0/0, 300/300 B. Normal 0/0, 300/300 B.

Patch from working source.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,7 +1902,14 @@
 void Stg_actor_init(StgRec *actor) {
+
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
@@ -1919,11 +1926,14 @@
     actor->f78 = PS1_A(D_80115BE0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
```

### clear-word-both-parent-macros

Use the computed-word assignment operation on the declared half/byte/byte members. Its PS1 arm is a member store; the component macro casts a scalar and moves the heading store ahead of the descriptor load. Full 6/130, 300/300 B. Normal 6/130, 300/300 B.

Patch from clear-word-both-chase-result-and-flags.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,4 +1903,2 @@

-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -1932,4 +1930,4 @@
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
```

### clear-word-first-parent-macros

Use the computed-word assignment operation on the declared half/byte/byte members. Its PS1 arm is a member store; the component macro casts a scalar and moves the heading store ahead of the descriptor load. Full 9/335, 300/300 B. Normal 9/335, 300/300 B.

Patch from clear-word-both-parent-macros.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1933,3 +1933,3 @@
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
-    STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### clear-word-last-hit-flags-heading

Use the computed-word assignment operation on the declared half/byte/byte members. Its PS1 arm is a member store; the component macro casts a scalar and moves the heading store ahead of the descriptor load. Full 6/130, 300/300 B. Normal 6/130, 300/300 B.

Patch from clear-word-first-parent-macros.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,2 +1903,4 @@

+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -1932,4 +1934,4 @@
     STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    hit->hit_flags = 0;
+    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### clear-word-last-parent-macros

Use the computed-word assignment operation on the declared half/byte/byte members. Its PS1 arm is a member store; the component macro casts a scalar and moves the heading store ahead of the descriptor load. Full 8/190, 300/300 B. Normal 8/190, 300/300 B.

Patch from clear-word-last-hit-flags-heading.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,4 +1903,2 @@

-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -1934,4 +1932,4 @@
     STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    hit->hit_flags = 0;
-    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### clear-word-last-typed-actor-tail

Use the computed-word assignment operation on the declared half/byte/byte members. Its PS1 arm is a member store; the component macro casts a scalar and moves the heading store ahead of the descriptor load. Full 0/0, 300/300 B. Normal 0/0, 300/300 B.

Patch from clear-word-last-parent-macros.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,2 +1903,4 @@

+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -1930,6 +1932,6 @@
     actor->fB2 = 0;
-    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
-    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### entry-before-resets

Sample the descriptor life before the header clear and separate the second kind/table lookup from tail resets. Full 17/830, 296/300 B. Normal 17/830, 296/300 B.

Patch from clear-word-last-typed-actor-tail.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,5 +1902,2 @@
 void Stg_actor_init(StgRec *actor) {
-
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -1931,8 +1928,8 @@
     actor->f6E = life << 4;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
+    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
+    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
+    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
     type_flags = descriptor[0xB] | 0x01000000;
```

### flat-actor-tail

Use the two actual chase/ground words and the hit-position/flag fields confirmed by the sibling handlers. Keep the +0x36c split lanes at their declared widths. Full 6/220, 300/300 B. Normal 6/220, 300/300 B.

Patch from entry-before-resets.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,2 +1902,5 @@
 void Stg_actor_init(StgRec *actor) {
+
+    typedef struct { u8 prefix[0x358]; s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)actor;
     u32 type_flags;
@@ -1928,8 +1931,8 @@
     actor->f6E = life << 4;
+    actor->fB2 = 0;
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
     type_flags = descriptor[0xB] | 0x01000000;
```

### heading-lane-copy

Use the two actual chase/ground words and the hit-position/flag fields confirmed by the sibling handlers. Keep the +0x36c split lanes at their declared widths. Full 3/305, 304/300 B. Normal 3/305, 304/300 B.

Patch from flat-actor-tail.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,4 +1903,4 @@

-    typedef struct { u8 prefix[0x358]; s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)actor;
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -1935,3 +1935,4 @@
     hit->hit_flags = 0;
-    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
+    hit->f36C = 0;
+    STG_SET_BYTE_PAIR(hit->f36E, hit->f36F, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### hit-flags-heading

Use the two actual chase/ground words and the hit-position/flag fields confirmed by the sibling handlers. Keep the +0x36c split lanes at their declared widths. Full 9/335, 300/300 B. Normal 9/335, 300/300 B.

Patch from heading-lane-copy.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1932,7 +1932,6 @@
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
     hit->hit_flags = 0;
-    hit->f36C = 0;
-    STG_SET_BYTE_PAIR(hit->f36E, hit->f36F, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### kind-after-b2

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 11/640, 300/300 B. Normal 11/640, 300/300 B.

Patch from hit-flags-heading.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,5 +1903,5 @@

-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
+    u32 *kind_table;
+    u32 kind;
     u8 *descriptor;
@@ -1929,2 +1929,3 @@
     actor->f74 = 0;
+    kind_table = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
@@ -1932,7 +1933,8 @@
     actor->fB2 = 0;
+    kind = actor->f02;
     STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
     STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    hit->hit_flags = 0;
-    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    descriptor = PS1_P(u8, kind_table[kind]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### kind-before-resets

Sample the descriptor life before the header clear and separate the second kind/table lookup from tail resets. Full 10/250, 300/300 B. Normal 10/250, 300/300 B.

Patch from working source.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,6 +1903,11 @@
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 kind;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
@@ -1919,5 +1924,8 @@
     actor->f78 = PS1_A(D_80115BE0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
@@ -1927,3 +1935,3 @@
     *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[kind])[0xB] | 0x01000000;
     actor->f37C = 0x100;
```

### life-flag-descriptors

Sample the descriptor life before the header clear and separate the second kind/table lookup from tail resets. Full 10/250, 300/300 B. Normal 10/250, 300/300 B.

Patch from kind-before-resets.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1904,3 +1904,2 @@
     u8 *descriptor;
-    s32 kind;
     s32 life;
@@ -1929,3 +1928,2 @@
     actor->f6E = life << 4;
-    kind = actor->f02;
     actor->fB2 = 0;
@@ -1935,3 +1933,4 @@
     *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[kind])[0xB] | 0x01000000;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
```

### life-header-helper

Sample the descriptor life before the header clear and separate the second kind/table lookup from tail resets. Full 10/250, 300/300 B. Normal 10/250, 300/300 B.

Patch from life-flag-descriptors.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1924,6 +1924,6 @@
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    life = descriptor[8];
+    life = descriptor[8] << 4;
+    actor->fB0 = life;
+    actor->f6E = life;
     actor->f74 = 0;
-    actor->fB0 = life << 4;
-    actor->f6E = life << 4;
     actor->fB2 = 0;
```

### load-after-tail-clears

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 11/640, 300/300 B. Normal 11/640, 300/300 B.

Patch from life-header-helper.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,3 +1902,6 @@
 void Stg_actor_init(StgRec *actor) {
+
     u32 type_flags;
+    u32 *kind_table;
+    u32 kind;
     u8 *descriptor;
@@ -1924,12 +1927,13 @@
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    life = descriptor[8] << 4;
-    actor->fB0 = life;
-    actor->f6E = life;
+    life = descriptor[8];
     actor->f74 = 0;
+    kind_table = PS1_P(u32, D_80098844);
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    descriptor = PS1_P(u8, kind_table[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### memset-tail-pairs

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 27/2058, 328/300 B. Normal 27/2058, 328/300 B.

Patch from load-after-tail-clears.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1932,8 +1932,7 @@
     actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
-    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
-    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, kind_table[actor->f02]);
+    __builtin_memset((u8 *)actor + 0x358, 0, 8);
+    __builtin_memset((u8 *)actor + 0x368, 0, 8);
+    descriptor = PS1_P(u8, kind_table[kind]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### memset-tail-words

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 34/2858, 360/300 B. Normal 34/2858, 360/300 B.

Patch from memset-tail-pairs.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1934,4 +1934,6 @@
     actor->fB2 = 0;
-    __builtin_memset((u8 *)actor + 0x358, 0, 8);
-    __builtin_memset((u8 *)actor + 0x368, 0, 8);
+    __builtin_memset((u8 *)actor + 0x358, 0, 4);
+    __builtin_memset((u8 *)actor + 0x35c, 0, 4);
+    __builtin_memset((u8 *)actor + 0x368, 0, 4);
+    __builtin_memset((u8 *)actor + 0x36c, 0, 4);
     descriptor = PS1_P(u8, kind_table[kind]);
```

### named-tail-initializer

Clear the actual heading aggregate at +36c and keep all three member widths. Check whether assignment or an object-sized clear yields the final word store. Full 25/2014, 324/300 B. Normal 25/2014, 324/300 B.

Patch from memset-tail-words.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,5 +1903,7 @@

+    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
+    HeadingState zero = {0, 0, 0};
     u32 type_flags;
-    u32 *kind_table;
-    u32 kind;
     u8 *descriptor;
@@ -1929,12 +1931,10 @@
     actor->f74 = 0;
-    kind_table = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
-    kind = actor->f02;
     actor->fB2 = 0;
-    __builtin_memset((u8 *)actor + 0x358, 0, 4);
-    __builtin_memset((u8 *)actor + 0x35c, 0, 4);
-    __builtin_memset((u8 *)actor + 0x368, 0, 4);
-    __builtin_memset((u8 *)actor + 0x36c, 0, 4);
-    descriptor = PS1_P(u8, kind_table[kind]);
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    hit->heading = zero;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### pair-members

Group each adjacent pair of reset words and vary the lifetime of the second table base against these writes. Full 0/0, 300/300 B. Normal 0/0, 300/300 B.

Patch from named-tail-initializer.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,8 +1902,6 @@
 void Stg_actor_init(StgRec *actor) {
-
-    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
-    HeadingState zero = {0, 0, 0};
     u32 type_flags;
+    typedef struct { u32 first, second; } ResetPair;
+    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
+    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
     u8 *descriptor;
@@ -1934,6 +1932,6 @@
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    hit->heading = zero;
+    chase_reset->first = 0;
+    chase_reset->second = 0;
+    motion_reset->first = 0;
+    motion_reset->second = 0;
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### parent-macros

Replace the private word overlays with actual halfword and byte fields, and compare direct clears to the named PS1 word operations. Full 10/250, 300/300 B. Normal 10/250, 300/300 B.

Patch from pair-members.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,6 +1902,4 @@
 void Stg_actor_init(StgRec *actor) {
+
     u32 type_flags;
-    typedef struct { u32 first, second; } ResetPair;
-    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
-    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
     u8 *descriptor;
@@ -1932,6 +1930,6 @@
     actor->fB2 = 0;
-    chase_reset->first = 0;
-    chase_reset->second = 0;
-    motion_reset->first = 0;
-    motion_reset->second = 0;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### read-table-and-kind

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 11/640, 300/300 B. Normal 11/640, 300/300 B.

Patch from parent-macros.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1904,2 +1904,4 @@
     u32 type_flags;
+    u32 *kind_table;
+    u32 kind;
     u8 *descriptor;
@@ -1927,4 +1929,6 @@
     actor->f74 = 0;
+    kind_table = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
@@ -1934,3 +1938,3 @@
     STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    descriptor = PS1_P(u8, kind_table[kind]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### record-address-before-b2

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 17/830, 296/300 B. Normal 17/830, 296/300 B.

Patch from read-table-and-kind.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1932,3 +1932,3 @@
     actor->f6E = life << 4;
-    kind = actor->f02;
+    descriptor = PS1_P(u8, kind_table[actor->f02]);
     actor->fB2 = 0;
@@ -1938,3 +1938,2 @@
     STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, kind_table[kind]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### separate-tail-fields

Clear the actual heading aggregate at +36c and keep all three member widths. Check whether assignment or an object-sized clear yields the final word store. Full 5/410, 308/300 B. Normal 5/410, 308/300 B.

Patch from record-address-before-b2.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,5 +1903,7 @@

+    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
+
     u32 type_flags;
-    u32 *kind_table;
-    u32 kind;
     u8 *descriptor;
@@ -1929,11 +1931,12 @@
     actor->f74 = 0;
-    kind_table = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
-    descriptor = PS1_P(u8, kind_table[actor->f02]);
     actor->fB2 = 0;
-    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
-    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    hit->heading.f36C = 0;
+    hit->heading.f36E = 0;
+    hit->heading.f36F = 0;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### slot-before-pairs

Group each adjacent pair of reset words and vary the lifetime of the second table base against these writes. Full 2/20, 300/300 B. Normal 2/20, 300/300 B.

Patch from separate-tail-fields.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,8 +1902,7 @@
 void Stg_actor_init(StgRec *actor) {
-
-    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
-
     u32 type_flags;
+    typedef struct { u32 first, second; } ResetPair;
+    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
+    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
+    u32 *records;
     u8 *descriptor;
@@ -1933,10 +1932,9 @@
     actor->f6E = life << 4;
+    records = PS1_P(u32, D_80098844) + actor->f02;
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    hit->heading.f36C = 0;
-    hit->heading.f36E = 0;
-    hit->heading.f36F = 0;
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    chase_reset->first = 0;
+    chase_reset->second = 0;
+    motion_reset->first = 0;
+    motion_reset->second = 0;
+    descriptor = PS1_P(u8, *records);
     type_flags = descriptor[0xB] | 0x01000000;
```

### static-tail-initializer

Clear the actual heading aggregate at +36c and keep all three member widths. Check whether assignment or an object-sized clear yields the final word store. Full 16/1670, 320/300 B. Normal 16/1670, 320/300 B.

Patch from slot-before-pairs.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,7 +1902,8 @@
 void Stg_actor_init(StgRec *actor) {
+
+    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
+    static const HeadingState zero = {0, 0, 0};
     u32 type_flags;
-    typedef struct { u32 first, second; } ResetPair;
-    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
-    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
-    u32 *records;
     u8 *descriptor;
@@ -1932,9 +1933,8 @@
     actor->f6E = life << 4;
-    records = PS1_P(u32, D_80098844) + actor->f02;
     actor->fB2 = 0;
-    chase_reset->first = 0;
-    chase_reset->second = 0;
-    motion_reset->first = 0;
-    motion_reset->second = 0;
-    descriptor = PS1_P(u8, *records);
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    hit->heading = zero;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### store-life-direct

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 20/1225, 288/300 B. Normal 20/1225, 288/300 B.

Patch from static-tail-initializer.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,7 +1903,5 @@

-    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
-    static const HeadingState zero = {0, 0, 0};
     u32 type_flags;
+    u32 *kind_table;
+    u32 kind;
     u8 *descriptor;
@@ -1929,12 +1927,13 @@
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    life = descriptor[8];
+    kind_table = PS1_P(u32, D_80098844);
+    actor->fB0 = descriptor[8] << 4;
+    actor->f6E = actor->fB0;
     actor->f74 = 0;
-    actor->fB0 = life << 4;
-    actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    hit->heading = zero;
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    descriptor = PS1_P(u8, kind_table[kind]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### table-after-gauge

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 11/640, 300/300 B. Normal 11/640, 300/300 B.

Patch from store-life-direct.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1927,6 +1927,7 @@
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
+    actor->f74 = 0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
     kind_table = PS1_P(u32, D_80098844);
-    actor->fB0 = descriptor[8] << 4;
-    actor->f6E = actor->fB0;
-    actor->f74 = 0;
     kind = actor->f02;
```

### table-and-kind-tail

Use the two actual chase/ground words and the hit-position/flag fields confirmed by the sibling handlers. Keep the +0x36c split lanes at their declared widths. Full 11/640, 300/300 B. Normal 11/640, 300/300 B.

Patch from table-after-gauge.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1903,7 +1903,9 @@

+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
-    u32 *kind_table;
-    u32 kind;
     u8 *descriptor;
     s32 life;
+    u32 *kinds;
+    u32 kind;
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
@@ -1929,12 +1931,12 @@
     actor->f74 = 0;
+    kinds = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
-    kind_table = PS1_P(u32, D_80098844);
     kind = actor->f02;
     actor->fB2 = 0;
-    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
-    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, kind_table[kind]);
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
+    descriptor = PS1_P(u8, kinds[kind]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### table-between-life-and-kind

Group each adjacent pair of reset words and vary the lifetime of the second table base against these writes. Full 0/0, 300/300 B. Normal 0/0, 300/300 B.

Patch from table-and-kind-tail.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,10 +1902,9 @@
 void Stg_actor_init(StgRec *actor) {
-
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
+    typedef struct { u32 first, second; } ResetPair;
+    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
+    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
+    u32 *records;
     u8 *descriptor;
     s32 life;
-    u32 *kinds;
-    u32 kind;
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
@@ -1931,12 +1930,11 @@
     actor->f74 = 0;
-    kinds = PS1_P(u32, D_80098844);
+    records = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
-    kind = actor->f02;
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, kinds[kind]);
+    chase_reset->first = 0;
+    chase_reset->second = 0;
+    motion_reset->first = 0;
+    motion_reset->second = 0;
+    descriptor = PS1_P(u8, records[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### tail-direct-fields

Replace the private word overlays with actual halfword and byte fields, and compare direct clears to the named PS1 word operations. Full 12/1410, 324/300 B. Normal 12/1410, 324/300 B.

Patch from table-between-life-and-kind.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,7 +1902,7 @@
 void Stg_actor_init(StgRec *actor) {
+    typedef struct { s16 z, w, f35C, f35E; } ChaseReset;
+    typedef struct { u16 f368; u8 f36A, f36B; s16 f36C; u8 f36E, f36F; } MotionReset;
+    typedef struct { ChaseReset chase; u8 gap[8]; MotionReset motion; } ActorReset;
+    ActorReset *reset = (ActorReset *)((u8 *)actor + 0x358);
     u32 type_flags;
-    typedef struct { u32 first, second; } ResetPair;
-    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
-    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
-    u32 *records;
     u8 *descriptor;
@@ -1930,3 +1930,2 @@
     actor->f74 = 0;
-    records = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
@@ -1934,7 +1933,13 @@
     actor->fB2 = 0;
-    chase_reset->first = 0;
-    chase_reset->second = 0;
-    motion_reset->first = 0;
-    motion_reset->second = 0;
-    descriptor = PS1_P(u8, records[actor->f02]);
+    reset->chase.z = 0;
+    reset->chase.w = 0;
+    reset->chase.f35C = 0;
+    reset->chase.f35E = 0;
+    reset->motion.f368 = 0;
+    reset->motion.f36A = 0;
+    reset->motion.f36B = 0;
+    reset->motion.f36C = 0;
+    reset->motion.f36E = 0;
+    reset->motion.f36F = 0;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### tail-macros

Replace the private word overlays with actual halfword and byte fields, and compare direct clears to the named PS1 word operations. Full 10/250, 300/300 B. Normal 10/250, 300/300 B.

Patch from tail-direct-fields.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1933,12 +1933,6 @@
     actor->fB2 = 0;
-    reset->chase.z = 0;
-    reset->chase.w = 0;
-    reset->chase.f35C = 0;
-    reset->chase.f35E = 0;
-    reset->motion.f368 = 0;
-    reset->motion.f36A = 0;
-    reset->motion.f36B = 0;
-    reset->motion.f36C = 0;
-    reset->motion.f36E = 0;
-    reset->motion.f36F = 0;
+    STG_SET_HALF_PAIR(reset->chase.z, reset->chase.w, 0, 0);
+    STG_SET_HALF_PAIR(reset->chase.f35C, reset->chase.f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(reset->motion.f368, reset->motion.f36A, reset->motion.f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(reset->motion.f36C, reset->motion.f36E, reset->motion.f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### tail-macros-kind-direct

Replace the private word overlays with actual halfword and byte fields, and compare direct clears to the named PS1 word operations. Full 10/250, 300/300 B. Normal 10/250, 300/300 B.

Patch from tail-macros.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1937,4 +1937,3 @@
     STG_SET_HALF_BYTE_BYTE(reset->motion.f36C, reset->motion.f36E, reset->motion.f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    type_flags = descriptor[0xB] | 0x01000000;
+    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
     actor->f37C = 0x100;
```

### tail-macros-life-direct

Replace the private word overlays with actual halfword and byte fields, and compare direct clears to the named PS1 word operations. Full 10/250, 300/300 B. Normal 10/250, 300/300 B.

Patch from tail-macros-kind-direct.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1928,6 +1928,5 @@
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    life = descriptor[8];
+    actor->fB0 = descriptor[8] << 4;
+    actor->f6E = actor->fB0;
     actor->f74 = 0;
-    actor->fB0 = life << 4;
-    actor->f6E = life << 4;
     actor->fB2 = 0;
@@ -1937,3 +1936,4 @@
     STG_SET_HALF_BYTE_BYTE(reset->motion.f36C, reset->motion.f36E, reset->motion.f36F, 0, 0, 0);
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
```

### two-tail-macros

Replace the private word overlays with actual halfword and byte fields, and compare direct clears to the named PS1 word operations. Full 10/250, 300/300 B. Normal 10/250, 300/300 B.

Patch from tail-macros-life-direct.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1905,3 +1905,4 @@
     typedef struct { ChaseReset chase; u8 gap[8]; MotionReset motion; } ActorReset;
-    ActorReset *reset = (ActorReset *)((u8 *)actor + 0x358);
+    ChaseReset *chase = (ChaseReset *)((u8 *)actor + 0x358);
+    MotionReset *motion = (MotionReset *)((u8 *)actor + 0x368);
     u32 type_flags;
@@ -1928,10 +1929,11 @@
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    actor->fB0 = descriptor[8] << 4;
-    actor->f6E = actor->fB0;
+    life = descriptor[8];
     actor->f74 = 0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
     actor->fB2 = 0;
-    STG_SET_HALF_PAIR(reset->chase.z, reset->chase.w, 0, 0);
-    STG_SET_HALF_PAIR(reset->chase.f35C, reset->chase.f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(reset->motion.f368, reset->motion.f36A, reset->motion.f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(reset->motion.f36C, reset->motion.f36E, reset->motion.f36F, 0, 0, 0);
+    STG_SET_HALF_PAIR(chase->z, chase->w, 0, 0);
+    STG_SET_HALF_PAIR(chase->f35C, chase->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(motion->f368, motion->f36A, motion->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(motion->f36C, motion->f36E, motion->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### typed-actor-tail

Use the two actual chase/ground words and the hit-position/flag fields confirmed by the sibling handlers. Keep the +0x36c split lanes at their declared widths. Full 6/220, 300/300 B. Normal 6/220, 300/300 B.

Patch from two-tail-macros.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,7 +1902,5 @@
 void Stg_actor_init(StgRec *actor) {
-    typedef struct { s16 z, w, f35C, f35E; } ChaseReset;
-    typedef struct { u16 f368; u8 f36A, f36B; s16 f36C; u8 f36E, f36F; } MotionReset;
-    typedef struct { ChaseReset chase; u8 gap[8]; MotionReset motion; } ActorReset;
-    ChaseReset *chase = (ChaseReset *)((u8 *)actor + 0x358);
-    MotionReset *motion = (MotionReset *)((u8 *)actor + 0x368);
+
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -1934,6 +1932,6 @@
     actor->fB2 = 0;
-    STG_SET_HALF_PAIR(chase->z, chase->w, 0, 0);
-    STG_SET_HALF_PAIR(chase->f35C, chase->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(motion->f368, motion->f36A, motion->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(motion->f36C, motion->f36E, motion->f36F, 0, 0, 0);
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### typed-index-before-pairs

Group each adjacent pair of reset words and vary the lifetime of the second table base against these writes. Full 0/0, 300/300 B. Normal 0/0, 300/300 B.

Patch from typed-actor-tail.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1902,6 +1902,7 @@
 void Stg_actor_init(StgRec *actor) {
-
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
+    typedef struct { u32 first, second; } ResetPair;
+    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
+    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
+    u32 *records;
     u8 *descriptor;
@@ -1931,8 +1932,9 @@
     actor->f6E = life << 4;
+    records = PS1_P(u32, D_80098844);
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    chase_reset->first = 0;
+    chase_reset->second = 0;
+    motion_reset->first = 0;
+    motion_reset->second = 0;
+    descriptor = PS1_P(u8, records[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
```

## st14/boss_and_lake_group / St14_step_walk_and_turn

### blend-arguments

At 0x334 and 0x448 the second product should survive in t1 until addition. Split interpolation into two endpoint contributions or consume the decrement result directly. Full 4/20, 1076/1076 B. Normal 4/20, 1076/1076 B.

Patch from working source.

```diff
--- src/ovl/st14/boss_and_lake_group.c
+++ src/ovl/st14/boss_and_lake_group.c
@@ -206,2 +206,6 @@
 #ifdef NON_MATCHING
+static inline s32 St14_blend_heading(s32 first, s32 ticks, s32 target, s32 duration) {
+    s32 elapsed = duration - ticks;
+    return (s32)((u32)(ticks * first) + (u32)elapsed * target) / duration;
+}
 void St14_step_walk_and_turn(StgRec *rec) {
@@ -240,3 +244,3 @@
         group->f8--;
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        rec->f56 = St14_blend_heading(group->f38, (s16)group->f8, group->f3A, group->fA);
         if ((s16)group->f8 == 0) {
@@ -271,3 +275,3 @@
         group->f8--;
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        rec->f56 = St14_blend_heading(group->f38, (s16)group->f8, group->f3A, group->fA);
         if ((s16)group->f8 == 0) {
```

### decrement-sample

At 0x334 and 0x448 the second product should survive in t1 until addition. Split interpolation into two endpoint contributions or consume the decrement result directly. Full 4/20, 1076/1076 B. Normal 4/20, 1076/1076 B.

Patch from working source.

```diff
--- src/ovl/st14/boss_and_lake_group.c
+++ src/ovl/st14/boss_and_lake_group.c
@@ -239,4 +239,6 @@
     case 1:
-        group->f8--;
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        {
+            s16 remaining = --group->f8;
+            rec->f56 = (remaining * group->f38 + (group->fA - remaining) * group->f3A) / group->fA;
+        }
         if ((s16)group->f8 == 0) {
@@ -270,4 +272,6 @@
     case 5:
-        group->f8--;
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        {
+            s16 remaining = --group->f8;
+            rec->f56 = (remaining * group->f38 + (group->fA - remaining) * group->f3A) / group->fA;
+        }
         if ((s16)group->f8 == 0) {
```

### keypair

At 0x334 and 0x448 the second product should survive in t1 until addition. Split interpolation into two endpoint contributions or consume the decrement result directly. Full 74/2078, 1108/1076 B. Normal 74/2078, 1108/1076 B.

Patch from working source.

```diff
--- src/ovl/st14/boss_and_lake_group.c
+++ src/ovl/st14/boss_and_lake_group.c
@@ -206,2 +206,3 @@
 #ifdef NON_MATCHING
+typedef struct { s32 start; s32 end; } St14TurnTerms;
 void St14_step_walk_and_turn(StgRec *rec) {
@@ -240,3 +241,8 @@
         group->f8--;
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        {
+            St14TurnTerms terms;
+            terms.start = (s16)group->f8 * group->f38;
+            terms.end = (group->fA - (s16)group->f8) * group->f3A;
+            rec->f56 = (s32)((u32)terms.start + terms.end) / group->fA;
+        }
         if ((s16)group->f8 == 0) {
@@ -271,3 +277,8 @@
         group->f8--;
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        {
+            St14TurnTerms terms;
+            terms.start = (s16)group->f8 * group->f38;
+            terms.end = (group->fA - (s16)group->f8) * group->f3A;
+            rec->f56 = (s32)((u32)terms.start + terms.end) / group->fA;
+        }
         if ((s16)group->f8 == 0) {
```

### keypair-reverse

At 0x334 and 0x448 the second product should survive in t1 until addition. Split interpolation into two endpoint contributions or consume the decrement result directly. Full 70/2358, 1116/1076 B. Normal 70/2358, 1116/1076 B.

Patch from keypair.

```diff
--- src/ovl/st14/boss_and_lake_group.c
+++ src/ovl/st14/boss_and_lake_group.c
@@ -243,4 +243,4 @@
             St14TurnTerms terms;
+            terms.end = (group->fA - (s16)group->f8) * group->f3A;
             terms.start = (s16)group->f8 * group->f38;
-            terms.end = (group->fA - (s16)group->f8) * group->f3A;
             rec->f56 = (s32)((u32)terms.start + terms.end) / group->fA;
@@ -279,4 +279,4 @@
             St14TurnTerms terms;
+            terms.end = (group->fA - (s16)group->f8) * group->f3A;
             terms.start = (s16)group->f8 * group->f38;
-            terms.end = (group->fA - (s16)group->f8) * group->f3A;
             rec->f56 = (s32)((u32)terms.start + terms.end) / group->fA;
```

## st17/point_actors_shots / St17_draw_sphere_quads

### capture-coordinates

The target keeps the red shift in s8 and texture V in s7 from 0x7d34. Compare separately captured channel and texture values over the primitive allocation. Full 69/4155, 476/496 B. Normal 69/4155, 476/496 B.

Patch from working source.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -4161,2 +4161,4 @@
     u32 c;
+    u32 red;
+    u32 texture_v = 0;
     s32 radius;
@@ -4165,3 +4167,3 @@
     u32 a;
-    u32 b;
+    u32 b, xy, zw;

@@ -4170,2 +4172,3 @@
     c = (u8)(fx->f0F * 6);
+    red = c << 16;
     radius = (s8)fx->f0D * 2 + 0x64;
@@ -4181,9 +4184,11 @@
         packet = Effect_take_sprite_primitive();
-        packet[1] = (c << 16) | (c << 8 | 0x2E000000) | c;
-        packet[3] = 0x3D480040;
-        packet[5] = 0x4E005F;
+        xy = PS1_GET_HALF_PAIR_WORD(pos.x, pos.y);
+        zw = PS1_GET_HALF_PAIR_WORD(pos.z, pos.w);
+        packet[1] = red | ((c << 8) | 0x2E000000u) | c;
+        packet[3] = texture_v | 0x3D480040;
+        packet[5] = texture_v | 0x4E005F;
         packet[7] = 0x1F40;
         packet[9] = 0x1F5F;
-        packet[2] = *(u32 *)&pos.x;     /* PS1-layout: x, y */
-        packet[4] = *(u32 *)&pos.z;     /* PS1-layout: z, w */
+        packet[2] = xy;     /* PS1-layout: x, y */
+        packet[4] = zw;     /* PS1-layout: z, w */
         switch (D_800C4C50) {
```

### captured-red-product

The target keeps the red shift in s8 and texture V in s7 from 0x7d34. Compare separately captured channel and texture values over the primitive allocation. Full 69/4155, 476/496 B. Normal 69/4155, 476/496 B.

Patch from capture-coordinates.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -4167,3 +4167,3 @@
     u32 a;
-    u32 b, xy, zw;
+    u32 b;

@@ -4184,4 +4184,2 @@
         packet = Effect_take_sprite_primitive();
-        xy = PS1_GET_HALF_PAIR_WORD(pos.x, pos.y);
-        zw = PS1_GET_HALF_PAIR_WORD(pos.z, pos.w);
         packet[1] = red | ((c << 8) | 0x2E000000u) | c;
@@ -4191,4 +4189,4 @@
         packet[9] = 0x1F5F;
-        packet[2] = xy;     /* PS1-layout: x, y */
-        packet[4] = zw;     /* PS1-layout: z, w */
+        packet[2] = PS1_GET_HALF_PAIR_WORD(pos.x, pos.y);     /* PS1-layout: x, y */
+        packet[4] = PS1_GET_HALF_PAIR_WORD(pos.z, pos.w);     /* PS1-layout: z, w */
         switch (D_800C4C50) {
```

### grouped-uv-components

The target keeps the red shift in s8 and texture V in s7 from 0x7d34. Compare separately captured channel and texture values over the primitive allocation. Full 67/4137, 476/496 B. Normal 67/4137, 476/496 B.

Patch from captured-red-product.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -4185,4 +4185,4 @@
         packet[1] = red | ((c << 8) | 0x2E000000u) | c;
-        packet[3] = texture_v | 0x3D480040;
-        packet[5] = texture_v | 0x4E005F;
+        packet[3] = (texture_v << 8 | 0x40) | (0x3D48u << 16);
+        packet[5] = (texture_v << 8 | 0x5F) | (0x4Eu << 16);
         packet[7] = 0x1F40;
```

### paired-angle-record

The target keeps the red shift in s8 and texture V in s7 from 0x7d34. Compare separately captured channel and texture values over the primitive allocation. Full 69/4155, 476/496 B. Normal 69/4155, 476/496 B.

Patch from grouped-uv-components.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -4156,3 +4156,4 @@
 void St17_draw_sphere_quads(StgFx *fx, s32 a1, s32 a2) {
-    u8 *ang;
+    typedef struct { u8 azimuth, elevation; } AnglePair;
+    AnglePair *ang;
     u32 *packet;
@@ -4170,3 +4171,3 @@
     PS1_RESIDUE(pos.w); /* never written: the primitive copies the whole word */
-    ang = (u8 *)fx + 0x28; /* PS1-layout: the 12 angle pairs of the record */
+    ang = (AnglePair *)((u8 *)fx + 0x28); /* PS1-layout: the 12 angle pairs of the record */
     c = (u8)(fx->f0F * 6);
@@ -4176,6 +4177,6 @@
     do {
-        a = ang[(i & 0xFF) * 2 + 1] << 7;
+        a = ang[(u8)i].elevation << 7;
         sy = rsin(a) * radius >> 12;
         h = rcos(a) * radius >> 12;
-        b = ang[(i & 0xFF) * 2] << 7;
+        b = ang[(u8)i].azimuth << 7;
         pos.x = fx->f1C + (rcos(b) * h >> 12);
@@ -4185,4 +4186,4 @@
         packet[1] = red | ((c << 8) | 0x2E000000u) | c;
-        packet[3] = (texture_v << 8 | 0x40) | (0x3D48u << 16);
-        packet[5] = (texture_v << 8 | 0x5F) | (0x4Eu << 16);
+        packet[3] = texture_v | 0x3D480040;
+        packet[5] = texture_v | 0x4E005F;
         packet[7] = 0x1F40;
```

### signed-radius-and-shade

The target keeps the red shift in s8 and texture V in s7 from 0x7d34. Compare separately captured channel and texture values over the primitive allocation. Full 43/2614, 488/496 B. Normal 44/2619, 488/496 B.

Patch from paired-angle-record.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -4156,4 +4156,3 @@
 void St17_draw_sphere_quads(StgFx *fx, s32 a1, s32 a2) {
-    typedef struct { u8 azimuth, elevation; } AnglePair;
-    AnglePair *ang;
+    u8 *ang;
     u32 *packet;
@@ -4161,6 +4160,6 @@
     u32 i;
-    u32 c;
+    u8 c;
     u32 red;
     u32 texture_v = 0;
-    s32 radius;
+    s16 radius;
     s32 sy;
@@ -4171,3 +4170,3 @@
     PS1_RESIDUE(pos.w); /* never written: the primitive copies the whole word */
-    ang = (AnglePair *)((u8 *)fx + 0x28); /* PS1-layout: the 12 angle pairs of the record */
+    ang = (u8 *)fx + 0x28; /* PS1-layout: the 12 angle pairs of the record */
     c = (u8)(fx->f0F * 6);
@@ -4177,6 +4176,6 @@
     do {
-        a = ang[(u8)i].elevation << 7;
+        a = ang[(i & 0xFF) * 2 + 1] << 7;
         sy = rsin(a) * radius >> 12;
         h = rcos(a) * radius >> 12;
-        b = ang[(u8)i].azimuth << 7;
+        b = ang[(i & 0xFF) * 2] << 7;
         pos.x = fx->f1C + (rcos(b) * h >> 12);
```

## st17/point_actors_shots / St17_init_random_drift_motion

### sample-r-rec-slot

Pass the random sample into a single inline dispatcher together with the record and effect slot. The original copies the sample at 0x57c4 before the mode branch at 0x57d0. Full 24/215, 664/668 B. Normal 23/210, 664/668 B.

Patch from working source.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2995,14 +2995,3 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
-void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
-    StgSlotAB *slot = (StgSlotAB *)slot_raw;
-    u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */
-
-    rec->f00 |= 2;
-    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
-    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
-    slot->f0 = 0;
-    slot->f1 = 0;
-    slot->f4 = 0;
-    slot->f6 = 0;
-    r = rand();
+static inline void St17_initialize_sampled_mode(u32 r, StgRec * rec, StgSlotAB * slot) {
     switch (rec->f03) {
@@ -3057,2 +3046,17 @@
     }
+}
+
+void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
+    StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */
+
+    rec->f00 |= 2;
+    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
+    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
+    slot->f0 = 0;
+    slot->f1 = 0;
+    slot->f4 = 0;
+    slot->f6 = 0;
+    r = rand();
+    St17_initialize_sampled_mode(r, rec, slot);
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
```

### sample-rec-r-slot

Pass the random sample into a single inline dispatcher together with the record and effect slot. The original copies the sample at 0x57c4 before the mode branch at 0x57d0. Full 24/215, 664/668 B. Normal 23/210, 664/668 B.

Patch from sample-r-rec-slot.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2995,3 +2995,3 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
-static inline void St17_initialize_sampled_mode(u32 r, StgRec * rec, StgSlotAB * slot) {
+static inline void St17_initialize_sampled_mode(StgRec * rec, u32 r, StgSlotAB * slot) {
     switch (rec->f03) {
@@ -3060,3 +3060,3 @@
     r = rand();
-    St17_initialize_sampled_mode(r, rec, slot);
+    St17_initialize_sampled_mode(rec, r, slot);
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
```

### sample-slot-rec-r

Pass the random sample into a single inline dispatcher together with the record and effect slot. The original copies the sample at 0x57c4 before the mode branch at 0x57d0. Full 24/215, 664/668 B. Normal 23/210, 664/668 B.

Patch from sample-rec-r-slot.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2995,3 +2995,3 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
-static inline void St17_initialize_sampled_mode(StgRec * rec, u32 r, StgSlotAB * slot) {
+static inline void St17_initialize_sampled_mode(StgSlotAB * slot, StgRec * rec, u32 r) {
     switch (rec->f03) {
@@ -3060,3 +3060,3 @@
     r = rand();
-    St17_initialize_sampled_mode(rec, r, slot);
+    St17_initialize_sampled_mode(slot, rec, r);
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
```

## st17/air_battle_timeline / Stg_spawn_linked_records

### sample-child-position

Separate the common +ad marker from mode-specific child header stores at +880, and sample the three child positions before fixed-point conversion at +764. Full 25/625, 1092/1096 B. Normal 25/625, 1092/1096 B.

Patch from working source.

```diff
--- src/ovl/st17/air_battle_timeline.c
+++ src/ovl/st17/air_battle_timeline.c
@@ -379,2 +379,3 @@
     StgRec *pool_rec;
+    s32 x, z, y;
     u16 *level;
@@ -399,5 +400,8 @@
         pool_rec->f44 = 0;
-        pool_rec->f1C = (u32)(s32)pool_rec->pos.x << 16;
-        pool_rec->f24 = (u32)(s32)pool_rec->pos.z << 16;
-        pool_rec->f20 = (u32)(s32)pool_rec->pos.y << 16;
+        x = pool_rec->pos.x;
+        z = pool_rec->pos.z;
+        y = pool_rec->pos.y;
+        pool_rec->f1C = (u32)x << 16;
+        pool_rec->f24 = (u32)z << 16;
+        pool_rec->f20 = (u32)y << 16;
         ((StgMove *)pool_rec)->pos2 = ((StgMove *)pool_rec)->pos;
```

### sample-child-shared-header

Separate the common +ad marker from mode-specific child header stores at +880, and sample the three child positions before fixed-point conversion at +764. Full 37/1415, 1088/1096 B. Normal 37/1415, 1088/1096 B.

Patch from sample-child-position.

```diff
--- src/ovl/st17/air_battle_timeline.c
+++ src/ovl/st17/air_battle_timeline.c
@@ -379,2 +379,4 @@
     StgRec *pool_rec;
+    u8 mode;
+    u8 script;
     s32 x, z, y;
@@ -412,5 +414,4 @@
             D_800C1B6C = D_800C1B6E;
-            pool_rec->fAC = 0;
-            pool_rec->fAD = 0xFF;
-            pool_rec->f0C = 0;
+            mode = 0;
+            script = 0;
         } else {
@@ -421,6 +422,8 @@
             }
-            pool_rec->fAC = 1;
-            pool_rec->fAD = 0xFF;
-            pool_rec->f0C = 0x2E;
-        }
+            mode = 1;
+            script = 0x2E;
+        }
+        pool_rec->fAC = mode;
+        pool_rec->fAD = 0xFF;
+        pool_rec->f0C = script;
         D_80122B48 = PS1_A(pool_rec);
```

### shared-mode-fields

Separate the common +ad marker from mode-specific child header stores at +880, and sample the three child positions before fixed-point conversion at +764. Full 37/1415, 1088/1096 B. Normal 37/1415, 1088/1096 B.

Patch from sample-child-shared-header.

```diff
--- src/ovl/st17/air_battle_timeline.c
+++ src/ovl/st17/air_battle_timeline.c
@@ -381,3 +381,2 @@
     u8 script;
-    s32 x, z, y;
     u16 *level;
@@ -402,8 +401,5 @@
         pool_rec->f44 = 0;
-        x = pool_rec->pos.x;
-        z = pool_rec->pos.z;
-        y = pool_rec->pos.y;
-        pool_rec->f1C = (u32)x << 16;
-        pool_rec->f24 = (u32)z << 16;
-        pool_rec->f20 = (u32)y << 16;
+        pool_rec->f1C = (u32)(s32)pool_rec->pos.x << 16;
+        pool_rec->f24 = (u32)(s32)pool_rec->pos.z << 16;
+        pool_rec->f20 = (u32)(s32)pool_rec->pos.y << 16;
         ((StgMove *)pool_rec)->pos2 = ((StgMove *)pool_rec)->pos;
```

### shared-mode-marker

Separate the common +ad marker from mode-specific child header stores at +880, and sample the three child positions before fixed-point conversion at +764. Full 38/875, 1084/1096 B. Normal 38/875, 1084/1096 B.

Patch from working source.

```diff
--- src/ovl/st17/air_battle_timeline.c
+++ src/ovl/st17/air_battle_timeline.c
@@ -409,3 +409,2 @@
             pool_rec->fAC = 0;
-            pool_rec->fAD = 0xFF;
             pool_rec->f0C = 0;
@@ -418,5 +417,5 @@
             pool_rec->fAC = 1;
-            pool_rec->fAD = 0xFF;
             pool_rec->f0C = 0x2E;
         }
+        pool_rec->fAD = 0xFF;
         D_80122B48 = PS1_A(pool_rec);
```

## st19/near_actors_and_gun_foes / St19_step_aim_release_child

### joint-and-pitch

The angle work keeps the actor and side across matrix and bearing calls at +3bcc. Use the same joint for xyz and both bearing calls, preserving child pointer reloads after every possibly aliasing store. Full 147/5851, 888/912 B. Normal 147/5851, 888/912 B.

Patch from working source.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -2077,2 +2077,3 @@
     SVECTOR *joint;
+    s16 *pitch;

@@ -2097,2 +2098,3 @@
         if (!(work->flags & 1)) return;
+        joint = &rec->f180[side];
         /* The child can overlap this record, so stores and calls can change its address. */
@@ -2107,7 +2109,7 @@
         child = PS1_P(StgRec, work->child);
-        child->pos.x = (s16)((u32)rec->f180[side].vx + (u32)child->f1C);
+        child->pos.x = (s16)((u32)joint->vx + (u32)child->f1C);
         child = PS1_P(StgRec, work->child);
-        child->pos.y = (s16)((u32)rec->f180[side].vy + (u32)child->f20);
+        child->pos.y = (s16)((u32)joint->vy + (u32)child->f20);
         child = PS1_P(StgRec, work->child);
-        child->pos.z = (s16)((u32)rec->f180[side].vz + (u32)child->f24);
+        child->pos.z = (s16)((u32)joint->vz + (u32)child->f24);
         child = PS1_P(StgRec, work->child);
@@ -2122,3 +2124,2 @@
         }
-        joint = &rec->f180[side];
         child = PS1_P(StgRec, work->child);
@@ -2128,5 +2129,6 @@
         rec->f56 = ((u16)rec->f56 + (u32)turn) & 0xFFF;
-        turn = Bearing_step_pitch(joint, (SVECTOR *)&pl->pos, work->pitch[side / 2], 0x20);
-        if (work->pitch[side / 2] == 0 || work->pitch[side / 2] > 0xC00)
-            work->pitch[side / 2] = ((u16)work->pitch[side / 2] + (u32)turn) & 0xFFF;
+        pitch = &work->pitch[side / 2];
+        turn = Bearing_step_pitch(joint, (SVECTOR *)&pl->pos, *pitch, 0x20);
+        if (*pitch == 0 || *pitch > 0xC00)
+            *pitch = ((u16)*pitch + (u32)turn) & 0xFFF;
         child = PS1_P(StgRec, work->child);
```

### joint-before-transform

The angle work keeps the actor and side across matrix and bearing calls at +3bcc. Use the same joint for xyz and both bearing calls, preserving child pointer reloads after every possibly aliasing store. Full 143/5351, 884/912 B. Normal 143/5351, 884/912 B.

Patch from joint-and-pitch.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -2077,3 +2077,2 @@
     SVECTOR *joint;
-    s16 *pitch;

@@ -2129,6 +2128,5 @@
         rec->f56 = ((u16)rec->f56 + (u32)turn) & 0xFFF;
-        pitch = &work->pitch[side / 2];
-        turn = Bearing_step_pitch(joint, (SVECTOR *)&pl->pos, *pitch, 0x20);
-        if (*pitch == 0 || *pitch > 0xC00)
-            *pitch = ((u16)*pitch + (u32)turn) & 0xFFF;
+        turn = Bearing_step_pitch(joint, (SVECTOR *)&pl->pos, work->pitch[side / 2], 0x20);
+        if (work->pitch[side / 2] == 0 || work->pitch[side / 2] > 0xC00)
+            work->pitch[side / 2] = ((u16)work->pitch[side / 2] + (u32)turn) & 0xFFF;
         child = PS1_P(StgRec, work->child);
```

### native-joint-selector

The angle work keeps the actor and side across matrix and bearing calls at +3bcc. Use the same joint for xyz and both bearing calls, preserving child pointer reloads after every possibly aliasing store. Full 146/6236, 880/912 B. Normal 146/6236, 880/912 B.

Patch from joint-before-transform.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -2074,5 +2074,6 @@
     StgRec *child;
-    u8 side;
+    s32 side;
     s32 turn;
     SVECTOR *joint;
+    s16 *pitch;

@@ -2080,4 +2081,3 @@
         work->flags |= 8;
-        side = 4;
-        if (!rec->f0B) side = 2;
+        side = rec->f0B ? 4 : 2;
         if (work->active == 0) {
@@ -2128,5 +2128,6 @@
         rec->f56 = ((u16)rec->f56 + (u32)turn) & 0xFFF;
-        turn = Bearing_step_pitch(joint, (SVECTOR *)&pl->pos, work->pitch[side / 2], 0x20);
-        if (work->pitch[side / 2] == 0 || work->pitch[side / 2] > 0xC00)
-            work->pitch[side / 2] = ((u16)work->pitch[side / 2] + (u32)turn) & 0xFFF;
+        pitch = &work->pitch[side / 2];
+        turn = Bearing_step_pitch(joint, (SVECTOR *)&pl->pos, *pitch, 0x20);
+        if (*pitch == 0 || *pitch > 0xC00)
+            *pitch = ((u16)*pitch + (u32)turn) & 0xFFF;
         child = PS1_P(StgRec, work->child);
```

### pitch-member

The angle work keeps the actor and side across matrix and bearing calls at +3bcc. Use the same joint for xyz and both bearing calls, preserving child pointer reloads after every possibly aliasing store. Full 144/4966, 892/912 B. Normal 144/4966, 892/912 B.

Patch from working source.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -2077,2 +2077,3 @@
     SVECTOR *joint;
+    s16 *pitch;

@@ -2128,5 +2129,6 @@
         rec->f56 = ((u16)rec->f56 + (u32)turn) & 0xFFF;
-        turn = Bearing_step_pitch(joint, (SVECTOR *)&pl->pos, work->pitch[side / 2], 0x20);
-        if (work->pitch[side / 2] == 0 || work->pitch[side / 2] > 0xC00)
-            work->pitch[side / 2] = ((u16)work->pitch[side / 2] + (u32)turn) & 0xFFF;
+        pitch = &work->pitch[side / 2];
+        turn = Bearing_step_pitch(joint, (SVECTOR *)&pl->pos, *pitch, 0x20);
+        if (*pitch == 0 || *pitch > 0xC00)
+            *pitch = ((u16)*pitch + (u32)turn) & 0xFFF;
         child = PS1_P(StgRec, work->child);
```

## st19/near_actors_and_gun_foes / St19_step_point_fx_then_flag

### column-stride-local

The original computes separate ten-byte strides for the slot and position. Use the named eight-byte copy and a translated column address through the typed work record; compare each column independently without narrowing its masked selector. Full 31/1560, 416/440 B. Normal 29/1550, 416/440 B.

Patch from working source.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3685,2 +3685,13 @@
 void St19_step_point_fx_then_flag(StgRec *r) {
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
     StgFx *fx;
@@ -3689,10 +3700,12 @@
     if (r->fA7 == -1) {
-        if (*(u8 *)&r->f36A == 0) {
+        if (work->sound_played == 0) {
             func_8001A050(0x1B5, &r->pos);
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
+                s32 position_stride = 10;
+                slot = D_80117B84[row_index * 10];
+                PS1_COPY_BYTES8(work->point, *PS1_P(StgPos, PS1_A(D_80117B86) + row_index * position_stride));
                 fx = (StgFx *)func_80031618();
@@ -3702,9 +3715,9 @@
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->point.x;
+                    fx->f38.y = r->f180[slot].vy + work->point.y;
+                    fx->f38.z = r->f180[slot].vz + work->point.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
@@ -3714,3 +3727,3 @@
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
```

### header-stride-local

The original computes separate ten-byte strides for the slot and position. Use the named eight-byte copy and a translated column address through the typed work record; compare each column independently without narrowing its masked selector. Full 20/800, 436/440 B. Normal 19/795, 436/440 B.

Patch from column-stride-local.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3707,5 +3707,5 @@
                 u32 row_index = (work->selector & 7);
-                s32 position_stride = 10;
-                slot = D_80117B84[row_index * 10];
-                PS1_COPY_BYTES8(work->point, *PS1_P(StgPos, PS1_A(D_80117B86) + row_index * position_stride));
+                s32 slot_stride = 10;
+                slot = *PS1_P(u8, PS1_A(D_80117B84) + row_index * slot_stride);
+                PS1_COPY_BYTES8(work->point, *PS1_P(StgPos, PS1_A(D_80117B86) + row_index * 10));
                 fx = (StgFx *)func_80031618();
```

### position-index-after-slot

The original computes separate ten-byte strides for the slot and position. Use the named eight-byte copy and a translated column address through the typed work record; compare each column independently without narrowing its masked selector. Full 17/395, 428/440 B. Normal 13/375, 428/440 B.

Patch from header-stride-local.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3707,5 +3707,4 @@
                 u32 row_index = (work->selector & 7);
-                s32 slot_stride = 10;
-                slot = *PS1_P(u8, PS1_A(D_80117B84) + row_index * slot_stride);
-                PS1_COPY_BYTES8(work->point, *PS1_P(StgPos, PS1_A(D_80117B86) + row_index * 10));
+                slot = D_80117B84[row_index * 10];
+                PS1_COPY_BYTES8(work->point, *PS1_P(StgPos, PS1_A(D_80117B86) + (work->selector & 7) * 10));
                 fx = (StgFx *)func_80031618();
```

### row-before-column

The original computes separate ten-byte strides for the slot and position. Use the named eight-byte copy and a translated column address through the typed work record; compare each column independently without narrowing its masked selector. Full 27/469, 428/440 B. Normal 23/449, 428/440 B.

Patch from position-index-after-slot.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3708,3 +3708,3 @@
                 slot = D_80117B84[row_index * 10];
-                PS1_COPY_BYTES8(work->point, *PS1_P(StgPos, PS1_A(D_80117B86) + (work->selector & 7) * 10));
+                PS1_COPY_BYTES8(work->point, *PS1_P(StgPos, PS1_A(D_80117B84) + row_index * 10 + 2));
                 fx = (StgFx *)func_80031618();
```

## st19/sparks_and_particles / St19_sparks_step_draw

### advance-at-z

At 0x764 the target forms packet width ahead of its second sine call and reads individual effect position lanes at 0x77c and 0x790. Full 65/3157, 396/436 B. Normal 65/3157, 396/436 B.

Patch from working source.

```diff
--- src/ovl/st19/sparks_and_particles.c
+++ src/ovl/st19/sparks_and_particles.c
@@ -554,4 +554,5 @@
 void St19_sparks_step_draw(StgRec *rec) {
+    StgFx *effect = (StgFx *)rec;
     u8 spark_index;
-    for (spark_index = 0; spark_index < 16; spark_index++) {
+    for (spark_index = 0; spark_index < 16;  ) {
         u8 *spark_counter = (u8 *)rec + 0x28 + spark_index * 2; /* PS1-layout: the counter bytes at +0x28, 2 apart */
@@ -561,2 +562,3 @@
         u32 counter_value;
+        u16 width;
         if (*spark_counter < 0x80) {
@@ -569,5 +571,7 @@
         counter_value = *spark_counter;
-        vertex_words[0] = rec->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
-        vertex_words[2] = *(u16 *)&rec->f20; /* PS1-layout: the low halfword */
-        vertex_words[1] = *(u16 *)((u8 *)rec + 0x1E) - (*spark_counter << 2); /* PS1-layout */
+        width = (counter_value >> 1) + 0x14;
+        vertex_words[0] = effect->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
+        vertex_words[2] = effect->f20; /* PS1-layout: the low halfword */
+        spark_index++;
+        vertex_words[1] = effect->f1E - (*spark_counter << 2); /* PS1-layout */
         pkt = Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
@@ -579,3 +583,3 @@
         pkt[9] = 0x1F5F;
-        pkt[6] = (u16)((counter_value >> 1) + 0x14);
+        pkt[6] = width;
         pkt[8] = 0;
```

### counter-before-phase

At 0x764 the target forms packet width ahead of its second sine call and reads individual effect position lanes at 0x77c and 0x790. Full 72/3922, 392/436 B. Normal 72/3922, 392/436 B.

Patch from advance-at-z.

```diff
--- src/ovl/st19/sparks_and_particles.c
+++ src/ovl/st19/sparks_and_particles.c
@@ -556,3 +556,3 @@
     u8 spark_index;
-    for (spark_index = 0; spark_index < 16;  ) {
+    for (spark_index = 0; spark_index < 16; spark_index++) {
         u8 *spark_counter = (u8 *)rec + 0x28 + spark_index * 2; /* PS1-layout: the counter bytes at +0x28, 2 apart */
@@ -569,8 +569,7 @@
         shade = 0x40 - ((*spark_counter >> 3) << 2);
-        radius = ((rsin((rec->f0E & 0x7F) << 5) * 0x3C) >> 12) + 0x50;
         counter_value = *spark_counter;
         width = (counter_value >> 1) + 0x14;
+        radius = ((rsin((rec->f0E & 0x7F) << 5) * 0x3C) >> 12) + 0x50;
         vertex_words[0] = effect->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
         vertex_words[2] = effect->f20; /* PS1-layout: the low halfword */
-        spark_index++;
         vertex_words[1] = effect->f1E - (*spark_counter << 2); /* PS1-layout */
```

### fx-position-and-width

At 0x764 the target forms packet width ahead of its second sine call and reads individual effect position lanes at 0x77c and 0x790. Full 65/3157, 396/436 B. Normal 65/3157, 396/436 B.

Patch from counter-before-phase.

```diff
--- src/ovl/st19/sparks_and_particles.c
+++ src/ovl/st19/sparks_and_particles.c
@@ -569,5 +569,5 @@
         shade = 0x40 - ((*spark_counter >> 3) << 2);
+        radius = ((rsin((rec->f0E & 0x7F) << 5) * 0x3C) >> 12) + 0x50;
         counter_value = *spark_counter;
         width = (counter_value >> 1) + 0x14;
-        radius = ((rsin((rec->f0E & 0x7F) << 5) * 0x3C) >> 12) + 0x50;
         vertex_words[0] = effect->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
```

### packed-point-and-width

At 0x764 the target forms packet width ahead of its second sine call and reads individual effect position lanes at 0x77c and 0x790. Full 65/3157, 396/436 B. Normal 65/3157, 396/436 B.

Patch from fx-position-and-width.

```diff
--- src/ovl/st19/sparks_and_particles.c
+++ src/ovl/st19/sparks_and_particles.c
@@ -556,3 +556,3 @@
     u8 spark_index;
-    for (spark_index = 0; spark_index < 16; spark_index++) {
+    for (spark_index = 0; spark_index < 16;  ) {
         u8 *spark_counter = (u8 *)rec + 0x28 + spark_index * 2; /* PS1-layout: the counter bytes at +0x28, 2 apart */
@@ -560,3 +560,3 @@
         s32 shade, radius;
-        s16 vertex_words[4];
+        StgPos point;
         u32 counter_value;
@@ -572,5 +572,6 @@
         width = (counter_value >> 1) + 0x14;
-        vertex_words[0] = effect->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
-        vertex_words[2] = effect->f20; /* PS1-layout: the low halfword */
-        vertex_words[1] = effect->f1E - (*spark_counter << 2); /* PS1-layout */
+        point.x = effect->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
+        point.z = effect->f20; /* PS1-layout: the low halfword */
+        spark_index++;
+        point.y = effect->f1E - (*spark_counter << 2); /* PS1-layout */
         pkt = Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
@@ -584,5 +585,5 @@
         pkt[8] = 0;
-        PS1_RESIDUE(vertex_words[3]); /* the word copy below takes vertex_words[3] too; the original leaves it as stack residue */
-        pkt[2] = *(u32 *)&vertex_words[0]; /* PS1-layout */
-        pkt[4] = *(u32 *)&vertex_words[2]; /* PS1-layout */
+        PS1_RESIDUE(point.w); /* the word copy below takes point.w too; the original leaves it as stack residue */
+        pkt[2] = PS1_GET_HALF_PAIR_WORD(point.x, point.y); /* PS1-layout */
+        pkt[4] = PS1_GET_HALF_PAIR_WORD(point.z, point.w); /* PS1-layout */
     }
```

### typed-slot-and-position

At 0x764 the target forms packet width ahead of its second sine call and reads individual effect position lanes at 0x77c and 0x790. Full 64/2785, 404/436 B. Normal 64/2785, 404/436 B.

Patch from packed-point-and-width.

```diff
--- src/ovl/st19/sparks_and_particles.c
+++ src/ovl/st19/sparks_and_particles.c
@@ -554,2 +554,4 @@
 void St19_sparks_step_draw(StgRec *rec) {
+    typedef struct { u8 counter, other; } SparkSlot;
+    SparkSlot *slots = (SparkSlot *)((u8 *)rec + 0x28);
     StgFx *effect = (StgFx *)rec;
@@ -557,3 +559,3 @@
     for (spark_index = 0; spark_index < 16;  ) {
-        u8 *spark_counter = (u8 *)rec + 0x28 + spark_index * 2; /* PS1-layout: the counter bytes at +0x28, 2 apart */
+        u8 *spark_counter = &slots[spark_index].counter; /* PS1-layout: the counter bytes at +0x28, 2 apart */
         u32 *pkt;
```

## st1a/ground_actors / Stg_actor_init

### aggregate-pairs

Group each adjacent pair of reset words and vary the lifetime of the second table base against these writes. Full 22/369, 300/300 B. Normal 17/344, 300/300 B.

Patch from working source.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,6 +693,13 @@
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    typedef struct { u32 first, second; } ResetPair;
+    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
+    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
@@ -709,11 +716,12 @@
     actor->f78 = PS1_A(D_80131E50);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    *chase_reset = (ResetPair){0, 0};
+    *motion_reset = (ResetPair){0, 0};
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
```

### builtin-tail-clear

Clear the actual heading aggregate at +36c and keep all three member widths. Check whether assignment or an object-sized clear yields the final word store. Full 18/1380, 308/300 B. Normal 16/1370, 308/300 B.

Patch from aggregate-pairs.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,6 +692,8 @@
 void Stg_actor_init(StgRec *actor) {
+
+    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
+
     u32 type_flags;
-    typedef struct { u32 first, second; } ResetPair;
-    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
-    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
     u8 *descriptor;
@@ -722,4 +724,6 @@
     actor->fB2 = 0;
-    *chase_reset = (ResetPair){0, 0};
-    *motion_reset = (ResetPair){0, 0};
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    __builtin_memset(&hit->heading, 0, sizeof(hit->heading));
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
@@ -728,3 +732,3 @@
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
```

### chase-result-and-flags

Use the two actual chase/ground words and the hit-position/flag fields confirmed by the sibling handlers. Keep the +0x36c split lanes at their declared widths. Full 11/435, 300/300 B. Normal 8/420, 300/300 B.

Patch from builtin-tail-clear.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,6 +693,4 @@

-    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
     ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
-
     u32 type_flags;
@@ -726,4 +724,4 @@
     hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    __builtin_memset(&hit->heading, 0, sizeof(hit->heading));
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### chase-status-declared-lanes

Use only the two chase-status words consumed by the update and walk handlers. Set the two remaining words through their parent halfword and byte members with the computed-word operation (literal-zero use withheld). Full 5/25, 300/300 B. Normal 0/0, 300/300 B.

Patch from chase-result-and-flags.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -682,2 +682,10 @@
  * Runs bank/model setup and the animation helper, then enters state 1. */
+/* The update stores the chase result at +0x358. The ground check updates flags
+ * at +0x35C, and the walk step tests bits 0 and 2 of that word. */
+typedef struct {
+    s32 chase_result;
+    u32 ground_flags;
+} StgActorChaseStatus;
+PS1_LAYOUT(StgActorChaseStatus, 8);
+
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st1a_Stg_actor_init.c). The best plain form is 8 differing lines (score 240, docs/hard/hard-m7-sweep82.md): the four word stores at
@@ -692,5 +700,3 @@
 void Stg_actor_init(StgRec *actor) {
-
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
+    StgActorChaseStatus *status;
     u32 type_flags;
@@ -698,3 +704,3 @@
     s32 life;
-    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */

@@ -722,6 +728,7 @@
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    status = (StgActorChaseStatus *)((u8 *)actor + 0x358); /* PS1-layout */
+    status->chase_result = 0;
+    status->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
+    PS1_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
@@ -730,3 +737,3 @@
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
```

### clear-word-both-chase-result-and-flags

Use the computed-word assignment operation on the declared half/byte/byte members. Its PS1 arm is a member store; the component macro casts a scalar and moves the heading store ahead of the descriptor load. Full 5/25, 300/300 B. Normal 0/0, 300/300 B.

Patch from working source.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,7 +692,14 @@
 void Stg_actor_init(StgRec *actor) {
+
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
@@ -709,14 +716,17 @@
     actor->f78 = PS1_A(D_80131E50);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
```

### clear-word-both-parent-macros

Use the computed-word assignment operation on the declared half/byte/byte members. Its PS1 arm is a member store; the component macro casts a scalar and moves the heading store ahead of the descriptor load. Full 9/145, 300/300 B. Normal 6/130, 300/300 B.

Patch from clear-word-both-chase-result-and-flags.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,4 +693,2 @@

-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -722,4 +720,4 @@
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
```

### clear-word-first-parent-macros

Use the computed-word assignment operation on the declared half/byte/byte members. Its PS1 arm is a member store; the component macro casts a scalar and moves the heading store ahead of the descriptor load. Full 13/355, 300/300 B. Normal 9/335, 300/300 B.

Patch from clear-word-both-parent-macros.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -723,3 +723,3 @@
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
-    STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### clear-word-last-hit-flags-heading

Use the computed-word assignment operation on the declared half/byte/byte members. Its PS1 arm is a member store; the component macro casts a scalar and moves the heading store ahead of the descriptor load. Full 9/145, 300/300 B. Normal 6/130, 300/300 B.

Patch from clear-word-first-parent-macros.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,2 +693,4 @@

+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -722,4 +724,4 @@
     STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    hit->hit_flags = 0;
+    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### clear-word-last-parent-macros

Use the computed-word assignment operation on the declared half/byte/byte members. Its PS1 arm is a member store; the component macro casts a scalar and moves the heading store ahead of the descriptor load. Full 12/210, 300/300 B. Normal 8/190, 300/300 B.

Patch from clear-word-last-hit-flags-heading.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,4 +693,2 @@

-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -724,4 +722,4 @@
     STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    hit->hit_flags = 0;
-    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### clear-word-last-typed-actor-tail

Use the computed-word assignment operation on the declared half/byte/byte members. Its PS1 arm is a member store; the component macro casts a scalar and moves the heading store ahead of the descriptor load. Full 5/25, 300/300 B. Normal 0/0, 300/300 B.

Patch from clear-word-last-parent-macros.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,2 +693,4 @@

+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -720,6 +722,6 @@
     actor->fB2 = 0;
-    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
-    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### entry-before-resets

Sample the descriptor life before the header clear and separate the second kind/table lookup from tail resets. Full 21/850, 296/300 B. Normal 17/830, 296/300 B.

Patch from working source.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,6 +693,10 @@
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
@@ -709,5 +713,8 @@
     actor->f78 = PS1_A(D_80131E50);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
     actor->fB2 = 0;
@@ -717,3 +724,3 @@
     *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
```

### flat-actor-tail

Use the two actual chase/ground words and the hit-position/flag fields confirmed by the sibling handlers. Keep the +0x36c split lanes at their declared widths. Full 9/235, 300/300 B. Normal 6/220, 300/300 B.

Patch from entry-before-resets.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,2 +692,5 @@
 void Stg_actor_init(StgRec *actor) {
+
+    typedef struct { u8 prefix[0x358]; s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)actor;
     u32 type_flags;
@@ -718,8 +721,8 @@
     actor->f6E = life << 4;
+    actor->fB2 = 0;
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
     type_flags = descriptor[0xB] | 0x01000000;
@@ -727,3 +730,3 @@
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
```

### heading-lane-copy

Use the two actual chase/ground words and the hit-position/flag fields confirmed by the sibling handlers. Keep the +0x36c split lanes at their declared widths. Full 6/320, 304/300 B. Normal 3/305, 304/300 B.

Patch from flat-actor-tail.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,4 +693,4 @@

-    typedef struct { u8 prefix[0x358]; s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)actor;
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -725,3 +725,4 @@
     hit->hit_flags = 0;
-    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
+    hit->f36C = 0;
+    STG_SET_BYTE_PAIR(hit->f36E, hit->f36F, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### hit-flags-heading

Use the two actual chase/ground words and the hit-position/flag fields confirmed by the sibling handlers. Keep the +0x36c split lanes at their declared widths. Full 13/355, 300/300 B. Normal 9/335, 300/300 B.

Patch from heading-lane-copy.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -722,7 +722,6 @@
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
     hit->hit_flags = 0;
-    hit->f36C = 0;
-    STG_SET_BYTE_PAIR(hit->f36E, hit->f36F, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### kind-after-b2

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 14/665, 300/300 B. Normal 11/640, 300/300 B.

Patch from hit-flags-heading.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,5 +693,5 @@

-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
+    u32 *kind_table;
+    u32 kind;
     u8 *descriptor;
@@ -719,2 +719,3 @@
     actor->f74 = 0;
+    kind_table = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
@@ -722,7 +723,8 @@
     actor->fB2 = 0;
+    kind = actor->f02;
     STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
     STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    hit->hit_flags = 0;
-    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    descriptor = PS1_P(u8, kind_table[kind]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### kind-before-resets

Sample the descriptor life before the header clear and separate the second kind/table lookup from tail resets. Full 14/270, 300/300 B. Normal 10/250, 300/300 B.

Patch from working source.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,6 +693,11 @@
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 kind;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
@@ -709,5 +714,8 @@
     actor->f78 = PS1_A(D_80131E50);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
@@ -717,3 +725,3 @@
     *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[kind])[0xB] | 0x01000000;
     actor->f37C = 0x100;
```

### life-flag-descriptors

Sample the descriptor life before the header clear and separate the second kind/table lookup from tail resets. Full 14/270, 300/300 B. Normal 10/250, 300/300 B.

Patch from kind-before-resets.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -694,3 +694,2 @@
     u8 *descriptor;
-    s32 kind;
     s32 life;
@@ -719,3 +718,2 @@
     actor->f6E = life << 4;
-    kind = actor->f02;
     actor->fB2 = 0;
@@ -725,3 +723,4 @@
     *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[kind])[0xB] | 0x01000000;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
```

### life-header-helper

Sample the descriptor life before the header clear and separate the second kind/table lookup from tail resets. Full 14/270, 300/300 B. Normal 10/250, 300/300 B.

Patch from life-flag-descriptors.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -714,6 +714,6 @@
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    life = descriptor[8];
+    life = descriptor[8] << 4;
+    actor->fB0 = life;
+    actor->f6E = life;
     actor->f74 = 0;
-    actor->fB0 = life << 4;
-    actor->f6E = life << 4;
     actor->fB2 = 0;
```

### load-after-tail-clears

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 14/665, 300/300 B. Normal 11/640, 300/300 B.

Patch from life-header-helper.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,3 +692,6 @@
 void Stg_actor_init(StgRec *actor) {
+
     u32 type_flags;
+    u32 *kind_table;
+    u32 kind;
     u8 *descriptor;
@@ -714,12 +717,13 @@
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    life = descriptor[8] << 4;
-    actor->fB0 = life;
-    actor->f6E = life;
+    life = descriptor[8];
     actor->f74 = 0;
+    kind_table = PS1_P(u32, D_80098844);
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    descriptor = PS1_P(u8, kind_table[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
@@ -727,3 +731,3 @@
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
```

### memset-tail-pairs

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 29/2068, 328/300 B. Normal 27/2058, 328/300 B.

Patch from load-after-tail-clears.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -722,8 +722,7 @@
     actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
-    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
-    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, kind_table[actor->f02]);
+    __builtin_memset((u8 *)actor + 0x358, 0, 8);
+    __builtin_memset((u8 *)actor + 0x368, 0, 8);
+    descriptor = PS1_P(u8, kind_table[kind]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### memset-tail-words

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 36/2868, 360/300 B. Normal 34/2858, 360/300 B.

Patch from memset-tail-pairs.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -724,4 +724,6 @@
     actor->fB2 = 0;
-    __builtin_memset((u8 *)actor + 0x358, 0, 8);
-    __builtin_memset((u8 *)actor + 0x368, 0, 8);
+    __builtin_memset((u8 *)actor + 0x358, 0, 4);
+    __builtin_memset((u8 *)actor + 0x35c, 0, 4);
+    __builtin_memset((u8 *)actor + 0x368, 0, 4);
+    __builtin_memset((u8 *)actor + 0x36c, 0, 4);
     descriptor = PS1_P(u8, kind_table[kind]);
```

### named-tail-initializer

Clear the actual heading aggregate at +36c and keep all three member widths. Check whether assignment or an object-sized clear yields the final word store. Full 27/2024, 324/300 B. Normal 25/2014, 324/300 B.

Patch from memset-tail-words.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,5 +693,7 @@

+    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
+    HeadingState zero = {0, 0, 0};
     u32 type_flags;
-    u32 *kind_table;
-    u32 kind;
     u8 *descriptor;
@@ -719,12 +721,10 @@
     actor->f74 = 0;
-    kind_table = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
-    kind = actor->f02;
     actor->fB2 = 0;
-    __builtin_memset((u8 *)actor + 0x358, 0, 4);
-    __builtin_memset((u8 *)actor + 0x35c, 0, 4);
-    __builtin_memset((u8 *)actor + 0x368, 0, 4);
-    __builtin_memset((u8 *)actor + 0x36c, 0, 4);
-    descriptor = PS1_P(u8, kind_table[kind]);
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    hit->heading = zero;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### pair-members

Group each adjacent pair of reset words and vary the lifetime of the second table base against these writes. Full 5/25, 300/300 B. Normal 0/0, 300/300 B.

Patch from named-tail-initializer.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,8 +692,6 @@
 void Stg_actor_init(StgRec *actor) {
-
-    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
-    HeadingState zero = {0, 0, 0};
     u32 type_flags;
+    typedef struct { u32 first, second; } ResetPair;
+    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
+    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
     u8 *descriptor;
@@ -724,6 +722,6 @@
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    hit->heading = zero;
+    chase_reset->first = 0;
+    chase_reset->second = 0;
+    motion_reset->first = 0;
+    motion_reset->second = 0;
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
@@ -732,3 +730,3 @@
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
     func_800322A8((u8 *)actor, 0, 0);
```

### parent-macros

Replace the private word overlays with actual halfword and byte fields, and compare direct clears to the named PS1 word operations. Full 14/270, 300/300 B. Normal 10/250, 300/300 B.

Patch from pair-members.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,6 +692,4 @@
 void Stg_actor_init(StgRec *actor) {
+
     u32 type_flags;
-    typedef struct { u32 first, second; } ResetPair;
-    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
-    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
     u8 *descriptor;
@@ -722,6 +720,6 @@
     actor->fB2 = 0;
-    chase_reset->first = 0;
-    chase_reset->second = 0;
-    motion_reset->first = 0;
-    motion_reset->second = 0;
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
@@ -730,3 +728,3 @@
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
```

### read-table-and-kind

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 14/665, 300/300 B. Normal 11/640, 300/300 B.

Patch from parent-macros.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -694,2 +694,4 @@
     u32 type_flags;
+    u32 *kind_table;
+    u32 kind;
     u8 *descriptor;
@@ -717,4 +719,6 @@
     actor->f74 = 0;
+    kind_table = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
@@ -724,3 +728,3 @@
     STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    descriptor = PS1_P(u8, kind_table[kind]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### record-address-before-b2

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 21/850, 296/300 B. Normal 17/830, 296/300 B.

Patch from read-table-and-kind.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -722,3 +722,3 @@
     actor->f6E = life << 4;
-    kind = actor->f02;
+    descriptor = PS1_P(u8, kind_table[actor->f02]);
     actor->fB2 = 0;
@@ -728,3 +728,2 @@
     STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, kind_table[kind]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### separate-tail-fields

Clear the actual heading aggregate at +36c and keep all three member widths. Check whether assignment or an object-sized clear yields the final word store. Full 8/425, 308/300 B. Normal 5/410, 308/300 B.

Patch from record-address-before-b2.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,5 +693,7 @@

+    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
+
     u32 type_flags;
-    u32 *kind_table;
-    u32 kind;
     u8 *descriptor;
@@ -719,11 +721,12 @@
     actor->f74 = 0;
-    kind_table = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
-    descriptor = PS1_P(u8, kind_table[actor->f02]);
     actor->fB2 = 0;
-    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
-    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    hit->heading.f36C = 0;
+    hit->heading.f36E = 0;
+    hit->heading.f36F = 0;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### slot-before-pairs

Group each adjacent pair of reset words and vary the lifetime of the second table base against these writes. Full 7/45, 300/300 B. Normal 2/20, 300/300 B.

Patch from separate-tail-fields.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,8 +692,7 @@
 void Stg_actor_init(StgRec *actor) {
-
-    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
-
     u32 type_flags;
+    typedef struct { u32 first, second; } ResetPair;
+    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
+    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
+    u32 *records;
     u8 *descriptor;
@@ -723,10 +722,9 @@
     actor->f6E = life << 4;
+    records = PS1_P(u32, D_80098844) + actor->f02;
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    hit->heading.f36C = 0;
-    hit->heading.f36E = 0;
-    hit->heading.f36F = 0;
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    chase_reset->first = 0;
+    chase_reset->second = 0;
+    motion_reset->first = 0;
+    motion_reset->second = 0;
+    descriptor = PS1_P(u8, *records);
     type_flags = descriptor[0xB] | 0x01000000;
@@ -734,3 +732,3 @@
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
     func_800322A8((u8 *)actor, 0, 0);
```

### static-tail-initializer

Clear the actual heading aggregate at +36c and keep all three member widths. Check whether assignment or an object-sized clear yields the final word store. Full 28/1590, 320/300 B. Normal 24/1710, 320/300 B.

Patch from slot-before-pairs.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,7 +692,8 @@
 void Stg_actor_init(StgRec *actor) {
+
+    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
+    static const HeadingState zero = {0, 0, 0};
     u32 type_flags;
-    typedef struct { u32 first, second; } ResetPair;
-    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
-    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
-    u32 *records;
     u8 *descriptor;
@@ -722,9 +723,8 @@
     actor->f6E = life << 4;
-    records = PS1_P(u32, D_80098844) + actor->f02;
     actor->fB2 = 0;
-    chase_reset->first = 0;
-    chase_reset->second = 0;
-    motion_reset->first = 0;
-    motion_reset->second = 0;
-    descriptor = PS1_P(u8, *records);
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    hit->heading = zero;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
@@ -732,3 +732,3 @@
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
```

### store-life-direct

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 22/1245, 288/300 B. Normal 20/1225, 288/300 B.

Patch from static-tail-initializer.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,7 +693,5 @@

-    typedef struct { u16 f36C; u8 f36E, f36F; } HeadingState;
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; HeadingState heading; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
-    static const HeadingState zero = {0, 0, 0};
     u32 type_flags;
+    u32 *kind_table;
+    u32 kind;
     u8 *descriptor;
@@ -719,12 +717,13 @@
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    life = descriptor[8];
+    kind_table = PS1_P(u32, D_80098844);
+    actor->fB0 = descriptor[8] << 4;
+    actor->f6E = actor->fB0;
     actor->f74 = 0;
-    actor->fB0 = life << 4;
-    actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    hit->heading = zero;
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    descriptor = PS1_P(u8, kind_table[kind]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### table-after-gauge

Capture both inputs of the post-clear descriptor lookup at the target register lifetimes while preserving real field widths. Full 14/665, 300/300 B. Normal 11/640, 300/300 B.

Patch from store-life-direct.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -717,6 +717,7 @@
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
+    actor->f74 = 0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
     kind_table = PS1_P(u32, D_80098844);
-    actor->fB0 = descriptor[8] << 4;
-    actor->f6E = actor->fB0;
-    actor->f74 = 0;
     kind = actor->f02;
```

### table-and-kind-tail

Use the two actual chase/ground words and the hit-position/flag fields confirmed by the sibling handlers. Keep the +0x36c split lanes at their declared widths. Full 14/665, 300/300 B. Normal 11/640, 300/300 B.

Patch from table-after-gauge.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -693,7 +693,9 @@

+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
-    u32 *kind_table;
-    u32 kind;
     u8 *descriptor;
     s32 life;
+    u32 *kinds;
+    u32 kind;
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
@@ -719,12 +721,12 @@
     actor->f74 = 0;
+    kinds = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
-    kind_table = PS1_P(u32, D_80098844);
     kind = actor->f02;
     actor->fB2 = 0;
-    STG_SET_HALF_PAIR(actor->f354.z, actor->f354.w, 0, 0);
-    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, kind_table[kind]);
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
+    descriptor = PS1_P(u8, kinds[kind]);
     type_flags = descriptor[0xB] | 0x01000000;
```

### table-between-life-and-kind

Group each adjacent pair of reset words and vary the lifetime of the second table base against these writes. Full 5/25, 300/300 B. Normal 0/0, 300/300 B.

Patch from table-and-kind-tail.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,10 +692,9 @@
 void Stg_actor_init(StgRec *actor) {
-
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
+    typedef struct { u32 first, second; } ResetPair;
+    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
+    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
+    u32 *records;
     u8 *descriptor;
     s32 life;
-    u32 *kinds;
-    u32 kind;
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
@@ -721,12 +720,11 @@
     actor->f74 = 0;
-    kinds = PS1_P(u32, D_80098844);
+    records = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
-    kind = actor->f02;
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, kinds[kind]);
+    chase_reset->first = 0;
+    chase_reset->second = 0;
+    motion_reset->first = 0;
+    motion_reset->second = 0;
+    descriptor = PS1_P(u8, records[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
@@ -734,3 +732,3 @@
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
     func_800322A8((u8 *)actor, 0, 0);
```

### tail-direct-fields

Replace the private word overlays with actual halfword and byte fields, and compare direct clears to the named PS1 word operations. Full 16/1430, 324/300 B. Normal 12/1410, 324/300 B.

Patch from table-between-life-and-kind.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,7 +692,7 @@
 void Stg_actor_init(StgRec *actor) {
+    typedef struct { s16 z, w, f35C, f35E; } ChaseReset;
+    typedef struct { u16 f368; u8 f36A, f36B; s16 f36C; u8 f36E, f36F; } MotionReset;
+    typedef struct { ChaseReset chase; u8 gap[8]; MotionReset motion; } ActorReset;
+    ActorReset *reset = (ActorReset *)((u8 *)actor + 0x358);
     u32 type_flags;
-    typedef struct { u32 first, second; } ResetPair;
-    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
-    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
-    u32 *records;
     u8 *descriptor;
@@ -720,3 +720,2 @@
     actor->f74 = 0;
-    records = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
@@ -724,7 +723,13 @@
     actor->fB2 = 0;
-    chase_reset->first = 0;
-    chase_reset->second = 0;
-    motion_reset->first = 0;
-    motion_reset->second = 0;
-    descriptor = PS1_P(u8, records[actor->f02]);
+    reset->chase.z = 0;
+    reset->chase.w = 0;
+    reset->chase.f35C = 0;
+    reset->chase.f35E = 0;
+    reset->motion.f368 = 0;
+    reset->motion.f36A = 0;
+    reset->motion.f36B = 0;
+    reset->motion.f36C = 0;
+    reset->motion.f36E = 0;
+    reset->motion.f36F = 0;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
@@ -732,3 +737,3 @@
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
```

### tail-macros

Replace the private word overlays with actual halfword and byte fields, and compare direct clears to the named PS1 word operations. Full 14/270, 300/300 B. Normal 10/250, 300/300 B.

Patch from tail-direct-fields.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -723,12 +723,6 @@
     actor->fB2 = 0;
-    reset->chase.z = 0;
-    reset->chase.w = 0;
-    reset->chase.f35C = 0;
-    reset->chase.f35E = 0;
-    reset->motion.f368 = 0;
-    reset->motion.f36A = 0;
-    reset->motion.f36B = 0;
-    reset->motion.f36C = 0;
-    reset->motion.f36E = 0;
-    reset->motion.f36F = 0;
+    STG_SET_HALF_PAIR(reset->chase.z, reset->chase.w, 0, 0);
+    STG_SET_HALF_PAIR(reset->chase.f35C, reset->chase.f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(reset->motion.f368, reset->motion.f36A, reset->motion.f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(reset->motion.f36C, reset->motion.f36E, reset->motion.f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### tail-macros-kind-direct

Replace the private word overlays with actual halfword and byte fields, and compare direct clears to the named PS1 word operations. Full 14/270, 300/300 B. Normal 10/250, 300/300 B.

Patch from tail-macros.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -727,4 +727,3 @@
     STG_SET_HALF_BYTE_BYTE(reset->motion.f36C, reset->motion.f36E, reset->motion.f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    type_flags = descriptor[0xB] | 0x01000000;
+    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
     actor->f37C = 0x100;
```

### tail-macros-life-direct

Replace the private word overlays with actual halfword and byte fields, and compare direct clears to the named PS1 word operations. Full 14/270, 300/300 B. Normal 10/250, 300/300 B.

Patch from tail-macros-kind-direct.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -718,6 +718,5 @@
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    life = descriptor[8];
+    actor->fB0 = descriptor[8] << 4;
+    actor->f6E = actor->fB0;
     actor->f74 = 0;
-    actor->fB0 = life << 4;
-    actor->f6E = life << 4;
     actor->fB2 = 0;
@@ -727,3 +726,4 @@
     STG_SET_HALF_BYTE_BYTE(reset->motion.f36C, reset->motion.f36E, reset->motion.f36F, 0, 0, 0);
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
```

### two-tail-macros

Replace the private word overlays with actual halfword and byte fields, and compare direct clears to the named PS1 word operations. Full 14/270, 300/300 B. Normal 10/250, 300/300 B.

Patch from tail-macros-life-direct.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -695,3 +695,4 @@
     typedef struct { ChaseReset chase; u8 gap[8]; MotionReset motion; } ActorReset;
-    ActorReset *reset = (ActorReset *)((u8 *)actor + 0x358);
+    ChaseReset *chase = (ChaseReset *)((u8 *)actor + 0x358);
+    MotionReset *motion = (MotionReset *)((u8 *)actor + 0x368);
     u32 type_flags;
@@ -718,10 +719,11 @@
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
-    actor->fB0 = descriptor[8] << 4;
-    actor->f6E = actor->fB0;
+    life = descriptor[8];
     actor->f74 = 0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
     actor->fB2 = 0;
-    STG_SET_HALF_PAIR(reset->chase.z, reset->chase.w, 0, 0);
-    STG_SET_HALF_PAIR(reset->chase.f35C, reset->chase.f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(reset->motion.f368, reset->motion.f36A, reset->motion.f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(reset->motion.f36C, reset->motion.f36E, reset->motion.f36F, 0, 0, 0);
+    STG_SET_HALF_PAIR(chase->z, chase->w, 0, 0);
+    STG_SET_HALF_PAIR(chase->f35C, chase->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(motion->f368, motion->f36A, motion->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(motion->f36C, motion->f36E, motion->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### typed-actor-tail

Use the two actual chase/ground words and the hit-position/flag fields confirmed by the sibling handlers. Keep the +0x36c split lanes at their declared widths. Full 9/235, 300/300 B. Normal 6/220, 300/300 B.

Patch from two-tail-macros.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,7 +692,5 @@
 void Stg_actor_init(StgRec *actor) {
-    typedef struct { s16 z, w, f35C, f35E; } ChaseReset;
-    typedef struct { u16 f368; u8 f36A, f36B; s16 f36C; u8 f36E, f36F; } MotionReset;
-    typedef struct { ChaseReset chase; u8 gap[8]; MotionReset motion; } ActorReset;
-    ChaseReset *chase = (ChaseReset *)((u8 *)actor + 0x358);
-    MotionReset *motion = (MotionReset *)((u8 *)actor + 0x368);
+
+    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
+    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
@@ -724,6 +722,6 @@
     actor->fB2 = 0;
-    STG_SET_HALF_PAIR(chase->z, chase->w, 0, 0);
-    STG_SET_HALF_PAIR(chase->f35C, chase->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(motion->f368, motion->f36A, motion->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(motion->f36C, motion->f36E, motion->f36F, 0, 0, 0);
+    hit->chase_result = 0;
+    hit->ground_flags = 0;
+    hit->hit_flags = 0;
+    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
     descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
```

### typed-index-before-pairs

Group each adjacent pair of reset words and vary the lifetime of the second table base against these writes. Full 5/25, 300/300 B. Normal 0/0, 300/300 B.

Patch from typed-actor-tail.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -692,6 +692,7 @@
 void Stg_actor_init(StgRec *actor) {
-
-    typedef struct { s32 chase_result; u32 ground_flags; StgPos hit_position; u32 hit_flags; u16 f36C; u8 f36E, f36F; } ActorHit;
-    ActorHit *hit = (ActorHit *)((u8 *)actor + 0x358);
     u32 type_flags;
+    typedef struct { u32 first, second; } ResetPair;
+    ResetPair *chase_reset = (ResetPair *)((u8 *)actor + 0x358);
+    ResetPair *motion_reset = (ResetPair *)((u8 *)actor + 0x368);
+    u32 *records;
     u8 *descriptor;
@@ -721,8 +722,9 @@
     actor->f6E = life << 4;
+    records = PS1_P(u32, D_80098844);
     actor->fB2 = 0;
-    hit->chase_result = 0;
-    hit->ground_flags = 0;
-    hit->hit_flags = 0;
-    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
-    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    chase_reset->first = 0;
+    chase_reset->second = 0;
+    motion_reset->first = 0;
+    motion_reset->second = 0;
+    descriptor = PS1_P(u8, records[actor->f02]);
     type_flags = descriptor[0xB] | 0x01000000;
@@ -730,3 +732,3 @@
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
     func_800322A8((u8 *)actor, 0, 0);
```

## st1a/actor_chaser / St1a_actor_init_with_owner

### inline-phase-dispatch

Give the second call and the byte update a shared incoming parameter in a typed inline dispatch helper. Full 1/5, 76/76 B. Normal 1/5, 76/76 B.

Patch from working source.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2404,2 +2404,6 @@
 #ifdef NON_MATCHING
+static inline void advance_indexed_mode(StgRec *rec, void *owner) {
+    rec->f08++;
+    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
+}
 void St1a_actor_init_with_owner(void *record, void *owner) {
@@ -2408,4 +2412,3 @@
     St1a_init_record_eighth_scale(rec);
-    rec->f08++;
-    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
+    advance_indexed_mode(rec, owner);
 }
```

### post-call-parameter

Use the original handler parameter for the post-call byte update, keeping the initializer argument in a separate typed local. Full 1/5, 76/76 B. Normal 1/5, 76/76 B.

Patch from working source.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2408,4 +2408,4 @@
     St1a_init_record_eighth_scale(rec);
-    rec->f08++;
-    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
+    ((StgRec *)record)->f08++;
+    MainGate_step_kind_13_scene_indexed_mode(record, owner);
 }
```

## st1a/foe_combat / St1a_choose_next_state

### life-sample

At 44dc through 44fc the health threshold is compared before the default weight base is formed. Sample the health operands before assigning that base, then vary flag and weight reload lifetimes. Full 36/445, 480/480 B. Normal 24/525, 480/480 B.

Patch from working source.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2240,2 +2240,4 @@
     s16 prefixWeight;
+    s32 half_life;
+    s32 low_life;
     s16 weightIndex;
@@ -2246,4 +2248,6 @@
     } else {
+        half_life = rec->fB0 >> 1;
+        low_life = rec->f6E < half_life;
         weights = D_80132ECC;
-        if (rec->f6E >= ((s16)rec->fB0 >> 1)) {
+        if (!low_life) {
             weights = D_80132EC4;
@@ -2269,3 +2273,3 @@
     rec->f09 = D_80132EDC[weightIndex];
-    *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: clear both state bytes */
+    PS1_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* PS1-layout: clear both state bytes */
     if (rec->f09 == 5) {
```

### life-sample-flags

At 44dc through 44fc the health threshold is compared before the default weight base is formed. Sample the health operands before assigning that base, then vary flag and weight reload lifetimes. Full 36/445, 480/480 B. Normal 24/525, 480/480 B.

Patch from life-sample.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2244,4 +2244,5 @@

-    if (!(choice->flags & 0x40)) {
-        choice->flags |= 0x40;
+    u16 flags = choice->flags;
+    if (!(flags & 0x40)) {
+        choice->flags = flags | 0x40;
         weights = D_80132EBC;
@@ -2254,3 +2255,3 @@
         }
-        choice->flags &= ~0x40;
+        choice->flags = flags & ~0x40;
     }
```

### life-sample-flags-late

At 44dc through 44fc the health threshold is compared before the default weight base is formed. Sample the health operands before assigning that base, then vary flag and weight reload lifetimes. Full 36/445, 480/480 B. Normal 24/525, 480/480 B.

Patch from life-sample-flags.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2262,4 +2262,5 @@
         } else {
-            weightSum += weights[weightIndex];
-            D_80132ED4[weightIndex] = weights[weightIndex];
+            u8 weight = weights[weightIndex];
+            D_80132ED4[weightIndex] = weight;
+            weightSum += weight;
         }
```

## st1a/foe_combat / Stg_draw_radial_bands

### band-after-allocation

Load the two radius/height parameters after the allocator and compute both trigonometric offsets independently of projected position stores. Targets the 0x60/0x68 frame and call-live register set. Full 117/6075, 604/680 B. Normal 117/6075, 604/680 B.

Patch from working source.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2188,2 +2188,3 @@
     s32 delta;
+    StgRingBand *desc;
     s16 radius, height;
@@ -2197,6 +2198,7 @@
             age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
-            delta = age - (u16)D_80132DFC[band].start;
-            angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
-            height = (s16)(D_80132DFC[band].height - delta * (D_80132DFC[band].height / 16));
-            radius = (s16)(D_80132DFC[band].radius - delta * (D_80132DFC[band].radius / 16));
+            desc = &D_80132DFC[band];
+            delta = age - (u16)desc->start;
+            angle = (desc->angle + (s16)delta * 24) & 0xFFF;
+            height = (s16)(desc->height - delta * (desc->height / 16));
+            radius = (s16)(desc->radius - delta * (desc->radius / 16));
             shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
```

### displacements-before-position

Load the two radius/height parameters after the allocator and compute both trigonometric offsets independently of projected position stores. Targets the 0x60/0x68 frame and call-live register set. Full 147/9024, 608/680 B. Normal 147/9024, 608/680 B.

Patch from band-after-allocation.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2200,11 +2200,18 @@
             delta = age - (u16)desc->start;
+            {
+                s32 base_radius = desc->radius;
+                s32 base_height = desc->height;
             angle = (desc->angle + (s16)delta * 24) & 0xFFF;
-            height = (s16)(desc->height - delta * (desc->height / 16));
-            radius = (s16)(desc->radius - delta * (desc->radius / 16));
+            height = (s16)(base_height - delta * (base_height / 16));
+            radius = (s16)(base_radius - delta * (base_radius / 16));
+            }
             shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
-            offset = (s32)((u32)rsin(angle) * (u32)radius) >> 12;
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
-            offset = (s32)((u32)rcos(angle) * (u32)radius) >> 12;
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
+            {
+                s32 dx, dz;
+            dx = (s32)((u32)rsin(angle) * (u32)radius) >> 12;
+            dz = (s32)((u32)rcos(angle) * (u32)radius) >> 12;
+            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + dx;
+            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + dz;
             position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
+            }
             packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
```

### sample-band-axes

Load the two radius/height parameters after the allocator and compute both trigonometric offsets independently of projected position stores. Targets the 0x60/0x68 frame and call-live register set. Full 125/7249, 608/680 B. Normal 125/7249, 608/680 B.

Patch from working source.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2188,2 +2188,3 @@
     s32 delta;
+    StgRingBand *desc;
     s16 radius, height;
@@ -2197,6 +2198,11 @@
             age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
-            delta = age - (u16)D_80132DFC[band].start;
-            angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
-            height = (s16)(D_80132DFC[band].height - delta * (D_80132DFC[band].height / 16));
-            radius = (s16)(D_80132DFC[band].radius - delta * (D_80132DFC[band].radius / 16));
+            desc = &D_80132DFC[band];
+            delta = age - (u16)desc->start;
+            {
+                s32 base_radius = desc->radius;
+                s32 base_height = desc->height;
+            angle = (desc->angle + (s16)delta * 24) & 0xFFF;
+            height = (s16)(base_height - delta * (base_height / 16));
+            radius = (s16)(base_radius - delta * (base_radius / 16));
+            }
             shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
```

## st1a/boss_and_shots / St1a_step_spinning_fade

### upper-first

At 56c4 the upper limit branches first, with a second signed load for the lower limit. Retain both tests and compare the transform and colour stores through their declared owner. Full 28/1808, 292/300 B. Normal 28/1808, 292/300 B.

Patch from working source.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2692,4 +2692,4 @@
     rec->f6E -= 0x200;
+    if (rec->f6E > 0x1000) rec->f6E = 0x1000;
     if (rec->f6E < 0) rec->f6E = 0;
-    else if (rec->f6E > 0x1000) rec->f6E = 0x1000;
     draw->transform.words[0] = 0x200;
```

### upper-owner

At 56c4 the upper limit branches first, with a second signed load for the lower limit. Retain both tests and compare the transform and colour stores through their declared owner. Full 28/1808, 292/300 B. Normal 28/1808, 292/300 B.

Patch from upper-first.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2694,7 +2694,7 @@
     if (rec->f6E < 0) rec->f6E = 0;
-    draw->transform.words[0] = 0x200;
-    draw->transform.words[1] = 0;
-    draw->transform.words[2] = 0x200;
-    draw->transform.words[3] = 0;
-    draw->transform.words[4] = 0x200;
+    rec->f8C = 0x200;
+    rec->f90 = 0;
+    rec->f94 = 0x200;
+    rec->f98 = 0;
+    rec->f9C = 0x200;
     RotMatrixY(rec->f09 * 256, &draw->transform.matrix);
@@ -2705,3 +2705,3 @@
     shade = (s32)rec->f6E >> 5;
-    draw->color = 0x02000000 | shade | (shade << 8) | (shade << 16);
+    rec->fB4 = 0x02000000 | shade | (shade << 8) | (shade << 16);
 }
```

### upper-owner-decay

At 56c4 the upper limit branches first, with a second signed load for the lower limit. Retain both tests and compare the transform and colour stores through their declared owner. Full 31/1458, 292/300 B. Normal 31/1458, 292/300 B.

Patch from upper-owner.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2690,4 +2690,4 @@
     }
+    rec->f6E -= 0x200;
     rec->f09++;
-    rec->f6E -= 0x200;
     if (rec->f6E > 0x1000) rec->f6E = 0x1000;
```

### upper-owner-decay-colour

At 56c4 the upper limit branches first, with a second signed load for the lower limit. Retain both tests and compare the transform and colour stores through their declared owner. Full 31/1458, 292/300 B. Normal 31/1458, 292/300 B.

Patch from upper-owner-decay.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2685,3 +2685,3 @@
     VECTOR scale;
-    u32 shade;
+    s32 shade;

@@ -2705,3 +2705,3 @@
     shade = (s32)rec->f6E >> 5;
-    rec->fB4 = 0x02000000 | shade | (shade << 8) | (shade << 16);
+    rec->fB4 = 0x02000000 | (u32)shade | ((u32)shade << 8) | ((u32)shade << 16);
 }
```

## st1a/boss_and_shots / Stg_colour_fade_step

### incoming-products

Materialize four incoming-products in channel order before the call to change second-product lifetimes. Full 75/4078, 500/436 B. Normal 75/4078, 500/436 B.

Patch from working source.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3253,6 +3253,11 @@
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        {
+            struct { s32 x, y, z, w; } out = {
+                fade->to.x * left,
+                fade->to.y * left,
+                fade->to.z * left,
+                fade->to.w * left
+            };
+            Fog_set_far_color_and_near((out.x + fade->from.x * step) / fade->steps, (out.y + fade->from.y * step) / fade->steps, (out.z + fade->from.z * step) / fade->steps, (out.w + fade->from.w * step) / fade->steps);
+        }
         fade->step++;
```

### leaving-products

Materialize four leaving-products in channel order before the call to change second-product lifetimes. Full 75/3818, 500/436 B. Normal 75/3818, 500/436 B.

Patch from incoming-products.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3255,8 +3255,8 @@
             struct { s32 x, y, z, w; } out = {
-                fade->to.x * left,
-                fade->to.y * left,
-                fade->to.z * left,
-                fade->to.w * left
+                fade->from.x * step,
+                fade->from.y * step,
+                fade->from.z * step,
+                fade->from.w * step
             };
-            Fog_set_far_color_and_near((out.x + fade->from.x * step) / fade->steps, (out.y + fade->from.y * step) / fade->steps, (out.z + fade->from.z * step) / fade->steps, (out.w + fade->from.w * step) / fade->steps);
+            Fog_set_far_color_and_near((fade->to.x * left + out.x) / fade->steps, (fade->to.y * left + out.y) / fade->steps, (fade->to.z * left + out.z) / fade->steps, (fade->to.w * left + out.w) / fade->steps);
         }
```

### quotients

Materialize four quotients in channel order before the call to change second-product lifetimes. Full 82/3213, 528/436 B. Normal 82/3213, 528/436 B.

Patch from leaving-products.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3255,8 +3255,8 @@
             struct { s32 x, y, z, w; } out = {
-                fade->from.x * step,
-                fade->from.y * step,
-                fade->from.z * step,
-                fade->from.w * step
+                (fade->to.x * left + fade->from.x * step) / fade->steps,
+                (fade->to.y * left + fade->from.y * step) / fade->steps,
+                (fade->to.z * left + fade->from.z * step) / fade->steps,
+                (fade->to.w * left + fade->from.w * step) / fade->steps
             };
-            Fog_set_far_color_and_near((fade->to.x * left + out.x) / fade->steps, (fade->to.y * left + out.y) / fade->steps, (fade->to.z * left + out.z) / fade->steps, (fade->to.w * left + out.w) / fade->steps);
+            Fog_set_far_color_and_near(out.x, out.y, out.z, out.w);
         }
```

### sums

Materialize four sums in channel order before the call to change second-product lifetimes. Full 80/5193, 504/436 B. Normal 80/5193, 504/436 B.

Patch from quotients.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3255,8 +3255,8 @@
             struct { s32 x, y, z, w; } out = {
-                (fade->to.x * left + fade->from.x * step) / fade->steps,
-                (fade->to.y * left + fade->from.y * step) / fade->steps,
-                (fade->to.z * left + fade->from.z * step) / fade->steps,
-                (fade->to.w * left + fade->from.w * step) / fade->steps
+                fade->to.x * left + fade->from.x * step,
+                fade->to.y * left + fade->from.y * step,
+                fade->to.z * left + fade->from.z * step,
+                fade->to.w * left + fade->from.w * step
             };
-            Fog_set_far_color_and_near(out.x, out.y, out.z, out.w);
+            Fog_set_far_color_and_near(out.x / fade->steps, out.y / fade->steps, out.z / fade->steps, out.w / fade->steps);
         }
```

## st1a/boss_and_shots / Stg_colour_fade_step_alt

### incoming-products

Materialize four incoming-products in channel order before the call to change second-product lifetimes. Full 75/4078, 500/436 B. Normal 75/4078, 500/436 B.

Patch from working source.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3278,6 +3278,11 @@
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        {
+            struct { s32 x, y, z, w; } out = {
+                fade->to.x * left,
+                fade->to.y * left,
+                fade->to.z * left,
+                fade->to.w * left
+            };
+            Fog_set_far_color_and_near((out.x + fade->from.x * step) / fade->steps, (out.y + fade->from.y * step) / fade->steps, (out.z + fade->from.z * step) / fade->steps, (out.w + fade->from.w * step) / fade->steps);
+        }
         fade->step++;
```

### leaving-products

Materialize four leaving-products in channel order before the call to change second-product lifetimes. Full 75/3818, 500/436 B. Normal 75/3818, 500/436 B.

Patch from incoming-products.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3280,8 +3280,8 @@
             struct { s32 x, y, z, w; } out = {
-                fade->to.x * left,
-                fade->to.y * left,
-                fade->to.z * left,
-                fade->to.w * left
+                fade->from.x * step,
+                fade->from.y * step,
+                fade->from.z * step,
+                fade->from.w * step
             };
-            Fog_set_far_color_and_near((out.x + fade->from.x * step) / fade->steps, (out.y + fade->from.y * step) / fade->steps, (out.z + fade->from.z * step) / fade->steps, (out.w + fade->from.w * step) / fade->steps);
+            Fog_set_far_color_and_near((fade->to.x * left + out.x) / fade->steps, (fade->to.y * left + out.y) / fade->steps, (fade->to.z * left + out.z) / fade->steps, (fade->to.w * left + out.w) / fade->steps);
         }
```

### quotients

Materialize four quotients in channel order before the call to change second-product lifetimes. Full 82/3213, 528/436 B. Normal 82/3213, 528/436 B.

Patch from leaving-products.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3280,8 +3280,8 @@
             struct { s32 x, y, z, w; } out = {
-                fade->from.x * step,
-                fade->from.y * step,
-                fade->from.z * step,
-                fade->from.w * step
+                (fade->to.x * left + fade->from.x * step) / fade->steps,
+                (fade->to.y * left + fade->from.y * step) / fade->steps,
+                (fade->to.z * left + fade->from.z * step) / fade->steps,
+                (fade->to.w * left + fade->from.w * step) / fade->steps
             };
-            Fog_set_far_color_and_near((fade->to.x * left + out.x) / fade->steps, (fade->to.y * left + out.y) / fade->steps, (fade->to.z * left + out.z) / fade->steps, (fade->to.w * left + out.w) / fade->steps);
+            Fog_set_far_color_and_near(out.x, out.y, out.z, out.w);
         }
```

### sums

Materialize four sums in channel order before the call to change second-product lifetimes. Full 80/5193, 504/436 B. Normal 80/5193, 504/436 B.

Patch from quotients.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3280,8 +3280,8 @@
             struct { s32 x, y, z, w; } out = {
-                (fade->to.x * left + fade->from.x * step) / fade->steps,
-                (fade->to.y * left + fade->from.y * step) / fade->steps,
-                (fade->to.z * left + fade->from.z * step) / fade->steps,
-                (fade->to.w * left + fade->from.w * step) / fade->steps
+                fade->to.x * left + fade->from.x * step,
+                fade->to.y * left + fade->from.y * step,
+                fade->to.z * left + fade->from.z * step,
+                fade->to.w * left + fade->from.w * step
             };
-            Fog_set_far_color_and_near(out.x, out.y, out.z, out.w);
+            Fog_set_far_color_and_near(out.x / fade->steps, out.y / fade->steps, out.z / fade->steps, out.w / fade->steps);
         }
```

## st1a/boss_and_shots / Stg_init_scaled_motion

### declared-reset-fields

Use registered reset and saved-coordinate operations in the actual fields, then issue both velocity products from a common coefficient before the position stores at +52ac. Full 45/2325, 680/684 B. Normal 45/2325, 680/684 B.

Patch from working source.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2579,5 +2579,5 @@
         record->f78=PS1_A(D_801330E4);
-        *(u32 *)((u8 *)record+0xBC)=0; /* PS1-layout: two adjacent halfwords. */
+        STG_SET_HALF_PAIR(record->fBC, record->fBE, 0, 0); /* PS1-layout: two adjacent halfwords. */
         record->fC0=0; record->fC4=0;
-        *(u32 *)((u8 *)record+0xC8)=0; /* PS1-layout: includes the following byte fields. */
+        STG_SET_HALF_BYTE_BYTE(record->fC8, record->fCA, record->fCB, 0, 0, 0); /* PS1-layout: includes the following byte fields. */
         record->f02=0x30; record->f00|=6;
@@ -2608,4 +2608,4 @@
         record->f4C=0; record->f4E=0; record->f50=0;
-        *(u32 *)((u8 *)record+0xBC)=0; /* PS1-layout */
-        record->fC0=0; record->fC4=0; *(u32 *)((u8 *)record+0xC8)=0; /* PS1-layout */
+        STG_SET_HALF_PAIR(record->fBC, record->fBE, 0, 0); /* PS1-layout */
+        record->fC0=0; record->fC4=0; STG_SET_HALF_BYTE_BYTE(record->fC8, record->fCA, record->fCB, 0, 0, 0); /* PS1-layout */
         record->fAE=motion->pos.y; record->fB0=motion->pos.z;
```

### declared-save-x

Use registered reset and saved-coordinate operations in the actual fields, then issue both velocity products from a common coefficient before the position stores at +52ac. Full 57/2760, 680/684 B. Normal 57/2760, 680/684 B.

Patch from declared-reset-fields.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2577,2 +2577,3 @@
     VECTOR scale;
+    s16 saved_x;
     if (record->f03 < 2) {
@@ -2590,3 +2591,4 @@
         motion->fix.x=(u32)(s32)motion->pos.x<<16;
-        *(s16 *)((u8 *)record+0xAC)=motion->pos.x; /* PS1-layout: saved x halfword. */
+        saved_x = motion->pos.x;
+        STG_SET_BYTE_PAIR_HALF(record->fAC, record->fAD, saved_x); /* PS1-layout: saved x halfword. */
         record->f50=0; record->fAE=motion->pos.y; record->fB0=motion->pos.z;
@@ -2611,3 +2613,4 @@
         record->fAE=motion->pos.y; record->fB0=motion->pos.z;
-        *(s16 *)((u8 *)record+0xAC)=motion->pos.x; /* PS1-layout */
+        saved_x = motion->pos.x;
+        STG_SET_BYTE_PAIR_HALF(record->fAC, record->fAD, saved_x); /* PS1-layout */
         motion->fix.y=(u32)(s32)motion->pos.y<<16;
```

### paired-velocity-sample

Use registered reset and saved-coordinate operations in the actual fields, then issue both velocity products from a common coefficient before the position stores at +52ac. Full 66/4160, 668/684 B. Normal 66/4160, 668/684 B.

Patch from declared-save-x.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2605,4 +2605,7 @@
     } else {
+        s32 factor = D_801330F4[0];
+        u32 x = (u32)(s32)record->f44 * (u32)factor;
+        u32 z = (u32)(s32)record->f48 * (u32)factor;
         record->f46=0;
-        record->f44=(s32)((u32)(s32)record->f44*(u32)(s32)D_801330F4[0])>>8;
+        record->f44=(s32)x >> 8;
         record->f78=PS1_A(D_801330E4);
@@ -2617,3 +2620,3 @@
         motion->fix.z=(u32)(s32)motion->pos.z<<16;
-        record->f48=(s32)((u32)(s32)record->f48*(u32)(s32)D_801330F4[0])>>8;
+        record->f48=(s32)z >> 8;
         motion->fix2=motion->fix; motion->pos2=motion->pos;
```

## st1a/boss_and_shots / Stg_step_scaled_motion

### branch-speed-sample

Read fixed-point x/z high halves ahead of the saved position stores at +5514. Feed the signed clamp from the just-computed speed, and compare the declared saved coordinate bytes. Full 56/2646, 700/704 B. Normal 52/2621, 700/704 B.

Patch from working source.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2647,6 +2647,13 @@
     ((StgMove *)record)->fix2=((StgMove *)record)->fix; ((StgMove *)record)->pos2=((StgMove *)record)->pos;
-    record->f46=(u16)record->f46+(u16)record->f4E;
-    if(record->f03 == 0) { lower=record->f46; upper=limit=D_80133100[0]; }
-    else { lower=limit=*PS1_P(s16,PS1_A(D_80133100)+record->f03*2); upper=record->f46; }
-    if(lower<upper) record->f46=limit;
+    {
+        s16 speed = (u16)record->f46 + (u16)record->f4E;
+        record->f46 = speed;
+        if (record->f03 == 0) {
+            limit = D_80133100[0];
+            if (speed < limit) record->f46 = limit;
+        } else {
+            limit = *PS1_P(s16, PS1_A(D_80133100) + record->f03 * 2);
+            if (limit < speed) record->f46 = limit;
+        }
+    }
     ((StgMove *)record)->fix.y=(u32)((StgMove *)record)->fix.y+(u32)(record->f46*1024);
```

### fixed-axis-samples

Read fixed-point x/z high halves ahead of the saved position stores at +5514. Feed the signed clamp from the just-computed speed, and compare the declared saved coordinate bytes. Full 57/2156, 700/704 B. Normal 53/2131, 700/704 B.

Patch from working source.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2652,6 +2652,13 @@
     ((StgMove *)record)->fix.y=(u32)((StgMove *)record)->fix.y+(u32)(record->f46*1024);
-    position->y=(u32)((StgMove *)record)->fix.y>>16;
-    *(s16 *)((u8 *)record+0xAC)=position->x=(u32)((StgMove *)record)->fix.x>>16; /* PS1-layout: saved coordinate halfword. */
-    record->fB0=position->z=(u32)((StgMove *)record)->fix.z>>16;
-    record->fAE=position->y;
+    {
+        s32 x = (u32)((StgMove *)record)->fix.x >> 16;
+        s32 z = (u32)((StgMove *)record)->fix.z >> 16;
+        s32 y = (u32)((StgMove *)record)->fix.y >> 16;
+        position->x = x;
+        *(s16 *)((u8 *)record+0xAC) = x;
+        position->z = z;
+        record->fB0 = z;
+        position->y = y;
+        record->fAE = y;
+    }
     record->f6E=(u16)record->f6E+0x100;
```

### saved-x-bytes

Read fixed-point x/z high halves ahead of the saved position stores at +5514. Feed the signed clamp from the just-computed speed, and compare the declared saved coordinate bytes. Full 58/2451, 696/704 B. Normal 57/2441, 696/704 B.

Patch from fixed-axis-samples.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2647,6 +2647,13 @@
     ((StgMove *)record)->fix2=((StgMove *)record)->fix; ((StgMove *)record)->pos2=((StgMove *)record)->pos;
-    record->f46=(u16)record->f46+(u16)record->f4E;
-    if(record->f03 == 0) { lower=record->f46; upper=limit=D_80133100[0]; }
-    else { lower=limit=*PS1_P(s16,PS1_A(D_80133100)+record->f03*2); upper=record->f46; }
-    if(lower<upper) record->f46=limit;
+    {
+        s16 speed = (u16)record->f46 + (u16)record->f4E;
+        record->f46 = speed;
+        if (record->f03 == 0) {
+            limit = D_80133100[0];
+            if (speed < limit) record->f46 = limit;
+        } else {
+            limit = *PS1_P(s16, PS1_A(D_80133100) + record->f03 * 2);
+            if (limit < speed) record->f46 = limit;
+        }
+    }
     ((StgMove *)record)->fix.y=(u32)((StgMove *)record)->fix.y+(u32)(record->f46*1024);
@@ -2657,3 +2664,3 @@
         position->x = x;
-        *(s16 *)((u8 *)record+0xAC) = x;
+        STG_SET_BYTE_PAIR_HALF(record->fAC, record->fAD, x);
         position->z = z;
```

### speed-and-axis-samples

Read fixed-point x/z high halves ahead of the saved position stores at +5514. Feed the signed clamp from the just-computed speed, and compare the declared saved coordinate bytes. Full 58/2451, 696/704 B. Normal 57/2441, 696/704 B.

Patch from saved-x-bytes.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2664,3 +2664,3 @@
         position->x = x;
-        STG_SET_BYTE_PAIR_HALF(record->fAC, record->fAD, x);
+        *(s16 *)((u8 *)record+0xAC) = x;
         position->z = z;
```

## st1a/quad_actors_shutters / Stg_watch_update

### entry-state

The saved watch-field address and two slot cursors survive the dispatch at 0x104 onward. Use the actual first/selected/key fields and a single cursor for the signed slot and class code. Keep the original segment address for selected. Full 105/3746, 1216/1216 B. Normal 105/3746, 1216/1216 B.

Patch from working source.

```diff
--- src/ovl/st1a/quad_actors_shutters.c
+++ src/ovl/st1a/quad_actors_shutters.c
@@ -94,4 +94,5 @@
     /* PS1-layout: the words at 0x14 and 0x18 and the byte 0x1C of the record */
-    u32 *watch_fields = (u32 *)((u8 *)rec + 0x14);
-    u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
+    struct WatchState { u32 first, selected; s8 key; };
+    struct WatchState *state = (struct WatchState *)((u8 *)rec + 0x14);
+    u32 entry_addr = state->first; /* the entry's address as stored (KSEG0 or KSEG1): state->selected gets the same form */
     StgWatch *ent = PS1_P(StgWatch, entry_addr);
@@ -101,3 +102,3 @@
         do {
-            if (ent->key != (s8)((u8 *)watch_fields)[8]) { /* PS1-layout */
+            if (ent->key != state->key) { /* PS1-layout */
                 u32 dx = (D_800B51C4[0] >> 9) - ent->x;
@@ -106,3 +107,3 @@
                 if (dx < ent->w && dz < ent->h) {
-                    if ((s8)((u8 *)watch_fields)[8] != -1 && (slot = D_8013975C, D_8013975D != 0xFF)) { /* PS1-layout */
+                    if (state->key != -1 && (slot = D_8013975C, D_8013975D != 0xFF)) { /* PS1-layout */
                         code = slot + 1;
@@ -158,3 +159,3 @@
                     }
-                    watch_fields[1] = entry_addr;
+                    state->selected = entry_addr;
                     rec->f08 = 2;
```

### entry-state-pair

The saved watch-field address and two slot cursors survive the dispatch at 0x104 onward. Use the actual first/selected/key fields and a single cursor for the signed slot and class code. Keep the original segment address for selected. Full 108/3091, 1220/1216 B. Normal 108/3091, 1220/1216 B.

Patch from entry-state.

```diff
--- src/ovl/st1a/quad_actors_shutters.c
+++ src/ovl/st1a/quad_actors_shutters.c
@@ -98,3 +98,4 @@
     StgWatch *ent = PS1_P(StgWatch, entry_addr);
-    u8 *code, *slot;
+    struct SlotPair { s8 index; u8 code; };
+    struct SlotPair *pair;

@@ -107,4 +108,4 @@
                 if (dx < ent->w && dz < ent->h) {
-                    if (state->key != -1 && (slot = D_8013975C, D_8013975D != 0xFF)) { /* PS1-layout */
-                        code = slot + 1;
+                    if (state->key != -1 && (pair = (struct SlotPair *)D_8013975C, D_8013975D != 0xFF)) { /* PS1-layout */
+                        /* pair already addresses the first slot and code */
                         do {
@@ -112,6 +113,6 @@

-                            switch (Pool_class_of_id(code[0])) {
+                            switch (Pool_class_of_id(pair->code)) {
                             case 0x20:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_80139750, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(pair->code);
+                                if (STG_EDGE(D_800987E8, D_80139750, pair->code) != 0) {
                                     goto notify;
@@ -120,7 +121,7 @@
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[object->kind])[object->sub])(object);
-                                code += 2;
+
                                 break;
                             case 0x40:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_8013974C, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(pair->code);
+                                if (STG_EDGE(D_80098B20[0], D_8013974C, pair->code) != 0) {
                                     goto notify;
@@ -129,7 +130,7 @@
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[object->kind])[object->sub])(object);
-                                code += 2;
+
                                 break;
                             case 0x60:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_80139754, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(pair->code);
+                                if (STG_EDGE(D_800987CC, D_80139754, pair->code) != 0) {
                                     goto notify;
@@ -138,10 +139,10 @@
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[object->kind])(object);
-                                code += 2;
+
                                 break;
                             case 0xE0:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_80139758, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(pair->code);
+                                if (STG_EDGE(D_800989CC, D_80139758, pair->code) != 0) {
                                 notify:
-                                    code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+
+                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + pair->index * 24 + 0x14));
                                     break;
@@ -150,10 +151,10 @@
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[object->kind])(object);
-                                code += 2;
+
                                 break;
                             default:
-                                code += 2;
+
                                 break;
                             }
-                            slot += 2;
-                        } while (code[0] != 0xFF);
+                            pair++;
+                        } while (pair->code != 0xFF);
                     }
@@ -162,4 +163,4 @@
                 }
-            } else if (slot = D_8013975C, D_8013975D != 0xFF) {
-                code = slot + 1;
+            } else if (pair = (struct SlotPair *)D_8013975C, D_8013975D != 0xFF) {
+                /* pair already addresses the first slot and code */
                 do {
@@ -167,3 +168,3 @@

-                    switch (Pool_class_of_id(code[0])) {
+                    switch (Pool_class_of_id(pair->code)) {
                     case 0x20:
@@ -185,12 +186,12 @@
                     default:
-                        code += 2;
+
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                    if (STG_EDGE(cur, prev, pair->code) != 0) {
+                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + pair->index * 24 + 0x14));
                     }
-                    code += 2;
+
                 next:
-                    slot += 2;
-                } while (code[0] != 0xFF);
+                    pair++;
+                } while (pair->code != 0xFF);
             }
```

### entry-state-pair-native

The saved watch-field address and two slot cursors survive the dispatch at 0x104 onward. Use the actual first/selected/key fields and a single cursor for the signed slot and class code. Keep the original segment address for selected. Full 128/3480, 1232/1216 B. Normal 128/3480, 1232/1216 B.

Patch from entry-state-pair.

```diff
--- src/ovl/st1a/quad_actors_shutters.c
+++ src/ovl/st1a/quad_actors_shutters.c
@@ -197,4 +197,4 @@
             }
-            entry_addr += 0xC;
-            ent = PS1_P(StgWatch, entry_addr);
+            entry_addr += sizeof(*ent);
+            ent++;
         } while (ent->end != -1);
```

## st1a/effects / St1a_draw_packet_row

### advance-before-allocation

The original increments the panel before allocation at 0x1ca0 and keeps five material constants in saved registers from 0x1c48. Preserve the unassigned pad with the registered macro and separate material setup from capture. Full 45/3304, 204/252 B. Normal 45/3304, 204/252 B.

Patch from working source.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1045,8 +1045,9 @@

-    for (panelIndex = 0; panelIndex < 9; panelIndex++) {
+    for (panelIndex = 0; panelIndex < 9;  ) {
         union { s16 half[4]; u32 word[2]; } point;
         point.half[0] = panelIndex * 50 - 200;
+        point.half[2] = 512;
         point.half[1] = rec->f1E;
-        point.half[2] = 512;
-        point.half[3] = 0;
+        PS1_RESIDUE(point.half[3]);
+        panelIndex++;
         packet = Effect_take_sprite_primitive();
@@ -1058,6 +1059,6 @@
         packet[9] = 0x1F5F;
+        packet[6] = 0x40;
+        packet[8] = 0;
         packet[2] = point.word[0];
         packet[4] = point.word[1];
-        packet[6] = 0x40;
-        packet[8] = 0;
     }
```

### clut-first

At 0x1cd4 and 0x1cd8 the renderer loads both stack words before storing the packet coordinates. Change when the two words are sampled and how the packed UV components cross allocation. Full 23/1007, 232/252 B. Normal 23/1007, 232/252 B.

Patch from advance-before-allocation.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1042,6 +1042,12 @@
     StgFx *rec = record;
-    u8 panelIndex; /* ASM andi at 80129758/801297D4 narrows the counter; u32: 54 lines, 188/252 B versus 44 lines, 204/252 B. */
+    u8 panelIndex = 0; /* ASM andi at 80129758/801297D4 narrows the counter; u32: 54 lines, 188/252 B versus 44 lines, 204/252 B. */
     u32 *packet;

-    for (panelIndex = 0; panelIndex < 9;  ) {
+    u32 clut_uv = 0x3D480040;
+    u32 edge_u = 0x5F;
+    u32 top_uv = 0x1F40;
+    u32 bottom_uv = 0x1F5F;
+    u32 page_v = 0;
+
+    do {
         union { s16 half[4]; u32 word[2]; } point;
@@ -1055,11 +1061,15 @@
         packet[1] = 0x2E202020;
-        packet[3] = 0x3D480040;
-        packet[5] = 0x002E005F;
-        packet[7] = 0x1F40;
-        packet[9] = 0x1F5F;
+        packet[3] = clut_uv;
+        packet[5] = edge_u | 0x002E0000 | page_v;
+        packet[7] = top_uv;
+        packet[9] = bottom_uv;
+        {
+            u32 xy0 = point.word[0];
+            u32 xy1 = point.word[1];
         packet[6] = 0x40;
         packet[8] = 0;
-        packet[2] = point.word[0];
-        packet[4] = point.word[1];
-    }
+        packet[2] = xy0;
+        packet[4] = xy1;
+        }
+    } while (panelIndex < 9);
 }
```

### initialise-at-first-panel

The original increments the panel before allocation at 0x1ca0 and keeps five material constants in saved registers from 0x1c48. Preserve the unassigned pad with the registered macro and separate material setup from capture. Full 32/2182, 256/252 B. Normal 32/2182, 256/252 B.

Patch from working source.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1045,8 +1045,22 @@

-    for (panelIndex = 0; panelIndex < 9; panelIndex++) {
+    u32 clut_uv;
+    u32 edge_u;
+    u32 top_uv;
+    u32 bottom_uv;
+    u32 page_v;
+
+    for (panelIndex = 0; panelIndex < 9;  ) {
         union { s16 half[4]; u32 word[2]; } point;
+        if (panelIndex == 0) {
+            clut_uv = 0x3D480040;
+            edge_u = 0x5F;
+            top_uv = 0x1F40;
+            bottom_uv = 0x1F5F;
+            page_v = 0;
+        }
         point.half[0] = panelIndex * 50 - 200;
+        point.half[2] = 512;
         point.half[1] = rec->f1E;
-        point.half[2] = 512;
-        point.half[3] = 0;
+        PS1_RESIDUE(point.half[3]);
+        panelIndex++;
         packet = Effect_take_sprite_primitive();
@@ -1054,10 +1068,10 @@
         packet[1] = 0x2E202020;
-        packet[3] = 0x3D480040;
-        packet[5] = 0x002E005F;
-        packet[7] = 0x1F40;
-        packet[9] = 0x1F5F;
+        packet[3] = clut_uv;
+        packet[5] = edge_u | 0x002E0000 | page_v;
+        packet[7] = top_uv;
+        packet[9] = bottom_uv;
+        packet[6] = 0x40;
+        packet[8] = 0;
         packet[2] = point.word[0];
         packet[4] = point.word[1];
-        packet[6] = 0x40;
-        packet[8] = 0;
     }
```

### packed-inline

At 0x1cd4 and 0x1cd8 the renderer loads both stack words before storing the packet coordinates. Change when the two words are sampled and how the packed UV components cross allocation. Full 23/1007, 232/252 B. Normal 23/1007, 232/252 B.

Patch from initialise-at-first-panel.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1040,22 +1040,17 @@
  * the original unassigned point halfword is defined as zero in C. */
+static inline u32 St1a_pack_page_uv(u32 page, u8 v, u8 u) { return (page << 16) | u | ((u32)v << 8); }
+
 void St1a_draw_packet_row(void *record) {
     StgFx *rec = record;
-    u8 panelIndex; /* ASM andi at 80129758/801297D4 narrows the counter; u32: 54 lines, 188/252 B versus 44 lines, 204/252 B. */
+    u8 panelIndex = 0; /* ASM andi at 80129758/801297D4 narrows the counter; u32: 54 lines, 188/252 B versus 44 lines, 204/252 B. */
     u32 *packet;

-    u32 clut_uv;
-    u32 edge_u;
-    u32 top_uv;
-    u32 bottom_uv;
-    u32 page_v;
-
-    for (panelIndex = 0; panelIndex < 9;  ) {
+    u32 clut_uv = 0x3D480040;
+    u8 edge_u = 0x5F;
+    u32 top_uv = 0x1F40;
+    u32 bottom_uv = 0x1F5F;
+    u8 page_v = 0;
+
+    do {
         union { s16 half[4]; u32 word[2]; } point;
-        if (panelIndex == 0) {
-            clut_uv = 0x3D480040;
-            edge_u = 0x5F;
-            top_uv = 0x1F40;
-            bottom_uv = 0x1F5F;
-            page_v = 0;
-        }
         point.half[0] = panelIndex * 50 - 200;
@@ -1069,10 +1064,14 @@
         packet[3] = clut_uv;
-        packet[5] = edge_u | 0x002E0000 | page_v;
+        packet[5] = St1a_pack_page_uv(0x2E, page_v, edge_u);
         packet[7] = top_uv;
         packet[9] = bottom_uv;
+        {
+            u32 xy0 = point.word[0];
+            u32 xy1 = point.word[1];
         packet[6] = 0x40;
         packet[8] = 0;
-        packet[2] = point.word[0];
-        packet[4] = point.word[1];
-    }
+        packet[2] = xy0;
+        packet[4] = xy1;
+        }
+    } while (panelIndex < 9);
 }
```

### park-uv-words

The original increments the panel before allocation at 0x1ca0 and keeps five material constants in saved registers from 0x1c48. Preserve the unassigned pad with the registered macro and separate material setup from capture. Full 32/2128, 236/252 B. Normal 32/2128, 236/252 B.

Patch from working source.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1045,8 +1045,15 @@

-    for (panelIndex = 0; panelIndex < 9; panelIndex++) {
+    u32 clut_uv = 0x3D480040;
+    u32 edge_u = 0x5F;
+    u32 top_uv = 0x1F40;
+    u32 bottom_uv = 0x1F5F;
+    u32 page_v = 0;
+
+    for (panelIndex = 0; panelIndex < 9;  ) {
         union { s16 half[4]; u32 word[2]; } point;
         point.half[0] = panelIndex * 50 - 200;
+        point.half[2] = 512;
         point.half[1] = rec->f1E;
-        point.half[2] = 512;
-        point.half[3] = 0;
+        PS1_RESIDUE(point.half[3]);
+        panelIndex++;
         packet = Effect_take_sprite_primitive();
@@ -1054,10 +1061,10 @@
         packet[1] = 0x2E202020;
-        packet[3] = 0x3D480040;
-        packet[5] = 0x002E005F;
-        packet[7] = 0x1F40;
-        packet[9] = 0x1F5F;
+        packet[3] = clut_uv;
+        packet[5] = edge_u | 0x002E0000 | page_v;
+        packet[7] = top_uv;
+        packet[9] = bottom_uv;
+        packet[6] = 0x40;
+        packet[8] = 0;
         packet[2] = point.word[0];
         packet[4] = point.word[1];
-        packet[6] = 0x40;
-        packet[8] = 0;
     }
```

### per-allocation-helper

At 0x1cd4 and 0x1cd8 the renderer loads both stack words before storing the packet coordinates. Change when the two words are sampled and how the packed UV components cross allocation. Full 23/1007, 232/252 B. Normal 23/1007, 232/252 B.

Patch from park-uv-words.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1040,5 +1040,23 @@
  * the original unassigned point halfword is defined as zero in C. */
+static inline void St1a_submit_panel(const u32 *point, u32 clut_uv, u32 edge_u, u32 page_v, u32 top_uv, u32 bottom_uv) {
+        u32 *packet = Effect_take_sprite_primitive();
+        /* Texture/color fields, then the captured point and panel coordinates. */
+        packet[1] = 0x2E202020;
+        packet[3] = clut_uv;
+        packet[5] = edge_u | 0x002E0000 | page_v;
+        packet[7] = top_uv;
+        packet[9] = bottom_uv;
+        {
+            u32 xy0 = point[0];
+            u32 xy1 = point[1];
+        packet[6] = 0x40;
+        packet[8] = 0;
+        packet[2] = xy0;
+        packet[4] = xy1;
+        }
+}
+
 void St1a_draw_packet_row(void *record) {
     StgFx *rec = record;
-    u8 panelIndex; /* ASM andi at 80129758/801297D4 narrows the counter; u32: 54 lines, 188/252 B versus 44 lines, 204/252 B. */
+    u8 panelIndex = 0; /* ASM andi at 80129758/801297D4 narrows the counter; u32: 54 lines, 188/252 B versus 44 lines, 204/252 B. */
     u32 *packet;
@@ -1051,3 +1069,3 @@

-    for (panelIndex = 0; panelIndex < 9;  ) {
+    do {
         union { s16 half[4]; u32 word[2]; } point;
@@ -1058,14 +1076,4 @@
         panelIndex++;
-        packet = Effect_take_sprite_primitive();
-        /* Texture/color fields, then the captured point and panel coordinates. */
-        packet[1] = 0x2E202020;
-        packet[3] = clut_uv;
-        packet[5] = edge_u | 0x002E0000 | page_v;
-        packet[7] = top_uv;
-        packet[9] = bottom_uv;
-        packet[6] = 0x40;
-        packet[8] = 0;
-        packet[2] = point.word[0];
-        packet[4] = point.word[1];
-    }
+        St1a_submit_panel(point.word, clut_uv, edge_u, page_v, top_uv, bottom_uv);
+    } while (panelIndex < 9);
 }
```

### texture-descriptor

At 0x1cd4 and 0x1cd8 the renderer loads both stack words before storing the packet coordinates. Change when the two words are sampled and how the packed UV components cross allocation. Full 48/2280, 252/252 B. Normal 48/2280, 252/252 B.

Patch from working source.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1042,11 +1042,19 @@
     StgFx *rec = record;
-    u8 panelIndex; /* ASM andi at 80129758/801297D4 narrows the counter; u32: 54 lines, 188/252 B versus 44 lines, 204/252 B. */
+    u8 panelIndex = 0; /* ASM andi at 80129758/801297D4 narrows the counter; u32: 54 lines, 188/252 B versus 44 lines, 204/252 B. */
     u32 *packet;

-    for (panelIndex = 0; panelIndex < 9; panelIndex++) {
+    struct { u32 clut_uv, edge_u, top_uv, bottom_uv, page_v; } material;
+    material.clut_uv = 0x3D480040;
+    material.edge_u = 0x5F;
+    material.top_uv = 0x1F40;
+    material.bottom_uv = 0x1F5F;
+    material.page_v = 0;
+
+    do {
         union { s16 half[4]; u32 word[2]; } point;
         point.half[0] = panelIndex * 50 - 200;
+        point.half[2] = 512;
         point.half[1] = rec->f1E;
-        point.half[2] = 512;
-        point.half[3] = 0;
+        PS1_RESIDUE(point.half[3]);
+        panelIndex++;
         packet = Effect_take_sprite_primitive();
@@ -1054,11 +1062,15 @@
         packet[1] = 0x2E202020;
-        packet[3] = 0x3D480040;
-        packet[5] = 0x002E005F;
-        packet[7] = 0x1F40;
-        packet[9] = 0x1F5F;
-        packet[2] = point.word[0];
-        packet[4] = point.word[1];
+        packet[3] = material.clut_uv;
+        packet[5] = material.edge_u | 0x002E0000 | material.page_v;
+        packet[7] = material.top_uv;
+        packet[9] = material.bottom_uv;
+        {
+            u32 xy0 = point.word[0];
+            u32 xy1 = point.word[1];
         packet[6] = 0x40;
         packet[8] = 0;
-    }
+        packet[2] = xy0;
+        packet[4] = xy1;
+        }
+    } while (panelIndex < 9);
 }
```

## st1a/effects / Stg_fx_sparks_update

### end-only

Compute both vertices through the same endpoint projection with its own distance sample. Use separate versus adjacent SVECTORs to test the stack and argument lifetimes at the line draw. Full 108/6043, 888/864 B. Normal 108/6043, 888/864 B.

Patch from working source.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -835,2 +835,9 @@
  * and reseeds expired sparks from the stage configuration and RNG. */
+static inline void St1a_project_spark(SVECTOR *point, StgRec *owner, s32 angle, s32 yaw, s32 distance) {
+    s32 radial = (rsin(angle) * distance) >> 12;
+    s32 height = (rcos(angle) * distance) >> 12;
+    point->vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
+    point->vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+    point->vy = owner->f38.y + height;
+}
 void Stg_fx_sparks_update(StgRec *effect) {
@@ -850,7 +857,3 @@
             p0.vy = owner->f38.y + height;
-            radial = (rsin(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
-            height = (rcos(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            St1a_project_spark(&p1, owner, angle, yaw, ents[i].h6 + ents[i].b3);
             brightness = ents[i].h6 >= 24 ? 16 : ents[i].h6 - 8;
```

### paired-points

Compute both vertices through the same endpoint projection with its own distance sample. Use separate versus adjacent SVECTORs to test the stack and argument lifetimes at the line draw. Full 127/6773, 876/864 B. Normal 127/6773, 876/864 B.

Patch from end-only.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -851,9 +851,5 @@
             s32 radial, height, brightness;
-            SVECTOR p0, p1;
-            radial = (rsin(angle) * ents[i].h6) >> 12;
-            height = (rcos(angle) * ents[i].h6) >> 12;
-            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p0.vy = owner->f38.y + height;
-            St1a_project_spark(&p1, owner, angle, yaw, ents[i].h6 + ents[i].b3);
+            SVECTOR points[2];
+            St1a_project_spark(&points[0], owner, angle, yaw, ents[i].h6);
+            St1a_project_spark(&points[1], owner, angle, yaw, ents[i].h6 + ents[i].b3);
             brightness = ents[i].h6 >= 24 ? 16 : ents[i].h6 - 8;
@@ -862,4 +858,4 @@
                  * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
-                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
-                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
+                StgSparkPt end = {(u16)points[0].vx | ((u32)(u16)points[0].vy << 16), points[0].vz, 0};
+                StgSparkPt start = {(u16)points[1].vx | ((u32)(u16)points[1].vy << 16), points[1].vz, 0};
                 Stg_fx_spark_line(end, start, brightness);
```

### project-endpoint-helper

Compute both vertices through the same endpoint projection with its own distance sample. Use separate versus adjacent SVECTORs to test the stack and argument lifetimes at the line draw. Full 127/6773, 876/864 B. Normal 127/6773, 876/864 B.

Patch from paired-points.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -851,5 +851,5 @@
             s32 radial, height, brightness;
-            SVECTOR points[2];
-            St1a_project_spark(&points[0], owner, angle, yaw, ents[i].h6);
-            St1a_project_spark(&points[1], owner, angle, yaw, ents[i].h6 + ents[i].b3);
+            SVECTOR p0, p1;
+            St1a_project_spark(&p0, owner, angle, yaw, ents[i].h6);
+            St1a_project_spark(&p1, owner, angle, yaw, ents[i].h6 + ents[i].b3);
             brightness = ents[i].h6 >= 24 ? 16 : ents[i].h6 - 8;
@@ -858,4 +858,4 @@
                  * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
-                StgSparkPt end = {(u16)points[0].vx | ((u32)(u16)points[0].vy << 16), points[0].vz, 0};
-                StgSparkPt start = {(u16)points[1].vx | ((u32)(u16)points[1].vy << 16), points[1].vz, 0};
+                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
+                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
                 Stg_fx_spark_line(end, start, brightness);
```

## st1a/effects / Stg_place_owner_orbit_sprite

### command-texture-index

At 2518 the texture selector is loaded before the extent store. Separate the default texture displacement from the two later scene-specific reads and capture the texture command before the coordinate stores. Full 60/3098, 540/536 B. Normal 55/3213, 540/536 B.

Patch from working source.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1269,2 +1269,4 @@
     u16 scene;
+    s32 texture_offset;
+    u32 texture_command;

@@ -1282,11 +1284,16 @@
     sprite->f20 += offset;
+    texture_command = 0x3DC0002E;
     sprite->f22 = *PS1_P(u8, PS1_A(D_80138D6C) + sprite->f0F * 2);
     sprite->f23 = *PS1_P(u8, PS1_A(D_80138D6D) + sprite->f0F * 2);
+    texture_offset = (s8)sprite->f0D * 4;
     sprite->f24 = *PS1_P(s16, PS1_A(D_80138DE8) + (s8)sprite->f0E * 8);
     shade = sprite->f0B * 6u;
-    sprite->f18 = 0x2E000000u | shade | (shade << 8) | (shade << 16);
-    sprite->f14 = 0x3DC0002E;
-    sprite->f26 = *PS1_P(u32, PS1_A(D_80138DC8) + (s8)sprite->f0D * 4);
-    scene = *(u16 *)(D_800C4C48 + 8); /* PS1-layout: complete scene record halfword. */
-    if ((u16)(scene - 0x1B00) <= 0x100 && (scene & 255) == 0) {
+    sprite->f18 = ((shade << 16) | ((shade << 8) | 0x2E000000u)) | shade;
+    sprite->f14 = texture_command;
+    sprite->f26 = *PS1_P(u32, PS1_A(D_80138DC8) + texture_offset);
+    scene = PS1_GET_BYTE_PAIR_HALF(Scene_work.f08, Scene_work.f09);
+    if (scene == 0x1B00) {
+        sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);
+    }
+    if (PS1_GET_BYTE_PAIR_HALF(Scene_work.f08, Scene_work.f09) == 0x1C00) {
         sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);
```

### command-texture-index-slot

At 2518 the texture selector is loaded before the extent store. Separate the default texture displacement from the two later scene-specific reads and capture the texture command before the coordinate stores. Full 60/3098, 540/536 B. Normal 55/3213, 540/536 B.

Patch from command-texture-index.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1271,2 +1271,3 @@
     u32 texture_command;
+    s32 radius_offset;

@@ -1287,4 +1288,5 @@
     sprite->f23 = *PS1_P(u8, PS1_A(D_80138D6D) + sprite->f0F * 2);
+    radius_offset = (s8)sprite->f0E * 8;
     texture_offset = (s8)sprite->f0D * 4;
-    sprite->f24 = *PS1_P(s16, PS1_A(D_80138DE8) + (s8)sprite->f0E * 8);
+    sprite->f24 = *PS1_P(s16, PS1_A(D_80138DE8) + radius_offset);
     shade = sprite->f0B * 6u;
```

### command-texture-index-slot-late

At 2518 the texture selector is loaded before the extent store. Separate the default texture displacement from the two later scene-specific reads and capture the texture command before the coordinate stores. Full 56/3763, 540/536 B. Normal 52/3743, 540/536 B.

Patch from command-texture-index-slot.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1289,4 +1289,4 @@
     radius_offset = (s8)sprite->f0E * 8;
+    sprite->f24 = *PS1_P(s16, PS1_A(D_80138DE8) + radius_offset);
     texture_offset = (s8)sprite->f0D * 4;
-    sprite->f24 = *PS1_P(s16, PS1_A(D_80138DE8) + radius_offset);
     shade = sprite->f0B * 6u;
```

## st1a/terminal_messages / Stg_player_in_box

### advance

Sample each player halfword and rectangle corner before converting them to signed cell coordinates. Test shared samples and explicit observation order at 0x844 and 0x878. Full 23/830, 112/104 B. Normal 23/830, 112/104 B.

Patch from working source.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -276,6 +276,14 @@
 s32 Stg_player_in_box(StgRec *rec, StgBlob4 *rect) {
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
-    }
-    return 0;
+    u16 player;
+    u8 corner;
+    u8 *axis = rect->b;
+    player = (u16)D_800B51C4[0];
+    corner = axis[0];
+    if ((u16)(((s16)player >> 9) - (s8)corner) >= rect->b[2]) {
+        return 0;
+    }
+    ++axis;
+    player = (u16)D_800B51C8[0];
+    corner = axis[0];
+    return (u16)(((s16)player >> 9) - (s8)corner) < rect->b[3];
 }
```

### ordered

Sample each player halfword and rectangle corner before converting them to signed cell coordinates. Test shared samples and explicit observation order at 0x844 and 0x878. Full 23/1030, 120/104 B. Normal 23/1030, 120/104 B.

Patch from working source.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -276,6 +276,12 @@
 s32 Stg_player_in_box(StgRec *rec, StgBlob4 *rect) {
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
-    }
-    return 0;
+    u16 x, z;
+    u8 left, top;
+    x = *(volatile const u16 *)D_800B51C4;
+    left = rect->b[0];
+    if ((u16)(((s16)x >> 9) - (s8)left) >= rect->b[2]) {
+        return 0;
+    }
+    z = *(volatile const u16 *)D_800B51C8;
+    top = rect->b[1];
+    return (u16)(((s16)z >> 9) - (s8)top) < rect->b[3];
 }
```

### ordered-pair

Sample each player halfword and rectangle corner before converting them to signed cell coordinates. Test shared samples and explicit observation order at 0x844 and 0x878. Full 25/850, 128/104 B. Normal 25/850, 128/104 B.

Patch from ordered.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -279,3 +279,3 @@
     x = *(volatile const u16 *)D_800B51C4;
-    left = rect->b[0];
+    left = *(volatile const u8 *)&rect->b[0];
     if ((u16)(((s16)x >> 9) - (s8)left) >= rect->b[2]) {
@@ -284,3 +284,3 @@
     z = *(volatile const u16 *)D_800B51C8;
-    top = rect->b[1];
+    top = *(volatile const u8 *)&rect->b[1];
     return (u16)(((s16)z >> 9) - (s8)top) < rect->b[3];
```

### pair

Sample each player halfword and rectangle corner before converting them to signed cell coordinates. Test shared samples and explicit observation order at 0x844 and 0x878. Full 21/670, 112/104 B. Normal 21/670, 112/104 B.

Patch from ordered-pair.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -278,3 +278,3 @@
     u8 left, top;
-    x = *(volatile const u16 *)D_800B51C4;
+    x = (u16)D_800B51C4[0];
     left = *(volatile const u8 *)&rect->b[0];
@@ -283,3 +283,3 @@
     }
-    z = *(volatile const u16 *)D_800B51C8;
+    z = (u16)D_800B51C8[0];
     top = *(volatile const u8 *)&rect->b[1];
```

### shared

Sample each player halfword and rectangle corner before converting them to signed cell coordinates. Test shared samples and explicit observation order at 0x844 and 0x878. Full 23/830, 112/104 B. Normal 23/830, 112/104 B.

Patch from working source.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -276,6 +276,12 @@
 s32 Stg_player_in_box(StgRec *rec, StgBlob4 *rect) {
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
-    }
-    return 0;
+    u16 player;
+    u8 corner;
+    player = (u16)D_800B51C4[0];
+    corner = rect->b[0];
+    if ((u16)(((s16)player >> 9) - (s8)corner) >= rect->b[2]) {
+        return 0;
+    }
+    player = (u16)D_800B51C8[0];
+    corner = rect->b[1];
+    return (u16)(((s16)player >> 9) - (s8)corner) < rect->b[3];
 }
```

## st1d/stage_entry_and_path_actor / St1d_step_burst_then_fade

### joint-origin-before-allocation

Vary when the burst samples the offset and forms the joint pointer around effect allocation; keep the selector read and the position snapshot before allocation. Full 67/1423, 504/520 B. Normal 68/1413, 504/520 B.

Patch from working source.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1384,2 +1384,3 @@
                 sub->f38 = D_80114B50[row_index].pos;
+                point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
                 fx = (StgFx *)func_80031618();
@@ -1390,3 +1391,3 @@
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
+
                     fx->f38.x = point->vx + sub->f38.x;
```

### offset-members

Vary when the burst samples the offset and forms the joint pointer around effect allocation; keep the selector read and the position snapshot before allocation. Full 59/2615, 516/520 B. Normal 54/2590, 516/520 B.

Patch from working source.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1383,3 +1383,6 @@
                 point_index = D_80114B50[row_index].idx;
-                sub->f38 = D_80114B50[row_index].pos;
+                sub->f38.x = D_80114B50[row_index].pos.x;
+                sub->f38.y = D_80114B50[row_index].pos.y;
+                sub->f38.z = D_80114B50[row_index].pos.z;
+                sub->f38.w = D_80114B50[row_index].pos.w;
                 fx = (StgFx *)func_80031618();
```

### position-before-selector

Vary when the burst samples the offset and forms the joint pointer around effect allocation; keep the selector read and the position snapshot before allocation. Full 52/1125, 512/520 B. Normal 49/970, 512/520 B.

Patch from working source.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1382,4 +1382,4 @@
                 row_index = sub->f52 & 7;
+                sub->f38 = D_80114B50[row_index].pos;
                 point_index = D_80114B50[row_index].idx;
-                sub->f38 = D_80114B50[row_index].pos;
                 fx = (StgFx *)func_80031618();
```

### translated-position-column

Vary when the burst samples the offset and forms the joint pointer around effect allocation; keep the selector read and the position snapshot before allocation. Full 48/675, 512/520 B. Normal 40/635, 512/520 B.

Patch from working source.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1383,3 +1383,3 @@
                 point_index = D_80114B50[row_index].idx;
-                sub->f38 = D_80114B50[row_index].pos;
+                sub->f38 = *PS1_P(StgPos, PS1_A(&D_80114B50[0].pos) + row_index * sizeof(D_80114B50[0]));
                 fx = (StgFx *)func_80031618();
```

## st1d/stage_entry_and_path_actor / St1d_step_damage_dispatch

### anchor-vector

At +698 the temporary range snapshots grow the frame. Use per-component lifetimes for the two overlap-safe copies, retaining all eight bytes, and compare named anchor lanes. Full 117/7248, 1436/1304 B. Normal 117/7248, 1436/1304 B.

Patch from working source.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -256,3 +256,3 @@
     u8 *linked;
-    s16 anchor[3];
+    SVECTOR anchor;
     s8 effect_flags;
@@ -332,6 +332,6 @@
         func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        memcpy(&anchor, rec->pad1E0, 6);
+        fx->pos[0] = anchor.vx;
+        fx->pos[1] = anchor.vy + 0x78;
+        fx->pos[2] = anchor.vz;
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
@@ -342,6 +342,6 @@
         func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        memcpy(&anchor, rec->pad1E0, 6);
+        fx->pos[0] = anchor.vx;
+        fx->pos[1] = anchor.vy + 0x78;
+        fx->pos[2] = anchor.vz;
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
@@ -352,6 +352,6 @@
         func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        memcpy(&anchor, rec->pad1E0, 6);
+        fx->pos[0] = anchor.vx;
+        fx->pos[1] = anchor.vy + 0x78;
+        fx->pos[2] = anchor.vz;
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
```

### pose-and-anchor

At +698 the temporary range snapshots grow the frame. Use per-component lifetimes for the two overlap-safe copies, retaining all eight bytes, and compare named anchor lanes. Full 121/7744, 1452/1304 B. Normal 121/7744, 1452/1304 B.

Patch from anchor-vector.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -258,3 +258,3 @@
     s8 effect_flags;
-    u8 copy[8];
+    StgPos rotation, position;

@@ -319,6 +319,6 @@
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        memcpy(&rotation, (u8 *)rec + 0x54, sizeof(rotation)); /* PS1-layout */
+        memcpy(linked + 0x54, &rotation, sizeof(rotation)); /* PS1-layout */
+        position = rec->pos; /* PS1-layout */
+        memcpy(linked + 0x14, &position, sizeof(position)); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
```

### pose-copy-helper

At +698 the temporary range snapshots grow the frame. Use per-component lifetimes for the two overlap-safe copies, retaining all eight bytes, and compare named anchor lanes. Full 129/8068, 1468/1304 B. Normal 129/8068, 1468/1304 B.

Patch from working source.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -248,2 +248,7 @@
 /* Applies damage and dispatches the state handler, then updates the linked object and effects. */
+static inline void St1d_copy_pose_component(u8 *dest, StgRec *rec, s32 offset) {
+    struct { u8 bytes[8]; } component;
+    memcpy(&component, (u8 *)rec + offset, sizeof(component));
+    memcpy(dest + offset, &component, sizeof(component));
+}
 void St1d_step_damage_dispatch(StgRec *rec) {
@@ -258,3 +263,3 @@
     s8 effect_flags;
-    u8 copy[8];
+

@@ -319,6 +324,4 @@
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        St1d_copy_pose_component(linked, rec, 0x54);
+        St1d_copy_pose_component(linked, rec, 0x14);
         fx->pos[0] = rec->f180[0].vx;
```

### separate-pose-values

At +698 the temporary range snapshots grow the frame. Use per-component lifetimes for the two overlap-safe copies, retaining all eight bytes, and compare named anchor lanes. Full 121/7744, 1452/1304 B. Normal 121/7744, 1452/1304 B.

Patch from working source.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -258,3 +258,3 @@
     s8 effect_flags;
-    u8 copy[8];
+    StgPos rotation, position;

@@ -319,6 +319,6 @@
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        memcpy(&rotation, (u8 *)rec + 0x54, sizeof(rotation)); /* PS1-layout */
+        memcpy(linked + 0x54, &rotation, sizeof(rotation)); /* PS1-layout */
+        position = rec->pos; /* PS1-layout */
+        memcpy(linked + 0x14, &position, sizeof(position)); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
```

## st1d/stage_entry_and_path_actor / Stg_entry_setup

### column-entry-helper

Translate the signed selector before taking rectangle members, or pass the unscaled entry to each column load. The original five column addresses differ in operand order with named symbols. Full 34/755, 364/360 B. Normal 34/755, 364/360 B.

Patch from working source.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -47,3 +47,8 @@
 #ifdef NON_MATCHING
+static inline u8 *St1d_entry_column(u8 *base, s32 entry) {
+    return PS1_P(u8, PS1_A(base) + (u32)entry * 8);
+}
 void Stg_entry_setup(void) {
+    extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[], D_80164008[];
+    u8 *word;
     s32 off;
@@ -54,10 +59,10 @@
     Backdrop_load_layers(PS1_P(u32, D_80114474[D_800C1B61[0]]));
-    off = D_800C1B61[0] * 8;
-    w = STAGE_RECT_W(off);
+    off = D_800C1B61[0];
+    w = *St1d_entry_column(D_80164006, off);
     *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
-    h = STAGE_RECT_H(off);
+    h = *St1d_entry_column(D_80164007, off);
     *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
-    x = STAGE_RECT_X(off);
+    x = *St1d_entry_column(D_80164004, off);
     *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
-    y = STAGE_RECT_Y(off);
+    y = *St1d_entry_column(D_80164005, off);
     *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
@@ -65,3 +70,4 @@
     *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
-    off = STAGE_RECT_WORD(off);
+    word = St1d_entry_column(D_80164008, off);
+    off = PS1_GET_BYTE_QUAD_WORD(word[0], word[1], word[2], word[3]);
     D_800B55FE[0] = 1;
```

### entry-and-distance

Translate the signed selector before taking rectangle members, or pass the unscaled entry to each column load. The original five column addresses differ in operand order with named symbols. Full 25/545, 360/360 B. Normal 25/545, 360/360 B.

Patch from working source.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -48,2 +48,4 @@
 void Stg_entry_setup(void) {
+    extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[], D_80164008[];
+    u8 *word;
     s32 off;
@@ -54,10 +56,11 @@
     Backdrop_load_layers(PS1_P(u32, D_80114474[D_800C1B61[0]]));
-    off = D_800C1B61[0] * 8;
-    w = STAGE_RECT_W(off);
+    entry = D_800C1B61[0];
+    off = entry * 8;
+    w = *PS1_P(u8, PS1_A(D_80164006) + off);
     *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
-    h = STAGE_RECT_H(off);
+    h = *PS1_P(u8, PS1_A(D_80164007) + off);
     *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
-    x = STAGE_RECT_X(off);
+    x = *PS1_P(u8, PS1_A(D_80164004) + off);
     *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
-    y = STAGE_RECT_Y(off);
+    y = *PS1_P(u8, PS1_A(D_80164005) + off);
     *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
@@ -65,3 +68,4 @@
     *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
-    off = STAGE_RECT_WORD(off);
+    word = PS1_P(u8, PS1_A(D_80164008) + off);
+    off = PS1_GET_BYTE_QUAD_WORD(word[0], word[1], word[2], word[3]);
     D_800B55FE[0] = 1;
```

### sample-at-column

Translate the signed selector before taking rectangle members, or pass the unscaled entry to each column load. The original five column addresses differ in operand order with named symbols. Full 5/50, 360/360 B. Normal 5/50, 360/360 B.

Patch from working source.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -48,2 +48,4 @@
 void Stg_entry_setup(void) {
+    extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[], D_80164008[];
+    u8 *word;
     s32 off;
@@ -55,9 +57,9 @@
     off = D_800C1B61[0] * 8;
-    w = STAGE_RECT_W(off);
+    w = *PS1_P(u8, PS1_A(D_80164006) + (s32)D_800C1B61[0] * 8);
     *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
-    h = STAGE_RECT_H(off);
+    h = *PS1_P(u8, PS1_A(D_80164007) + (s32)D_800C1B61[0] * 8);
     *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
-    x = STAGE_RECT_X(off);
+    x = *PS1_P(u8, PS1_A(D_80164004) + (s32)D_800C1B61[0] * 8);
     *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
-    y = STAGE_RECT_Y(off);
+    y = *PS1_P(u8, PS1_A(D_80164005) + (s32)D_800C1B61[0] * 8);
     *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
@@ -65,3 +67,4 @@
     *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
-    off = STAGE_RECT_WORD(off);
+    word = PS1_P(u8, PS1_A(D_80164008) + (s32)D_800C1B61[0] * 8);
+    off = PS1_GET_BYTE_QUAD_WORD(word[0], word[1], word[2], word[3]);
     D_800B55FE[0] = 1;
```

### translated-row-members

Translate the signed selector before taking rectangle members, or pass the unscaled entry to each column load. The original five column addresses differ in operand order with named symbols. Full 32/1250, 332/360 B. Normal 32/1250, 332/360 B.

Patch from working source.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -48,2 +48,6 @@
 void Stg_entry_setup(void) {
+    extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[], D_80164008[];
+    typedef struct { u8 x, y, w, h, word[4]; } EntryRect;
+    EntryRect *rect;
+    u8 *word;
     s32 off;
@@ -54,10 +58,10 @@
     Backdrop_load_layers(PS1_P(u32, D_80114474[D_800C1B61[0]]));
-    off = D_800C1B61[0] * 8;
-    w = STAGE_RECT_W(off);
+    rect = PS1_P(EntryRect, PS1_A(D_80164004) + (s32)D_800C1B61[0] * sizeof(*rect));
+    w = *&rect->w;
     *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
-    h = STAGE_RECT_H(off);
+    h = *&rect->h;
     *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
-    x = STAGE_RECT_X(off);
+    x = *&rect->x;
     *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
-    y = STAGE_RECT_Y(off);
+    y = *&rect->y;
     *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
@@ -65,3 +69,4 @@
     *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
-    off = STAGE_RECT_WORD(off);
+    word = &rect->word[0];
+    off = PS1_GET_BYTE_QUAD_WORD(word[0], word[1], word[2], word[3]);
     D_800B55FE[0] = 1;
```

## st1d/gunner_and_patrol / St1d_step_countdown_point_fx

### column-stride-local

The original computes separate ten-byte strides for the slot and position. Use the named eight-byte copy and a translated column address through the typed work record; compare each column independently without narrowing its masked selector. Full 28/1545, 316/340 B. Normal 28/1545, 316/340 B.

Patch from working source.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -590,4 +590,14 @@
 void St1d_step_countdown_point_fx(StgRec *rec) {
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+typedef struct {
+    u8 pad00[0x38];
+    StgPos offset;
+    u8 pad40[0x6];
+    u8 selector;
+    u8 pad47;
+    s8 countdown;
+} St1dPointWork;
+
+    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + STG_OFF(StgRec, f308));
+    s32 selected;
+    s32 position_stride;
     u8 *fx;
@@ -595,8 +605,8 @@

-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &D_80114D70[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+        if ((work->countdown & 3) == 0) {
+        selected = work->selector & 7;
+        position_stride = 10;
+                slot = D_80114D70[selected].idx;
+        PS1_COPY_BYTES8(work->offset, *PS1_P(StgPos, PS1_A(&D_80114D70[0].pos) + selected * position_stride)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
@@ -606,10 +616,13 @@
             fx[3] = 0x40; /* PS1-layout */
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector /* PS1-layout */ & 3; /* PS1-layout */
             point_index = slot;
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
 }
```

### header-stride-local

The original computes separate ten-byte strides for the slot and position. Use the named eight-byte copy and a translated column address through the typed work record; compare each column independently without narrowing its masked selector. Full 18/790, 336/340 B. Normal 18/790, 336/340 B.

Patch from column-stride-local.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -601,3 +601,3 @@
     s32 selected;
-    s32 position_stride;
+    s32 slot_stride;
     u8 *fx;
@@ -608,5 +608,5 @@
         selected = work->selector & 7;
-        position_stride = 10;
-                slot = D_80114D70[selected].idx;
-        PS1_COPY_BYTES8(work->offset, *PS1_P(StgPos, PS1_A(&D_80114D70[0].pos) + selected * position_stride)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+        slot_stride = 10;
+                slot = *PS1_P(u8, PS1_A(&D_80114D70[0].idx) + selected * slot_stride);
+        PS1_COPY_BYTES8(work->offset, *PS1_P(StgPos, PS1_A(&D_80114D70[0].pos) + selected * 10)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
```

### position-index-after-slot

The original computes separate ten-byte strides for the slot and position. Use the named eight-byte copy and a translated column address through the typed work record; compare each column independently without narrowing its masked selector. Full 12/370, 328/340 B. Normal 12/370, 328/340 B.

Patch from header-stride-local.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -601,3 +601,2 @@
     s32 selected;
-    s32 slot_stride;
     u8 *fx;
@@ -608,5 +607,4 @@
         selected = work->selector & 7;
-        slot_stride = 10;
-                slot = *PS1_P(u8, PS1_A(&D_80114D70[0].idx) + selected * slot_stride);
-        PS1_COPY_BYTES8(work->offset, *PS1_P(StgPos, PS1_A(&D_80114D70[0].pos) + selected * 10)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+        slot = D_80114D70[selected].idx;
+        PS1_COPY_BYTES8(work->offset, *PS1_P(StgPos, PS1_A(&D_80114D70[0].pos) + (work->selector & 7) * 10)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
```

### row-before-column

The original computes separate ten-byte strides for the slot and position. Use the named eight-byte copy and a translated column address through the typed work record; compare each column independently without narrowing its masked selector. Full 12/370, 328/340 B. Normal 12/370, 328/340 B.

Patch from position-index-after-slot.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -608,3 +608,3 @@
         slot = D_80114D70[selected].idx;
-        PS1_COPY_BYTES8(work->offset, *PS1_P(StgPos, PS1_A(&D_80114D70[0].pos) + (work->selector & 7) * 10)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+        PS1_COPY_BYTES8(work->offset, *PS1_P(StgPos, PS1_A(D_80114D70) + selected * 10 + 2)); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
```

## st1d/gunner_and_patrol / Stg_init_object_with_children

### index-from-array-end

Take the SVECTOR within the owned array before allocation or at child initialization, or select its two valid elements explicitly. Targets the reversed source-address add. Full 12/935, 416/404 B. Normal 11/930, 416/404 B.

Patch from working source.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1379,4 +1379,3 @@
             /* Copy the owned SVECTOR's bytes, including its fourth halfword. */
-            memcpy(&child->pos, (const u8 *)parent + ((u32)(s32)child_index << 3) +
-                   STG_OFF(StgRec, f180[1]), sizeof(child->pos)); /* PS1-layout */
+            memcpy(&child->pos, &parent->f180[3] - (2 - child_index), sizeof(child->pos)); /* PS1-layout */
             child->f1C = (u32)(s32)child->pos.x << 16;
```

### point-at-record

Take the SVECTOR within the owned array before allocation or at child initialization, or select its two valid elements explicitly. Targets the reversed source-address add. Full 6/125, 408/404 B. Normal 5/120, 408/404 B.

Patch from index-from-array-end.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1347,2 +1347,3 @@
     StgRec *owner;
+    const SVECTOR *point;
     s8 child_index; /* the child being made: 0 or 1; stays a signed byte: the asm truncates the incremented counter with sll 24 / sra 24 (0x8010CF20-24), and widening it to s32 changes 48 differing lines and the size, 404 -> 388 B (formlint) */
@@ -1368,2 +1369,3 @@
             }
+        point = &parent->f180[1 + child_index];
             child->f00 = 1;
@@ -1379,3 +1381,3 @@
             /* Copy the owned SVECTOR's bytes, including its fourth halfword. */
-            memcpy(&child->pos, &parent->f180[3] - (2 - child_index), sizeof(child->pos)); /* PS1-layout */
+            memcpy(&child->pos, point, sizeof(child->pos)); /* PS1-layout */
             child->f1C = (u32)(s32)child->pos.x << 16;
```

### point-at-slot

Take the SVECTOR within the owned array before allocation or at child initialization, or select its two valid elements explicitly. Targets the reversed source-address add. Full 75/2045, 420/404 B. Normal 75/2045, 420/404 B.

Patch from point-at-record.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1361,2 +1361,3 @@
     for (child_index = 0; child_index < 2; child_index++) {
+        point = &parent->f180[1 + child_index];
         child = (StgRec *)Pool_take_class20_actor();
@@ -1369,3 +1370,2 @@
             }
-        point = &parent->f180[1 + child_index];
             child->f00 = 1;
```

### separate-child-points

Take the SVECTOR within the owned array before allocation or at child initialization, or select its two valid elements explicitly. Targets the reversed source-address add. Full 32/705, 408/404 B. Normal 31/700, 408/404 B.

Patch from working source.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -1379,4 +1379,3 @@
             /* Copy the owned SVECTOR's bytes, including its fourth halfword. */
-            memcpy(&child->pos, (const u8 *)parent + ((u32)(s32)child_index << 3) +
-                   STG_OFF(StgRec, f180[1]), sizeof(child->pos)); /* PS1-layout */
+            memcpy(&child->pos, child_index == 0 ? &parent->f180[1] : &parent->f180[2], sizeof(child->pos)); /* PS1-layout */
             child->f1C = (u32)(s32)child->pos.x << 16;
```

## st1d/key_door / Stg_spawn_pass_nodes

### eligibility-value

Feed the odd-loop seed from the successful comparison itself to test delay-slot scheduling. Full 33/1875, 1284/1248 B. Normal 33/1875, 1284/1248 B.

Patch from working source.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -747,4 +747,3 @@
                     }
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
+                    if (done1 == 0 && (i = (list[1].head == D_8011A758 || list[1].key == D_8011A758))) {
                         match = list[1].head == D_8011A758;
```

### head-and-key-choice

Represent the two odd rows as two iterations of a pair count, or use the initial odd index in the entry predicate. The target initializes that index in the first comparison delay slot at 0x17f4. Full 5/175, 1252/1248 B. Normal 5/175, 1252/1248 B.

Patch from working source.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -747,3 +747,4 @@
                     }
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
+                    if (done1 == 0) {
+                        if (list[1].head != D_8011A758 && list[1].key != D_8011A758) continue;
                         i = 1;
```

### head-or-key-selector

Feed the odd-loop seed from the successful comparison itself to test delay-slot scheduling. Full 50/2120, 1284/1248 B. Normal 50/2120, 1284/1248 B.

Patch from working source.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -747,4 +747,3 @@
                     }
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
+                    if (done1 == 0 && (list[1].head == D_8011A758 ? (i = 1) : (i = list[1].key == D_8011A758))) {
                         match = list[1].head == D_8011A758;
```

### key-fallback-value

Feed the odd-loop seed from the successful comparison itself to test delay-slot scheduling. Full 41/1970, 1268/1248 B. Normal 41/1970, 1268/1248 B.

Patch from head-or-key-selector.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -747,3 +747,3 @@
                     }
-                    if (done1 == 0 && (list[1].head == D_8011A758 ? (i = 1) : (i = list[1].key == D_8011A758))) {
+                    if (done1 == 0 && ((i = list[1].head == D_8011A758) || (i = list[1].key == D_8011A758))) {
                         match = list[1].head == D_8011A758;
```

### odd-row-kinds

Represent the two odd rows as two iterations of a pair count, or use the initial odd index in the entry predicate. The target initializes that index in the first comparison delay slot at 0x17f4. Full 67/1668, 1260/1248 B. Normal 67/1668, 1260/1248 B.

Patch from working source.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,7 +748,6 @@
                     if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
+                        row = &list[1];
                         match = list[1].head == D_8011A758;
                         off = cell * 12;
-                        for (; i < 4; i += 2) {
-                            row = &list[i];
+                        for (i = 1; i < 4; i += 2, row += 2) {
                             if (match) {
@@ -762,3 +761,3 @@
                                 o->f02 = 0x35;
-                                if (i == 1)
+                                if (row == &list[1])
                                     o->f03 = 0;
```

### pair-row-count

Represent the two odd rows as two iterations of a pair count, or use the initial odd index in the entry predicate. The target initializes that index in the first comparison delay slot at 0x17f4. Full 19/1450, 1256/1248 B. Normal 19/1450, 1256/1248 B.

Patch from odd-row-kinds.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,6 +748,7 @@
                     if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        row = &list[1];
+                        i = 0;
                         match = list[1].head == D_8011A758;
                         off = cell * 12;
-                        for (i = 1; i < 4; i += 2, row += 2) {
+                        for (; i < 2; i++) {
+                            row = &list[i * 2 + 1];
                             if (match) {
@@ -761,3 +762,3 @@
                                 o->f02 = 0x35;
-                                if (row == &list[1])
+                                if (i == 0)
                                     o->f03 = 0;
```

### seed-at-outer-loop

Represent the two odd rows as two iterations of a pair count, or use the initial odd index in the entry predicate. The target initializes that index in the first comparison delay slot at 0x17f4. Full 8/870, 1248/1248 B. Normal 8/870, 1248/1248 B.

Patch from working source.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -747,5 +747,5 @@
                     }
-                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
-                        match = list[1].head == D_8011A758;
+                    i = 1;
+                    if (done1 == 0 && (list[i].head == D_8011A758 || list[i].key == D_8011A758)) {
+                        match = list[i].head == D_8011A758;
                         off = cell * 12;
```

### start-at-odd-parity

Represent the two odd rows as two iterations of a pair count, or use the initial odd index in the entry predicate. The target initializes that index in the first comparison delay slot at 0x17f4. Full 17/1630, 1256/1248 B. Normal 17/1630, 1256/1248 B.

Patch from working source.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -748,3 +748,3 @@
                     if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
-                        i = 1;
+                        i = 0;
                         match = list[1].head == D_8011A758;
@@ -752,3 +752,3 @@
                         for (; i < 4; i += 2) {
-                            row = &list[i];
+                            row = &list[i | 1];
                             if (match) {
@@ -762,3 +762,3 @@
                                 o->f02 = 0x35;
-                                if (i == 1)
+                                if (i == 0)
                                     o->f03 = 0;
```

## st1d/key_door / Stg_watch_update

### entry-state

The saved watch-field address and two slot cursors survive the dispatch at 0x104 onward. Use the actual first/selected/key fields and a single cursor for the signed slot and class code. Keep the original segment address for selected. Full 105/3746, 1216/1216 B. Normal 105/3746, 1216/1216 B.

Patch from working source.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -85,4 +85,5 @@
     /* PS1-layout: the words at 0x14 and 0x18 and the byte 0x1C of the record */
-    u32 *watch_fields = (u32 *)((u8 *)rec + 0x14);
-    u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
+    struct WatchState { u32 first, selected; s8 key; };
+    struct WatchState *state = (struct WatchState *)((u8 *)rec + 0x14);
+    u32 entry_addr = state->first; /* the entry's address as stored (KSEG0 or KSEG1): state->selected gets the same form */
     StgWatch *ent = PS1_P(StgWatch, entry_addr);
@@ -92,3 +93,3 @@
         do {
-            if (ent->key != (s8)((u8 *)watch_fields)[8]) { /* PS1-layout */
+            if (ent->key != state->key) { /* PS1-layout */
                 u32 dx = (D_800B51C4[0] >> 9) - ent->x;
@@ -97,3 +98,3 @@
                 if (dx < ent->w && dz < ent->h) {
-                    if ((s8)((u8 *)watch_fields)[8] != -1 && (slot = D_8011A6D8, D_8011A6D9 != 0xFF)) { /* PS1-layout */
+                    if (state->key != -1 && (slot = D_8011A6D8, D_8011A6D9 != 0xFF)) { /* PS1-layout */
                         code = slot + 1;
@@ -149,3 +150,3 @@
                     }
-                    watch_fields[1] = entry_addr;
+                    state->selected = entry_addr;
                     rec->f08 = 2;
```

### entry-state-pair

The saved watch-field address and two slot cursors survive the dispatch at 0x104 onward. Use the actual first/selected/key fields and a single cursor for the signed slot and class code. Keep the original segment address for selected. Full 108/3091, 1220/1216 B. Normal 108/3091, 1220/1216 B.

Patch from entry-state.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -89,3 +89,4 @@
     StgWatch *ent = PS1_P(StgWatch, entry_addr);
-    u8 *code, *slot;
+    struct SlotPair { s8 index; u8 code; };
+    struct SlotPair *pair;

@@ -98,4 +99,4 @@
                 if (dx < ent->w && dz < ent->h) {
-                    if (state->key != -1 && (slot = D_8011A6D8, D_8011A6D9 != 0xFF)) { /* PS1-layout */
-                        code = slot + 1;
+                    if (state->key != -1 && (pair = (struct SlotPair *)D_8011A6D8, D_8011A6D9 != 0xFF)) { /* PS1-layout */
+                        /* pair already addresses the first slot and code */
                         do {
@@ -103,6 +104,6 @@

-                            switch (Pool_class_of_id(code[0])) {
+                            switch (Pool_class_of_id(pair->code)) {
                             case 0x20:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_8011A6CC, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(pair->code);
+                                if (STG_EDGE(D_800987E8, D_8011A6CC, pair->code) != 0) {
                                     goto notify;
@@ -111,7 +112,7 @@
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[object->kind])[object->sub])(object);
-                                code += 2;
+
                                 break;
                             case 0x40:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_8011A6C8, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(pair->code);
+                                if (STG_EDGE(D_80098B20[0], D_8011A6C8, pair->code) != 0) {
                                     goto notify;
@@ -120,7 +121,7 @@
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[object->kind])[object->sub])(object);
-                                code += 2;
+
                                 break;
                             case 0x60:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_8011A6D0, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(pair->code);
+                                if (STG_EDGE(D_800987CC, D_8011A6D0, pair->code) != 0) {
                                     goto notify;
@@ -129,10 +130,10 @@
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[object->kind])(object);
-                                code += 2;
+
                                 break;
                             case 0xE0:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_8011A6D4, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(pair->code);
+                                if (STG_EDGE(D_800989CC, D_8011A6D4, pair->code) != 0) {
                                 notify:
-                                    code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+
+                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + pair->index * 24 + 0x14));
                                     break;
@@ -141,10 +142,10 @@
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[object->kind])(object);
-                                code += 2;
+
                                 break;
                             default:
-                                code += 2;
+
                                 break;
                             }
-                            slot += 2;
-                        } while (code[0] != 0xFF);
+                            pair++;
+                        } while (pair->code != 0xFF);
                     }
@@ -153,4 +154,4 @@
                 }
-            } else if (slot = D_8011A6D8, D_8011A6D9 != 0xFF) {
-                code = slot + 1;
+            } else if (pair = (struct SlotPair *)D_8011A6D8, D_8011A6D9 != 0xFF) {
+                /* pair already addresses the first slot and code */
                 do {
@@ -158,3 +159,3 @@

-                    switch (Pool_class_of_id(code[0])) {
+                    switch (Pool_class_of_id(pair->code)) {
                     case 0x20:
@@ -176,12 +177,12 @@
                     default:
-                        code += 2;
+
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                    if (STG_EDGE(cur, prev, pair->code) != 0) {
+                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + pair->index * 24 + 0x14));
                     }
-                    code += 2;
+
                 next:
-                    slot += 2;
-                } while (code[0] != 0xFF);
+                    pair++;
+                } while (pair->code != 0xFF);
             }
```

### entry-state-pair-native

The saved watch-field address and two slot cursors survive the dispatch at 0x104 onward. Use the actual first/selected/key fields and a single cursor for the signed slot and class code. Keep the original segment address for selected. Full 128/3480, 1232/1216 B. Normal 128/3480, 1232/1216 B.

Patch from entry-state-pair.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -188,4 +188,4 @@
             }
-            entry_addr += 0xC;
-            ent = PS1_P(StgWatch, entry_addr);
+            entry_addr += sizeof(*ent);
+            ent++;
         } while (ent->end != -1);
```

## st1e/sprite_scroll_textures / Stg_scroll_sprite_list

### all-heights

Use the linked fourth-column symbol for translated predecessor access, separating the displacement from the sprite-list relocation. Full 66/1379, 496/512 B. Normal 66/1379, 496/512 B.

Patch from working source.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -308,2 +308,3 @@
 #ifdef NON_MATCHING
+extern u8 D_8010563F[];
 void Stg_scroll_sprite_list(StgRec *obj) {
@@ -324,4 +325,3 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = *PS1_P(u8, PS1_A(D_8010563F) + (u32)(row - 1) * 4);
             row--;
@@ -332,3 +332,3 @@
     if (scroll->frame % 18 == 0) {
-        if (Stg_scroll_sprite_data.list[scroll->row][3] == 0) {
+        if (D_8010563F[(scroll->row) * 4] == 0) {
             scroll->row = scroll->row + 1;
@@ -337,3 +337,3 @@
             scroll->h++;
-            if ((s16)scroll->h == Stg_scroll_sprite_data.list[(s16)scroll->row][3] + 1) {
+            if ((s16)scroll->h == D_8010563F[((s16)scroll->row) * 4] + 1) {
                 scroll->row++;
```

### direct-column-address

Test the final widened line counter with its predecessor stride used directly instead of parked in a local. Full 51/778, 492/512 B. Normal 51/778, 492/512 B.

Patch from working source.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -313,3 +313,2 @@
     u32 line_in_row = scroll->h;
-    s32 row_stride;
     s32 y = 0x102 - scroll->frame % 18;
@@ -326,4 +325,3 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            row_stride = sizeof(Stg_scroll_sprite_data.list[0]);
-            line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data.list[0][3]) + (row - 1) * row_stride);
+            line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data.list[0][3]) + (row - 1) * 4);
             row--;
```

### distinct-columns

Use the linked fourth-column symbol for translated predecessor access, separating the displacement from the sprite-list relocation. Full 40/1168, 504/512 B. Normal 40/1168, 504/512 B.

Patch from working source.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -308,2 +308,6 @@
 #ifdef NON_MATCHING
+extern u8 D_8010563F[];
+extern u8 D_8010563C[];
+extern u8 D_8010563D[];
+extern u8 D_8010563E[];
 void Stg_scroll_sprite_list(StgRec *obj) {
@@ -321,7 +325,6 @@
             row_y = y - (s16)line_in_row * 18;
-            Stg_draw_scroll_sprite(0, Stg_scroll_sprite_data.list[row][0], row_y);
-            Stg_draw_scroll_sprite(1, Stg_scroll_sprite_data.list[row][1], row_y);
-            Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            Stg_draw_scroll_sprite(0, D_8010563C[row * 4], row_y);
+            Stg_draw_scroll_sprite(1, D_8010563D[row * 4], row_y);
+            Stg_draw_scroll_sprite(2, D_8010563E[row * 4], row_y);
+            line_in_row = *PS1_P(u8, PS1_A(D_8010563F) + (u32)(row - 1) * 4);
             row--;
```

### height-column

Use the linked fourth-column symbol for translated predecessor access, separating the displacement from the sprite-list relocation. Full 51/778, 492/512 B. Normal 51/778, 492/512 B.

Patch from working source.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -308,2 +308,3 @@
 #ifdef NON_MATCHING
+extern u8 D_8010563F[];
 void Stg_scroll_sprite_list(StgRec *obj) {
@@ -324,4 +325,3 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = *PS1_P(u8, PS1_A(D_8010563F) + (u32)(row - 1) * 4);
             row--;
```

### inline-row-size

Test the final widened line counter with its predecessor stride used directly instead of parked in a local. Full 51/778, 492/512 B. Normal 51/778, 492/512 B.

Patch from working source.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -313,3 +313,2 @@
     u32 line_in_row = scroll->h;
-    s32 row_stride;
     s32 y = 0x102 - scroll->frame % 18;
@@ -326,4 +325,3 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            row_stride = sizeof(Stg_scroll_sprite_data.list[0]);
-            line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data.list[0][3]) + (row - 1) * row_stride);
+            line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data.list[0][3]) + (row - 1) * (s32)sizeof(Stg_scroll_sprite_data.list[0]));
             row--;
```

### named-stride

Address the predecessor byte in the enclosing RAM object. Test a saved row stride or a predecessor shared with the loop backedge at 0x5d4; the row-zero byte is inside sprite 194. Full 33/842, 528/512 B. Normal 33/842, 528/512 B.

Patch from working source.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -308,2 +308,3 @@
 #ifdef NON_MATCHING
+extern u8 D_8010563F[];
 void Stg_scroll_sprite_list(StgRec *obj) {
@@ -312,2 +313,3 @@
     u16 line_in_row = scroll->h;
+    s32 row_stride = sizeof(Stg_scroll_sprite_data.list[0]);
     s32 y = 0x102 - scroll->frame % 18;
@@ -324,4 +326,3 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = *PS1_P(u8, PS1_A(D_8010563F) + (row - 1) * row_stride);
             row--;
```

### named-stride-after

Address the predecessor byte in the enclosing RAM object. Test a saved row stride or a predecessor shared with the loop backedge at 0x5d4; the row-zero byte is inside sprite 194. Full 0/0, 512/512 B. Normal 0/0, 512/512 B.

Patch from named-stride.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -313,3 +313,3 @@
     u16 line_in_row = scroll->h;
-    s32 row_stride = sizeof(Stg_scroll_sprite_data.list[0]);
+    s32 row_stride;
     s32 y = 0x102 - scroll->frame % 18;
@@ -326,2 +326,3 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
+            row_stride = sizeof(Stg_scroll_sprite_data.list[0]);
             line_in_row = *PS1_P(u8, PS1_A(D_8010563F) + (row - 1) * row_stride);
```

### prior-and-loop

Use the linked fourth-column symbol for translated predecessor access, separating the displacement from the sprite-list relocation. Full 50/1083, 512/512 B. Normal 50/1083, 512/512 B.

Patch from working source.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -308,2 +308,3 @@
 #ifdef NON_MATCHING
+extern u8 D_8010563F[];
 void Stg_scroll_sprite_list(StgRec *obj) {
@@ -324,5 +325,5 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
-            row--;
+            --row;
+            line_in_row = *PS1_P(u8, PS1_A(D_8010563F) + (u32)row * 4);
+
             y = row_y - 18;
```

### prior-stride

Address the predecessor byte in the enclosing RAM object. Test a saved row stride or a predecessor shared with the loop backedge at 0x5d4; the row-zero byte is inside sprite 194. Full 35/892, 524/512 B. Normal 35/892, 524/512 B.

Patch from working source.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -312,2 +312,3 @@
     u16 line_in_row = scroll->h;
+    s32 row_stride = sizeof(Stg_scroll_sprite_data.list[0]);
     s32 y = 0x102 - scroll->frame % 18;
@@ -324,4 +325,3 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data.sprites[194].tpage) + row * row_stride);
             row--;
```

### saved-stride

Address the predecessor byte in the enclosing RAM object. Test a saved row stride or a predecessor shared with the loop backedge at 0x5d4; the row-zero byte is inside sprite 194. Full 53/1373, 516/512 B. Normal 53/1373, 516/512 B.

Patch from prior-stride.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -317,2 +317,3 @@
         do {
+            s32 previous_row = row - 1;
             s32 row_y;
@@ -325,4 +326,4 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data.sprites[194].tpage) + row * row_stride);
-            row--;
+            line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data.list[0][3]) + previous_row * row_stride);
+            row = previous_row;
             y = row_y - 18;
```

### saved-tuple

Address the predecessor byte in the enclosing RAM object. Test a saved row stride or a predecessor shared with the loop backedge at 0x5d4; the row-zero byte is inside sprite 194. Full 53/1373, 516/512 B. Normal 53/1373, 516/512 B.

Patch from saved-stride.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -308,2 +308,3 @@
 #ifdef NON_MATCHING
+typedef struct { u8 index[3]; u8 height; } St1eListRow;
 void Stg_scroll_sprite_list(StgRec *obj) {
@@ -326,3 +327,3 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data.list[0][3]) + previous_row * row_stride);
+            line_in_row = PS1_P(St1eListRow, PS1_A(Stg_scroll_sprite_data.list) + previous_row * row_stride)->height;
             row = previous_row;
```

### stride

Address the predecessor byte in the enclosing RAM object. Test a saved row stride or a predecessor shared with the loop backedge at 0x5d4; the row-zero byte is inside sprite 194. Full 33/842, 528/512 B. Normal 33/842, 528/512 B.

Patch from working source.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -312,2 +312,3 @@
     u16 line_in_row = scroll->h;
+    s32 row_stride = sizeof(Stg_scroll_sprite_data.list[0]);
     s32 y = 0x102 - scroll->frame % 18;
@@ -324,4 +325,3 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data.list[0][3]) + (row - 1) * row_stride);
             row--;
```

### stride-after

Address the predecessor byte in the enclosing RAM object. Test a saved row stride or a predecessor shared with the loop backedge at 0x5d4; the row-zero byte is inside sprite 194. Full 0/0, 512/512 B. Normal 0/0, 512/512 B.

Patch from stride.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -312,3 +312,3 @@
     u16 line_in_row = scroll->h;
-    s32 row_stride = sizeof(Stg_scroll_sprite_data.list[0]);
+    s32 row_stride;
     s32 y = 0x102 - scroll->frame % 18;
@@ -325,2 +325,3 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
+            row_stride = sizeof(Stg_scroll_sprite_data.list[0]);
             line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data.list[0][3]) + (row - 1) * row_stride);
```

### tuple-stride

Address the predecessor byte in the enclosing RAM object. Test a saved row stride or a predecessor shared with the loop backedge at 0x5d4; the row-zero byte is inside sprite 194. Full 33/842, 528/512 B. Normal 33/842, 528/512 B.

Patch from working source.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -308,2 +308,3 @@
 #ifdef NON_MATCHING
+typedef struct { u8 index[3]; u8 height; } St1eListRow;
 void Stg_scroll_sprite_list(StgRec *obj) {
@@ -312,2 +313,3 @@
     u16 line_in_row = scroll->h;
+    s32 row_stride = sizeof(Stg_scroll_sprite_data.list[0]);
     s32 y = 0x102 - scroll->frame % 18;
@@ -324,4 +326,3 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = PS1_P(St1eListRow, PS1_A(Stg_scroll_sprite_data.list) + (row - 1) * row_stride)->height;
             row--;
```

### whole-stride

Address the predecessor byte in the enclosing RAM object. Test a saved row stride or a predecessor shared with the loop backedge at 0x5d4; the row-zero byte is inside sprite 194. Full 33/847, 528/512 B. Normal 33/847, 528/512 B.

Patch from working source.

```diff
--- src/ovl/st1e/sprite_scroll_textures.c
+++ src/ovl/st1e/sprite_scroll_textures.c
@@ -312,2 +312,3 @@
     u16 line_in_row = scroll->h;
+    s32 row_stride = sizeof(Stg_scroll_sprite_data.list[0]);
     s32 y = 0x102 - scroll->frame % 18;
@@ -324,4 +325,3 @@
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data) + (row - 1 + 195) * row_stride + 3);
             row--;
```

## support/text / Support_draw_weapon_gauge

### cursor

Shorten the packet pointer lifetime and use the scratchpad pool cursor directly. The gauge starts with a 24-byte frame for a 16-byte target at 0x26ac; the list has 104 versus 64 at 0x1b4c. Full 217/10706, 836/892 B. Normal 213/10691, 836/892 B.

Patch from working source.

```diff
--- src/ovl/support/text.c
+++ src/ovl/support/text.c
@@ -1422,2 +1422,3 @@
 void Support_draw_weapon_gauge(s32 length, s32 row_offset, s32 highlighted) {
+    u32 *pool_cursor = SUP_POOL;
     POLY_FT4 *primitive;
@@ -1428,3 +1429,8 @@
         if (sup_ld16s(&SUPSCR->f0A) == 0 && highlighted == 0) {
-            primitive = sup_prim_new();
+            {
+            u32 address = sup_ld32(pool_cursor);
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(pool_cursor, address + sizeof(*primitive));
+            sup_st32((u32 *)primitive, 0x09000000);
+        }
             sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1468,3 +1474,8 @@
     right = (u32)width + 0x36;
-    primitive = sup_prim_new();
+    {
+            u32 address = sup_ld32(pool_cursor);
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(pool_cursor, address + sizeof(*primitive));
+            sup_st32((u32 *)primitive, 0x09000000);
+        }
     sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1498,3 +1509,8 @@

-    primitive = sup_prim_new();
+    {
+            u32 address = sup_ld32(pool_cursor);
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(pool_cursor, address + sizeof(*primitive));
+            sup_st32((u32 *)primitive, 0x09000000);
+        }
     sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
```

### scoped-packet

Shorten the packet pointer lifetime and use the scratchpad pool cursor directly. The gauge starts with a 24-byte frame for a 16-byte target at 0x26ac; the list has 104 versus 64 at 0x1b4c. Full 218/12646, 848/892 B. Normal 217/12646, 848/892 B.

Patch from working source.

```diff
--- src/ovl/support/text.c
+++ src/ovl/support/text.c
@@ -1422,3 +1422,3 @@
 void Support_draw_weapon_gauge(s32 length, s32 row_offset, s32 highlighted) {
-    POLY_FT4 *primitive;
+
     s32 width, scale;
@@ -1428,3 +1428,3 @@
         if (sup_ld16s(&SUPSCR->f0A) == 0 && highlighted == 0) {
-            primitive = sup_prim_new();
+            { POLY_FT4 *primitive = sup_prim_new();
             sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1456,3 +1456,3 @@
             display_buffer = sup_ld32(&D_80098934[0]);
-            sup_link(primitive, tag_word, SUP_OT(display_buffer));
+            sup_link(primitive, tag_word, SUP_OT(display_buffer)); }
         }
@@ -1468,3 +1468,3 @@
     right = (u32)width + 0x36;
-    primitive = sup_prim_new();
+    { POLY_FT4 *primitive = sup_prim_new();
     sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1496,5 +1496,5 @@
     SH(primitive, y2, y2);
-    sup_link(primitive, tag_word, SUP_OT(display_buffer));
-
-    primitive = sup_prim_new();
+    sup_link(primitive, tag_word, SUP_OT(display_buffer)); }
+
+    { POLY_FT4 *primitive = sup_prim_new();
     sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1526,3 +1526,3 @@
     SH(primitive, y2, y2);
-    sup_link(primitive, tag_word, SUP_OT(display_buffer));
+    sup_link(primitive, tag_word, SUP_OT(display_buffer)); }
 }
```

### tag

Shorten the packet pointer lifetime and use the scratchpad pool cursor directly. The gauge starts with a 24-byte frame for a 16-byte target at 0x26ac; the list has 104 versus 64 at 0x1b4c. Full 196/11631, 856/892 B. Normal 195/11631, 856/892 B.

Patch from working source.

```diff
--- src/ovl/support/text.c
+++ src/ovl/support/text.c
@@ -1428,3 +1428,8 @@
         if (sup_ld16s(&SUPSCR->f0A) == 0 && highlighted == 0) {
-            primitive = sup_prim_new();
+            {
+            u32 address = sup_ld32(SUP_POOL);
+            sup_st32(SUP_POOL, address + sizeof(*primitive));
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(&primitive->tag, 9u << 24);
+        }
             sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1468,3 +1473,8 @@
     right = (u32)width + 0x36;
-    primitive = sup_prim_new();
+    {
+            u32 address = sup_ld32(SUP_POOL);
+            sup_st32(SUP_POOL, address + sizeof(*primitive));
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(&primitive->tag, 9u << 24);
+        }
     sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1498,3 +1508,8 @@

-    primitive = sup_prim_new();
+    {
+            u32 address = sup_ld32(SUP_POOL);
+            sup_st32(SUP_POOL, address + sizeof(*primitive));
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(&primitive->tag, 9u << 24);
+        }
     sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
```

## support/text / Support_draw_weapon_list

### cursor

Shorten the packet pointer lifetime and use the scratchpad pool cursor directly. The gauge starts with a 24-byte frame for a 16-byte target at 0x26ac; the list has 104 versus 64 at 0x1b4c. Full 565/19501, 2812/2920 B. Normal 565/19501, 2812/2920 B.

Patch from working source.

```diff
--- src/ovl/support/text.c
+++ src/ovl/support/text.c
@@ -1054,2 +1054,3 @@
 void Support_draw_weapon_list(void) {
+    u32 *pool_cursor = SUP_POOL;
     s32 selected = SUPSCR->sel;
@@ -1075,3 +1076,8 @@

-        primitive = sup_prim_new();
+        {
+            u32 address = sup_ld32(pool_cursor);
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(pool_cursor, address + sizeof(*primitive));
+            sup_st32((u32 *)primitive, 0x09000000);
+        }
         frame = sup_ld16u(MEMMAP_PTR(SCRATCHPAD(2)));
@@ -1116,3 +1122,8 @@
         }
-        primitive = sup_prim_new();
+        {
+            u32 address = sup_ld32(pool_cursor);
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(pool_cursor, address + sizeof(*primitive));
+            sup_st32((u32 *)primitive, 0x09000000);
+        }
         value = sup_ld16s(&SUPSCR->f0A);
@@ -1170,3 +1181,8 @@

-        primitive = sup_prim_new();
+        {
+            u32 address = sup_ld32(pool_cursor);
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(pool_cursor, address + sizeof(*primitive));
+            sup_st32((u32 *)primitive, 0x09000000);
+        }
         sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1198,3 +1214,8 @@

-        primitive = sup_prim_new();
+        {
+            u32 address = sup_ld32(pool_cursor);
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(pool_cursor, address + sizeof(*primitive));
+            sup_st32((u32 *)primitive, 0x09000000);
+        }
         sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1226,3 +1247,8 @@

-        primitive = sup_prim_new();
+        {
+            u32 address = sup_ld32(pool_cursor);
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(pool_cursor, address + sizeof(*primitive));
+            sup_st32((u32 *)primitive, 0x09000000);
+        }
         sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1325,3 +1351,8 @@

-        primitive = sup_prim_new();
+        {
+            u32 address = sup_ld32(pool_cursor);
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(pool_cursor, address + sizeof(*primitive));
+            sup_st32((u32 *)primitive, 0x09000000);
+        }
         sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C010101);
```

### scoped-packet

Shorten the packet pointer lifetime and use the scratchpad pool cursor directly. The gauge starts with a 24-byte frame for a 16-byte target at 0x26ac; the list has 104 versus 64 at 0x1b4c. Full 576/21389, 2848/2920 B. Normal 576/21389, 2848/2920 B.

Patch from working source.

```diff
--- src/ovl/support/text.c
+++ src/ovl/support/text.c
@@ -1057,3 +1057,3 @@
     SupWorkRec *record;
-    POLY_FT4 *primitive;
+
     u32 tag_word, display_buffer;
@@ -1075,3 +1075,3 @@

-        primitive = sup_prim_new();
+        { POLY_FT4 *primitive = sup_prim_new();
         frame = sup_ld16u(MEMMAP_PTR(SCRATCHPAD(2)));
@@ -1105,3 +1105,3 @@
         display_buffer = sup_ld32(&D_80098934[0]);
-        sup_link(primitive, tag_word, SUP_OT(display_buffer));
+        sup_link(primitive, tag_word, SUP_OT(display_buffer)); }
     }
@@ -1116,3 +1116,3 @@
         }
-        primitive = sup_prim_new();
+        { POLY_FT4 *primitive = sup_prim_new();
         value = sup_ld16s(&SUPSCR->f0A);
@@ -1157,3 +1157,3 @@
         SH(primitive, tpage, 0xC);
-        sup_link(primitive, tag_word, SUP_OT(display_buffer));
+        sup_link(primitive, tag_word, SUP_OT(display_buffer)); }
     }
@@ -1170,3 +1170,3 @@

-        primitive = sup_prim_new();
+        { POLY_FT4 *primitive = sup_prim_new();
         sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1196,5 +1196,5 @@
         SH(primitive, y2, y2 + 0x5D);
-        sup_link(primitive, tag_word, SUP_OT(display_buffer));
-
-        primitive = sup_prim_new();
+        sup_link(primitive, tag_word, SUP_OT(display_buffer)); }
+
+        { POLY_FT4 *primitive = sup_prim_new();
         sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1224,5 +1224,5 @@
         SH(primitive, y2, y2 + 0x50);
-        sup_link(primitive, tag_word, SUP_OT(display_buffer));
-
-        primitive = sup_prim_new();
+        sup_link(primitive, tag_word, SUP_OT(display_buffer)); }
+
+        { POLY_FT4 *primitive = sup_prim_new();
         sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1252,3 +1252,3 @@
         SH(primitive, y2, y2 + 0x9C);
-        sup_link(primitive, tag_word, SUP_OT(display_buffer));
+        sup_link(primitive, tag_word, SUP_OT(display_buffer)); }
     }
@@ -1325,3 +1325,3 @@

-        primitive = sup_prim_new();
+        { POLY_FT4 *primitive = sup_prim_new();
         sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C010101);
@@ -1351,3 +1351,3 @@
         SH(primitive, tpage, 0xC);
-        sup_link(primitive, tag_word, list_head);
+        sup_link(primitive, tag_word, list_head); }
     }
```

### tag

Shorten the packet pointer lifetime and use the scratchpad pool cursor directly. The gauge starts with a 24-byte frame for a 16-byte target at 0x26ac; the list has 104 versus 64 at 0x1b4c. Full 548/17034, 2848/2920 B. Normal 548/17034, 2848/2920 B.

Patch from working source.

```diff
--- src/ovl/support/text.c
+++ src/ovl/support/text.c
@@ -1075,3 +1075,8 @@

-        primitive = sup_prim_new();
+        {
+            u32 address = sup_ld32(SUP_POOL);
+            sup_st32(SUP_POOL, address + sizeof(*primitive));
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(&primitive->tag, 9u << 24);
+        }
         frame = sup_ld16u(MEMMAP_PTR(SCRATCHPAD(2)));
@@ -1116,3 +1121,8 @@
         }
-        primitive = sup_prim_new();
+        {
+            u32 address = sup_ld32(SUP_POOL);
+            sup_st32(SUP_POOL, address + sizeof(*primitive));
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(&primitive->tag, 9u << 24);
+        }
         value = sup_ld16s(&SUPSCR->f0A);
@@ -1170,3 +1180,8 @@

-        primitive = sup_prim_new();
+        {
+            u32 address = sup_ld32(SUP_POOL);
+            sup_st32(SUP_POOL, address + sizeof(*primitive));
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(&primitive->tag, 9u << 24);
+        }
         sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1198,3 +1213,8 @@

-        primitive = sup_prim_new();
+        {
+            u32 address = sup_ld32(SUP_POOL);
+            sup_st32(SUP_POOL, address + sizeof(*primitive));
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(&primitive->tag, 9u << 24);
+        }
         sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1226,3 +1246,8 @@

-        primitive = sup_prim_new();
+        {
+            u32 address = sup_ld32(SUP_POOL);
+            sup_st32(SUP_POOL, address + sizeof(*primitive));
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(&primitive->tag, 9u << 24);
+        }
         sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
@@ -1325,3 +1350,8 @@

-        primitive = sup_prim_new();
+        {
+            u32 address = sup_ld32(SUP_POOL);
+            sup_st32(SUP_POOL, address + sizeof(*primitive));
+            primitive = PS1_P(POLY_FT4, address);
+            sup_st32(&primitive->tag, 9u << 24);
+        }
         sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C010101);
```

## Private fixture control, shl_05_Shl05_initialize_shot-fixture

```diff
--- src/pc/functest/shl_05_Shl05_initialize_shot.c
+++ src/pc/functest/shl_05_Shl05_initialize_shot.c
@@ -41,12 +41,14 @@
 void functest_shl_05_Shl05_initialize_shot(void) {
     u8 save[sizeof(StgRec)], oldspeed[64], oldtable[8], oldlevel=ps1ram[LEVEL]; StgRec expected; unsigned k,j,i; s32 fix[3], f2[3]; s16 pos[3],p2[3],scale;
     memcpy(save,ps1ram+REC,sizeof(save)); memcpy(oldspeed,ps1ram+SPEED,sizeof(oldspeed)); memcpy(oldtable,ps1ram+TABLE,sizeof(oldtable));
+    u8 window[256 * 8];
+    memcpy(window, ps1ram + SPEED - 128 * 8, sizeof window);
     ft_gen_hook=hook; ft_hook_RotMatrixYXZ=rotate; ft_hook_ApplyMatrix=apply; ft_hook_func_8001A050=sound;
-    for(k=0;k<8;k++) for(j=0;j<3;j++) {
+    for(k=0;k<256;k++) for(j=0;j<3;j++) {
         StgRec *r=(StgRec *)(ps1ram+REC); u8 *e=(u8 *)&expected;
         for(i=0;i<sizeof(expected);i++) { e[i]=(u8)(i*17+k); } expected.f0C=-7; expected.f64=0x2345;
         fix[0]=(s32)0x7fff8000u; fix[1]=(s32)((1u << 31) + 0x18000u); fix[2]=0x01234567; memcpy(e+0x1c,fix,12); /* PS1-layout */
-        memcpy(r,&expected,sizeof(expected)); ps1ram[LEVEL]=k; scale=40+k*7; w16(ps1ram+SPEED+4+k*8,scale); w32(ps1ram+TABLE,0x42); w32(ps1ram+TABLE+4,0x53);
+        memcpy(r,&expected,sizeof(expected)); ps1ram[LEVEL]=k; scale=40+k*7; w16(ps1ram+SPEED+4+(s8)k*8,scale); w32(ps1ram+TABLE,0x42); w32(ps1ram+TABLE+4,0x53);
         outv[0]=32769+k; outv[1]=-3000-k; outv[2]=1500+k; landing=j==0?0:j==1?1:0x10000;
         expected.f09=expected.f0B=expected.state=expected.f0E=0; expected.fC4=0; memset(e+0xc8,0,4); expected.f06|=0x20; /* PS1-layout */
         expected.f44=((s16)outv[0]*scale)>>4; expected.f46=((s16)outv[1]*scale)>>4; expected.f48=((s16)outv[2]*scale)>>4;
@@ -59,5 +61,5 @@
         if((s16)landing) {expected.f08=3; expected.f0D=0;}
         event=conv=0; shl_05__Shl05_initialize_shot(r); FT_CHECK(event==10 && conv==2); FT_CHECK(memcmp(r,&expected,sizeof(expected))==0);
     }
-    ft_gen_hook=NULL; ft_hook_RotMatrixYXZ=NULL; ft_hook_ApplyMatrix=NULL; ft_hook_func_8001A050=NULL; memcpy(ps1ram+REC,save,sizeof(save)); memcpy(ps1ram+SPEED,oldspeed,sizeof(oldspeed)); memcpy(ps1ram+TABLE,oldtable,sizeof(oldtable)); ps1ram[LEVEL]=oldlevel;
+    ft_gen_hook=NULL; ft_hook_RotMatrixYXZ=NULL; ft_hook_ApplyMatrix=NULL; ft_hook_func_8001A050=NULL; memcpy(ps1ram+REC,save,sizeof(save)); memcpy(ps1ram+SPEED,oldspeed,sizeof(oldspeed)); memcpy(ps1ram+TABLE,oldtable,sizeof(oldtable)); ps1ram[LEVEL]=oldlevel; memcpy(ps1ram + SPEED - 128 * 8, window, sizeof window); FT_CHECK(memcmp(ps1ram + SPEED - 128 * 8, window, sizeof window)==0);
 }
```

## Private fixture control, shl_09_Shl09_update_attachment_matrix-fixture

```diff
--- src/pc/functest/shl_09_Shl09_update_attachment_matrix.c
+++ src/pc/functest/shl_09_Shl09_update_attachment_matrix.c
@@ -69,6 +69,11 @@
     memset(rec + 0xBC, 0xA5, 8); /* the callee may fill the result words; the caller clears them after */
     return 0x1234;
 }
+static u32 read_word(int address) {
+    u32 value;
+    memcpy(&value, ps1ram + address, sizeof value);
+    return value;
+}
 void functest_shl_09_Shl09_update_attachment_matrix(void) {
     u8 *saved = malloc(PS1_RAM_SIZE), *initial = malloc(PS1_RAM_SIZE);
     s32 offs[8], radii[8], scales[16];
@@ -85,7 +90,7 @@
     rec = ps1ram + REC;
     ft_hook_ScaleMatrix = scale; ft_hook_MulMatrix2 = mul; ft_hook_ApplyMatrix = apply; ft_hook_Nearobj_append_pair = near;
     for (seed = 0; seed < 512; seed++) {
-        s8 level = (s8)(seed & 7);
+        s8 level = (s8)(seed & 255);
         s16 pos[3], contact;
         fill(rec, RECSIZE, seed);
         fill(D_800B51B0 + 0x248, 32, seed + 5u); /* PS1-layout: the player's matrix */
@@ -96,23 +101,18 @@
         contact = (s16)(seed * 0x2F3u + 0x8000u); /* both signs: the halfword is sign-extended before the or */
         fill(ps1ram + TAB, 64, seed + 13u);
         memcpy(ps1ram + TAB + 8 * level, &contact, 2);
-        for (i = 0; i < 8; i++) {
-            Shl09_attachment_offsets[i] = (s32)(seed * 0x9E3779B1u + i * 0x45u) >> 20;
-            Shl09_attachment_radii[i] = (s32)((seed * 37u + i * 101u) & 0x3FFu);
-            Shl09_attachment_scales[2 * i] = (s32)((seed * 0x51u + i * 0x33u) & 0x1FFFu) - 0x1000;
-            Shl09_attachment_scales[2 * i + 1] = (s32)((seed * 0x63u + i * 0x29u) & 0x1FFFu) - 0x1000;
-        }
+        fill(ps1ram + 0xd9200, 0xc00, seed + 11u);
         for (i = 0; i < 3; i++) out[i] = (s32)(seed * 0x10001u * (i + 3u) + i * 0x7123u) - (seed & 64 ? 0x40000000 : 0x1800);
         memcpy(pos, &pl->f3C8, 6);
         for (i = 0; i < 3; i++) {
             s32 a = (s32)((u32)out[i] * 0x50u) >> 4;
             s32 b = (s32)((u32)a << 16) >> 8;
-            u32 sum = ((u32)(s32)pos[i] << 16) + (u32)b * (u32)Shl09_attachment_offsets[level];
+            u32 sum = ((u32)(s32)pos[i] << 16) + (u32)b * (u32)read_word(0xd9758 + 4 * level);
             want_off[i] = (s16)(sum >> 16);
         }
-        want_scale[0] = want_scale[2] = Shl09_attachment_scales[2 * level + 1] + 0x1000;
-        want_scale[1] = Shl09_attachment_scales[2 * level] + 0x1000;
-        want_radius = Shl09_attachment_radii[level];
+        want_scale[0] = want_scale[2] = read_word(0xd979c + 8 * level) + 0x1000;
+        want_scale[1] = read_word(0xd9798 + 8 * level) + 0x1000;
+        want_radius = read_word(0xd9778 + 4 * level);
         want_contact = (s32)contact | 0x28000000;
         memcpy(initial, ps1ram, PS1_RAM_SIZE);
         step = 0;
@@ -128,5 +128,5 @@
     ft_hook_ScaleMatrix = old_scale; ft_hook_MulMatrix2 = old_mul; ft_hook_ApplyMatrix = old_apply; ft_hook_Nearobj_append_pair = old_near;
     memcpy(Shl09_attachment_offsets, offs, sizeof offs); memcpy(Shl09_attachment_radii, radii, sizeof radii);
     memcpy(Shl09_attachment_scales, scales, sizeof scales);
-    memcpy(ps1ram, saved, PS1_RAM_SIZE); Weapon_slot_stat_tables[9] = slot9; free(saved); free(initial);
+    memcpy(ps1ram, saved, PS1_RAM_SIZE); Weapon_slot_stat_tables[9] = slot9; FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0); free(saved); free(initial);
 }
```

## Linked bodies at the original pass tip

The patch below uses the task BASE for every file. It records the declarations, markers and comments at d0f8731413. Only the shl_06 frame-pad promotion survived review. The shl_05, shl_09 and P188 diffs are historical measurements. See [the ruling proposals](hard-m7-fnlstage8.md#for-the-users-ruling). The actor experiments above were withdrawn in 2e255d21cb.

```diff
diff --git a/src/ovl/shl_05/text.c b/src/ovl/shl_05/text.c
index ec39ee8025..e815eb5fb0 100644
--- a/src/ovl/shl_05/text.c
+++ b/src/ovl/shl_05/text.c
@@ -70,8 +70,2 @@ PS1_LAYOUT(StgDisp, 0x9A);

-/* State 0 of a shot: velocity from the current aim times the player-selected scale,
- * previous motion, display fields and distance; queues sound 0x127 and goes to state 3
- * on an immediate contact. The flags byte at +0 is stored back unchanged
- * (STG_REWRITE_FLAGS, user ruling 2026-11-10, question 25). */
-#ifdef NON_MATCHING
-/* FUNCTIONAL: The signed player selector at +0x51E needs a proved 0..7 range for the tuning table. */
 typedef union { StgPos point; s16 values[4]; } Shl05Pos;
@@ -80,2 +74,9 @@ typedef struct { u8 prefix[0x14]; Shl05Pos pos; Shl05Fix fix; Shl05Pos previous_
 PS1_LAYOUT(Shl05Motion, 0x44);
+extern s8 D_800B56CE[];
+
+/* State 0 of a shot: velocity from the current aim times the player-selected scale,
+ * previous motion, display fields and distance; queues sound 0x127 and goes to state 3
+ * on an immediate contact. The flags byte at +0 is stored back unchanged
+ * (STG_REWRITE_FLAGS, user ruling 2026-11-10, question 25). */
+/* FAKEMATCH(parked-const, edited body): the tuning row size is held in a local for the three signed address calculations (ruling 2026-11-01). */
 void Shl05_initialize_shot(StgRec *shot) {
@@ -84,2 +85,3 @@ void Shl05_initialize_shot(StgRec *shot) {
     VECTOR velocity;
+    s32 row_stride;
     MATRIX matrix;
@@ -108,5 +110,6 @@ void Shl05_initialize_shot(StgRec *shot) {
     direction.vz = velocity.vz;
-    shot->f44 = (direction.vx * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f46 = (direction.vy * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
-    shot->f48 = (direction.vz * D_80089C6C[((s8 *)(PL_WORK *)D_800B51B0)[0x51E]].scale) >> 4; /* PS1-layout: signed player index */
+    row_stride = sizeof(Shl05Tuning);
+    shot->f44 = (direction.vx * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * row_stride)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f46 = (direction.vy * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * row_stride)->scale) >> 4; /* PS1-layout: signed player index */
+    shot->f48 = (direction.vz * PS1_P(Shl05Tuning, PS1_A(D_80089C6C) + D_800B56CE[0] * row_stride)->scale) >> 4; /* PS1-layout: signed player index */
     shot->f4C = 0;
@@ -141,5 +144,2 @@ void Shl05_initialize_shot(StgRec *shot) {
 }
-#else
-INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", Shl05_initialize_shot);
-#endif

diff --git a/src/ovl/shl_06/text.c b/src/ovl/shl_06/text.c
index 8927df36c9..5ce7dc6518 100644
--- a/src/ovl/shl_06/text.c
+++ b/src/ovl/shl_06/text.c
@@ -40,11 +40,19 @@ void Shl06_launch_shot(StgRec *r, s32 ang, s32 spread);

-/* Aims the shot, then allocates two to six copies with random spread.
- * The player level enables each extra pair; failed allocations consume
- * no random draw. Queues the firing sound after all launch attempts. */
-/* Aims the original shot, then attempts two extra shots and up to two additional pairs.
- * The player level enables each extra pair; failed allocations consume no random draw.
- * Queues the firing sound after all launch attempts; runs as state 0. */
-#ifdef NON_MATCHING
-/* FUNCTIONAL: 370 (the frame and the aim slot match); each of the six spread draws sets a0 after the mask instead
- * of before it, and the inline draw folds K into f64 (docs/hard/hard-m7-retry23a.md). */
+extern s8 D_800B56D8[]; /* Signed player level at +0x528, also read by Actor_action_choose_by_facing. */
+
+static inline void Shl06_spawn_spread_shot(const SVECTOR *rotation, StgRec *shot, s32 bias) {
+    StgRec *child = (StgRec *)Pool_take_child_effect_slot();
+    s32 sample;
+
+    if (child == NULL) {
+        return;
+    }
+    Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
+    sample = rand();
+    Shl06_launch_shot(child, rotation->vx, shot->f64 + ((sample & 0x1F) + bias));
+}
+
+/* Aims the original shot, then attempts one pair plus the pairs enabled by the
+ * signed player level. Each successful allocation consumes one random draw. */
+/* FAKEMATCH(frame-pad, edited body): unused direction, velocity and matrix locals accompany the pitch vector (refused 2026-11-07). */
 void Shl06_initialize_spread_shots(StgHdlRec *header) {
@@ -57,4 +65,2 @@ void Shl06_initialize_spread_shots(StgHdlRec *header) {
     MATRIX matrix;
-    s32 spread;
-    u8 *child;

@@ -63,40 +69,10 @@ void Shl06_initialize_spread_shots(StgHdlRec *header) {
     Shl06_launch_shot(shot, rotation.vx, shot->f64);
-    child = Pool_take_child_effect_slot();
-    if (child != NULL) {
-        Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-        spread = (rand() & 0x1F) + 0x80;
-        Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
-    }
-    child = Pool_take_child_effect_slot();
-    if (child != NULL) {
-        Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-        spread = (rand() & 0x1F) - 0x80;
-        Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
-    }
-    if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) > 0) { /* PS1-layout: the player's signed level byte +0x528 */
-        child = Pool_take_child_effect_slot();
-        if (child != NULL) {
-            Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-            spread = (rand() & 0x1F) + 0x100;
-            Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
-        }
-        child = Pool_take_child_effect_slot();
-        if (child != NULL) {
-            Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-            spread = (rand() & 0x1F) - 0x100;
-            Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
-        }
-        if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) >= 2) { /* PS1-layout */
-            child = Pool_take_child_effect_slot();
-            if (child != NULL) {
-                Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-                spread = (rand() & 0x1F) + 0x180;
-                Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
-            }
-            child = Pool_take_child_effect_slot();
-            if (child != NULL) {
-                Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
-                spread = (rand() & 0x1F) - 0x180;
-                Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
-            }
+    Shl06_spawn_spread_shot(&rotation, shot, 0x80);
+    Shl06_spawn_spread_shot(&rotation, shot, -0x80);
+    if (D_800B56D8[0] > 0) {
+        Shl06_spawn_spread_shot(&rotation, shot, 0x100);
+        Shl06_spawn_spread_shot(&rotation, shot, -0x100);
+        if (D_800B56D8[0] >= 2) {
+            Shl06_spawn_spread_shot(&rotation, shot, 0x180);
+            Shl06_spawn_spread_shot(&rotation, shot, -0x180);
         }
@@ -105,5 +81,2 @@ void Shl06_initialize_spread_shots(StgHdlRec *header) {
 }
-#else
-INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", Shl06_initialize_spread_shots);
-#endif

diff --git a/src/ovl/shl_09/text.c b/src/ovl/shl_09/text.c
index 69f70f4afe..2ff54f3513 100644
--- a/src/ovl/shl_09/text.c
+++ b/src/ovl/shl_09/text.c
@@ -326,7 +326,3 @@ STATIC_ASSERT(STG_OFF(Shl09MatrixRec, fBC) == 0xBC, shl09_matrix_off_bc);

-#ifdef NON_MATCHING
-/* FUNCTIONAL: MATCH as written (linked, m7-promo5 r1) with the ps1-split macros PS1_RESIDUE, PS1_GET_S8_SCALAR and PS1_SET_MATRIX_PAD_WORD and the matrix as
- * the Shl09MatrixRec kind type's declared field at 0x8C (form 2, no longer a view over f8C..fA8). Held on one question, as shl_05 Shl05_initialize_shot: the
- * signed player byte +0x53C indexes the three 8-row tables, and no write path proves it 0..7. The PS1 build is INCLUDE_ASM; functest
- * shl_09_Shl09_update_attachment_matrix. */
+/* FAKEMATCH(ps1-split, parked-const, edited body): signed byte and matrix pad split macros (2026-11-19), local scale-row stride (2026-11-01). */
 void Shl09_update_attachment_matrix(StgRec *rec) {
@@ -338,2 +334,3 @@ void Shl09_update_attachment_matrix(StgRec *rec) {
     s32 level;
+    s32 scale_stride;
     s32 contact_value;
@@ -368,8 +365,12 @@ void Shl09_update_attachment_matrix(StgRec *rec) {
     ApplyMatrix(effect_matrix, &offset, &vector);
-    offset.vx = (vector.vx * 0x50) >> 4;
-    offset.vy = (vector.vy * 0x50) >> 4;
-    offset.vz = (vector.vz * 0x50) >> 4;
-    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * Shl09_attachment_offsets[level];
-    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * Shl09_attachment_offsets[level];
-    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * Shl09_attachment_offsets[level];
+    offset.vx = (s32)((u32)vector.vx * 0x50u) >> 4;
+    offset.vy = (s32)((u32)vector.vy * 0x50u) >> 4;
+    offset.vz = (s32)((u32)vector.vz * 0x50u) >> 4;
+    /* Translate each signed displacement in PS1 RAM, including levels outside 0..7. */
+    vector.vx = ((u32)attachment_pos.x << 16) + ((u32)offset.vx << 8) *
+                *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * sizeof(s32));
+    vector.vy = ((u32)attachment_pos.y << 16) + ((u32)offset.vy << 8) *
+                *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * sizeof(s32));
+    vector.vz = ((u32)attachment_pos.z << 16) + ((u32)offset.vz << 8) *
+                *PS1_P(s32, PS1_A(Shl09_attachment_offsets) + level * sizeof(s32));
     offset.vx = vector.vx >> 16;
@@ -377,7 +378,11 @@ void Shl09_update_attachment_matrix(StgRec *rec) {
     offset.vz = vector.vz >> 16;
-    vector.vx = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vz = Shl09_attachment_scales[level].xz + 0x1000;
-    vector.vy = Shl09_attachment_scales[level].y + 0x1000;
+    scale_stride = sizeof(ShlScaleRow);
+    vector.vx = (u32)PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->xz + 0x1000;
+    vector.vz = (u32)PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->xz + 0x1000;
+    vector.vy = (u32)PS1_P(ShlScaleRow, PS1_A(Shl09_attachment_scales) + level * scale_stride)->y + 0x1000;
     ScaleMatrix(effect_matrix, &vector);
-    Nearobj_append_pair((u8 *)&offset, Shl09_attachment_radii[level], (u8 *)&rec->pos, Shl09_attachment_radii[level], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
+    Nearobj_append_pair((u8 *)&offset,
+                       *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * sizeof(s32)), (u8 *)&rec->pos,
+                       *PS1_P(s32, PS1_A(Shl09_attachment_radii) + level * sizeof(s32)),
+                       0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
     STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
@@ -385,5 +390,2 @@ void Shl09_update_attachment_matrix(StgRec *rec) {
 }
-#else
-INCLUDE_ASM("asm/us/ovl/shl_09/nonmatchings/text", Shl09_update_attachment_matrix);
-#endif

diff --git a/src/ovl/st1e/sprite_scroll_textures.c b/src/ovl/st1e/sprite_scroll_textures.c
index e631f6d735..b6735e25f2 100644
--- a/src/ovl/st1e/sprite_scroll_textures.c
+++ b/src/ovl/st1e/sprite_scroll_textures.c
@@ -305,9 +305,11 @@ STATIC_ASSERT(STG_OFF(St1eScroll, h) == 6, st1escroll_h);
  * sprites per row of Stg_scroll_sprite_data, advances a line every 18 frames and ends at row 0xA5.
- * PC guards the asm's dead list[row - 1][3] read at row zero; the unguarded C is UB.
+ * At row zero the preceding height byte belongs to the last sprite in the same RAM object.
  * The existing st1e_Stg_scroll_sprite_list fixture covers this scrolling body and its sprite stores. */
-#ifdef NON_MATCHING
+/* FAKEMATCH(parked-const, edited body): the predecessor read keeps the four-byte row stride in a local (ruling 2026-11-01). */
 void Stg_scroll_sprite_list(StgRec *obj) {
     St1eScroll *scroll = (St1eScroll *)((u8 *)obj + 0x28); /* PS1-layout */
+    /* The loop sign-extends row with sll/sra after decrement. Widening changes 63 lines and shrinks 512 to 484 bytes. */
     s16 row = scroll->row;
-    u16 line_in_row = scroll->h;
+    u32 line_in_row = scroll->h;
+    s32 row_stride;
     s32 y = 0x102 - scroll->frame % 18;
@@ -324,4 +326,4 @@ void Stg_scroll_sprite_list(StgRec *obj) {
             Stg_draw_scroll_sprite(2, Stg_scroll_sprite_data.list[row][2], row_y);
-            if (row > 0)
-                line_in_row = Stg_scroll_sprite_data.list[row - 1][3];
+            row_stride = sizeof(Stg_scroll_sprite_data.list[0]);
+            line_in_row = *PS1_P(u8, PS1_A(&Stg_scroll_sprite_data.list[0][3]) + (row - 1) * row_stride);
             row--;
@@ -330,3 +332,3 @@ void Stg_scroll_sprite_list(StgRec *obj) {
     }
-    scroll->frame += 1;
+    scroll->frame = (u32)scroll->frame + 1;
     if (scroll->frame % 18 == 0) {
@@ -346,5 +348,3 @@ void Stg_scroll_sprite_list(StgRec *obj) {
 }
-#else
-INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/sprite_scroll_textures", Stg_scroll_sprite_list);
-#endif
+

```
