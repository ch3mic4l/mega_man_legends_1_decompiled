# Nearpass1 retained C trials

Only the nine assigned functions were varied. Each linked measurement temporarily enabled only the named FUNCTIONAL body in its ordinary unit, rebuilt its normal ELF, ran the command shown, then restored the source and rebuilt. Temporary wrapper removal is not part of the C patch below. Full NON_MATCHING exploratory comparisons were superseded by these individual-link results. No assembly or game bytes are retained here.

Each patch is relative to BASE `5d1151e2a9ce5263d8c6d55fedfde3db684562a2`. Trial labels are unique within a row. Exit 1 from diff means a measured mismatch. Raw listing outputs are local, ignored `.team/m7-nearpass1-r1-ROW-LABEL.txt`; the permanent evidence below retains commands, verdicts and C diffs.

Blank context lines in the unified C diffs are shown empty to keep range whitespace clean. Each `###` section is one measured variant; linked baselines precede the variants in each function group.

## St03_step_idle (F140)

Baseline (ordinary linked body):

Command: `.venv/bin/python tools/diff.py St03_step_idle --unit st03/text_8010CD68 --context 1`

Result (exit 1): `diff: St03_step_idle (st03/text_8010CD68): 1 differing line, size 32 vs 28 bytes (score 100)`

### literal-one

Lines off / expected bytes: 2 / 28.

Command: `.venv/bin/python tools/diff.py St03_step_idle --unit st03/text_8010CD68 --context 1`

Result (exit 1): `diff: St03_step_idle (st03/text_8010CD68): 2 differing lines, size 32 vs 28 bytes (score 300)`

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -471,7 +471,7 @@
  * A handler's first-call set-up (the state byte at +0x0A is 0): the byte becomes 1 (the incremented value) and the byte at +0xAC is cleared. */
 void St03_step_idle(StgRec *rec) {
     if (rec->state == 0) {
-        rec->state++;
+        rec->state = 1;
         rec->fAC = 0;
     }
 }
```

### zero-after-state

Lines off / expected bytes: 6 / 28.

Command: `.venv/bin/python tools/diff.py St03_step_idle --unit st03/text_8010CD68 --context 1`

Result (exit 1): `diff: St03_step_idle (st03/text_8010CD68): 6 differing lines, size 40 vs 28 bytes (score 380)`

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -471,8 +471,8 @@
  * A handler's first-call set-up (the state byte at +0x0A is 0): the byte becomes 1 (the incremented value) and the byte at +0xAC is cleared. */
 void St03_step_idle(StgRec *rec) {
     if (rec->state == 0) {
+        rec->fAC = 0;
         rec->state++;
-        rec->fAC = 0;
     }
 }
 #else
```

### switch-zero

Lines off / expected bytes: 1 / 28.

Command: `.venv/bin/python tools/diff.py St03_step_idle --unit st03/text_8010CD68 --context 1`

Result (exit 1): `diff: St03_step_idle (st03/text_8010CD68): 1 differing line, size 32 vs 28 bytes (score 100)`

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -470,9 +470,11 @@
  * slot; the compiler's own function is 32 bytes and the file would grow by 4 (docs/hard-ptrorder.md). Equivalence: src/pc/functest/st03_St03_step_idle.c.
  * A handler's first-call set-up (the state byte at +0x0A is 0): the byte becomes 1 (the incremented value) and the byte at +0xAC is cleared. */
 void St03_step_idle(StgRec *rec) {
-    if (rec->state == 0) {
+    switch (rec->state) {
+    case 0:
         rec->state++;
         rec->fAC = 0;
+        break;
     }
 }
 #else
```

### state-snapshot

Lines off / expected bytes: 2 / 28.

Command: `.venv/bin/python tools/diff.py St03_step_idle --unit st03/text_8010CD68 --context 1`

Result (exit 1): `diff: St03_step_idle (st03/text_8010CD68): 2 differing lines, size 32 vs 28 bytes (score 300)`

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -470,8 +470,9 @@
  * slot; the compiler's own function is 32 bytes and the file would grow by 4 (docs/hard-ptrorder.md). Equivalence: src/pc/functest/st03_St03_step_idle.c.
  * A handler's first-call set-up (the state byte at +0x0A is 0): the byte becomes 1 (the incremented value) and the byte at +0xAC is cleared. */
 void St03_step_idle(StgRec *rec) {
-    if (rec->state == 0) {
-        rec->state++;
+    u32 state = rec->state;
+    if (state == 0) {
+        rec->state = state + 1;
         rec->fAC = 0;
     }
 }
```

### explicit-else-return

Lines off / expected bytes: 1 / 28.

Command: `.venv/bin/python tools/diff.py St03_step_idle --unit st03/text_8010CD68 --context 1`

Result (exit 1): `diff: St03_step_idle (st03/text_8010CD68): 1 differing line, size 32 vs 28 bytes (score 100)`

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -473,6 +473,9 @@
     if (rec->state == 0) {
         rec->state++;
         rec->fAC = 0;
+        return;
+    } else {
+        return;
     }
 }
 #else
```

## Stg_face_near_obj_step (F141)

Baseline (ordinary linked body):

Command: `.venv/bin/python tools/diff.py Stg_face_near_obj_step --unit st03/text_8010CD68 --context 1`

Result (exit 1): `diff: Stg_face_near_obj_step (st03/text_8010CD68): 16 differing lines, size 176 vs 192 bytes (score 494)`

### tail-reproduction

Lines off / expected bytes: 2 / 192.

Command: `.venv/bin/python tools/diff.py Stg_face_near_obj_step --unit st03/text_8010CD68 --context 1`

Result (exit 1): `diff: Stg_face_near_obj_step (st03/text_8010CD68): 2 differing lines, size 188 vs 192 bytes (score 105)`

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -487,7 +487,10 @@
  * tail +0x348 in `s1` across the calls, which no form of a pointer local reproduced (the compiler folds it into `s0 + 0x354`). The asm's first word (0x8010D400) is the `nop` that is the
  * delay slot of St03_step_idle's `jr`, and the table entry D_80117110[2] is the address after it (the PC build's table has that address as a second entry of this function: tools/pc/closure.py,
  * R4_ENTRY_ALIASES), so the PS1 build keeps the asm (docs/hard-ptrorder.md, St03_step_idle). Equivalence: src/pc/functest/st03_Stg_face_near_obj_step.c. */
+typedef struct { StgSub sub; u8 pad08[4]; StgPos target; } NearpassApproachTail;
+PS1_LAYOUT(NearpassApproachTail, 0x14);
 void Stg_face_near_obj_step(StgRec *rec) {
+    NearpassApproachTail *tail = (NearpassApproachTail *)((u8 *)rec + 0x348); /* PS1-layout */
     StgRec *target; /* the near-object rec->f0C names */
     s32 turn;
     u8 state;
@@ -505,8 +508,8 @@
         return;
     }
     target = (StgRec *)func_80036294(rec->f0C);
-    rec->f354 = target->pos;
-    turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&rec->f354, rec->f56, rec->f64); /* +0x56 is read again after the call, as the asm does */
+    tail->target = target->pos;
+    turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(tail->target), rec->f56, rec->f64); /* +0x56 is read again after the call, as the asm does */
     rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
 }
 #else
```

### tail-state-wide

Lines off / expected bytes: 2 / 192.

Command: `.venv/bin/python tools/diff.py Stg_face_near_obj_step --unit st03/text_8010CD68 --context 1`

Result (exit 1): `diff: Stg_face_near_obj_step (st03/text_8010CD68): 2 differing lines, size 188 vs 192 bytes (score 105)`

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -487,10 +487,13 @@
  * tail +0x348 in `s1` across the calls, which no form of a pointer local reproduced (the compiler folds it into `s0 + 0x354`). The asm's first word (0x8010D400) is the `nop` that is the
  * delay slot of St03_step_idle's `jr`, and the table entry D_80117110[2] is the address after it (the PC build's table has that address as a second entry of this function: tools/pc/closure.py,
  * R4_ENTRY_ALIASES), so the PS1 build keeps the asm (docs/hard-ptrorder.md, St03_step_idle). Equivalence: src/pc/functest/st03_Stg_face_near_obj_step.c. */
+typedef struct { StgSub sub; u8 pad08[4]; StgPos target; } NearpassApproachTail;
+PS1_LAYOUT(NearpassApproachTail, 0x14);
 void Stg_face_near_obj_step(StgRec *rec) {
+    NearpassApproachTail *tail = (NearpassApproachTail *)((u8 *)rec + 0x348); /* PS1-layout */
     StgRec *target; /* the near-object rec->f0C names */
     s32 turn;
-    u8 state;
+    u32 state;

     state = rec->state;
     switch (state) {
@@ -505,8 +508,8 @@
         return;
     }
     target = (StgRec *)func_80036294(rec->f0C);
-    rec->f354 = target->pos;
-    turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&rec->f354, rec->f56, rec->f64); /* +0x56 is read again after the call, as the asm does */
+    tail->target = target->pos;
+    turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(tail->target), rec->f56, rec->f64); /* +0x56 is read again after the call, as the asm does */
     rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
 }
 #else
```

### tail-if-state

Lines off / expected bytes: 14 / 192.

Command: `.venv/bin/python tools/diff.py Stg_face_near_obj_step --unit st03/text_8010CD68 --context 1`

Result (exit 1): `diff: Stg_face_near_obj_step (st03/text_8010CD68): 14 differing lines, size 184 vs 192 bytes (score 915)`

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -487,26 +487,25 @@
  * tail +0x348 in `s1` across the calls, which no form of a pointer local reproduced (the compiler folds it into `s0 + 0x354`). The asm's first word (0x8010D400) is the `nop` that is the
  * delay slot of St03_step_idle's `jr`, and the table entry D_80117110[2] is the address after it (the PC build's table has that address as a second entry of this function: tools/pc/closure.py,
  * R4_ENTRY_ALIASES), so the PS1 build keeps the asm (docs/hard-ptrorder.md, St03_step_idle). Equivalence: src/pc/functest/st03_Stg_face_near_obj_step.c. */
+typedef struct { StgSub sub; u8 pad08[4]; StgPos target; } NearpassApproachTail;
+PS1_LAYOUT(NearpassApproachTail, 0x14);
 void Stg_face_near_obj_step(StgRec *rec) {
+    NearpassApproachTail *tail = (NearpassApproachTail *)((u8 *)rec + 0x348); /* PS1-layout */
     StgRec *target; /* the near-object rec->f0C names */
     s32 turn;
     u8 state;

     state = rec->state;
-    switch (state) {
-    case 0:
+    if (state == 0) {
         rec->state++;
         rec->fAC = 0;
         rec->f64 = 0x20;
-        /* fall through */
-    case 1:
-        break;
-    default:
+    } else if (state != 1) {
         return;
     }
     target = (StgRec *)func_80036294(rec->f0C);
-    rec->f354 = target->pos;
-    turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&rec->f354, rec->f56, rec->f64); /* +0x56 is read again after the call, as the asm does */
+    tail->target = target->pos;
+    turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(tail->target), rec->f56, rec->f64); /* +0x56 is read again after the call, as the asm does */
     rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
 }
 #else
```

### tail-zero-state-last

Lines off / expected bytes: 10 / 192.

Command: `.venv/bin/python tools/diff.py Stg_face_near_obj_step --unit st03/text_8010CD68 --context 1`

Result (exit 1): `diff: Stg_face_near_obj_step (st03/text_8010CD68): 10 differing lines, size 188 vs 192 bytes (score 440)`

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -487,7 +487,10 @@
  * tail +0x348 in `s1` across the calls, which no form of a pointer local reproduced (the compiler folds it into `s0 + 0x354`). The asm's first word (0x8010D400) is the `nop` that is the
  * delay slot of St03_step_idle's `jr`, and the table entry D_80117110[2] is the address after it (the PC build's table has that address as a second entry of this function: tools/pc/closure.py,
  * R4_ENTRY_ALIASES), so the PS1 build keeps the asm (docs/hard-ptrorder.md, St03_step_idle). Equivalence: src/pc/functest/st03_Stg_face_near_obj_step.c. */
+typedef struct { StgSub sub; u8 pad08[4]; StgPos target; } NearpassApproachTail;
+PS1_LAYOUT(NearpassApproachTail, 0x14);
 void Stg_face_near_obj_step(StgRec *rec) {
+    NearpassApproachTail *tail = (NearpassApproachTail *)((u8 *)rec + 0x348); /* PS1-layout */
     StgRec *target; /* the near-object rec->f0C names */
     s32 turn;
     u8 state;
@@ -495,9 +498,9 @@
     state = rec->state;
     switch (state) {
     case 0:
-        rec->state++;
         rec->fAC = 0;
         rec->f64 = 0x20;
+        rec->state++;
         /* fall through */
     case 1:
         break;
@@ -505,8 +508,8 @@
         return;
     }
     target = (StgRec *)func_80036294(rec->f0C);
-    rec->f354 = target->pos;
-    turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&rec->f354, rec->f56, rec->f64); /* +0x56 is read again after the call, as the asm does */
+    tail->target = target->pos;
+    turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(tail->target), rec->f56, rec->f64); /* +0x56 is read again after the call, as the asm does */
     rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
 }
 #else
```

### tail-return-after-heading

Lines off / expected bytes: 2 / 192.

Command: `.venv/bin/python tools/diff.py Stg_face_near_obj_step --unit st03/text_8010CD68 --context 1`

Result (exit 1): `diff: Stg_face_near_obj_step (st03/text_8010CD68): 2 differing lines, size 188 vs 192 bytes (score 105)`

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -487,7 +487,10 @@
  * tail +0x348 in `s1` across the calls, which no form of a pointer local reproduced (the compiler folds it into `s0 + 0x354`). The asm's first word (0x8010D400) is the `nop` that is the
  * delay slot of St03_step_idle's `jr`, and the table entry D_80117110[2] is the address after it (the PC build's table has that address as a second entry of this function: tools/pc/closure.py,
  * R4_ENTRY_ALIASES), so the PS1 build keeps the asm (docs/hard-ptrorder.md, St03_step_idle). Equivalence: src/pc/functest/st03_Stg_face_near_obj_step.c. */
+typedef struct { StgSub sub; u8 pad08[4]; StgPos target; } NearpassApproachTail;
+PS1_LAYOUT(NearpassApproachTail, 0x14);
 void Stg_face_near_obj_step(StgRec *rec) {
+    NearpassApproachTail *tail = (NearpassApproachTail *)((u8 *)rec + 0x348); /* PS1-layout */
     StgRec *target; /* the near-object rec->f0C names */
     s32 turn;
     u8 state;
@@ -505,9 +508,10 @@
         return;
     }
     target = (StgRec *)func_80036294(rec->f0C);
-    rec->f354 = target->pos;
-    turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&rec->f354, rec->f56, rec->f64); /* +0x56 is read again after the call, as the asm does */
-    rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
+    tail->target = target->pos;
+    turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(tail->target), rec->f56, rec->f64); /* +0x56 is read again after the call, as the asm does */
+    rec->f56 = (rec->f56 + turn) & 0xFFF;
+    return;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010CD68", Stg_face_near_obj_step);
```

## Map_draw_queued_tiles (F026)

Baseline (ordinary linked body):

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 2 differing lines (score 210)`

### narrow-input-reproduction

Lines off / expected bytes: 1 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 1 differing line (score 10)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -955,12 +955,14 @@
         u32 p;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
```

### index-bit-slice

Lines off / expected bytes: 22 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 22 differing lines, size 388 vs 380 bytes (score 517)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -955,18 +955,20 @@
         u32 p;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
         if ((s8)tile < 0) {
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            rec = PS1_P(u8, D_80139F04[(w >> 1) & 0x3E]);
         } else {
             rec = MEMMAP_PTR(STAGE_STG);
         }
```

### index-unsigned-local

Lines off / expected bytes: 1 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 1 differing line (score 10)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -953,20 +953,24 @@
         s32 out[3];
         u8 *rec;
         u32 p;
+        u32 table_index;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
         if ((s8)tile < 0) {
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            table_index = ((w << 1) & 0xF8) >> 2;
+            rec = PS1_P(u8, D_80139F04[table_index]);
         } else {
             rec = MEMMAP_PTR(STAGE_STG);
         }
```

### index-byte-local

Lines off / expected bytes: 1 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 1 differing line (score 10)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -953,20 +953,24 @@
         s32 out[3];
         u8 *rec;
         u32 p;
+        u8 table_index;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
         if ((s8)tile < 0) {
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            table_index = ((w << 1) & 0xF8) >> 2;
+            rec = PS1_P(u8, D_80139F04[table_index]);
         } else {
             rec = MEMMAP_PTR(STAGE_STG);
         }
```

### index-byte-bit-slice

Lines off / expected bytes: 1 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 1 differing line (score 10)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -953,20 +953,24 @@
         s32 out[3];
         u8 *rec;
         u32 p;
+        u8 table_index;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
         if ((s8)tile < 0) {
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            table_index = (w >> 1) & 0x3E;
+            rec = PS1_P(u8, D_80139F04[table_index]);
         } else {
             rec = MEMMAP_PTR(STAGE_STG);
         }
```

### flags-from-input

Lines off / expected bytes: 6 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 6 differing lines (score 475)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -955,17 +955,19 @@
         u32 p;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
-        if ((s8)tile < 0) {
+        if (tile_word & 0x80) {
             rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
         } else {
             rec = MEMMAP_PTR(STAGE_STG);
```

### flags-from-wide

Lines off / expected bytes: 24 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 24 differing lines, size 388 vs 380 bytes (score 967)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -955,17 +955,19 @@
         u32 p;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
-        if ((s8)tile < 0) {
+        if (tile & 0x80) {
             rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
         } else {
             rec = MEMMAP_PTR(STAGE_STG);
```

### tile-before-draw

Lines off / expected bytes: 6 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 6 differing lines, size 384 vs 380 bytes (score 380)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -955,17 +955,18 @@
         u32 p;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
-        if ((s8)tile < 0) {
+        if ((s8)tile_word < 0) {
             rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
         } else {
             rec = MEMMAP_PTR(STAGE_STG);
@@ -975,6 +976,7 @@
         z = out[2];
         fog[2] = (u32)Fog_depth_factors[(z / 0x200) & 0x1F] << 16; /* the fog word, scratchpad 0x138 */
         gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x1C)));
+        tile = tile_word;
         Tile_draw_subdivided(PS1_P(u8, p) + 8, &v, tile);
         gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x30)));
     }
```

### index-from-tile

Lines off / expected bytes: 2 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 2 differing lines (score 15)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -955,18 +955,20 @@
         u32 p;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
         if ((s8)tile < 0) {
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            rec = PS1_P(u8, D_80139F04[((tile << 1) & 0xF8) >> 2]);
         } else {
             rec = MEMMAP_PTR(STAGE_STG);
         }
```

### index-from-input

Lines off / expected bytes: 2 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 2 differing lines (score 15)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -955,18 +955,20 @@
         u32 p;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
         if ((s8)tile < 0) {
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            rec = PS1_P(u8, D_80139F04[((tile_word << 1) & 0xF8) >> 2]);
         } else {
             rec = MEMMAP_PTR(STAGE_STG);
         }
```

### separate-stage-branches

Lines off / expected bytes: 9 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 9 differing lines, size 376 vs 380 bytes (score 580)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -955,20 +955,22 @@
         u32 p;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
-        if ((s8)tile < 0) {
+        if ((s8)tile >= 0) {
+            rec = MEMMAP_PTR(STAGE_STG);
+        } else {
             rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
-        } else {
-            rec = MEMMAP_PTR(STAGE_STG);
         }
         p = *(u32 *)(rec + 0x18); /* PS1-layout */
         gte_swc2_mac(out);
```

### unsigned-loop-count

Lines off / expected bytes: 1 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 1 differing line (score 10)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -947,7 +947,7 @@
     u32 *fog = MEMMAP_PTR(SCRATCHPAD(0x130));
     u32 *queue = D_800BBE50;

-    for (i = 0; i < n; i++) {
+    for (i = 0; n > i; ++i) {
         u32 w = queue[i];
         SVECTOR v;
         s32 out[3];
@@ -955,12 +955,14 @@
         u32 p;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
```

### index-first-pointer-add

Lines off / expected bytes: 1 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 1 differing line (score 10)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -955,18 +955,20 @@
         u32 p;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
         if ((s8)tile < 0) {
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            rec = PS1_P(u8, *(((w << 1) & 0xF8) / 4 + D_80139F04));
         } else {
             rec = MEMMAP_PTR(STAGE_STG);
         }
```

### index-first-subscript

Lines off / expected bytes: 1 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 1 differing line (score 10)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -955,18 +955,20 @@
         u32 p;
         s32 z;
         u32 tile;
+        u16 tile_word;

         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w & 0xFFFF;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
         if ((s8)tile < 0) {
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            rec = PS1_P(u8, (((w << 1) & 0xF8) >> 2)[D_80139F04]);
         } else {
             rec = MEMMAP_PTR(STAGE_STG);
         }
```

### wide-lowword-cast

Lines off / expected bytes: 22 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 22 differing lines, size 388 vs 380 bytes (score 517)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -959,8 +959,8 @@
         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile = (u16)(w & 0xFFFF);
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
```

### wide-lowword-shifts

Lines off / expected bytes: 1 / 380.

Command: `.venv/bin/python tools/diff.py Map_draw_queued_tiles --unit main/game_800203A8 --context 1`

Result (exit 1): `diff: Map_draw_queued_tiles (main/game_800203A8): 1 differing line (score 10)`

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -959,8 +959,8 @@
         v.vx = ((w >> 24) << 9) - 0x7F00;
         v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
         v.vy = -((u32)(w & 0x1F00) >> 1);
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile = (w << 16) >> 16;
+        PS1_RESIDUE(v.pad);
         gte_lwc2(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
```

## Stg_route_check_entry (F151)

Baseline (ordinary linked body):

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st05/stage_objects): 5 differing lines (score 75)`

### typed-waypoint

Lines off / expected bytes: 5 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st05/stage_objects): 5 differing lines (score 75)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -4298,6 +4298,8 @@
  * Mask 0xE0 equal to 0x40 selects the next entry and returns 0; a reached entry returns 1.
  * FUNCTIONAL: 10 differing lines (score 100): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -4324,8 +4326,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->f12 = cell_offset_sum;
         if (sub->dir < 2) {
```

### corner-reproduction

Lines off / expected bytes: 3 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st05/stage_objects): 3 differing lines (score 15)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -4298,6 +4298,8 @@
  * Mask 0xE0 equal to 0x40 selects the next entry and returns 0; a reached entry returns 1.
  * FUNCTIONAL: 10 differing lines (score 100): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -4324,8 +4326,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->f12 = cell_offset_sum;
         if (sub->dir < 2) {
@@ -4334,8 +4336,9 @@
         sub->f16 = cell_x - 0x40;
         sub->f18 = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
             sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
```

### corner-byte-result

Lines off / expected bytes: 3 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st05/stage_objects): 3 differing lines (score 15)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -4298,6 +4298,8 @@
  * Mask 0xE0 equal to 0x40 selects the next entry and returns 0; a reached entry returns 1.
  * FUNCTIONAL: 10 differing lines (score 100): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -4306,7 +4308,7 @@
     s16 cell_z;
     s16 cell_x;
     s32 cell_offset_sum;
-    s32 at_corner;
+    u8 at_corner;
     s32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */

     if ((sub->flags & 0xE0) == 0x40) {
@@ -4324,8 +4326,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->f12 = cell_offset_sum;
         if (sub->dir < 2) {
@@ -4334,8 +4336,9 @@
         sub->f16 = cell_x - 0x40;
         sub->f18 = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
             sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
```

### corner-wide-cells

Lines off / expected bytes: 35 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st05/stage_objects): 35 differing lines, size 452 vs 456 bytes (score 1255)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -4298,13 +4298,15 @@
  * Mask 0xE0 equal to 0x40 selects the next entry and returns 0; a reached entry returns 1.
  * FUNCTIONAL: 10 differing lines (score 100): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
     u8 direction;
     u8 turn_bit;
-    s16 cell_z;
-    s16 cell_x;
+    s32 cell_z;
+    s32 cell_x;
     s32 cell_offset_sum;
     s32 at_corner;
     s32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */
@@ -4324,8 +4326,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->f12 = cell_offset_sum;
         if (sub->dir < 2) {
@@ -4334,8 +4336,9 @@
         sub->f16 = cell_x - 0x40;
         sub->f18 = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
             sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
```

### corner-direction-local

Lines off / expected bytes: 25 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st05/stage_objects): 25 differing lines, size 452 vs 456 bytes (score 425)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -4298,6 +4298,8 @@
  * Mask 0xE0 equal to 0x40 selects the next entry and returns 0; a reached entry returns 1.
  * FUNCTIONAL: 10 differing lines (score 100): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -4324,8 +4326,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->f12 = cell_offset_sum;
         if (sub->dir < 2) {
@@ -4333,11 +4335,12 @@
         }
         sub->f16 = cell_x - 0x40;
         sub->f18 = cell_z - 0x40;
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+        if (direction & 1) {
+            step = ((direction >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((turn_bit + ((direction >> 1) & 1)) & 1) * 2) - 1;
         }
         sub->f16 = (u32)(s32)sub->f16 << 9;
         sub->f18 = (u32)(s32)sub->f18 << 9;
```

### corner-indexed-record

Lines off / expected bytes: 3 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st05/stage_objects): 3 differing lines (score 15)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -4298,6 +4298,8 @@
  * Mask 0xE0 equal to 0x40 selects the next entry and returns 0; a reached entry returns 1.
  * FUNCTIONAL: 10 differing lines (score 100): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -4324,8 +4326,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl)[sub->idx].x && cell_z == PS1_P(NearpassWaypoint, sub->tbl)[sub->idx].z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl)[sub->idx].flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->f12 = cell_offset_sum;
         if (sub->dir < 2) {
@@ -4334,8 +4336,9 @@
         sub->f16 = cell_x - 0x40;
         sub->f18 = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
             sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
```

### corner-direct-result

Lines off / expected bytes: 14 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st05/stage_objects): 14 differing lines, size 448 vs 456 bytes (score 260)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -4298,6 +4298,8 @@
  * Mask 0xE0 equal to 0x40 selects the next entry and returns 0; a reached entry returns 1.
  * FUNCTIONAL: 10 differing lines (score 100): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -4324,8 +4326,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->f12 = cell_offset_sum;
         if (sub->dir < 2) {
@@ -4334,8 +4336,9 @@
         sub->f16 = cell_x - 0x40;
         sub->f18 = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
             sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
@@ -4346,7 +4349,7 @@
         } else {
             sub->turn = (sub->dir + 1) & 3;
         }
-        at_corner = 1;
+        return 1;
     }
     return at_corner;
 }
```

### corner-unsigned-step

Lines off / expected bytes: 3 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st05/stage_objects): 3 differing lines (score 15)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -4298,6 +4298,8 @@
  * Mask 0xE0 equal to 0x40 selects the next entry and returns 0; a reached entry returns 1.
  * FUNCTIONAL: 10 differing lines (score 100): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -4307,7 +4309,7 @@
     s16 cell_x;
     s32 cell_offset_sum;
     s32 at_corner;
-    s32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */
+    u32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */

     if ((sub->flags & 0xE0) == 0x40) {
         Stg_cell_select_next(obj);
@@ -4324,8 +4326,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->f12 = cell_offset_sum;
         if (sub->dir < 2) {
@@ -4334,8 +4336,9 @@
         sub->f16 = cell_x - 0x40;
         sub->f18 = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
             sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
```

## Stg_route_check_entry (F159)

Baseline (ordinary linked body):

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st06/flyers_and_routes): 5 differing lines (score 75)`

### typed-waypoint

Lines off / expected bytes: 5 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st06/flyers_and_routes): 5 differing lines (score 75)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -2509,6 +2509,8 @@
  * FUNCTIONAL; equivalence test: src/pc/functest/st05_Stg_route_check_entry.c. The st05 copy's C, ported unchanged: 6 differing lines
  * (score 80): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -2535,8 +2537,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->blend = cell_offset_sum;
         if (sub->dir < 2) {
```

### corner-reproduction

Lines off / expected bytes: 3 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st06/flyers_and_routes): 3 differing lines (score 15)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -2509,6 +2509,8 @@
  * FUNCTIONAL; equivalence test: src/pc/functest/st05_Stg_route_check_entry.c. The st05 copy's C, ported unchanged: 6 differing lines
  * (score 80): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -2535,8 +2537,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->blend = cell_offset_sum;
         if (sub->dir < 2) {
@@ -2545,8 +2547,9 @@
         sub->edge_x = cell_x - 0x40;
         sub->edge_z = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
             sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
```

### corner-byte-result

Lines off / expected bytes: 3 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st06/flyers_and_routes): 3 differing lines (score 15)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -2509,6 +2509,8 @@
  * FUNCTIONAL; equivalence test: src/pc/functest/st05_Stg_route_check_entry.c. The st05 copy's C, ported unchanged: 6 differing lines
  * (score 80): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -2517,7 +2519,7 @@
     s16 cell_z;
     s16 cell_x;
     s32 cell_offset_sum;
-    s32 at_corner;
+    u8 at_corner;
     s32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */

     if ((sub->flags & 0xE0) == 0x40) {
@@ -2535,8 +2537,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->blend = cell_offset_sum;
         if (sub->dir < 2) {
@@ -2545,8 +2547,9 @@
         sub->edge_x = cell_x - 0x40;
         sub->edge_z = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
             sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
```

### corner-wide-cells

Lines off / expected bytes: 35 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st06/flyers_and_routes): 35 differing lines, size 452 vs 456 bytes (score 1255)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -2509,13 +2509,15 @@
  * FUNCTIONAL; equivalence test: src/pc/functest/st05_Stg_route_check_entry.c. The st05 copy's C, ported unchanged: 6 differing lines
  * (score 80): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
     u8 direction;
     u8 turn_bit;
-    s16 cell_z;
-    s16 cell_x;
+    s32 cell_z;
+    s32 cell_x;
     s32 cell_offset_sum;
     s32 at_corner;
     s32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */
@@ -2535,8 +2537,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->blend = cell_offset_sum;
         if (sub->dir < 2) {
@@ -2545,8 +2547,9 @@
         sub->edge_x = cell_x - 0x40;
         sub->edge_z = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
             sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
```

### corner-direction-local

Lines off / expected bytes: 25 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st06/flyers_and_routes): 25 differing lines, size 452 vs 456 bytes (score 425)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -2509,6 +2509,8 @@
  * FUNCTIONAL; equivalence test: src/pc/functest/st05_Stg_route_check_entry.c. The st05 copy's C, ported unchanged: 6 differing lines
  * (score 80): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -2535,8 +2537,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->blend = cell_offset_sum;
         if (sub->dir < 2) {
@@ -2544,11 +2546,12 @@
         }
         sub->edge_x = cell_x - 0x40;
         sub->edge_z = cell_z - 0x40;
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+        if (direction & 1) {
+            step = ((direction >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += (((turn_bit + ((direction >> 1) & 1)) & 1) * 2) - 1;
         }
         sub->edge_x = (u32)(s32)sub->edge_x << 9;
         sub->edge_z = (u32)(s32)sub->edge_z << 9;
```

### corner-indexed-record

Lines off / expected bytes: 3 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st06/flyers_and_routes): 3 differing lines (score 15)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -2509,6 +2509,8 @@
  * FUNCTIONAL; equivalence test: src/pc/functest/st05_Stg_route_check_entry.c. The st05 copy's C, ported unchanged: 6 differing lines
  * (score 80): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -2535,8 +2537,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl)[sub->idx].x && cell_z == PS1_P(NearpassWaypoint, sub->tbl)[sub->idx].z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl)[sub->idx].flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->blend = cell_offset_sum;
         if (sub->dir < 2) {
@@ -2545,8 +2547,9 @@
         sub->edge_x = cell_x - 0x40;
         sub->edge_z = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
             sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
```

### corner-direct-result

Lines off / expected bytes: 14 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st06/flyers_and_routes): 14 differing lines, size 448 vs 456 bytes (score 260)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -2509,6 +2509,8 @@
  * FUNCTIONAL; equivalence test: src/pc/functest/st05_Stg_route_check_entry.c. The st05 copy's C, ported unchanged: 6 differing lines
  * (score 80): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -2535,8 +2537,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->blend = cell_offset_sum;
         if (sub->dir < 2) {
@@ -2545,8 +2547,9 @@
         sub->edge_x = cell_x - 0x40;
         sub->edge_z = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
             sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
@@ -2557,7 +2560,7 @@
         } else {
             sub->turn = (sub->dir + 1) & 3;
         }
-        at_corner = 1;
+        return 1;
     }
     return at_corner;
 }
```

### corner-unsigned-step

Lines off / expected bytes: 3 / 456.

Command: `.venv/bin/python tools/diff.py Stg_route_check_entry --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: Stg_route_check_entry (st06/flyers_and_routes): 3 differing lines (score 15)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -2509,6 +2509,8 @@
  * FUNCTIONAL; equivalence test: src/pc/functest/st05_Stg_route_check_entry.c. The st05 copy's C, ported unchanged: 6 differing lines
  * (score 80): the asm reloads sub->dir into v1, this C into a0 (docs/hard/hard-m7-regperm2.md). */
 #ifdef NON_MATCHING
+typedef struct { u8 x, z, flags, reserved[5]; } NearpassWaypoint;
+PS1_LAYOUT(NearpassWaypoint, 8);
 s32 Stg_route_check_entry(u8 *record_bytes) {
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
@@ -2518,7 +2520,7 @@
     s16 cell_x;
     s32 cell_offset_sum;
     s32 at_corner;
-    s32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */
+    u32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */

     if ((sub->flags & 0xE0) == 0x40) {
         Stg_cell_select_next(obj);
@@ -2535,8 +2537,8 @@
     } else if (direction == 1) {
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->x && cell_z == PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->z) {
+        turn_bit = (PS1_P(NearpassWaypoint, sub->tbl + sub->idx * sizeof(NearpassWaypoint))->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->blend = cell_offset_sum;
         if (sub->dir < 2) {
@@ -2545,8 +2547,9 @@
         sub->edge_x = cell_x - 0x40;
         sub->edge_z = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 0x41;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
         } else {
             sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
```

## Stg_jump_toward_player_step (F171)

Baseline (ordinary linked body):

Command: `.venv/bin/python tools/diff.py Stg_jump_toward_player_step --unit st09/slam_and_throwables --context 1`

Result (exit 1): `diff: Stg_jump_toward_player_step (st09/slam_and_throwables): 3 differing lines (score 65)`

### x-owner-reproduction

Lines off / expected bytes: 1 / 836.

Command: `.venv/bin/python tools/diff.py Stg_jump_toward_player_step --unit st09/slam_and_throwables --context 1`

Result (exit 1): `diff: Stg_jump_toward_player_step (st09/slam_and_throwables): 1 differing line (score 10)`

```diff
--- a/src/ovl/st09/slam_and_throwables.c
+++ b/src/ovl/st09/slam_and_throwables.c
@@ -1704,7 +1704,8 @@

 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
     StgFx *mypos;
     u16 rot;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -1714,20 +1715,20 @@
     case 0:
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        actorpos = &rec->pos; /* PS1-layout: pos and the words after it */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
+        plpos = &pl->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
         } else {
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
+        rec->f44 = (pl->pos.x - actorpos->x) / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
         pl->pos = D_8011E9A0;
         pl->fix = D_8011E9A8;
```

### both-coordinate-owners

Lines off / expected bytes: 2 / 836.

Command: `.venv/bin/python tools/diff.py Stg_jump_toward_player_step --unit st09/slam_and_throwables --context 1`

Result (exit 1): `diff: Stg_jump_toward_player_step (st09/slam_and_throwables): 2 differing lines (score 20)`

```diff
--- a/src/ovl/st09/slam_and_throwables.c
+++ b/src/ovl/st09/slam_and_throwables.c
@@ -1704,7 +1704,8 @@

 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
     StgFx *mypos;
     u16 rot;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -1714,21 +1715,21 @@
     case 0:
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        actorpos = &rec->pos; /* PS1-layout: pos and the words after it */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
+        plpos = &pl->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
         } else {
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
-        rec->f48 = (pl->pos.z - rec->pos.z) / 32;
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
+        rec->f44 = (pl->pos.x - actorpos->x) / 32;
+        rec->f48 = (pl->pos.z - actorpos->z) / 32;
         pl->pos = D_8011E9A0;
         pl->fix = D_8011E9A8;
         pl->rot.y = rot;
```

### player-coordinate-owner

Lines off / expected bytes: 2 / 836.

Command: `.venv/bin/python tools/diff.py Stg_jump_toward_player_step --unit st09/slam_and_throwables --context 1`

Result (exit 1): `diff: Stg_jump_toward_player_step (st09/slam_and_throwables): 2 differing lines (score 20)`

```diff
--- a/src/ovl/st09/slam_and_throwables.c
+++ b/src/ovl/st09/slam_and_throwables.c
@@ -1704,7 +1704,8 @@

 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
     StgFx *mypos;
     u16 rot;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -1714,20 +1715,20 @@
     case 0:
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        actorpos = &rec->pos; /* PS1-layout: pos and the words after it */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
+        plpos = &pl->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
         } else {
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
+        rec->f44 = (plpos->x - actorpos->x) / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
         pl->pos = D_8011E9A0;
         pl->fix = D_8011E9A8;
```

### heading-wide

Lines off / expected bytes: 2 / 836.

Command: `.venv/bin/python tools/diff.py Stg_jump_toward_player_step --unit st09/slam_and_throwables --context 1`

Result (exit 1): `diff: Stg_jump_toward_player_step (st09/slam_and_throwables): 2 differing lines (score 210)`

```diff
--- a/src/ovl/st09/slam_and_throwables.c
+++ b/src/ovl/st09/slam_and_throwables.c
@@ -1704,9 +1704,10 @@

 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
     StgFx *mypos;
-    u16 rot;
+    u32 rot;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     s32 t;

@@ -1714,20 +1715,20 @@
     case 0:
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        actorpos = &rec->pos; /* PS1-layout: pos and the words after it */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
+        plpos = &pl->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
         } else {
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
+        rec->f44 = (pl->pos.x - actorpos->x) / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
         pl->pos = D_8011E9A0;
         pl->fix = D_8011E9A8;
```

### position-owner-order

Lines off / expected bytes: 1 / 836.

Command: `.venv/bin/python tools/diff.py Stg_jump_toward_player_step --unit st09/slam_and_throwables --context 1`

Result (exit 1): `diff: Stg_jump_toward_player_step (st09/slam_and_throwables): 1 differing line (score 10)`

```diff
--- a/src/ovl/st09/slam_and_throwables.c
+++ b/src/ovl/st09/slam_and_throwables.c
@@ -1704,7 +1704,8 @@

 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
+    StgPos *actorpos;
+    StgPos *plpos;
     StgFx *mypos;
     u16 rot;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -1714,20 +1715,20 @@
     case 0:
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        actorpos = &rec->pos; /* PS1-layout: pos and the words after it */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
+        plpos = &pl->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
         } else {
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
+        rec->f44 = (pl->pos.x - actorpos->x) / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
         pl->pos = D_8011E9A0;
         pl->fix = D_8011E9A8;
```

### fixed-snapshot-before-position

Lines off / expected bytes: 47 / 836.

Command: `.venv/bin/python tools/diff.py Stg_jump_toward_player_step --unit st09/slam_and_throwables --context 1`

Result (exit 1): `diff: Stg_jump_toward_player_step (st09/slam_and_throwables): 47 differing lines, size 884 vs 836 bytes (score 2235)`

```diff
--- a/src/ovl/st09/slam_and_throwables.c
+++ b/src/ovl/st09/slam_and_throwables.c
@@ -1704,7 +1704,8 @@

 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
     StgFx *mypos;
     u16 rot;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -1713,21 +1714,22 @@
     switch (rec->state) {
     case 0:
         rec->state = 1;
+        D_8011E9A8 = pl->fix;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        actorpos = &rec->pos; /* PS1-layout: pos and the words after it */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
+        plpos = &pl->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
         } else {
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
+        rec->f44 = (pl->pos.x - actorpos->x) / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
         pl->pos = D_8011E9A0;
         pl->fix = D_8011E9A8;
```

### volatile-record-x

Lines off / expected bytes: 43 / 836.

Command: `.venv/bin/python tools/diff.py Stg_jump_toward_player_step --unit st09/slam_and_throwables --context 1`

Result (exit 1): `diff: Stg_jump_toward_player_step (st09/slam_and_throwables): 43 differing lines, size 840 vs 836 bytes (score 731)`

```diff
--- a/src/ovl/st09/slam_and_throwables.c
+++ b/src/ovl/st09/slam_and_throwables.c
@@ -1704,7 +1704,8 @@

 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
     StgFx *mypos;
     u16 rot;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -1714,20 +1715,20 @@
     case 0:
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        actorpos = &rec->pos; /* PS1-layout: pos and the words after it */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
+        plpos = &pl->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
         } else {
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
+        rec->f44 = (pl->pos.x - ((volatile StgRec *)rec)->pos.x) / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
         pl->pos = D_8011E9A0;
         pl->fix = D_8011E9A8;
```

### volatile-position-x

Lines off / expected bytes: 43 / 836.

Command: `.venv/bin/python tools/diff.py Stg_jump_toward_player_step --unit st09/slam_and_throwables --context 1`

Result (exit 1): `diff: Stg_jump_toward_player_step (st09/slam_and_throwables): 43 differing lines, size 840 vs 836 bytes (score 731)`

```diff
--- a/src/ovl/st09/slam_and_throwables.c
+++ b/src/ovl/st09/slam_and_throwables.c
@@ -1704,7 +1704,8 @@

 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
     StgFx *mypos;
     u16 rot;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -1714,20 +1715,20 @@
     case 0:
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        actorpos = &rec->pos; /* PS1-layout: pos and the words after it */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
+        plpos = &pl->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
         } else {
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
+        rec->f44 = (pl->pos.x - ((volatile StgPos *)&rec->pos)->x) / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
         pl->pos = D_8011E9A0;
         pl->fix = D_8011E9A8;
```

### volatile-player-x

Lines off / expected bytes: 43 / 836.

Command: `.venv/bin/python tools/diff.py Stg_jump_toward_player_step --unit st09/slam_and_throwables --context 1`

Result (exit 1): `diff: Stg_jump_toward_player_step (st09/slam_and_throwables): 43 differing lines, size 840 vs 836 bytes (score 726)`

```diff
--- a/src/ovl/st09/slam_and_throwables.c
+++ b/src/ovl/st09/slam_and_throwables.c
@@ -1704,7 +1704,8 @@

 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
     StgFx *mypos;
     u16 rot;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -1714,20 +1715,20 @@
     case 0:
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        actorpos = &rec->pos; /* PS1-layout: pos and the words after it */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
+        plpos = &pl->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
         } else {
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
+        rec->f44 = (((volatile PL_WORK *)pl)->pos.x - rec->pos.x) / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
         pl->pos = D_8011E9A0;
         pl->fix = D_8011E9A8;
```

### coordinate-difference-local

Lines off / expected bytes: 35 / 836.

Command: `.venv/bin/python tools/diff.py Stg_jump_toward_player_step --unit st09/slam_and_throwables --context 1`

Result (exit 1): `diff: Stg_jump_toward_player_step (st09/slam_and_throwables): 35 differing lines (score 196)`

```diff
--- a/src/ovl/st09/slam_and_throwables.c
+++ b/src/ovl/st09/slam_and_throwables.c
@@ -1704,30 +1704,33 @@

 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
     StgFx *mypos;
     u16 rot;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     s32 t;
+    s32 dx;

     switch (rec->state) {
     case 0:
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        actorpos = &rec->pos; /* PS1-layout: pos and the words after it */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
+        plpos = &pl->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
         } else {
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
+        dx = pl->pos.x - rec->pos.x;
+        rec->f44 = dx / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
         pl->pos = D_8011E9A0;
         pl->fix = D_8011E9A8;
```

### coordinate-reverse-subtract

Lines off / expected bytes: 42 / 836.

Command: `.venv/bin/python tools/diff.py Stg_jump_toward_player_step --unit st09/slam_and_throwables --context 1`

Result (exit 1): `diff: Stg_jump_toward_player_step (st09/slam_and_throwables): 42 differing lines, size 840 vs 836 bytes (score 521)`

```diff
--- a/src/ovl/st09/slam_and_throwables.c
+++ b/src/ovl/st09/slam_and_throwables.c
@@ -1704,7 +1704,8 @@

 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
     StgFx *mypos;
     u16 rot;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -1714,20 +1715,20 @@
     case 0:
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        actorpos = &rec->pos; /* PS1-layout: pos and the words after it */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
+        plpos = &pl->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
         } else {
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
+        rec->f44 = -((rec->pos.x - pl->pos.x) / 32);
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
         pl->pos = D_8011E9A0;
         pl->fix = D_8011E9A8;
```

## St06_step_damage_and_death_fx (F160)

Baseline (ordinary linked body):

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 4 differing lines, size 756 vs 760 bytes (score 310)`

### wide-sign-sample

Lines off / expected bytes: 34 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 34 differing lines, size 752 vs 760 bytes (score 945)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3637,7 +3637,7 @@
     s32 vec[4];
     s16 off[4];
     s32 low24;
-    s16 rnd;
+    s32 rnd;
     StgFx *fx;
     u32 hit = sub->hit;

@@ -3665,7 +3665,7 @@
         if (rec->f0C % 5 == 0) {
             fx = (StgFx *)func_80031618();
             if (fx != NULL) {
-                rnd = rand();
+                rnd = (s16)rand();
                 fx->kind = 5;
                 fx->f2 = 0x80;
                 fx->f3 = 0x41;
```

### signed-z-sample

Lines off / expected bytes: 4 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 4 differing lines, size 756 vs 760 bytes (score 310)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3638,6 +3638,7 @@
     s16 off[4];
     s32 low24;
     s16 rnd;
+    s16 z_sample;
     StgFx *fx;
     u32 hit = sub->hit;

@@ -3677,7 +3678,8 @@
                 } else {
                     off[0] = off[0] - ((rnd >> 2) & 0xF);
                 }
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                z_sample = rnd >> 6;
+                off[2] = off[2] + (z_sample & 0xF);
                 fx->f38.x = rec->pos.x + off[0];
                 fx->f38.z = rec->pos.z + off[2];
                 fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
```

### bounded-z-copy

Lines off / expected bytes: 4 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 4 differing lines, size 756 vs 760 bytes (score 310)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3638,6 +3638,7 @@
     s16 off[4];
     s32 low24;
     s16 rnd;
+    s16 z_sample;
     StgFx *fx;
     u32 hit = sub->hit;

@@ -3677,7 +3678,8 @@
                 } else {
                     off[0] = off[0] - ((rnd >> 2) & 0xF);
                 }
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                z_sample = rnd;
+                off[2] = off[2] + ((z_sample >> 6) & 0xF);
                 fx->f38.x = rec->pos.x + off[0];
                 fx->f38.z = rec->pos.z + off[2];
                 fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
```

### unsigned-z-mask

Lines off / expected bytes: 5 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 5 differing lines, size 756 vs 760 bytes (score 510)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3677,7 +3677,7 @@
                 } else {
                     off[0] = off[0] - ((rnd >> 2) & 0xF);
                 }
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (((u16)rnd & 0x3C0) >> 6);
                 fx->f38.x = rec->pos.x + off[0];
                 fx->f38.z = rec->pos.z + off[2];
                 fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
```

### signed-division-z

Lines off / expected bytes: 14 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 14 differing lines, size 788 vs 760 bytes (score 945)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3677,7 +3677,7 @@
                 } else {
                     off[0] = off[0] - ((rnd >> 2) & 0xF);
                 }
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + ((rnd >= 0 ? rnd / 64 : (rnd - 63) / 64) & 0xF);
                 fx->f38.x = rec->pos.x + off[0];
                 fx->f38.z = rec->pos.z + off[2];
                 fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
```

### offset-member-update

Lines off / expected bytes: 4 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 4 differing lines, size 756 vs 760 bytes (score 310)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3677,7 +3677,7 @@
                 } else {
                     off[0] = off[0] - ((rnd >> 2) & 0xF);
                 }
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] += (rnd >> 6) & 0xF;
                 fx->f38.x = rec->pos.x + off[0];
                 fx->f38.z = rec->pos.z + off[2];
                 fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
```

### wide-return-value

Lines off / expected bytes: 65 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 65 differing lines, size 740 vs 760 bytes (score 1012)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3637,7 +3637,7 @@
     s32 vec[4];
     s16 off[4];
     s32 low24;
-    s16 rnd;
+    s32 rnd;
     StgFx *fx;
     u32 hit = sub->hit;

```

### wide-narrow-at-z

Lines off / expected bytes: 65 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 65 differing lines, size 740 vs 760 bytes (score 1202)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3637,7 +3637,7 @@
     s32 vec[4];
     s16 off[4];
     s32 low24;
-    s16 rnd;
+    s32 rnd;
     StgFx *fx;
     u32 hit = sub->hit;

@@ -3677,7 +3677,7 @@
                 } else {
                     off[0] = off[0] - ((rnd >> 2) & 0xF);
                 }
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (((s16)rnd >> 6) & 0xF);
                 fx->f38.x = rec->pos.x + off[0];
                 fx->f38.z = rec->pos.z + off[2];
                 fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
```

### wide-unsigned-x

Lines off / expected bytes: 65 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 65 differing lines, size 740 vs 760 bytes (score 817)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3637,7 +3637,7 @@
     s32 vec[4];
     s16 off[4];
     s32 low24;
-    s16 rnd;
+    s32 rnd;
     StgFx *fx;
     u32 hit = sub->hit;

@@ -3673,9 +3673,9 @@
                 Offset_rotate_y(vec, rec->f56, -0x2000, 0, 0);
                 func_80030150(vec, off);
                 if (!(rnd & 1)) {
-                    off[0] = off[0] + ((rnd >> 2) & 0xF);
+                    off[0] = off[0] + (((u32)rnd >> 2) & 0xF);
                 } else {
-                    off[0] = off[0] - ((rnd >> 2) & 0xF);
+                    off[0] = off[0] - (((u32)rnd >> 2) & 0xF);
                 }
                 off[2] = off[2] + ((rnd >> 6) & 0xF);
                 fx->f38.x = rec->pos.x + off[0];
```

### wide-sign-z-mask

Lines off / expected bytes: 65 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 65 differing lines, size 740 vs 760 bytes (score 1202)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3637,7 +3637,7 @@
     s32 vec[4];
     s16 off[4];
     s32 low24;
-    s16 rnd;
+    s32 rnd;
     StgFx *fx;
     u32 hit = sub->hit;

@@ -3677,7 +3677,7 @@
                 } else {
                     off[0] = off[0] - ((rnd >> 2) & 0xF);
                 }
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (((s32)(s16)rnd >> 6) & 0xF);
                 fx->f38.x = rec->pos.x + off[0];
                 fx->f38.z = rec->pos.z + off[2];
                 fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
```

### wide-narrow-z-local

Lines off / expected bytes: 65 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 65 differing lines, size 740 vs 760 bytes (score 1202)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3637,7 +3637,8 @@
     s32 vec[4];
     s16 off[4];
     s32 low24;
-    s16 rnd;
+    s32 rnd;
+    s16 z_sample;
     StgFx *fx;
     u32 hit = sub->hit;

@@ -3677,7 +3678,8 @@
                 } else {
                     off[0] = off[0] - ((rnd >> 2) & 0xF);
                 }
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                z_sample = rnd;
+                off[2] = off[2] + ((z_sample >> 6) & 0xF);
                 fx->f38.x = rec->pos.x + off[0];
                 fx->f38.z = rec->pos.z + off[2];
                 fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
```

### wide-narrow-xz

Lines off / expected bytes: 65 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 65 differing lines, size 740 vs 760 bytes (score 1007)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3637,7 +3637,7 @@
     s32 vec[4];
     s16 off[4];
     s32 low24;
-    s16 rnd;
+    s32 rnd;
     StgFx *fx;
     u32 hit = sub->hit;

@@ -3673,11 +3673,11 @@
                 Offset_rotate_y(vec, rec->f56, -0x2000, 0, 0);
                 func_80030150(vec, off);
                 if (!(rnd & 1)) {
-                    off[0] = off[0] + ((rnd >> 2) & 0xF);
+                    off[0] = off[0] + (((s16)rnd >> 2) & 0xF);
                 } else {
-                    off[0] = off[0] - ((rnd >> 2) & 0xF);
+                    off[0] = off[0] - (((s16)rnd >> 2) & 0xF);
                 }
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (((s16)rnd >> 6) & 0xF);
                 fx->f38.x = rec->pos.x + off[0];
                 fx->f38.z = rec->pos.z + off[2];
                 fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
```

### unsigned-return-narrow-z

Lines off / expected bytes: 65 / 760.

Command: `.venv/bin/python tools/diff.py St06_step_damage_and_death_fx --unit st06/flyers_and_routes --context 1`

Result (exit 1): `diff: St06_step_damage_and_death_fx (st06/flyers_and_routes): 65 differing lines, size 740 vs 760 bytes (score 1007)`

```diff
--- a/src/ovl/st06/flyers_and_routes.c
+++ b/src/ovl/st06/flyers_and_routes.c
@@ -3637,7 +3637,7 @@
     s32 vec[4];
     s16 off[4];
     s32 low24;
-    s16 rnd;
+    u32 rnd;
     StgFx *fx;
     u32 hit = sub->hit;

@@ -3677,7 +3677,7 @@
                 } else {
                     off[0] = off[0] - ((rnd >> 2) & 0xF);
                 }
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (((s16)rnd >> 6) & 0xF);
                 fx->f38.x = rec->pos.x + off[0];
                 fx->f38.z = rec->pos.z + off[2];
                 fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
```
## Stg_landing_sequence_step (F148)

Baseline (ordinary linked body):

Command: `.venv/bin/python tools/diff.py Stg_landing_sequence_step --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_landing_sequence_step (st05/stage_objects): 20 differing lines, size 788 vs 792 bytes (score 440)`

### owning-cycle-segments

Lines off / expected bytes: 20 / 792.

Command: `.venv/bin/python tools/diff.py Stg_landing_sequence_step --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_landing_sequence_step (st05/stage_objects): 20 differing lines, size 788 vs 792 bytes (score 440)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -1096,33 +1096,33 @@
  * fourteen segments. FUNCTIONAL: position/fixed-coordinate scheduling differs
  * by 20 lines (score 440), 788 / 792 B; the state-5 temporary is a scheduling device. */
 void Stg_landing_sequence_step(StgRec *obj) {
-    u16 *cycle_words;
+    LandingCycle *cycle;
     s16 segment;
     s16 pitch;
     u16 counter;

-    cycle_words = (u16 *)((u8 *)obj + 0x440); /* PS1-layout */
+    cycle = &((LandingActor *)obj)->cycle; /* PS1-layout */
     switch (obj->f09) {
     case 0:
         break;
     case 1:
         obj->fAC = 0x10;
         if (obj->fA4 == 4) {
-            cycle_words[2] = 0x78;
-            cycle_words[0] &= 0xFFEF;
+            cycle->blend = 0x78;
+            cycle->flags &= 0xFFEF;
             obj->f09++;
         }
         break;
     case 2:
-        if (cycle_words[2] & 1) {
+        if (cycle->blend & 1) {
             St05_spawn_kind3_fx_at_four_points(obj);
         }
-        counter = cycle_words[2] - 1;
-        cycle_words[2] = counter;
+        counter = cycle->blend - 1;
+        cycle->blend = counter;
         if ((s16)counter == 2) {
-            cycle_words[0] |= 0x10;
-        }
-        if (((s16 *)cycle_words)[2] == 0) {
+            cycle->flags |= 0x10;
+        }
+        if ((s16)cycle->blend == 0) {
             obj->f46 = -0x1000;
             obj->f09++;
         }
@@ -1133,17 +1133,17 @@
         pitch = obj->f46 + 0x80;
         obj->f46 = pitch;
         func_8002FEA4((u8 *)obj, 0, pitch, 0);
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         if (obj->state != 0) {
             segment = 0;
             do {
-                *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+                ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
                 segment++;
             } while (segment < 14);
         }
         break;
     case 4:
-        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
+        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
         obj->pos.x = 0x800;
         obj->pos.y = -1;
         obj->pos.z = 0x2A00;
@@ -1151,11 +1151,11 @@
         obj->f09 = 3;
         obj->fAD = 0;
         obj->f56 = 0;
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f24 = obj->pos.z * 65536;
         goto set_height;
     case 5:
-        cycle_words[0] |= 0x180;
+        cycle->flags |= 0x180;
         obj->pos.x = 0x400;
         obj->pos.y = -0x2800;
         obj->pos.z = 0x2100;
@@ -1165,12 +1165,12 @@
         obj->fAD = 0;
         obj->f46 = 0;
         /* field order: no moved statement reads a field another writes (reorder allowed, ruling 2026-11-02) */
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f20 = obj->pos.y * 65536;
+        obj->f24 = obj->pos.z * 65536;
         segment = 0;
         do {
-            *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+            ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
             segment++;
         } while (segment < 14);
         break;
@@ -1188,10 +1188,10 @@
             St05_spawn_kind3_fx_at_four_points(obj);
         }
     set_height:
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         break;
     case 7:
-        cycle_words[0] &= 0xFE7F;
+        cycle->flags &= 0xFE7F;
         obj->f09 = 0;
         break;
     }
```

### signed-countdown-owner

Lines off / expected bytes: 20 / 792.

Command: `.venv/bin/python tools/diff.py Stg_landing_sequence_step --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_landing_sequence_step (st05/stage_objects): 20 differing lines, size 788 vs 792 bytes (score 440)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -1096,33 +1096,33 @@
  * fourteen segments. FUNCTIONAL: position/fixed-coordinate scheduling differs
  * by 20 lines (score 440), 788 / 792 B; the state-5 temporary is a scheduling device. */
 void Stg_landing_sequence_step(StgRec *obj) {
-    u16 *cycle_words;
+    LandingCycle *cycle;
     s16 segment;
     s16 pitch;
-    u16 counter;
-
-    cycle_words = (u16 *)((u8 *)obj + 0x440); /* PS1-layout */
+    s16 counter;
+
+    cycle = &((LandingActor *)obj)->cycle; /* PS1-layout */
     switch (obj->f09) {
     case 0:
         break;
     case 1:
         obj->fAC = 0x10;
         if (obj->fA4 == 4) {
-            cycle_words[2] = 0x78;
-            cycle_words[0] &= 0xFFEF;
+            cycle->blend = 0x78;
+            cycle->flags &= 0xFFEF;
             obj->f09++;
         }
         break;
     case 2:
-        if (cycle_words[2] & 1) {
+        if (cycle->blend & 1) {
             St05_spawn_kind3_fx_at_four_points(obj);
         }
-        counter = cycle_words[2] - 1;
-        cycle_words[2] = counter;
+        counter = cycle->blend - 1;
+        cycle->blend = counter;
         if ((s16)counter == 2) {
-            cycle_words[0] |= 0x10;
-        }
-        if (((s16 *)cycle_words)[2] == 0) {
+            cycle->flags |= 0x10;
+        }
+        if ((s16)cycle->blend == 0) {
             obj->f46 = -0x1000;
             obj->f09++;
         }
@@ -1133,17 +1133,17 @@
         pitch = obj->f46 + 0x80;
         obj->f46 = pitch;
         func_8002FEA4((u8 *)obj, 0, pitch, 0);
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         if (obj->state != 0) {
             segment = 0;
             do {
-                *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+                ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
                 segment++;
             } while (segment < 14);
         }
         break;
     case 4:
-        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
+        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
         obj->pos.x = 0x800;
         obj->pos.y = -1;
         obj->pos.z = 0x2A00;
@@ -1151,11 +1151,11 @@
         obj->f09 = 3;
         obj->fAD = 0;
         obj->f56 = 0;
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f24 = obj->pos.z * 65536;
         goto set_height;
     case 5:
-        cycle_words[0] |= 0x180;
+        cycle->flags |= 0x180;
         obj->pos.x = 0x400;
         obj->pos.y = -0x2800;
         obj->pos.z = 0x2100;
@@ -1165,12 +1165,12 @@
         obj->fAD = 0;
         obj->f46 = 0;
         /* field order: no moved statement reads a field another writes (reorder allowed, ruling 2026-11-02) */
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f20 = obj->pos.y * 65536;
+        obj->f24 = obj->pos.z * 65536;
         segment = 0;
         do {
-            *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+            ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
             segment++;
         } while (segment < 14);
         break;
@@ -1188,10 +1188,10 @@
             St05_spawn_kind3_fx_at_four_points(obj);
         }
     set_height:
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         break;
     case 7:
-        cycle_words[0] &= 0xFE7F;
+        cycle->flags &= 0xFE7F;
         obj->f09 = 0;
         break;
     }
```

### wide-segment-counter

Lines off / expected bytes: 48 / 792.

Command: `.venv/bin/python tools/diff.py Stg_landing_sequence_step --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_landing_sequence_step (st05/stage_objects): 48 differing lines, size 740 vs 792 bytes (score 3505)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -1096,33 +1096,33 @@
  * fourteen segments. FUNCTIONAL: position/fixed-coordinate scheduling differs
  * by 20 lines (score 440), 788 / 792 B; the state-5 temporary is a scheduling device. */
 void Stg_landing_sequence_step(StgRec *obj) {
-    u16 *cycle_words;
-    s16 segment;
+    LandingCycle *cycle;
+    s32 segment;
     s16 pitch;
     u16 counter;

-    cycle_words = (u16 *)((u8 *)obj + 0x440); /* PS1-layout */
+    cycle = &((LandingActor *)obj)->cycle; /* PS1-layout */
     switch (obj->f09) {
     case 0:
         break;
     case 1:
         obj->fAC = 0x10;
         if (obj->fA4 == 4) {
-            cycle_words[2] = 0x78;
-            cycle_words[0] &= 0xFFEF;
+            cycle->blend = 0x78;
+            cycle->flags &= 0xFFEF;
             obj->f09++;
         }
         break;
     case 2:
-        if (cycle_words[2] & 1) {
+        if (cycle->blend & 1) {
             St05_spawn_kind3_fx_at_four_points(obj);
         }
-        counter = cycle_words[2] - 1;
-        cycle_words[2] = counter;
+        counter = cycle->blend - 1;
+        cycle->blend = counter;
         if ((s16)counter == 2) {
-            cycle_words[0] |= 0x10;
-        }
-        if (((s16 *)cycle_words)[2] == 0) {
+            cycle->flags |= 0x10;
+        }
+        if ((s16)cycle->blend == 0) {
             obj->f46 = -0x1000;
             obj->f09++;
         }
@@ -1133,17 +1133,17 @@
         pitch = obj->f46 + 0x80;
         obj->f46 = pitch;
         func_8002FEA4((u8 *)obj, 0, pitch, 0);
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         if (obj->state != 0) {
             segment = 0;
             do {
-                *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+                ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
                 segment++;
             } while (segment < 14);
         }
         break;
     case 4:
-        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
+        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
         obj->pos.x = 0x800;
         obj->pos.y = -1;
         obj->pos.z = 0x2A00;
@@ -1151,11 +1151,11 @@
         obj->f09 = 3;
         obj->fAD = 0;
         obj->f56 = 0;
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f24 = obj->pos.z * 65536;
         goto set_height;
     case 5:
-        cycle_words[0] |= 0x180;
+        cycle->flags |= 0x180;
         obj->pos.x = 0x400;
         obj->pos.y = -0x2800;
         obj->pos.z = 0x2100;
@@ -1165,12 +1165,12 @@
         obj->fAD = 0;
         obj->f46 = 0;
         /* field order: no moved statement reads a field another writes (reorder allowed, ruling 2026-11-02) */
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f20 = obj->pos.y * 65536;
+        obj->f24 = obj->pos.z * 65536;
         segment = 0;
         do {
-            *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+            ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
             segment++;
         } while (segment < 14);
         break;
@@ -1188,10 +1188,10 @@
             St05_spawn_kind3_fx_at_four_points(obj);
         }
     set_height:
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         break;
     case 7:
-        cycle_words[0] &= 0xFE7F;
+        cycle->flags &= 0xFE7F;
         obj->f09 = 0;
         break;
     }
```

### split-horizontal-store

Lines off / expected bytes: 20 / 792.

Command: `.venv/bin/python tools/diff.py Stg_landing_sequence_step --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_landing_sequence_step (st05/stage_objects): 20 differing lines, size 788 vs 792 bytes (score 440)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -1096,33 +1096,33 @@
  * fourteen segments. FUNCTIONAL: position/fixed-coordinate scheduling differs
  * by 20 lines (score 440), 788 / 792 B; the state-5 temporary is a scheduling device. */
 void Stg_landing_sequence_step(StgRec *obj) {
-    u16 *cycle_words;
+    LandingCycle *cycle;
     s16 segment;
     s16 pitch;
     u16 counter;

-    cycle_words = (u16 *)((u8 *)obj + 0x440); /* PS1-layout */
+    cycle = &((LandingActor *)obj)->cycle; /* PS1-layout */
     switch (obj->f09) {
     case 0:
         break;
     case 1:
         obj->fAC = 0x10;
         if (obj->fA4 == 4) {
-            cycle_words[2] = 0x78;
-            cycle_words[0] &= 0xFFEF;
+            cycle->blend = 0x78;
+            cycle->flags &= 0xFFEF;
             obj->f09++;
         }
         break;
     case 2:
-        if (cycle_words[2] & 1) {
+        if (cycle->blend & 1) {
             St05_spawn_kind3_fx_at_four_points(obj);
         }
-        counter = cycle_words[2] - 1;
-        cycle_words[2] = counter;
+        counter = cycle->blend - 1;
+        cycle->blend = counter;
         if ((s16)counter == 2) {
-            cycle_words[0] |= 0x10;
-        }
-        if (((s16 *)cycle_words)[2] == 0) {
+            cycle->flags |= 0x10;
+        }
+        if ((s16)cycle->blend == 0) {
             obj->f46 = -0x1000;
             obj->f09++;
         }
@@ -1133,29 +1133,29 @@
         pitch = obj->f46 + 0x80;
         obj->f46 = pitch;
         func_8002FEA4((u8 *)obj, 0, pitch, 0);
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         if (obj->state != 0) {
             segment = 0;
             do {
-                *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+                ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
                 segment++;
             } while (segment < 14);
         }
         break;
     case 4:
-        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
+        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
         obj->pos.x = 0x800;
         obj->pos.y = -1;
+        obj->f1C = obj->pos.x * 65536;
         obj->pos.z = 0x2A00;
         obj->f46 = -0x1400;
         obj->f09 = 3;
         obj->fAD = 0;
         obj->f56 = 0;
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f24 = obj->pos.z * 65536;
         goto set_height;
     case 5:
-        cycle_words[0] |= 0x180;
+        cycle->flags |= 0x180;
         obj->pos.x = 0x400;
         obj->pos.y = -0x2800;
         obj->pos.z = 0x2100;
@@ -1165,12 +1165,12 @@
         obj->fAD = 0;
         obj->f46 = 0;
         /* field order: no moved statement reads a field another writes (reorder allowed, ruling 2026-11-02) */
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f20 = obj->pos.y * 65536;
+        obj->f24 = obj->pos.z * 65536;
         segment = 0;
         do {
-            *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+            ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
             segment++;
         } while (segment < 14);
         break;
@@ -1188,10 +1188,10 @@
             St05_spawn_kind3_fx_at_four_points(obj);
         }
     set_height:
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         break;
     case 7:
-        cycle_words[0] &= 0xFE7F;
+        cycle->flags &= 0xFE7F;
         obj->f09 = 0;
         break;
     }
```

### signed-counter-reload

Lines off / expected bytes: 20 / 792.

Command: `.venv/bin/python tools/diff.py Stg_landing_sequence_step --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_landing_sequence_step (st05/stage_objects): 20 differing lines, size 788 vs 792 bytes (score 440)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -1096,33 +1096,33 @@
  * fourteen segments. FUNCTIONAL: position/fixed-coordinate scheduling differs
  * by 20 lines (score 440), 788 / 792 B; the state-5 temporary is a scheduling device. */
 void Stg_landing_sequence_step(StgRec *obj) {
-    u16 *cycle_words;
+    LandingCycle *cycle;
     s16 segment;
     s16 pitch;
     u16 counter;

-    cycle_words = (u16 *)((u8 *)obj + 0x440); /* PS1-layout */
+    cycle = &((LandingActor *)obj)->cycle; /* PS1-layout */
     switch (obj->f09) {
     case 0:
         break;
     case 1:
         obj->fAC = 0x10;
         if (obj->fA4 == 4) {
-            cycle_words[2] = 0x78;
-            cycle_words[0] &= 0xFFEF;
+            cycle->blend = 0x78;
+            cycle->flags &= 0xFFEF;
             obj->f09++;
         }
         break;
     case 2:
-        if (cycle_words[2] & 1) {
+        if (cycle->blend & 1) {
             St05_spawn_kind3_fx_at_four_points(obj);
         }
-        counter = cycle_words[2] - 1;
-        cycle_words[2] = counter;
+        counter = (s16)cycle->blend - 1;
+        cycle->blend = counter;
         if ((s16)counter == 2) {
-            cycle_words[0] |= 0x10;
-        }
-        if (((s16 *)cycle_words)[2] == 0) {
+            cycle->flags |= 0x10;
+        }
+        if ((s16)cycle->blend == 0) {
             obj->f46 = -0x1000;
             obj->f09++;
         }
@@ -1133,17 +1133,17 @@
         pitch = obj->f46 + 0x80;
         obj->f46 = pitch;
         func_8002FEA4((u8 *)obj, 0, pitch, 0);
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         if (obj->state != 0) {
             segment = 0;
             do {
-                *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+                ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
                 segment++;
             } while (segment < 14);
         }
         break;
     case 4:
-        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
+        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
         obj->pos.x = 0x800;
         obj->pos.y = -1;
         obj->pos.z = 0x2A00;
@@ -1151,11 +1151,11 @@
         obj->f09 = 3;
         obj->fAD = 0;
         obj->f56 = 0;
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f24 = obj->pos.z * 65536;
         goto set_height;
     case 5:
-        cycle_words[0] |= 0x180;
+        cycle->flags |= 0x180;
         obj->pos.x = 0x400;
         obj->pos.y = -0x2800;
         obj->pos.z = 0x2100;
@@ -1165,12 +1165,12 @@
         obj->fAD = 0;
         obj->f46 = 0;
         /* field order: no moved statement reads a field another writes (reorder allowed, ruling 2026-11-02) */
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f20 = obj->pos.y * 65536;
+        obj->f24 = obj->pos.z * 65536;
         segment = 0;
         do {
-            *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+            ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
             segment++;
         } while (segment < 14);
         break;
@@ -1188,10 +1188,10 @@
             St05_spawn_kind3_fx_at_four_points(obj);
         }
     set_height:
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         break;
     case 7:
-        cycle_words[0] &= 0xFE7F;
+        cycle->flags &= 0xFE7F;
         obj->f09 = 0;
         break;
     }
```

### countdown-direct-zero

Lines off / expected bytes: 41 / 792.

Command: `.venv/bin/python tools/diff.py Stg_landing_sequence_step --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_landing_sequence_step (st05/stage_objects): 41 differing lines, size 784 vs 792 bytes (score 1500)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -1096,33 +1096,33 @@
  * fourteen segments. FUNCTIONAL: position/fixed-coordinate scheduling differs
  * by 20 lines (score 440), 788 / 792 B; the state-5 temporary is a scheduling device. */
 void Stg_landing_sequence_step(StgRec *obj) {
-    u16 *cycle_words;
+    LandingCycle *cycle;
     s16 segment;
     s16 pitch;
     u16 counter;

-    cycle_words = (u16 *)((u8 *)obj + 0x440); /* PS1-layout */
+    cycle = &((LandingActor *)obj)->cycle; /* PS1-layout */
     switch (obj->f09) {
     case 0:
         break;
     case 1:
         obj->fAC = 0x10;
         if (obj->fA4 == 4) {
-            cycle_words[2] = 0x78;
-            cycle_words[0] &= 0xFFEF;
+            cycle->blend = 0x78;
+            cycle->flags &= 0xFFEF;
             obj->f09++;
         }
         break;
     case 2:
-        if (cycle_words[2] & 1) {
+        if (cycle->blend & 1) {
             St05_spawn_kind3_fx_at_four_points(obj);
         }
-        counter = cycle_words[2] - 1;
-        cycle_words[2] = counter;
+        counter = cycle->blend - 1;
+        cycle->blend = counter;
         if ((s16)counter == 2) {
-            cycle_words[0] |= 0x10;
-        }
-        if (((s16 *)cycle_words)[2] == 0) {
+            cycle->flags |= 0x10;
+        }
+        if (counter == 0) {
             obj->f46 = -0x1000;
             obj->f09++;
         }
@@ -1133,17 +1133,17 @@
         pitch = obj->f46 + 0x80;
         obj->f46 = pitch;
         func_8002FEA4((u8 *)obj, 0, pitch, 0);
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         if (obj->state != 0) {
             segment = 0;
             do {
-                *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+                ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
                 segment++;
             } while (segment < 14);
         }
         break;
     case 4:
-        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
+        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
         obj->pos.x = 0x800;
         obj->pos.y = -1;
         obj->pos.z = 0x2A00;
@@ -1151,11 +1151,11 @@
         obj->f09 = 3;
         obj->fAD = 0;
         obj->f56 = 0;
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f24 = obj->pos.z * 65536;
         goto set_height;
     case 5:
-        cycle_words[0] |= 0x180;
+        cycle->flags |= 0x180;
         obj->pos.x = 0x400;
         obj->pos.y = -0x2800;
         obj->pos.z = 0x2100;
@@ -1165,12 +1165,12 @@
         obj->fAD = 0;
         obj->f46 = 0;
         /* field order: no moved statement reads a field another writes (reorder allowed, ruling 2026-11-02) */
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f20 = obj->pos.y * 65536;
+        obj->f24 = obj->pos.z * 65536;
         segment = 0;
         do {
-            *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+            ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
             segment++;
         } while (segment < 14);
         break;
@@ -1188,10 +1188,10 @@
             St05_spawn_kind3_fx_at_four_points(obj);
         }
     set_height:
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         break;
     case 7:
-        cycle_words[0] &= 0xFE7F;
+        cycle->flags &= 0xFE7F;
         obj->f09 = 0;
         break;
     }
```

### shared-height-helper

Lines off / expected bytes: 4 / 792.

Command: `.venv/bin/python tools/diff.py Stg_landing_sequence_step --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_landing_sequence_step (st05/stage_objects): 4 differing lines (score 70)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -1095,34 +1095,44 @@
  * controls animation, turning and the landing callback; states 3 and 5 tint
  * fourteen segments. FUNCTIONAL: position/fixed-coordinate scheduling differs
  * by 20 lines (score 440), 788 / 792 B; the state-5 temporary is a scheduling device. */
+static inline s32 nearpass_landing_height(StgRec *obj) {
+    s32 y = obj->pos.y;
+    if (y < 0) return y;
+    obj->pos.y = -1;
+    obj->f48 = 0; obj->f46 = 0; obj->f44 = 0;
+    obj->fAC = 0x13; obj->f09 = 0;
+    St05_spawn_kind3_fx_at_four_points(obj);
+    return obj->pos.y;
+}
 void Stg_landing_sequence_step(StgRec *obj) {
-    u16 *cycle_words;
+    LandingCycle *cycle;
     s16 segment;
     s16 pitch;
     u16 counter;
-
-    cycle_words = (u16 *)((u8 *)obj + 0x440); /* PS1-layout */
+    s32 y, x, z;
+
+    cycle = &((LandingActor *)obj)->cycle; /* PS1-layout */
     switch (obj->f09) {
     case 0:
         break;
     case 1:
         obj->fAC = 0x10;
         if (obj->fA4 == 4) {
-            cycle_words[2] = 0x78;
-            cycle_words[0] &= 0xFFEF;
+            cycle->blend = 0x78;
+            cycle->flags &= 0xFFEF;
             obj->f09++;
         }
         break;
     case 2:
-        if (cycle_words[2] & 1) {
+        if (cycle->blend & 1) {
             St05_spawn_kind3_fx_at_four_points(obj);
         }
-        counter = cycle_words[2] - 1;
-        cycle_words[2] = counter;
+        counter = cycle->blend - 1;
+        cycle->blend = counter;
         if ((s16)counter == 2) {
-            cycle_words[0] |= 0x10;
-        }
-        if (((s16 *)cycle_words)[2] == 0) {
+            cycle->flags |= 0x10;
+        }
+        if ((s16)cycle->blend == 0) {
             obj->f46 = -0x1000;
             obj->f09++;
         }
@@ -1133,17 +1143,17 @@
         pitch = obj->f46 + 0x80;
         obj->f46 = pitch;
         func_8002FEA4((u8 *)obj, 0, pitch, 0);
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         if (obj->state != 0) {
             segment = 0;
             do {
-                *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+                ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
                 segment++;
             } while (segment < 14);
         }
         break;
     case 4:
-        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
+        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
         obj->pos.x = 0x800;
         obj->pos.y = -1;
         obj->pos.z = 0x2A00;
@@ -1151,11 +1161,12 @@
         obj->f09 = 3;
         obj->fAD = 0;
         obj->f56 = 0;
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f24 = obj->pos.z * 65536;
+        y = obj->pos.y;
         goto set_height;
     case 5:
-        cycle_words[0] |= 0x180;
+        cycle->flags |= 0x180;
         obj->pos.x = 0x400;
         obj->pos.y = -0x2800;
         obj->pos.z = 0x2100;
@@ -1165,12 +1176,12 @@
         obj->fAD = 0;
         obj->f46 = 0;
         /* field order: no moved statement reads a field another writes (reorder allowed, ruling 2026-11-02) */
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f20 = obj->pos.y * 65536;
+        obj->f24 = obj->pos.z * 65536;
         segment = 0;
         do {
-            *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+            ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
             segment++;
         } while (segment < 14);
         break;
@@ -1178,20 +1189,13 @@
         pitch = obj->f46 + 0x80;
         obj->f46 = pitch;
         func_8002FEA4((u8 *)obj, 0, pitch, 0);
-        if (obj->pos.y >= 0) {
-            obj->pos.y = -1;
-            obj->f48 = 0;
-            obj->f46 = 0;
-            obj->f44 = 0;
-            obj->fAC = 0x13;
-            obj->f09 = 0;
-            St05_spawn_kind3_fx_at_four_points(obj);
-        }
+        obj->f20 = nearpass_landing_height(obj) * 65536;
+        return;
     set_height:
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = y * 65536;
         break;
     case 7:
-        cycle_words[0] &= 0xFE7F;
+        cycle->flags &= 0xFE7F;
         obj->f09 = 0;
         break;
     }
```

### shared-height-centres

Lines off / expected bytes: 4 / 792.

Command: `.venv/bin/python tools/diff.py Stg_landing_sequence_step --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_landing_sequence_step (st05/stage_objects): 4 differing lines (score 70)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -1095,34 +1095,44 @@
  * controls animation, turning and the landing callback; states 3 and 5 tint
  * fourteen segments. FUNCTIONAL: position/fixed-coordinate scheduling differs
  * by 20 lines (score 440), 788 / 792 B; the state-5 temporary is a scheduling device. */
+static inline s32 nearpass_landing_height(StgRec *obj) {
+    s32 y = obj->pos.y;
+    if (y < 0) return y;
+    obj->pos.y = -1;
+    obj->f48 = 0; obj->f46 = 0; obj->f44 = 0;
+    obj->fAC = 0x13; obj->f09 = 0;
+    St05_spawn_kind3_fx_at_four_points(obj);
+    return obj->pos.y;
+}
 void Stg_landing_sequence_step(StgRec *obj) {
-    u16 *cycle_words;
+    LandingCycle *cycle;
     s16 segment;
     s16 pitch;
     u16 counter;
-
-    cycle_words = (u16 *)((u8 *)obj + 0x440); /* PS1-layout */
+    s32 y, x, z;
+
+    cycle = &((LandingActor *)obj)->cycle; /* PS1-layout */
     switch (obj->f09) {
     case 0:
         break;
     case 1:
         obj->fAC = 0x10;
         if (obj->fA4 == 4) {
-            cycle_words[2] = 0x78;
-            cycle_words[0] &= 0xFFEF;
+            cycle->blend = 0x78;
+            cycle->flags &= 0xFFEF;
             obj->f09++;
         }
         break;
     case 2:
-        if (cycle_words[2] & 1) {
+        if (cycle->blend & 1) {
             St05_spawn_kind3_fx_at_four_points(obj);
         }
-        counter = cycle_words[2] - 1;
-        cycle_words[2] = counter;
+        counter = cycle->blend - 1;
+        cycle->blend = counter;
         if ((s16)counter == 2) {
-            cycle_words[0] |= 0x10;
-        }
-        if (((s16 *)cycle_words)[2] == 0) {
+            cycle->flags |= 0x10;
+        }
+        if ((s16)cycle->blend == 0) {
             obj->f46 = -0x1000;
             obj->f09++;
         }
@@ -1133,29 +1143,31 @@
         pitch = obj->f46 + 0x80;
         obj->f46 = pitch;
         func_8002FEA4((u8 *)obj, 0, pitch, 0);
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         if (obj->state != 0) {
             segment = 0;
             do {
-                *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+                ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
                 segment++;
             } while (segment < 14);
         }
         break;
     case 4:
-        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
+        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
         obj->pos.x = 0x800;
         obj->pos.y = -1;
         obj->pos.z = 0x2A00;
         obj->f46 = -0x1400;
         obj->f09 = 3;
+        obj->f1C = obj->pos.x * 65536;
+        z = obj->pos.z;
         obj->fAD = 0;
         obj->f56 = 0;
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f24 = z * 65536;
+        y = obj->pos.y;
         goto set_height;
     case 5:
-        cycle_words[0] |= 0x180;
+        cycle->flags |= 0x180;
         obj->pos.x = 0x400;
         obj->pos.y = -0x2800;
         obj->pos.z = 0x2100;
@@ -1165,12 +1177,12 @@
         obj->fAD = 0;
         obj->f46 = 0;
         /* field order: no moved statement reads a field another writes (reorder allowed, ruling 2026-11-02) */
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f20 = obj->pos.y * 65536;
+        obj->f24 = obj->pos.z * 65536;
         segment = 0;
         do {
-            *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+            ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
             segment++;
         } while (segment < 14);
         break;
@@ -1178,20 +1190,13 @@
         pitch = obj->f46 + 0x80;
         obj->f46 = pitch;
         func_8002FEA4((u8 *)obj, 0, pitch, 0);
-        if (obj->pos.y >= 0) {
-            obj->pos.y = -1;
-            obj->f48 = 0;
-            obj->f46 = 0;
-            obj->f44 = 0;
-            obj->fAC = 0x13;
-            obj->f09 = 0;
-            St05_spawn_kind3_fx_at_four_points(obj);
-        }
+        obj->f20 = nearpass_landing_height(obj) * 65536;
+        return;
     set_height:
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = y * 65536;
         break;
     case 7:
-        cycle_words[0] &= 0xFE7F;
+        cycle->flags &= 0xFE7F;
         obj->f09 = 0;
         break;
     }
```

### shared-height-signed-count

Lines off / expected bytes: 4 / 792.

Command: `.venv/bin/python tools/diff.py Stg_landing_sequence_step --unit st05/stage_objects --context 1`

Result (exit 1): `diff: Stg_landing_sequence_step (st05/stage_objects): 4 differing lines (score 70)`

```diff
--- a/src/ovl/st05/stage_objects.c
+++ b/src/ovl/st05/stage_objects.c
@@ -1095,34 +1095,44 @@
  * controls animation, turning and the landing callback; states 3 and 5 tint
  * fourteen segments. FUNCTIONAL: position/fixed-coordinate scheduling differs
  * by 20 lines (score 440), 788 / 792 B; the state-5 temporary is a scheduling device. */
+static inline s32 nearpass_landing_height(StgRec *obj) {
+    s32 y = obj->pos.y;
+    if (y < 0) return y;
+    obj->pos.y = -1;
+    obj->f48 = 0; obj->f46 = 0; obj->f44 = 0;
+    obj->fAC = 0x13; obj->f09 = 0;
+    St05_spawn_kind3_fx_at_four_points(obj);
+    return obj->pos.y;
+}
 void Stg_landing_sequence_step(StgRec *obj) {
-    u16 *cycle_words;
+    LandingCycle *cycle;
     s16 segment;
     s16 pitch;
-    u16 counter;
-
-    cycle_words = (u16 *)((u8 *)obj + 0x440); /* PS1-layout */
+    s16 counter;
+    s32 y, x, z;
+
+    cycle = &((LandingActor *)obj)->cycle; /* PS1-layout */
     switch (obj->f09) {
     case 0:
         break;
     case 1:
         obj->fAC = 0x10;
         if (obj->fA4 == 4) {
-            cycle_words[2] = 0x78;
-            cycle_words[0] &= 0xFFEF;
+            cycle->blend = 0x78;
+            cycle->flags &= 0xFFEF;
             obj->f09++;
         }
         break;
     case 2:
-        if (cycle_words[2] & 1) {
+        if (cycle->blend & 1) {
             St05_spawn_kind3_fx_at_four_points(obj);
         }
-        counter = cycle_words[2] - 1;
-        cycle_words[2] = counter;
+        counter = cycle->blend - 1;
+        cycle->blend = counter;
         if ((s16)counter == 2) {
-            cycle_words[0] |= 0x10;
-        }
-        if (((s16 *)cycle_words)[2] == 0) {
+            cycle->flags |= 0x10;
+        }
+        if ((s16)cycle->blend == 0) {
             obj->f46 = -0x1000;
             obj->f09++;
         }
@@ -1133,17 +1143,17 @@
         pitch = obj->f46 + 0x80;
         obj->f46 = pitch;
         func_8002FEA4((u8 *)obj, 0, pitch, 0);
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = obj->pos.y * 65536;
         if (obj->state != 0) {
             segment = 0;
             do {
-                *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+                ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
                 segment++;
             } while (segment < 14);
         }
         break;
     case 4:
-        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
+        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
         obj->pos.x = 0x800;
         obj->pos.y = -1;
         obj->pos.z = 0x2A00;
@@ -1151,11 +1161,12 @@
         obj->f09 = 3;
         obj->fAD = 0;
         obj->f56 = 0;
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f24 = obj->pos.z * 65536;
+        y = obj->pos.y;
         goto set_height;
     case 5:
-        cycle_words[0] |= 0x180;
+        cycle->flags |= 0x180;
         obj->pos.x = 0x400;
         obj->pos.y = -0x2800;
         obj->pos.z = 0x2100;
@@ -1165,12 +1176,12 @@
         obj->fAD = 0;
         obj->f46 = 0;
         /* field order: no moved statement reads a field another writes (reorder allowed, ruling 2026-11-02) */
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        obj->f20 = obj->pos.y * 65536;
+        obj->f24 = obj->pos.z * 65536;
         segment = 0;
         do {
-            *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+            ((LandingActor *)obj)->segments[segment].pad = 0x2108; /* PS1-layout */
             segment++;
         } while (segment < 14);
         break;
@@ -1178,20 +1189,13 @@
         pitch = obj->f46 + 0x80;
         obj->f46 = pitch;
         func_8002FEA4((u8 *)obj, 0, pitch, 0);
-        if (obj->pos.y >= 0) {
-            obj->pos.y = -1;
-            obj->f48 = 0;
-            obj->f46 = 0;
-            obj->f44 = 0;
-            obj->fAC = 0x13;
-            obj->f09 = 0;
-            St05_spawn_kind3_fx_at_four_points(obj);
-        }
+        obj->f20 = nearpass_landing_height(obj) * 65536;
+        return;
     set_height:
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = y * 65536;
         break;
     case 7:
-        cycle_words[0] &= 0xFE7F;
+        cycle->flags &= 0xFE7F;
         obj->f09 = 0;
         break;
     }
```

## Stg_update_multi_part_actor (F179)

Baseline (ordinary linked body):

Command: `.venv/bin/python tools/diff.py Stg_update_multi_part_actor --unit st0b/scene_and_near_actors --context 1`

Result (exit 1): `diff: Stg_update_multi_part_actor (st0b/scene_and_near_actors): 4 differing lines (score 30)`

### held-brightness-reproduction

Lines off / expected bytes: 2 / 2076.

Command: `.venv/bin/python tools/diff.py Stg_update_multi_part_actor --unit st0b/scene_and_near_actors --context 1`

Result (exit 1): `diff: Stg_update_multi_part_actor (st0b/scene_and_near_actors): 2 differing lines (score 10)`

```diff
--- a/src/ovl/st0b/scene_and_near_actors.c
+++ b/src/ovl/st0b/scene_and_near_actors.c
@@ -2142,6 +2142,7 @@
     StgMultipartActor *companion;
     PL_WORK *player = (PL_WORK *)D_800B51B0;
     int i;
+    u32 brightness;
     u32 *handlers;
     u32 bit;
     u32 phase;
@@ -2152,7 +2153,8 @@
     actor->fix2 = actor->fix;
     actor->rot2 = actor->rot;
     if (tail->flags & 0x4000) {
-        for (i = 8; i >= 0; --i) actor->parts[i].w = 0x4210;
+        brightness = 0x4210;
+        for (i = 8; i >= 0; --i) actor->parts[i].w = brightness;
     } else actor->f15E = 0x4210;
     PS1_P(StgMultipartActor, tail->companion)->f15E = 0x4210;
     tail->random = rand();
```

### brightness-at-definition

Lines off / expected bytes: 13 / 2076.

Command: `.venv/bin/python tools/diff.py Stg_update_multi_part_actor --unit st0b/scene_and_near_actors --context 1`

Result (exit 1): `diff: Stg_update_multi_part_actor (st0b/scene_and_near_actors): 13 differing lines (score 595)`

```diff
--- a/src/ovl/st0b/scene_and_near_actors.c
+++ b/src/ovl/st0b/scene_and_near_actors.c
@@ -2142,6 +2142,7 @@
     StgMultipartActor *companion;
     PL_WORK *player = (PL_WORK *)D_800B51B0;
     int i;
+    u32 brightness = 0x4210;
     u32 *handlers;
     u32 bit;
     u32 phase;
@@ -2152,7 +2153,7 @@
     actor->fix2 = actor->fix;
     actor->rot2 = actor->rot;
     if (tail->flags & 0x4000) {
-        for (i = 8; i >= 0; --i) actor->parts[i].w = 0x4210;
+        for (i = 8; i >= 0; --i) actor->parts[i].w = brightness;
     } else actor->f15E = 0x4210;
     PS1_P(StgMultipartActor, tail->companion)->f15E = 0x4210;
     tail->random = rand();
```

### brightness-halfword

Lines off / expected bytes: 2 / 2076.

Command: `.venv/bin/python tools/diff.py Stg_update_multi_part_actor --unit st0b/scene_and_near_actors --context 1`

Result (exit 1): `diff: Stg_update_multi_part_actor (st0b/scene_and_near_actors): 2 differing lines (score 10)`

```diff
--- a/src/ovl/st0b/scene_and_near_actors.c
+++ b/src/ovl/st0b/scene_and_near_actors.c
@@ -2142,6 +2142,7 @@
     StgMultipartActor *companion;
     PL_WORK *player = (PL_WORK *)D_800B51B0;
     int i;
+    u16 brightness;
     u32 *handlers;
     u32 bit;
     u32 phase;
@@ -2152,7 +2153,8 @@
     actor->fix2 = actor->fix;
     actor->rot2 = actor->rot;
     if (tail->flags & 0x4000) {
-        for (i = 8; i >= 0; --i) actor->parts[i].w = 0x4210;
+        brightness = 0x4210;
+        for (i = 8; i >= 0; --i) actor->parts[i].w = brightness;
     } else actor->f15E = 0x4210;
     PS1_P(StgMultipartActor, tail->companion)->f15E = 0x4210;
     tail->random = rand();
```

### state-pair-clear

Lines off / expected bytes: 2 / 2076.

Command: `.venv/bin/python tools/diff.py Stg_update_multi_part_actor --unit st0b/scene_and_near_actors --context 1`

Result (exit 1): `diff: Stg_update_multi_part_actor (st0b/scene_and_near_actors): 2 differing lines (score 10)`

```diff
--- a/src/ovl/st0b/scene_and_near_actors.c
+++ b/src/ovl/st0b/scene_and_near_actors.c
@@ -2142,6 +2142,7 @@
     StgMultipartActor *companion;
     PL_WORK *player = (PL_WORK *)D_800B51B0;
     int i;
+    u32 brightness;
     u32 *handlers;
     u32 bit;
     u32 phase;
@@ -2152,7 +2153,8 @@
     actor->fix2 = actor->fix;
     actor->rot2 = actor->rot;
     if (tail->flags & 0x4000) {
-        for (i = 8; i >= 0; --i) actor->parts[i].w = 0x4210;
+        brightness = 0x4210;
+        for (i = 8; i >= 0; --i) actor->parts[i].w = brightness;
     } else actor->f15E = 0x4210;
     PS1_P(StgMultipartActor, tail->companion)->f15E = 0x4210;
     tail->random = rand();
@@ -2184,7 +2186,7 @@
     if (tail->flags & 1) {
         if (actor->f09 == 0) actor->f09 = 2;
         else actor->f09 = 0;
-        *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
+        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0); /* PS1-layout */
         tail->flags &= ~1;
     }
     if (tail->timerC) --tail->timerC;
```

### toggle-conditional

Lines off / expected bytes: 17 / 2076.

Command: `.venv/bin/python tools/diff.py Stg_update_multi_part_actor --unit st0b/scene_and_near_actors --context 1`

Result (exit 1): `diff: Stg_update_multi_part_actor (st0b/scene_and_near_actors): 17 differing lines, size 2064 vs 2076 bytes (score 815)`

```diff
--- a/src/ovl/st0b/scene_and_near_actors.c
+++ b/src/ovl/st0b/scene_and_near_actors.c
@@ -2142,6 +2142,7 @@
     StgMultipartActor *companion;
     PL_WORK *player = (PL_WORK *)D_800B51B0;
     int i;
+    u32 brightness;
     u32 *handlers;
     u32 bit;
     u32 phase;
@@ -2152,7 +2153,8 @@
     actor->fix2 = actor->fix;
     actor->rot2 = actor->rot;
     if (tail->flags & 0x4000) {
-        for (i = 8; i >= 0; --i) actor->parts[i].w = 0x4210;
+        brightness = 0x4210;
+        for (i = 8; i >= 0; --i) actor->parts[i].w = brightness;
     } else actor->f15E = 0x4210;
     PS1_P(StgMultipartActor, tail->companion)->f15E = 0x4210;
     tail->random = rand();
@@ -2182,8 +2184,7 @@
     if (tail->flags & 2) PS1_FN(StgFn, D_8011AB40[tail->handlerBC])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        if (actor->f09 == 0) actor->f09 = 2;
-        else actor->f09 = 0;
+        actor->f09 = actor->f09 == 0 ? 2 : 0;
         *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
         tail->flags &= ~1;
     }
```

### toggle-snapshot

Lines off / expected bytes: 2 / 2076.

Command: `.venv/bin/python tools/diff.py Stg_update_multi_part_actor --unit st0b/scene_and_near_actors --context 1`

Result (exit 1): `diff: Stg_update_multi_part_actor (st0b/scene_and_near_actors): 2 differing lines (score 10)`

```diff
--- a/src/ovl/st0b/scene_and_near_actors.c
+++ b/src/ovl/st0b/scene_and_near_actors.c
@@ -2142,6 +2142,7 @@
     StgMultipartActor *companion;
     PL_WORK *player = (PL_WORK *)D_800B51B0;
     int i;
+    u32 brightness;
     u32 *handlers;
     u32 bit;
     u32 phase;
@@ -2152,7 +2153,8 @@
     actor->fix2 = actor->fix;
     actor->rot2 = actor->rot;
     if (tail->flags & 0x4000) {
-        for (i = 8; i >= 0; --i) actor->parts[i].w = 0x4210;
+        brightness = 0x4210;
+        for (i = 8; i >= 0; --i) actor->parts[i].w = brightness;
     } else actor->f15E = 0x4210;
     PS1_P(StgMultipartActor, tail->companion)->f15E = 0x4210;
     tail->random = rand();
@@ -2182,7 +2184,8 @@
     if (tail->flags & 2) PS1_FN(StgFn, D_8011AB40[tail->handlerBC])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        if (actor->f09 == 0) actor->f09 = 2;
+        u32 mode = actor->f09;
+        if (mode == 0) actor->f09 = 2;
         else actor->f09 = 0;
         *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
         tail->flags &= ~1;
```
