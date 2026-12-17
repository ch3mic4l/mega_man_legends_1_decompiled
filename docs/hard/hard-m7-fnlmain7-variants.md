# Main FUNCTIONAL pass 7 — measured source changes

Each heading compares a saved candidate body to its FUNCTIONAL source at `5d69e9a4457c936c750cab6b5e1aa4639a4d9575`. Diffs contain project C only. The first figure gives differing lines / score, built / expected bytes with relocations resolved. Earlier probes compiled the unit with NON_MATCHING enabled. Later probes enabled only the candidate body. The second figure recompiles only the candidate in the normal unit, links a separate main ELF and counts equal words at the same offset. Whole MATCH compares the complete .main section. An exact diagnostic form can still fail a source or bounds ruling.

## Table_copy_row8

### aligned-source

Use a complete eight-byte output and an aligned source-row snapshot, including the reverse field initialization order.

Linked comparison: 2/60, 76/76. Normal ELF: 13/19 words, 76/76 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ aligned-source/src/main/game_8002D004.c
@@ -1,11 +1,8 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    void *address = dst;
+    Bytes8 *out = address;
+    Row8 row = tbl[i];
+    PS1_COPY_BYTES8_VIEW(*out, row);
     return dst;
 }
```

### first-field

Use a complete eight-byte output and an aligned source-row snapshot, including the reverse field initialization order.

Linked comparison: 5/265, 76/76. Normal ELF: 11/19 words, 76/76 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ first-field/src/main/game_8002D004.c
@@ -1,11 +1,10 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    void *address = dst;
+    Bytes8 *out = address;
+    Row8 row;
+    row.w[0] = tbl[i].w[0];
+    row.w[1] = tbl[i].w[1];
+    PS1_COPY_BYTES8_VIEW(*out, row);
     return dst;
 }
```

### initialized-copy

Snapshot the aligned source as one aggregate, then copy its eight-byte representation to the caller. This permits unaligned destinations and preserves load-before-store when the ranges overlap. The union-member test separately tests the alignment-one destination view.

Linked comparison: 10/1005, 108/76. Normal ELF: 0/27 words, 108/76 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ initialized-copy/src/main/game_8002D004.c
@@ -1,11 +1,6 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
-    Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    const Row8 *rows = PS1_P(Row8, table);
+    Row8 snapshot = {{ rows[i].w[0], rows[i].w[1] }};
+    memcpy(dst, &snapshot, sizeof(snapshot));
     return dst;
 }
```

### row-compound

Keep both words in the actual row type and apply the registered unaligned copy at the output.

Linked comparison: 13/1170, 112/76. Normal ELF: 3/28 words, 112/76 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ row-compound/src/main/game_8002D004.c
@@ -1,11 +1,7 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    Row8 row;
+    row = (Row8){{tbl[i].w[0], tbl[i].w[1]}};
+    PS1_COPY_BYTES8_VIEW(*dst, row);
     return dst;
 }
```

### row-copy

Snapshot the aligned source as one aggregate, then copy its eight-byte representation to the caller. This permits unaligned destinations and preserves load-before-store when the ranges overlap. The union-member test separately tests the alignment-one destination view.

Linked comparison: 2/60, 76/76. Normal ELF: 13/19 words, 76/76 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ row-copy/src/main/game_8002D004.c
@@ -1,11 +1,6 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
-    Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    const Row8 *rows = PS1_P(Row8, table);
+    Row8 snapshot = rows[i];
+    memcpy(dst, &snapshot, sizeof(snapshot));
     return dst;
 }
```

### row-words

Keep both words in the actual row type and apply the registered unaligned copy at the output.

Linked comparison: 13/1170, 112/76. Normal ELF: 3/28 words, 112/76 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ row-words/src/main/game_8002D004.c
@@ -1,11 +1,6 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    Row8 row = {{tbl[i].w[0], tbl[i].w[1]}};
+    PS1_COPY_BYTES8_VIEW(*dst, row);
     return dst;
 }
```

### second-field

Use a complete eight-byte output and an aligned source-row snapshot, including the reverse field initialization order.

Linked comparison: 7/278, 76/76. Normal ELF: 11/19 words, 76/76 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ second-field/src/main/game_8002D004.c
@@ -1,11 +1,10 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    void *address = dst;
+    Bytes8 *out = address;
+    Row8 row;
+    row.w[1] = tbl[i].w[1];
+    row.w[0] = tbl[i].w[0];
+    PS1_COPY_BYTES8_VIEW(*out, row);
     return dst;
 }
```

### union-member

Snapshot the aligned source as one aggregate, then copy its eight-byte representation to the caller. This permits unaligned destinations and preserves load-before-store when the ranges overlap. The union-member test separately tests the alignment-one destination view.

Linked comparison: 2/60, 76/76. Normal ELF: 13/19 words, 76/76 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ union-member/src/main/game_8002D004.c
@@ -1,11 +1,8 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
-    Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    const Row8 *rows = PS1_P(Row8, table);
+    union { Row8 row; Bytes8 bytes; } snapshot;
+    Bytes8 *out = (Bytes8 *)dst;
+    snapshot.row = rows[i];
+    *out = snapshot.bytes;
     return dst;
 }
```

### union-row-copy

Snapshot the aligned source as one aggregate, then copy its eight-byte representation to the caller. This permits unaligned destinations and preserves load-before-store when the ranges overlap. The union-member test separately tests the alignment-one destination view.

Linked comparison: 2/60, 76/76. Normal ELF: 13/19 words, 76/76 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ union-row-copy/src/main/game_8002D004.c
@@ -1,11 +1,7 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
-    Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    const Row8 *rows = PS1_P(Row8, table);
+    union { Row8 row; Bytes8 bytes; } snapshot;
+    snapshot.row = rows[i];
+    memcpy(dst, snapshot.bytes.b, sizeof(snapshot.bytes));
     return dst;
 }
```

## Stage_idx_break_cell_step

### fields

The second neighbor loop compares the node keys at +2 for c and rec after loading IDX +8. Replace the refused per-neighbor rec * 12 scheduling temporary with the existing IdxRecord node and d fields. Test reusing the origin record across both loops and a halfword-indexed key. Plain trials also remove the frame pad.

Linked comparison: 0/0, 648/648. Normal ELF: 162/162 words, 648/648 B, whole MATCH.

```diff
--- BASE/src/main/game_80037534.c
+++ fields/src/main/game_80037534.c
@@ -2,5 +2,4 @@
     u32 x, z, i, nx, nz;
     s32 c;
-    int roff;
     u16 rec;
     u8 pad[8];
@@ -9,5 +8,5 @@
     x = cell & 0xFF;
     rec = *(TILE_MAP + x + z * TILE_W);
-    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF) != 0) {
+    if ((((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec].d & 0xFFF) != 0) {
         for (i = 0; i < 8; i++) {
             nx = x + D_80089EEC[i];
@@ -29,8 +28,7 @@
             if (nx < TILE_W && nz < TILE_H) {
                 c = *(TILE_MAP + nx + nz * TILE_W);
-                roff = rec * 12;
                 if ((u32)(c - 1) < 0x7FF && c != rec
-                    && *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + c * 12)) + 2) == *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + roff)) + 2)
-                    && (*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + c * 12) & 0xFFF) != 0) {
+                    && *(u16 *)(PS1_P(u8, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[c].node) + 2) == *(u16 *)(PS1_P(u8, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec].node) + 2)
+                    && (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[c].d & 0xFFF) != 0) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
                     D_80097D24++;
```

### fields-key-plain

The second neighbor loop compares the node keys at +2 for c and rec after loading IDX +8. Replace the refused per-neighbor rec * 12 scheduling temporary with the existing IdxRecord node and d fields. Test reusing the origin record across both loops and a halfword-indexed key. Plain trials also remove the frame pad.

Linked comparison: 4/26, 648/648. Normal ELF: 158/162 words, 648/648 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ fields-key-plain/src/main/game_80037534.c
@@ -2,12 +2,10 @@
     u32 x, z, i, nx, nz;
     s32 c;
-    int roff;
     u16 rec;
-    u8 pad[8];

     z = cell >> 8;
     x = cell & 0xFF;
     rec = *(TILE_MAP + x + z * TILE_W);
-    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF) != 0) {
+    if ((((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec].d & 0xFFF) != 0) {
         for (i = 0; i < 8; i++) {
             nx = x + D_80089EEC[i];
@@ -29,8 +27,7 @@
             if (nx < TILE_W && nz < TILE_H) {
                 c = *(TILE_MAP + nx + nz * TILE_W);
-                roff = rec * 12;
                 if ((u32)(c - 1) < 0x7FF && c != rec
-                    && *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + c * 12)) + 2) == *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + roff)) + 2)
-                    && (*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + c * 12) & 0xFFF) != 0) {
+                    && PS1_P(u16, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[c].node)[1] == PS1_P(u16, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec].node)[1]
+                    && (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[c].d & 0xFFF) != 0) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
                     D_80097D24++;
```

### fields-plain

The second neighbor loop compares the node keys at +2 for c and rec after loading IDX +8. Replace the refused per-neighbor rec * 12 scheduling temporary with the existing IdxRecord node and d fields. Test reusing the origin record across both loops and a halfword-indexed key. Plain trials also remove the frame pad.

Linked comparison: 4/26, 648/648. Normal ELF: 158/162 words, 648/648 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ fields-plain/src/main/game_80037534.c
@@ -2,12 +2,10 @@
     u32 x, z, i, nx, nz;
     s32 c;
-    int roff;
     u16 rec;
-    u8 pad[8];

     z = cell >> 8;
     x = cell & 0xFF;
     rec = *(TILE_MAP + x + z * TILE_W);
-    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF) != 0) {
+    if ((((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec].d & 0xFFF) != 0) {
         for (i = 0; i < 8; i++) {
             nx = x + D_80089EEC[i];
@@ -29,8 +27,7 @@
             if (nx < TILE_W && nz < TILE_H) {
                 c = *(TILE_MAP + nx + nz * TILE_W);
-                roff = rec * 12;
                 if ((u32)(c - 1) < 0x7FF && c != rec
-                    && *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + c * 12)) + 2) == *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + roff)) + 2)
-                    && (*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + c * 12) & 0xFFF) != 0) {
+                    && *(u16 *)(PS1_P(u8, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[c].node) + 2) == *(u16 *)(PS1_P(u8, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec].node) + 2)
+                    && (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[c].d & 0xFFF) != 0) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
                     D_80097D24++;
```

### macro-raw-frame

Read the high half of StgNode.key at +2 through its declared 32-bit field. Compare the arithmetic shift with the registered unsigned high-half macro. Group scratchpad 0x44/46/48 as width, height and map address; test whether only the four frame operands still differ.

Linked comparison: 0/0, 648/648. Normal ELF: 162/162 words, 648/648 B, whole MATCH.

```diff
--- BASE/src/main/game_80037534.c
+++ macro-raw-frame/src/main/game_80037534.c
@@ -2,5 +2,4 @@
     u32 x, z, i, nx, nz;
     s32 c;
-    int roff;
     u16 rec;
     u8 pad[8];
@@ -9,5 +8,5 @@
     x = cell & 0xFF;
     rec = *(TILE_MAP + x + z * TILE_W);
-    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF) != 0) {
+    if ((PS1_P(IdxRecord, STAGE_IDX)[rec].d & 0xFFF) != 0) {
         for (i = 0; i < 8; i++) {
             nx = x + D_80089EEC[i];
@@ -29,8 +28,7 @@
             if (nx < TILE_W && nz < TILE_H) {
                 c = *(TILE_MAP + nx + nz * TILE_W);
-                roff = rec * 12;
                 if ((u32)(c - 1) < 0x7FF && c != rec
-                    && *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + c * 12)) + 2) == *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + roff)) + 2)
-                    && (*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + c * 12) & 0xFFF) != 0) {
+                    && PS1_GET_WORD_HI_U16(PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[c].node)->key) == PS1_GET_WORD_HI_U16(PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[rec].node)->key)
+                    && (PS1_P(IdxRecord, STAGE_IDX)[c].d & 0xFFF) != 0) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
                     D_80097D24++;
```

### macro-window-frame

Read the high half of StgNode.key at +2 through its declared 32-bit field. Compare the arithmetic shift with the registered unsigned high-half macro. Group scratchpad 0x44/46/48 as width, height and map address; test whether only the four frame operands still differ.

Linked comparison: 40/1095, 636/648. Normal ELF: 24/162 words, 636/648 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ macro-window-frame/src/main/game_80037534.c
@@ -1,6 +1,10 @@
 void Stage_idx_break_cell_step(u16 cell) {
+    typedef struct {
+        u16 width;
+        u16 height;
+        u32 map;
+    } TileWindow;
     u32 x, z, i, nx, nz;
     s32 c;
-    int roff;
     u16 rec;
     u8 pad[8];
@@ -8,11 +12,11 @@
     z = cell >> 8;
     x = cell & 0xFF;
-    rec = *(TILE_MAP + x + z * TILE_W);
-    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF) != 0) {
+    rec = *(PS1_P(s16, PS1_P(TileWindow, SCRATCHPAD(0x44))->map) + x + z * PS1_P(TileWindow, SCRATCHPAD(0x44))->width);
+    if ((PS1_P(IdxRecord, STAGE_IDX)[rec].d & 0xFFF) != 0) {
         for (i = 0; i < 8; i++) {
             nx = x + D_80089EEC[i];
             nz = z + D_80089EF4[i];
-            if (nx < TILE_W && nz < TILE_H) {
-                c = *(TILE_MAP + nx + nz * TILE_W);
+            if (nx < PS1_P(TileWindow, SCRATCHPAD(0x44))->width && nz < PS1_P(TileWindow, SCRATCHPAD(0x44))->height) {
+                c = *(PS1_P(s16, PS1_P(TileWindow, SCRATCHPAD(0x44))->map) + nx + nz * PS1_P(TileWindow, SCRATCHPAD(0x44))->width);
                 if ((u32)(c - 1) < 0x7FF && c == rec) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
@@ -27,10 +31,9 @@
             nx = x + D_80089EFC[i];
             nz = z + D_80089F00[i];
-            if (nx < TILE_W && nz < TILE_H) {
-                c = *(TILE_MAP + nx + nz * TILE_W);
-                roff = rec * 12;
+            if (nx < PS1_P(TileWindow, SCRATCHPAD(0x44))->width && nz < PS1_P(TileWindow, SCRATCHPAD(0x44))->height) {
+                c = *(PS1_P(s16, PS1_P(TileWindow, SCRATCHPAD(0x44))->map) + nx + nz * PS1_P(TileWindow, SCRATCHPAD(0x44))->width);
                 if ((u32)(c - 1) < 0x7FF && c != rec
-                    && *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + c * 12)) + 2) == *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + roff)) + 2)
-                    && (*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + c * 12) & 0xFFF) != 0) {
+                    && PS1_GET_WORD_HI_U16(PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[c].node)->key) == PS1_GET_WORD_HI_U16(PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[rec].node)->key)
+                    && (PS1_P(IdxRecord, STAGE_IDX)[c].d & 0xFFF) != 0) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
                     D_80097D24++;
```

### macro-window-plain

Read the high half of StgNode.key at +2 through its declared 32-bit field. Compare the arithmetic shift with the registered unsigned high-half macro. Group scratchpad 0x44/46/48 as width, height and map address; test whether only the four frame operands still differ.

Linked comparison: 44/1121, 636/648. Normal ELF: 22/162 words, 636/648 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ macro-window-plain/src/main/game_80037534.c
@@ -1,18 +1,21 @@
 void Stage_idx_break_cell_step(u16 cell) {
+    typedef struct {
+        u16 width;
+        u16 height;
+        u32 map;
+    } TileWindow;
     u32 x, z, i, nx, nz;
     s32 c;
-    int roff;
     u16 rec;
-    u8 pad[8];

     z = cell >> 8;
     x = cell & 0xFF;
-    rec = *(TILE_MAP + x + z * TILE_W);
-    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF) != 0) {
+    rec = *(PS1_P(s16, PS1_P(TileWindow, SCRATCHPAD(0x44))->map) + x + z * PS1_P(TileWindow, SCRATCHPAD(0x44))->width);
+    if ((PS1_P(IdxRecord, STAGE_IDX)[rec].d & 0xFFF) != 0) {
         for (i = 0; i < 8; i++) {
             nx = x + D_80089EEC[i];
             nz = z + D_80089EF4[i];
-            if (nx < TILE_W && nz < TILE_H) {
-                c = *(TILE_MAP + nx + nz * TILE_W);
+            if (nx < PS1_P(TileWindow, SCRATCHPAD(0x44))->width && nz < PS1_P(TileWindow, SCRATCHPAD(0x44))->height) {
+                c = *(PS1_P(s16, PS1_P(TileWindow, SCRATCHPAD(0x44))->map) + nx + nz * PS1_P(TileWindow, SCRATCHPAD(0x44))->width);
                 if ((u32)(c - 1) < 0x7FF && c == rec) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
@@ -27,10 +30,9 @@
             nx = x + D_80089EFC[i];
             nz = z + D_80089F00[i];
-            if (nx < TILE_W && nz < TILE_H) {
-                c = *(TILE_MAP + nx + nz * TILE_W);
-                roff = rec * 12;
+            if (nx < PS1_P(TileWindow, SCRATCHPAD(0x44))->width && nz < PS1_P(TileWindow, SCRATCHPAD(0x44))->height) {
+                c = *(PS1_P(s16, PS1_P(TileWindow, SCRATCHPAD(0x44))->map) + nx + nz * PS1_P(TileWindow, SCRATCHPAD(0x44))->width);
                 if ((u32)(c - 1) < 0x7FF && c != rec
-                    && *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + c * 12)) + 2) == *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + roff)) + 2)
-                    && (*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + c * 12) & 0xFFF) != 0) {
+                    && PS1_GET_WORD_HI_U16(PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[c].node)->key) == PS1_GET_WORD_HI_U16(PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[rec].node)->key)
+                    && (PS1_P(IdxRecord, STAGE_IDX)[c].d & 0xFFF) != 0) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
                     D_80097D24++;
```

### origin-record-key

The second neighbor loop compares the node keys at +2 for c and rec after loading IDX +8. Replace the refused per-neighbor rec * 12 scheduling temporary with the existing IdxRecord node and d fields. Test reusing the origin record across both loops and a halfword-indexed key. Plain trials also remove the frame pad.

Linked comparison: 40/1100, 644/648. Normal ELF: 7/162 words, 644/648 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ origin-record-key/src/main/game_80037534.c
@@ -2,5 +2,5 @@
     u32 x, z, i, nx, nz;
     s32 c;
-    int roff;
+    IdxRecord *origin;
     u16 rec;
     u8 pad[8];
@@ -9,5 +9,6 @@
     x = cell & 0xFF;
     rec = *(TILE_MAP + x + z * TILE_W);
-    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF) != 0) {
+    origin = &((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec];
+    if ((origin->d & 0xFFF) != 0) {
         for (i = 0; i < 8; i++) {
             nx = x + D_80089EEC[i];
@@ -29,8 +30,7 @@
             if (nx < TILE_W && nz < TILE_H) {
                 c = *(TILE_MAP + nx + nz * TILE_W);
-                roff = rec * 12;
                 if ((u32)(c - 1) < 0x7FF && c != rec
-                    && *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + c * 12)) + 2) == *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + roff)) + 2)
-                    && (*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + c * 12) & 0xFFF) != 0) {
+                    && PS1_P(u16, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[c].node)[1] == PS1_P(u16, origin->node)[1]
+                    && (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[c].d & 0xFFF) != 0) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
                     D_80097D24++;
```

### origin-record-key-plain

The second neighbor loop compares the node keys at +2 for c and rec after loading IDX +8. Replace the refused per-neighbor rec * 12 scheduling temporary with the existing IdxRecord node and d fields. Test reusing the origin record across both loops and a halfword-indexed key. Plain trials also remove the frame pad.

Linked comparison: 44/1126, 644/648. Normal ELF: 6/162 words, 644/648 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ origin-record-key-plain/src/main/game_80037534.c
@@ -2,12 +2,12 @@
     u32 x, z, i, nx, nz;
     s32 c;
-    int roff;
+    IdxRecord *origin;
     u16 rec;
-    u8 pad[8];

     z = cell >> 8;
     x = cell & 0xFF;
     rec = *(TILE_MAP + x + z * TILE_W);
-    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF) != 0) {
+    origin = &((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec];
+    if ((origin->d & 0xFFF) != 0) {
         for (i = 0; i < 8; i++) {
             nx = x + D_80089EEC[i];
@@ -29,8 +29,7 @@
             if (nx < TILE_W && nz < TILE_H) {
                 c = *(TILE_MAP + nx + nz * TILE_W);
-                roff = rec * 12;
                 if ((u32)(c - 1) < 0x7FF && c != rec
-                    && *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + c * 12)) + 2) == *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + roff)) + 2)
-                    && (*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + c * 12) & 0xFFF) != 0) {
+                    && PS1_P(u16, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[c].node)[1] == PS1_P(u16, origin->node)[1]
+                    && (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[c].d & 0xFFF) != 0) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
                     D_80097D24++;
```

### shift-raw-frame

Read the high half of StgNode.key at +2 through its declared 32-bit field. Compare the arithmetic shift with the registered unsigned high-half macro. Group scratchpad 0x44/46/48 as width, height and map address; test whether only the four frame operands still differ.

Linked comparison: 0/0, 648/648. Normal ELF: 162/162 words, 648/648 B, whole MATCH.

```diff
--- BASE/src/main/game_80037534.c
+++ shift-raw-frame/src/main/game_80037534.c
@@ -2,5 +2,4 @@
     u32 x, z, i, nx, nz;
     s32 c;
-    int roff;
     u16 rec;
     u8 pad[8];
@@ -9,5 +8,5 @@
     x = cell & 0xFF;
     rec = *(TILE_MAP + x + z * TILE_W);
-    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF) != 0) {
+    if ((PS1_P(IdxRecord, STAGE_IDX)[rec].d & 0xFFF) != 0) {
         for (i = 0; i < 8; i++) {
             nx = x + D_80089EEC[i];
@@ -29,8 +28,7 @@
             if (nx < TILE_W && nz < TILE_H) {
                 c = *(TILE_MAP + nx + nz * TILE_W);
-                roff = rec * 12;
                 if ((u32)(c - 1) < 0x7FF && c != rec
-                    && *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + c * 12)) + 2) == *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + roff)) + 2)
-                    && (*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + c * 12) & 0xFFF) != 0) {
+                    && (PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[c].node)->key >> 16) == (PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[rec].node)->key >> 16)
+                    && (PS1_P(IdxRecord, STAGE_IDX)[c].d & 0xFFF) != 0) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
                     D_80097D24++;
```

### shift-window-frame

Read the high half of StgNode.key at +2 through its declared 32-bit field. Compare the arithmetic shift with the registered unsigned high-half macro. Group scratchpad 0x44/46/48 as width, height and map address; test whether only the four frame operands still differ.

Linked comparison: 40/1095, 636/648. Normal ELF: 24/162 words, 636/648 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ shift-window-frame/src/main/game_80037534.c
@@ -1,6 +1,10 @@
 void Stage_idx_break_cell_step(u16 cell) {
+    typedef struct {
+        u16 width;
+        u16 height;
+        u32 map;
+    } TileWindow;
     u32 x, z, i, nx, nz;
     s32 c;
-    int roff;
     u16 rec;
     u8 pad[8];
@@ -8,11 +12,11 @@
     z = cell >> 8;
     x = cell & 0xFF;
-    rec = *(TILE_MAP + x + z * TILE_W);
-    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF) != 0) {
+    rec = *(PS1_P(s16, PS1_P(TileWindow, SCRATCHPAD(0x44))->map) + x + z * PS1_P(TileWindow, SCRATCHPAD(0x44))->width);
+    if ((PS1_P(IdxRecord, STAGE_IDX)[rec].d & 0xFFF) != 0) {
         for (i = 0; i < 8; i++) {
             nx = x + D_80089EEC[i];
             nz = z + D_80089EF4[i];
-            if (nx < TILE_W && nz < TILE_H) {
-                c = *(TILE_MAP + nx + nz * TILE_W);
+            if (nx < PS1_P(TileWindow, SCRATCHPAD(0x44))->width && nz < PS1_P(TileWindow, SCRATCHPAD(0x44))->height) {
+                c = *(PS1_P(s16, PS1_P(TileWindow, SCRATCHPAD(0x44))->map) + nx + nz * PS1_P(TileWindow, SCRATCHPAD(0x44))->width);
                 if ((u32)(c - 1) < 0x7FF && c == rec) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
@@ -27,10 +31,9 @@
             nx = x + D_80089EFC[i];
             nz = z + D_80089F00[i];
-            if (nx < TILE_W && nz < TILE_H) {
-                c = *(TILE_MAP + nx + nz * TILE_W);
-                roff = rec * 12;
+            if (nx < PS1_P(TileWindow, SCRATCHPAD(0x44))->width && nz < PS1_P(TileWindow, SCRATCHPAD(0x44))->height) {
+                c = *(PS1_P(s16, PS1_P(TileWindow, SCRATCHPAD(0x44))->map) + nx + nz * PS1_P(TileWindow, SCRATCHPAD(0x44))->width);
                 if ((u32)(c - 1) < 0x7FF && c != rec
-                    && *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + c * 12)) + 2) == *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + roff)) + 2)
-                    && (*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + c * 12) & 0xFFF) != 0) {
+                    && (PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[c].node)->key >> 16) == (PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[rec].node)->key >> 16)
+                    && (PS1_P(IdxRecord, STAGE_IDX)[c].d & 0xFFF) != 0) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
                     D_80097D24++;
```

### shift-window-plain

Read the high half of StgNode.key at +2 through its declared 32-bit field. Compare the arithmetic shift with the registered unsigned high-half macro. Group scratchpad 0x44/46/48 as width, height and map address; test whether only the four frame operands still differ.

Linked comparison: 44/1121, 636/648. Normal ELF: 22/162 words, 636/648 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ shift-window-plain/src/main/game_80037534.c
@@ -1,18 +1,21 @@
 void Stage_idx_break_cell_step(u16 cell) {
+    typedef struct {
+        u16 width;
+        u16 height;
+        u32 map;
+    } TileWindow;
     u32 x, z, i, nx, nz;
     s32 c;
-    int roff;
     u16 rec;
-    u8 pad[8];

     z = cell >> 8;
     x = cell & 0xFF;
-    rec = *(TILE_MAP + x + z * TILE_W);
-    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + rec * 12) & 0xFFF) != 0) {
+    rec = *(PS1_P(s16, PS1_P(TileWindow, SCRATCHPAD(0x44))->map) + x + z * PS1_P(TileWindow, SCRATCHPAD(0x44))->width);
+    if ((PS1_P(IdxRecord, STAGE_IDX)[rec].d & 0xFFF) != 0) {
         for (i = 0; i < 8; i++) {
             nx = x + D_80089EEC[i];
             nz = z + D_80089EF4[i];
-            if (nx < TILE_W && nz < TILE_H) {
-                c = *(TILE_MAP + nx + nz * TILE_W);
+            if (nx < PS1_P(TileWindow, SCRATCHPAD(0x44))->width && nz < PS1_P(TileWindow, SCRATCHPAD(0x44))->height) {
+                c = *(PS1_P(s16, PS1_P(TileWindow, SCRATCHPAD(0x44))->map) + nx + nz * PS1_P(TileWindow, SCRATCHPAD(0x44))->width);
                 if ((u32)(c - 1) < 0x7FF && c == rec) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
@@ -27,10 +30,9 @@
             nx = x + D_80089EFC[i];
             nz = z + D_80089F00[i];
-            if (nx < TILE_W && nz < TILE_H) {
-                c = *(TILE_MAP + nx + nz * TILE_W);
-                roff = rec * 12;
+            if (nx < PS1_P(TileWindow, SCRATCHPAD(0x44))->width && nz < PS1_P(TileWindow, SCRATCHPAD(0x44))->height) {
+                c = *(PS1_P(s16, PS1_P(TileWindow, SCRATCHPAD(0x44))->map) + nx + nz * PS1_P(TileWindow, SCRATCHPAD(0x44))->width);
                 if ((u32)(c - 1) < 0x7FF && c != rec
-                    && *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + c * 12)) + 2) == *(u16 *)(PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + roff)) + 2)
-                    && (*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + c * 12) & 0xFFF) != 0) {
+                    && (PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[c].node)->key >> 16) == (PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[rec].node)->key >> 16)
+                    && (PS1_P(IdxRecord, STAGE_IDX)[c].d & 0xFFF) != 0) {
                     D_8009A378[D_80097D24] = nx + (nz << 8);
                     D_80097D24++;
```

## Player_step_request

### snapshot-word

Separate the four linked words from the unchecked tail, or copy the selected word through its byte representation. The 704-byte baseline reproduces the original hold-off access in phases 1 and 3. All possible u8 values still require an accounted-for source extent.

Linked comparison: 50/2333, 768/704. Normal ELF: 60/192 words, 768/704 B, differs.

```diff
--- BASE/src/main/game_80063BA8.c
+++ snapshot-word/src/main/game_80063BA8.c
@@ -2,4 +2,5 @@
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     ReqRec *req = D_800987B0;
+    u32 hold;

     if ((s8)req->active == 0) {
@@ -27,5 +28,6 @@
             Moji_work_stop_all();
         }
-        if ((D_80098A58[0] & REQ_HOLD_BITS(req->arg_a)) != 0) {
+        memcpy(&hold, PS1_P(u8, PS1_A(Player_request_hold_bits) + (u32)req->arg_a * 4), sizeof(hold));
+        if ((D_80098A58[0] & hold) != 0) {
             break;
         }
@@ -56,5 +58,6 @@
             Moji_work_stop_all();
         }
-        if ((D_80098A58[0] & REQ_HOLD_BITS(req->arg_a)) != 0) {
+        memcpy(&hold, PS1_P(u8, PS1_A(Player_request_hold_bits) + (u32)req->arg_a * 4), sizeof(hold));
+        if ((D_80098A58[0] & hold) != 0) {
             break;
         }
```

### table-snapshot

Separate the four linked words from the unchecked tail, or copy the selected word through its byte representation. The 704-byte baseline reproduces the original hold-off access in phases 1 and 3. All possible u8 values still require an accounted-for source extent.

Linked comparison: 70/3673, 824/704. Normal ELF: 56/206 words, 824/704 B, differs.

```diff
--- BASE/src/main/game_80063BA8.c
+++ table-snapshot/src/main/game_80063BA8.c
@@ -2,4 +2,5 @@
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     ReqRec *req = D_800987B0;
+    u32 hold;

     if ((s8)req->active == 0) {
@@ -27,5 +28,10 @@
             Moji_work_stop_all();
         }
-        if ((D_80098A58[0] & REQ_HOLD_BITS(req->arg_a)) != 0) {
+        if (req->arg_a < 4) {
+            hold = Player_request_hold_bits[req->arg_a];
+        } else {
+            memcpy(&hold, PS1_P(u8, PS1_A(Player_request_hold_bits) + (u32)req->arg_a * 4), sizeof(hold));
+        }
+        if ((D_80098A58[0] & hold) != 0) {
             break;
         }
@@ -56,5 +62,10 @@
             Moji_work_stop_all();
         }
-        if ((D_80098A58[0] & REQ_HOLD_BITS(req->arg_a)) != 0) {
+        if (req->arg_a < 4) {
+            hold = Player_request_hold_bits[req->arg_a];
+        } else {
+            memcpy(&hold, PS1_P(u8, PS1_A(Player_request_hold_bits) + (u32)req->arg_a * 4), sizeof(hold));
+        }
+        if ((D_80098A58[0] & hold) != 0) {
             break;
         }
```

### table-tail

Separate the four linked words from the unchecked tail, or copy the selected word through its byte representation. The 704-byte baseline reproduces the original hold-off access in phases 1 and 3. All possible u8 values still require an accounted-for source extent.

Linked comparison: 12/80, 704/704. Normal ELF: 164/176 words, 704/704 B, differs.

```diff
--- BASE/src/main/game_80063BA8.c
+++ table-tail/src/main/game_80063BA8.c
@@ -27,5 +27,5 @@
             Moji_work_stop_all();
         }
-        if ((D_80098A58[0] & REQ_HOLD_BITS(req->arg_a)) != 0) {
+        if ((D_80098A58[0] & (req->arg_a < 4 ? Player_request_hold_bits[req->arg_a] : REQ_HOLD_BITS(req->arg_a))) != 0) {
             break;
         }
@@ -56,5 +56,5 @@
             Moji_work_stop_all();
         }
-        if ((D_80098A58[0] & REQ_HOLD_BITS(req->arg_a)) != 0) {
+        if ((D_80098A58[0] & (req->arg_a < 4 ? Player_request_hold_bits[req->arg_a] : REQ_HOLD_BITS(req->arg_a))) != 0) {
             break;
         }
```

## Actor_action_aim_target

### init-fallthrough

Use the already-tested manual-aim mask as the call input or preserve the record argument from its first field access; the target fills the call slot with the record.

Linked comparison: 1/200, 712/712. Normal ELF: 177/178 words, 712/712 B, differs.

```diff
--- BASE/src/main/game_8003BE40.c
+++ init-fallthrough/src/main/game_8003BE40.c
@@ -4,5 +4,7 @@
     s16 cur2, step;

-    if (rec[0xA] == 0) {
+    if (rec[0xA] != 0) {
+        goto initialized;
+    } else {
         rec[0xA] = 1;
         *(s16 *)(rec + 0x44) = 0;
@@ -13,4 +15,5 @@
         *(s16 *)(rec + 0x10E) = 0;
     }
+initialized:
     tgt = Nearobj_target[0];
     if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, 2) != 0) {
```

### manual-mode-variable

Use the already-tested manual-aim mask as the call input or preserve the record argument from its first field access; the target fills the call slot with the record.

Linked comparison: 1/200, 712/712. Normal ELF: 177/178 words, 712/712 B, differs.

```diff
--- BASE/src/main/game_8003BE40.c
+++ manual-mode-variable/src/main/game_8003BE40.c
@@ -1,3 +1,4 @@
 void Actor_action_aim_target(u8 *rec) {
+    enum { manual_mode = 2 };
     u32 tgt;
     s32 aim, cur;
@@ -14,6 +15,6 @@
     }
     tgt = Nearobj_target[0];
-    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, 2) != 0) {
-        Actor_aim_pitch_from_input(rec, 2, 0x40);
+    if (tgt == 0 || !(D_80098B18[0] & manual_mode) || Actor_manual_aim_requested(rec, manual_mode) != 0) {
+        Actor_aim_pitch_from_input(rec, manual_mode, 0x40);
         Camera_set_aim_pitch(*(s16 *)(rec + 0x108), 0x15E); /* PS1-layout: actor aim pitch */
         *(s16 *)(rec + 0x10E) = 0;
```

### record-on-both-calls

Use the already-tested manual-aim mask as the call input or preserve the record argument from its first field access; the target fills the call slot with the record.

Linked comparison: 28/395, 716/712. Normal ELF: 9/179 words, 716/712 B, differs.

```diff
--- BASE/src/main/game_8003BE40.c
+++ record-on-both-calls/src/main/game_8003BE40.c
@@ -1,4 +1,5 @@
 void Actor_action_aim_target(u8 *rec) {
     u32 tgt;
+    void *actor = rec;
     s32 aim, cur;
     s16 cur2, step;
@@ -14,6 +15,6 @@
     }
     tgt = Nearobj_target[0];
-    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, 2) != 0) {
-        Actor_aim_pitch_from_input(rec, 2, 0x40);
+    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(actor, 2) != 0) {
+        Actor_aim_pitch_from_input(actor, 2, 0x40);
         Camera_set_aim_pitch(*(s16 *)(rec + 0x108), 0x15E); /* PS1-layout: actor aim pitch */
         *(s16 *)(rec + 0x10E) = 0;
```

### target-after-init

Use the already-tested manual-aim mask as the call input or preserve the record argument from its first field access; the target fills the call slot with the record.

Linked comparison: 1/200, 712/712. Normal ELF: 177/178 words, 712/712 B, differs.

```diff
--- BASE/src/main/game_8003BE40.c
+++ target-after-init/src/main/game_8003BE40.c
@@ -13,6 +13,5 @@
         *(s16 *)(rec + 0x10E) = 0;
     }
-    tgt = Nearobj_target[0];
-    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, 2) != 0) {
+    if ((tgt = Nearobj_target[0]) == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, 2) != 0) {
         Actor_aim_pitch_from_input(rec, 2, 0x40);
         Camera_set_aim_pitch(*(s16 *)(rec + 0x108), 0x15E); /* PS1-layout: actor aim pitch */
```

### tested-mask

Use the already-tested manual-aim mask as the call input or preserve the record argument from its first field access; the target fills the call slot with the record.

Linked comparison: 3/215, 712/712. Normal ELF: 175/178 words, 712/712 B, differs.

```diff
--- BASE/src/main/game_8003BE40.c
+++ tested-mask/src/main/game_8003BE40.c
@@ -1,4 +1,4 @@
 void Actor_action_aim_target(u8 *rec) {
-    u32 tgt;
+    u32 tgt, mode;
     s32 aim, cur;
     s16 cur2, step;
@@ -14,5 +14,5 @@
     }
     tgt = Nearobj_target[0];
-    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, 2) != 0) {
+    if (tgt == 0 || !(mode = D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, mode) != 0) {
         Actor_aim_pitch_from_input(rec, 2, 0x40);
         Camera_set_aim_pitch(*(s16 *)(rec + 0x108), 0x15E); /* PS1-layout: actor aim pitch */
```

## Memory_range_zero

### byte-parameter

Advance the incoming parameter directly and keep the endpoint in the caller register.

Linked comparison: 4/265, 28/20. Normal ELF: 1/7 words, 28/20 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ byte-parameter/src/main/game_80017618.c
@@ -1,9 +1,10 @@
 void Memory_range_zero(void *first, void *last) {
-    u32 *p = first;
-    u32 *end = last;
-
     do {
-        *p = 0;
+        *(u32 *)first = 0;
         PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+        if (last == first) {
+            break;
+        }
+        first = (u32 *)first + 1;
+    } while (1);
 }
```

### cursor-result

Tie the loop test to the destination of the completed store, with a postincremented cursor.

Linked comparison: 4/370, 24/20. Normal ELF: 0/6 words, 24/20 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ cursor-result/src/main/game_80017618.c
@@ -1,9 +1,9 @@
 void Memory_range_zero(void *first, void *last) {
-    u32 *p = first;
-    u32 *end = last;
-
+    u32 *cursor = first;
+    u32 *written;
     do {
-        *p = 0;
+        written = cursor++;
+        *written = 0;
         PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+    } while (last != written);
 }
```

### inclusive-order

Test the advanced cursor against the inclusive end. The ordered test assumes an ordered range and is diagnostic only.

Linked comparison: 4/460, 28/20. Normal ELF: 2/7 words, 28/20 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ inclusive-order/src/main/game_80017618.c
@@ -2,8 +2,8 @@
     u32 *p = first;
     u32 *end = last;
-
     do {
         *p = 0;
         PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+        p++;
+    } while (p <= end);
 }
```

### indexed-end

Give the inclusive endpoint its own exit before incrementing, eliminating a live old cursor on exit.

Linked comparison: 2/300, 24/20. Normal ELF: 0/6 words, 24/20 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ indexed-end/src/main/game_80017618.c
@@ -1,9 +1,12 @@
 void Memory_range_zero(void *first, void *last) {
-    u32 *p = first;
+    u32 *cursor = first;
     u32 *end = last;
-
-    do {
-        *p = 0;
+    for (;;) {
+        *cursor = 0;
         PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+        if (end == cursor) {
+            return;
+        }
+        ++cursor;
+    }
 }
```

### next-address

Test the advanced cursor against the inclusive end. The ordered test assumes an ordered range and is diagnostic only.

Linked comparison: 4/270, 28/20. Normal ELF: 2/7 words, 28/20 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ next-address/src/main/game_80017618.c
@@ -2,8 +2,8 @@
     u32 *p = first;
     u32 *end = last;
-
     do {
         *p = 0;
         PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+        ++p;
+    } while (p - 1 != end);
 }
```

### simultaneous-end

Test the advanced cursor against the inclusive end. The ordered test assumes an ordered range and is diagnostic only.

Linked comparison: 3/260, 28/20. Normal ELF: 2/7 words, 28/20 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ simultaneous-end/src/main/game_80017618.c
@@ -2,8 +2,8 @@
     u32 *p = first;
     u32 *end = last;
-
     do {
         *p = 0;
         PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+        p++;
+    } while (end + 1 != p);
 }
```

## Memory_range_is_clear

### scan-assigned-comparison

Bind the comparison constant to the result at the common exit. The target returns the already-live sentinel on mismatch.

Linked comparison: 12/1175, 52/40. Normal ELF: 0/13 words, 52/40 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ scan-assigned-comparison/src/main/game_80017618.c
@@ -1,11 +1,13 @@
 s32 Memory_range_is_clear(s32 *first, s32 *last) {
-    for (;;) {
-        if (*first != -1) {
-            return -1;
+    s32 result;
+    do {
+        if ((result = -1) != *first) {
+            break;
         }
-        if (last == first) {
-            return 0;
+        if (last == first++) {
+            result = 0;
+            break;
         }
-        first++;
-    }
+    } while (1);
+    return result;
 }
```

### scan-conditional-result

Bind the comparison constant to the result at the common exit. The target returns the already-live sentinel on mismatch.

Linked comparison: 5/315, 44/40. Normal ELF: 1/11 words, 44/40 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ scan-conditional-result/src/main/game_80017618.c
@@ -1,11 +1,10 @@
 s32 Memory_range_is_clear(s32 *first, s32 *last) {
-    for (;;) {
-        if (*first != -1) {
+    s32 result;
+    do {
+        result = *first;
+        if (result != -1) {
             return -1;
         }
-        if (last == first) {
-            return 0;
-        }
-        first++;
-    }
+    } while (last != first++);
+    return ~result;
 }
```

### scan-outer-sentinel

Bind the comparison constant to the result at the common exit. The target returns the already-live sentinel on mismatch.

Linked comparison: 11/1180, 60/40. Normal ELF: 0/15 words, 60/40 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ scan-outer-sentinel/src/main/game_80017618.c
@@ -1,11 +1,11 @@
 s32 Memory_range_is_clear(s32 *first, s32 *last) {
-    for (;;) {
-        if (*first != -1) {
-            return -1;
+    s32 result = -1;
+    while (*first == result) {
+        if (first == last) {
+            result = 0;
+            break;
         }
-        if (last == first) {
-            return 0;
-        }
-        first++;
+        ++first;
     }
+    return result;
 }
```

### scan-shared-exit

Bind the comparison constant to the result at the common exit. The target returns the already-live sentinel on mismatch.

Linked comparison: 10/915, 52/40. Normal ELF: 0/13 words, 52/40 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ scan-shared-exit/src/main/game_80017618.c
@@ -1,11 +1,11 @@
 s32 Memory_range_is_clear(s32 *first, s32 *last) {
-    for (;;) {
-        if (*first != -1) {
-            return -1;
+    s32 result = 0;
+    do {
+        s32 word = *first;
+        if (word != -1) {
+            result = -1;
+            break;
         }
-        if (last == first) {
-            return 0;
-        }
-        first++;
-    }
+    } while (last != first++);
+    return result;
 }
```

### scanned-result

Use the cleared word as the failure return and govern iteration with the loaded value.

Linked comparison: 9/1040, 48/40. Normal ELF: 0/12 words, 48/40 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ scanned-result/src/main/game_80017618.c
@@ -1,6 +1,8 @@
 s32 Memory_range_is_clear(s32 *first, s32 *last) {
-    for (;;) {
-        if (*first != -1) {
-            return -1;
+    s32 word;
+    do {
+        word = *first;
+        if (~word) {
+            break;
         }
         if (last == first) {
@@ -8,4 +10,5 @@
         }
         first++;
-    }
+    } while (1);
+    return -1;
 }
```

### value-exit

Use the cleared word as the failure return and govern iteration with the loaded value.

Linked comparison: 6/325, 44/40. Normal ELF: 1/11 words, 44/40 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ value-exit/src/main/game_80017618.c
@@ -1,11 +1,9 @@
 s32 Memory_range_is_clear(s32 *first, s32 *last) {
-    for (;;) {
-        if (*first != -1) {
-            return -1;
+    s32 result = -1;
+    do {
+        if (result != *first) {
+            return result;
         }
-        if (last == first) {
-            return 0;
-        }
-        first++;
-    }
+    } while (last != first++);
+    return 0;
 }
```

### value-loop

Use the cleared word as the failure return and govern iteration with the loaded value.

Linked comparison: 13/1285, 64/40. Normal ELF: 1/16 words, 64/40 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ value-loop/src/main/game_80017618.c
@@ -1,11 +1,9 @@
 s32 Memory_range_is_clear(s32 *first, s32 *last) {
-    for (;;) {
-        if (*first != -1) {
-            return -1;
-        }
-        if (last == first) {
+    s32 cleared = -1;
+    while (cleared == *first) {
+        if (last == first++) {
             return 0;
         }
-        first++;
     }
+    return cleared;
 }
```

## Memory_range_clear

### byte-parameter

Advance the incoming parameter directly and keep the endpoint in the caller register.

Linked comparison: 4/265, 32/24. Normal ELF: 2/8 words, 32/24 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ byte-parameter/src/main/game_80017618.c
@@ -1,8 +1,9 @@
 void Memory_range_clear(void *first, void *last) {
-    s32 *p = first;
-    s32 *end = last;
-
     do {
-        *p = -1;
-    } while (end != p++);
+        *(s32 *)first = -1;
+        if (last == first) {
+            break;
+        }
+        first = (s32 *)first + 1;
+    } while (1);
 }
```

### cursor-result

Tie the loop test to the destination of the completed store, with a postincremented cursor.

Linked comparison: 5/375, 28/24. Normal ELF: 0/7 words, 28/24 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ cursor-result/src/main/game_80017618.c
@@ -1,8 +1,8 @@
 void Memory_range_clear(void *first, void *last) {
-    s32 *p = first;
-    s32 *end = last;
-
+    s32 *cursor = first;
+    s32 *written;
     do {
-        *p = -1;
-    } while (end != p++);
+        written = cursor++;
+        *written = -1;
+    } while (last != written);
 }
```

### inclusive-order

Test the advanced cursor against the inclusive end. The ordered test assumes an ordered range and is diagnostic only.

Linked comparison: 6/470, 32/24. Normal ELF: 1/8 words, 32/24 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ inclusive-order/src/main/game_80017618.c
@@ -2,7 +2,7 @@
     s32 *p = first;
     s32 *end = last;
-
     do {
         *p = -1;
-    } while (end != p++);
+        p++;
+    } while (p <= end);
 }
```

### indexed-end

Give the inclusive endpoint its own exit before incrementing, eliminating a live old cursor on exit.

Linked comparison: 2/300, 28/24. Normal ELF: 1/7 words, 28/24 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ indexed-end/src/main/game_80017618.c
@@ -1,8 +1,11 @@
 void Memory_range_clear(void *first, void *last) {
-    s32 *p = first;
+    s32 *cursor = first;
     s32 *end = last;
-
-    do {
-        *p = -1;
-    } while (end != p++);
+    for (;;) {
+        *cursor = -1;
+        if (end == cursor) {
+            return;
+        }
+        ++cursor;
+    }
 }
```

### next-address

Test the advanced cursor against the inclusive end. The ordered test assumes an ordered range and is diagnostic only.

Linked comparison: 6/280, 32/24. Normal ELF: 1/8 words, 32/24 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ next-address/src/main/game_80017618.c
@@ -2,7 +2,7 @@
     s32 *p = first;
     s32 *end = last;
-
     do {
         *p = -1;
-    } while (end != p++);
+        ++p;
+    } while (p - 1 != end);
 }
```

### simultaneous-end

Test the advanced cursor against the inclusive end. The ordered test assumes an ordered range and is diagnostic only.

Linked comparison: 3/260, 32/24. Normal ELF: 3/8 words, 32/24 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ simultaneous-end/src/main/game_80017618.c
@@ -2,7 +2,7 @@
     s32 *p = first;
     s32 *end = last;
-
     do {
         *p = -1;
-    } while (end != p++);
+        p++;
+    } while (end + 1 != p);
 }
```

## func_80031F84

### angle-delta-once

Change the first use and lifetime of the saved angle while preserving the s32 mode parameter (M27).

Linked comparison: 25/1475, 284/308. Normal ELF: 15/77 words, 284/308 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ angle-delta-once/src/main/game_80031618.c
@@ -2,4 +2,5 @@
     s32 result = 0;
     s32 target_bearing;
+    s32 angle_delta;

     if (to->pad & 1) {
@@ -8,8 +9,9 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
+    angle_delta = (s16)target_bearing - angle;
     if ((quadrants & 0xFFFF) == 0) {
         s32 bearing = (s16)target_bearing;

-        if (((bearing - angle + 0x400) & 0xFFF) < 0x800) {
+        if (((angle_delta + 0x400) & 0xFFF) < 0x800) {
             result = (bearing + 0x800) & 0xFFF;
         } else {
@@ -18,5 +20,4 @@
     } else {
         s32 bearing = (s16)target_bearing;
-        s32 angle_delta = bearing - angle;

         if (((angle_delta + 0x200) & 0xFFF) < 0x400) {
```

### farm-mode

Decode the actual low sixteen mode bits before the bearing call; preserve full-width parameter ABI.

Linked comparison: 0/0, 308/308. Normal ELF: 77/77 words, 308/308 B, whole MATCH.

```diff
--- BASE/src/main/game_80031618.c
+++ farm-mode/src/main/game_80031618.c
@@ -2,4 +2,6 @@
     s32 result = 0;
     s32 target_bearing;
+
+    u16 mode = (u16)quadrants;

     if (to->pad & 1) {
@@ -8,5 +10,5 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    if (!mode) {
         s32 bearing = (s16)target_bearing;

```

### farm-mode-center

Decode the actual low sixteen mode bits before the bearing call; preserve full-width parameter ABI.

Linked comparison: 0/0, 308/308. Normal ELF: 77/77 words, 308/308 B, whole MATCH.

```diff
--- BASE/src/main/game_80031618.c
+++ farm-mode-center/src/main/game_80031618.c
@@ -2,4 +2,6 @@
     s32 result = 0;
     s32 target_bearing;
+
+    u16 mode = (u16)quadrants;

     if (to->pad & 1) {
@@ -8,5 +10,5 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    if (!mode) {
         s32 bearing = (s16)target_bearing;

@@ -18,5 +20,6 @@
     } else {
         s32 bearing = (s16)target_bearing;
-        s32 angle_delta = bearing - angle;
+        s16 center = angle;
+        s32 angle_delta = bearing - center;

         if (((angle_delta + 0x200) & 0xFFF) < 0x400) {
```

### mask-mode

Decode the actual low sixteen mode bits before the bearing call; preserve full-width parameter ABI.

Linked comparison: 5/600, 308/308. Normal ELF: 58/77 words, 308/308 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ mask-mode/src/main/game_80031618.c
@@ -2,4 +2,6 @@
     s32 result = 0;
     s32 target_bearing;
+
+    u32 mode = quadrants & 0xffff;

     if (to->pad & 1) {
@@ -8,5 +10,5 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    if (!mode) {
         s32 bearing = (s16)target_bearing;

```

### mask-parameter

Decode the actual low sixteen mode bits before the bearing call; preserve full-width parameter ABI.

Linked comparison: 12/643, 308/308. Normal ELF: 52/77 words, 308/308 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ mask-parameter/src/main/game_80031618.c
@@ -2,4 +2,6 @@
     s32 result = 0;
     s32 target_bearing;
+
+    quadrants &= 0xffff;

     if (to->pad & 1) {
@@ -8,5 +10,5 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    if (!quadrants) {
         s32 bearing = (s16)target_bearing;

```

### mode-after-bearing

Change the first use and lifetime of the saved angle while preserving the s32 mode parameter (M27).

Linked comparison: 5/25, 308/308. Normal ELF: 72/77 words, 308/308 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ mode-after-bearing/src/main/game_80031618.c
@@ -8,5 +8,5 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    if (!(u16)quadrants) {
         s32 bearing = (s16)target_bearing;

@@ -18,5 +18,6 @@
     } else {
         s32 bearing = (s16)target_bearing;
-        s32 angle_delta = bearing - angle;
+        s16 center = angle;
+        s32 angle_delta = bearing - center;

         if (((angle_delta + 0x200) & 0xFFF) < 0x400) {
```

### normalize

Normalize the low-word input in its native word type or select bearing arguments before the call.

Linked comparison: 12/643, 308/308. Normal ELF: 52/77 words, 308/308 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ normalize/src/main/game_80031618.c
@@ -2,4 +2,6 @@
     s32 result = 0;
     s32 target_bearing;
+
+    quadrants = (u16)quadrants;

     if (to->pad & 1) {
@@ -8,5 +10,5 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    if (!quadrants) {
         s32 bearing = (s16)target_bearing;

```

### one-bearing

Change the first use and lifetime of the saved angle while preserving the s32 mode parameter (M27).

Linked comparison: 22/930, 292/308. Normal ELF: 22/77 words, 292/308 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ one-bearing/src/main/game_80031618.c
@@ -2,4 +2,5 @@
     s32 result = 0;
     s32 target_bearing;
+    s32 bearing;

     if (to->pad & 1) {
@@ -8,6 +9,6 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
+    bearing = (s16)target_bearing;
     if ((quadrants & 0xFFFF) == 0) {
-        s32 bearing = (s16)target_bearing;

         if (((bearing - angle + 0x400) & 0xFFF) < 0x800) {
@@ -17,5 +18,4 @@
         }
     } else {
-        s32 bearing = (s16)target_bearing;
         s32 angle_delta = bearing - angle;

```

### order-angle

Normalize the low-word input in its native word type or select bearing arguments before the call.

Linked comparison: 5/25, 308/308. Normal ELF: 72/77 words, 308/308 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ order-angle/src/main/game_80031618.c
@@ -2,4 +2,6 @@
     s32 result = 0;
     s32 target_bearing;
+
+    angle = (s16)angle;

     if (to->pad & 1) {
@@ -8,5 +10,5 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    if (!(u16)quadrants) {
         s32 bearing = (s16)target_bearing;

```

### order-args

Normalize the low-word input in its native word type or select bearing arguments before the call.

Linked comparison: 6/61, 308/308. Normal ELF: 71/77 words, 308/308 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ order-args/src/main/game_80031618.c
@@ -3,10 +3,10 @@
     s32 target_bearing;

-    if (to->pad & 1) {
-        target_bearing = Bearing_between_svec(from, to);
-    } else {
-        target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
+    if (!(to->pad & 1)) {
+        from = to;
+        to = (SVECTOR *)Bearing_default_target;
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    target_bearing = Bearing_between_svec(from, to);
+    if (!(u16)quadrants) {
         s32 bearing = (s16)target_bearing;

```

### two-sectors

Decode the actual low sixteen mode bits before the bearing call; preserve full-width parameter ABI.

Linked comparison: 12/730, 312/308. Normal ELF: 18/78 words, 312/308 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ two-sectors/src/main/game_80031618.c
@@ -2,4 +2,6 @@
     s32 result = 0;
     s32 target_bearing;
+
+    s32 two_sectors = (u16)quadrants == 0;

     if (to->pad & 1) {
@@ -8,5 +10,5 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    if (two_sectors) {
         s32 bearing = (s16)target_bearing;

```

### unsigned-value

Normalize the low-word input in its native word type or select bearing arguments before the call.

Linked comparison: 5/600, 308/308. Normal ELF: 58/77 words, 308/308 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ unsigned-value/src/main/game_80031618.c
@@ -2,4 +2,6 @@
     s32 result = 0;
     s32 target_bearing;
+
+    u32 mode = (u16)quadrants;

     if (to->pad & 1) {
@@ -8,5 +10,5 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    if (!mode) {
         s32 bearing = (s16)target_bearing;

```

### width-at-use

Change the first use and lifetime of the saved angle while preserving the s32 mode parameter (M27).

Linked comparison: 5/25, 308/308. Normal ELF: 72/77 words, 308/308 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ width-at-use/src/main/game_80031618.c
@@ -8,8 +8,9 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    if ((u16)quadrants == 0) {
         s32 bearing = (s16)target_bearing;
+        s32 center = angle;

-        if (((bearing - angle + 0x400) & 0xFFF) < 0x800) {
+        if (((bearing - center + 0x400) & 0xFFF) < 0x800) {
             result = (bearing + 0x800) & 0xFFF;
         } else {
@@ -18,5 +19,6 @@
     } else {
         s32 bearing = (s16)target_bearing;
-        s32 angle_delta = bearing - angle;
+        s32 center = angle;
+        s32 angle_delta = bearing - center;

         if (((angle_delta + 0x200) & 0xFFF) < 0x400) {
```

### word-value

Normalize the low-word input in its native word type or select bearing arguments before the call.

Linked comparison: 5/600, 308/308. Normal ELF: 58/77 words, 308/308 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ word-value/src/main/game_80031618.c
@@ -2,4 +2,6 @@
     s32 result = 0;
     s32 target_bearing;
+
+    s32 mode = (u16)quadrants;

     if (to->pad & 1) {
@@ -8,5 +10,5 @@
         target_bearing = Bearing_between_svec(to, (SVECTOR *)Bearing_default_target);
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    if (!mode) {
         s32 bearing = (s16)target_bearing;

```

## Model_draw_jointed_unflagged

### depth

At 101c–1028 the target materializes the fog table base separately from its byte index. Bind the declared table across projection or clipping, and test an unsigned index following positive depth clipping.

Linked comparison: 9/535, 1248/1252. Normal ELF: 52/313 words, 1248/1252 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ depth/src/main/game_8002D004.c
@@ -5,4 +5,5 @@
     s32 i;
     s32 col;       /* the base colour (0: each joint has its own) */
+    const u8 *fog;
     s32 joint_col;

@@ -16,4 +17,5 @@
     gte_swc2(14, sxy, 0);
     gte_mfc2_sz3q(&z);
+    fog = Fog_depth_factors;
     if (*(u16 *)SPAD(6) < z) {
         return;
@@ -28,5 +30,5 @@
         return;
     }
-    *(u32 *)SPAD(0xE0) = Fog_depth_factors[(z / 128) & 0x1F] << 16;
+    *(u32 *)SPAD(0xE0) = fog[(z / 128) & 31] << 16;
     /* PS1-layout: obj + 0x80 the address of the model's head, its words +0x70 / +0x74 / +0x78 the near / middle / far block lists */
     if (z >= 0x709) {
```

### depth-unsigned

At 101c–1028 the target materializes the fog table base separately from its byte index. Bind the declared table across projection or clipping, and test an unsigned index following positive depth clipping.

Linked comparison: 17/1345, 1232/1252. Normal ELF: 54/313 words, 1232/1252 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ depth-unsigned/src/main/game_8002D004.c
@@ -5,4 +5,5 @@
     s32 i;
     s32 col;       /* the base colour (0: each joint has its own) */
+    const u8 *fog;
     s32 joint_col;

@@ -16,4 +17,5 @@
     gte_swc2(14, sxy, 0);
     gte_mfc2_sz3q(&z);
+    fog = Fog_depth_factors;
     if (*(u16 *)SPAD(6) < z) {
         return;
@@ -28,5 +30,5 @@
         return;
     }
-    *(u32 *)SPAD(0xE0) = Fog_depth_factors[(z / 128) & 0x1F] << 16;
+    *(u32 *)SPAD(0xE0) = fog[((u32)z >> 7) & 31] << 16;
     /* PS1-layout: obj + 0x80 the address of the model's head, its words +0x70 / +0x74 / +0x78 the near / middle / far block lists */
     if (z >= 0x709) {
```

### projection

At 101c–1028 the target materializes the fog table base separately from its byte index. Bind the declared table across projection or clipping, and test an unsigned index following positive depth clipping.

Linked comparison: 7/430, 1252/1252. Normal ELF: 237/313 words, 1252/1252 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ projection/src/main/game_8002D004.c
@@ -5,6 +5,8 @@
     s32 i;
     s32 col;       /* the base colour (0: each joint has its own) */
+    const u8 *fog;
     s32 joint_col;

+    fog = Fog_depth_factors;
     gte_ctc2_rt(SPAD(0x08));
     gte_ctc2_tv(SPAD(0x30));
@@ -28,5 +30,5 @@
         return;
     }
-    *(u32 *)SPAD(0xE0) = Fog_depth_factors[(z / 128) & 0x1F] << 16;
+    *(u32 *)SPAD(0xE0) = fog[(z / 128) & 31] << 16;
     /* PS1-layout: obj + 0x80 the address of the model's head, its words +0x70 / +0x74 / +0x78 the near / middle / far block lists */
     if (z >= 0x709) {
```

## Stage_effect_pickup_test

### group-bytes

Form the PS1 byte address before translating each halfword. At 0x2ae4 and the amount loads, compare kind and entry scaling separately or as a single index. The signed mode displacement is in bytes and can cross the two named amount tables.

Linked comparison: 27/800, 300/296. Normal ELF: 3/75 words, 300/296 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ group-bytes/src/main/game_80043F34.c
@@ -1,10 +1,9 @@
 void Stage_effect_pickup_test(u8 *rec) {
-    u16 *table = Pickup_reach;
+    u32 table = PS1_A(Pickup_reach);
     StgPos *pos = (StgPos *)(rec + 0x38); /* PS1-layout: the record's own f38 */
-    u16 *kind_row = table + rec[3] * 4; /* PS1-layout: the kind byte f03; four halfwords a kind */
-    s32 entry = rec[0xA]; /* PS1-layout: the entry byte f0A */
+    s32 entry = rec[0xA] * 2; /* PS1-layout: the entry byte f0A */
     s32 dx = D_800B51C4[0] - pos->x;
-    u32 reach = kind_row[entry];
-    u16 *amounts;
+    u32 reach = *PS1_P(u16, table + rec[3] * 8 + entry);
+    u32 amounts;
     u32 rise;

@@ -21,9 +20,9 @@
     rec[8] = 5;
     if (rec[3] == 0) {
-        amounts = Pickup_amounts + Game_stage_mode[0] * 8;
-        Game_zenny_add(amounts[entry], 0, 0);
+        amounts = PS1_A(Pickup_amounts) + Game_stage_mode[0] * 16;
+        Game_zenny_add(*PS1_P(u16, amounts + entry), 0, 0);
     } else {
-        amounts = D_8008A680 + Game_stage_mode[0] * 8;
-        Player_change_life(amounts[entry], 0);
+        amounts = PS1_A(D_8008A680) + Game_stage_mode[0] * 16;
+        Player_change_life(*PS1_P(u16, amounts + entry), 0);
     }
 }
```

### group-index

Form the PS1 byte address before translating each halfword. At 0x2ae4 and the amount loads, compare kind and entry scaling separately or as a single index. The signed mode displacement is in bytes and can cross the two named amount tables.

Linked comparison: 33/1135, 300/296. Normal ELF: 10/75 words, 300/296 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ group-index/src/main/game_80043F34.c
@@ -1,10 +1,9 @@
 void Stage_effect_pickup_test(u8 *rec) {
-    u16 *table = Pickup_reach;
+    u32 table = PS1_A(Pickup_reach);
     StgPos *pos = (StgPos *)(rec + 0x38); /* PS1-layout: the record's own f38 */
-    u16 *kind_row = table + rec[3] * 4; /* PS1-layout: the kind byte f03; four halfwords a kind */
     s32 entry = rec[0xA]; /* PS1-layout: the entry byte f0A */
     s32 dx = D_800B51C4[0] - pos->x;
-    u32 reach = kind_row[entry];
-    u16 *amounts;
+    u32 reach = *PS1_P(u16, table + (rec[3] * 4 + entry) * 2);
+    u32 amounts;
     u32 rise;

@@ -21,9 +20,9 @@
     rec[8] = 5;
     if (rec[3] == 0) {
-        amounts = Pickup_amounts + Game_stage_mode[0] * 8;
-        Game_zenny_add(amounts[entry], 0, 0);
+        amounts = PS1_A(Pickup_amounts) + Game_stage_mode[0] * 16;
+        Game_zenny_add(*PS1_P(u16, amounts + entry * 2), 0, 0);
     } else {
-        amounts = D_8008A680 + Game_stage_mode[0] * 8;
-        Player_change_life(amounts[entry], 0);
+        amounts = PS1_A(D_8008A680) + Game_stage_mode[0] * 16;
+        Player_change_life(*PS1_P(u16, amounts + entry * 2), 0);
     }
 }
```

### row-bytes

Form the PS1 byte address before translating each halfword. At 0x2ae4 and the amount loads, compare kind and entry scaling separately or as a single index. The signed mode displacement is in bytes and can cross the two named amount tables.

Linked comparison: 4/230, 296/296. Normal ELF: 70/74 words, 296/296 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ row-bytes/src/main/game_80043F34.c
@@ -1,10 +1,10 @@
 void Stage_effect_pickup_test(u8 *rec) {
-    u16 *table = Pickup_reach;
+    u32 table = PS1_A(Pickup_reach);
     StgPos *pos = (StgPos *)(rec + 0x38); /* PS1-layout: the record's own f38 */
-    u16 *kind_row = table + rec[3] * 4; /* PS1-layout: the kind byte f03; four halfwords a kind */
-    s32 entry = rec[0xA]; /* PS1-layout: the entry byte f0A */
+    u32 kind_row = table + rec[3] * 8; /* PS1-layout: the kind byte f03; four halfwords a kind */
+    s32 entry = rec[0xA] * 2; /* PS1-layout: the entry byte f0A */
     s32 dx = D_800B51C4[0] - pos->x;
-    u32 reach = kind_row[entry];
-    u16 *amounts;
+    u32 reach = *PS1_P(u16, kind_row + entry);
+    u32 amounts;
     u32 rise;

@@ -21,9 +21,9 @@
     rec[8] = 5;
     if (rec[3] == 0) {
-        amounts = Pickup_amounts + Game_stage_mode[0] * 8;
-        Game_zenny_add(amounts[entry], 0, 0);
+        amounts = PS1_A(Pickup_amounts) + Game_stage_mode[0] * 16;
+        Game_zenny_add(*PS1_P(u16, amounts + entry), 0, 0);
     } else {
-        amounts = D_8008A680 + Game_stage_mode[0] * 8;
-        Player_change_life(amounts[entry], 0);
+        amounts = PS1_A(D_8008A680) + Game_stage_mode[0] * 16;
+        Player_change_life(*PS1_P(u16, amounts + entry), 0);
     }
 }
```

### row-index

Form the PS1 byte address before translating each halfword. At 0x2ae4 and the amount loads, compare kind and entry scaling separately or as a single index. The signed mode displacement is in bytes and can cross the two named amount tables.

Linked comparison: 0/0, 296/296. Normal ELF: 74/74 words, 296/296 B, whole MATCH.

```diff
--- BASE/src/main/game_80043F34.c
+++ row-index/src/main/game_80043F34.c
@@ -1,10 +1,10 @@
 void Stage_effect_pickup_test(u8 *rec) {
-    u16 *table = Pickup_reach;
+    u32 table = PS1_A(Pickup_reach);
     StgPos *pos = (StgPos *)(rec + 0x38); /* PS1-layout: the record's own f38 */
-    u16 *kind_row = table + rec[3] * 4; /* PS1-layout: the kind byte f03; four halfwords a kind */
+    u32 kind_row = table + rec[3] * 8; /* PS1-layout: the kind byte f03; four halfwords a kind */
     s32 entry = rec[0xA]; /* PS1-layout: the entry byte f0A */
     s32 dx = D_800B51C4[0] - pos->x;
-    u32 reach = kind_row[entry];
-    u16 *amounts;
+    u32 reach = *PS1_P(u16, kind_row + entry * 2);
+    u32 amounts;
     u32 rise;

@@ -21,9 +21,9 @@
     rec[8] = 5;
     if (rec[3] == 0) {
-        amounts = Pickup_amounts + Game_stage_mode[0] * 8;
-        Game_zenny_add(amounts[entry], 0, 0);
+        amounts = PS1_A(Pickup_amounts) + Game_stage_mode[0] * 16;
+        Game_zenny_add(*PS1_P(u16, amounts + entry * 2), 0, 0);
     } else {
-        amounts = D_8008A680 + Game_stage_mode[0] * 8;
-        Player_change_life(amounts[entry], 0);
+        amounts = PS1_A(D_8008A680) + Game_stage_mode[0] * 16;
+        Player_change_life(*PS1_P(u16, amounts + entry * 2), 0);
     }
 }
```

## Table_lookup_entry

### cursor-after

Normal single-wrapper link identifies the seven apparent jumps/calls as placement differences. Remove the early four-byte advance across Pool_class_of_id. Compute the row from the original table address after classification, in the loop initializer or per index, or step once past the decoded count header. The existing miss trap still needs its own ruling.

Linked comparison: 16/440, 440/444. Normal ELF: 6/111 words, 440/444 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ cursor-after/src/main/game_8002D004.c
@@ -5,5 +5,4 @@
     s32 i;

-    table += 4;
     /* PS1-layout: rec's bytes +1 (kind) and +2 (sub-key), its words +0x14, +0x88, +0x90, +0x9C, +0xA0 and the 0x18 words at +0xF8 */
     cls = Pool_class_of_id(rec[1]);
@@ -11,5 +10,5 @@
         cls = 0x10;
     }
-    for (e = PS1_P(EntryRec, table), i = 0; i < n; i++, e++) {
+    for (e = PS1_P(EntryRec, table + 4), i = 0; i < n; i++, e++) {
         if (cls != e->cls || rec[2] != e->b1 || (key != 0 && *key != e->b2)) {
             continue;
```

### cursor-header

Normal single-wrapper link identifies the seven apparent jumps/calls as placement differences. Remove the early four-byte advance across Pool_class_of_id. Compute the row from the original table address after classification, in the loop initializer or per index, or step once past the decoded count header. The existing miss trap still needs its own ruling.

Linked comparison: 19/616, 440/444. Normal ELF: 3/111 words, 440/444 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ cursor-header/src/main/game_8002D004.c
@@ -1,9 +1,9 @@
 s32 Table_lookup_entry(u8 *rec, u32 table, u8 *key) {
-    s32 n = *PS1_P(u32, table);
+    u32 *header = PS1_P(u32, table);
+    s32 n = *header;
     EntryRec *e;
     s32 cls;
     s32 i;

-    table += 4;
     /* PS1-layout: rec's bytes +1 (kind) and +2 (sub-key), its words +0x14, +0x88, +0x90, +0x9C, +0xA0 and the 0x18 words at +0xF8 */
     cls = Pool_class_of_id(rec[1]);
@@ -11,5 +11,5 @@
         cls = 0x10;
     }
-    for (e = PS1_P(EntryRec, table), i = 0; i < n; i++, e++) {
+    for (e = (EntryRec *)(header + 1), i = 0; i < n; i++, e++) {
         if (cls != e->cls || rec[2] != e->b1 || (key != 0 && *key != e->b2)) {
             continue;
```

### row-index

Normal single-wrapper link identifies the seven apparent jumps/calls as placement differences. Remove the early four-byte advance across Pool_class_of_id. Compute the row from the original table address after classification, in the loop initializer or per index, or step once past the decoded count header. The existing miss trap still needs its own ruling.

Linked comparison: 36/1242, 452/444. Normal ELF: 17/113 words, 452/444 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ row-index/src/main/game_8002D004.c
@@ -5,5 +5,4 @@
     s32 i;

-    table += 4;
     /* PS1-layout: rec's bytes +1 (kind) and +2 (sub-key), its words +0x14, +0x88, +0x90, +0x9C, +0xA0 and the 0x18 words at +0xF8 */
     cls = Pool_class_of_id(rec[1]);
@@ -11,5 +10,6 @@
         cls = 0x10;
     }
-    for (e = PS1_P(EntryRec, table), i = 0; i < n; i++, e++) {
+    for (i = 0; i < n; i++) {
+        e = PS1_P(EntryRec, table + 4 + i * sizeof(EntryRec));
         if (cls != e->cls || rec[2] != e->b1 || (key != 0 && *key != e->b2)) {
             continue;
```

## Memory_clear_mask_bits

### masked-xor

Shorten the live source cursor across the read/modify/write and bind the final mask to the loaded destination.

Linked comparison: 7/245, 44/52. Normal ELF: 1/13 words, 44/52 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ masked-xor/src/main/game_80017618.c
@@ -1,14 +1,8 @@
 void Memory_clear_mask_bits(s32 *src, s32 *dst) {
-    s32 *end = src + 0x40;
-    s32 ones = -1;
-    s32 a, b;
-
+    s32 *end = src + 64;
     do {
-        a = *src;
-        b = *dst;
-        a = a & b;
-        *dst = b & (a ^ ones);
-        src++;
-        dst++;
+        s32 source = *src++;
+        s32 original = *dst;
+        *dst++ = original ^ (original & source);
     } while (end != src);
 }
```

### read-before-advance

Shorten the live source cursor across the read/modify/write and bind the final mask to the loaded destination.

Linked comparison: 7/625, 44/52. Normal ELF: 1/13 words, 44/52 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ read-before-advance/src/main/game_80017618.c
@@ -1,14 +1,9 @@
 void Memory_clear_mask_bits(s32 *src, s32 *dst) {
-    s32 *end = src + 0x40;
-    s32 ones = -1;
-    s32 a, b;
-
+    const s32 *end = src + 64;
     do {
-        a = *src;
-        b = *dst;
-        a = a & b;
-        *dst = b & (a ^ ones);
-        src++;
-        dst++;
+        s32 original = *dst;
+        s32 masked = *src & original;
+        ++src;
+        *dst++ = ~masked & original;
     } while (end != src);
 }
```

### update-destination

Shorten the live source cursor across the read/modify/write and bind the final mask to the loaded destination.

Linked comparison: 8/635, 44/52. Normal ELF: 1/13 words, 44/52 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ update-destination/src/main/game_80017618.c
@@ -1,14 +1,9 @@
 void Memory_clear_mask_bits(s32 *src, s32 *dst) {
-    s32 *end = src + 0x40;
-    s32 ones = -1;
-    s32 a, b;
-
+    s32 *end = src + 64;
     do {
-        a = *src;
-        b = *dst;
-        a = a & b;
-        *dst = b & (a ^ ones);
-        src++;
-        dst++;
-    } while (end != src);
+        s32 source = *src++;
+        s32 original = *dst;
+        s32 shared = source & original;
+        *dst++ = original & ~shared;
+    } while (src != end);
 }
```

## Bearing_step_toward_angle

### backward-delta

Target 0x744 keeps the default in v1 while the reverse path still sign-extends a2 at 0x788. Separate the backwards distance or its sign from the clamp and use unsigned arithmetic for wrapping inputs.

Linked comparison: 21/790, 108/112. Normal ELF: 0/28 words, 108/112 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ backward-delta/src/main/game_80031618.c
@@ -1,23 +1,20 @@
 s32 Bearing_step_toward_angle(s32 target, s32 current, s32 limit) {
-    s32 step = limit;
+    u32 delta = (u32)target - (u32)current;
+    u32 step = limit;
+    s32 angle;

-    target -= current;
-    current = target;
-    if ((s16)target < 0) {
-        current = target + 0x1000;
+    if ((s16)delta < 0) {
+        delta += 0x1000;
     }
-    target = (s16)current;
-    if (target < 0x800) {
-        if (target < (s16)limit) {
-            step = current;
-        }
+    angle = (s16)delta;
+
+    if (angle < 0x800) {
+        if (angle < (s16)limit) step = delta;
     } else {
-        s32 signed_limit = (s16)limit;
+        s32 backwards = angle - 0x1000;
+        step = backwards;
+        if (backwards <= -(s16)limit) step = 0u - (u32)limit;
+    }

-        step = current - 0x1000;
-        if (0x1000 - target >= signed_limit) {
-            step = -limit;
-        }
-    }
     return (s16)step;
 }
```

### direction-step

Share the saved default step in both signed comparison arms and separate the wrapped residual from the input register.

Linked comparison: 8/105, 112/112. Normal ELF: 21/28 words, 112/112 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ direction-step/src/main/game_80031618.c
@@ -1,21 +1,21 @@
 s32 Bearing_step_toward_angle(s32 target, s32 current, s32 limit) {
-    s32 step = limit;
+    u32 step = (u32)limit;

-    target -= current;
+    target = (u32)target - (u32)current;
     current = target;
     if ((s16)target < 0) {
-        current = target + 0x1000;
+        current = (u32)target + 0x1000;
     }
     target = (s16)current;
     if (target < 0x800) {
-        if (target < (s16)limit) {
+        if (target < (s16)step) {
             step = current;
         }
     } else {
-        s32 signed_limit = (s16)limit;
+        s32 signed_limit = (s16)step;

-        step = current - 0x1000;
+        step = (u32)current - 0x1000;
         if (0x1000 - target >= signed_limit) {
-            step = -limit;
+            step = 0u - (u32)limit;
         }
     }
```

### limit-result

Share the saved default step in both signed comparison arms and separate the wrapped residual from the input register.

Linked comparison: 8/105, 112/112. Normal ELF: 21/28 words, 112/112 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ limit-result/src/main/game_80031618.c
@@ -1,23 +1,23 @@
 s32 Bearing_step_toward_angle(s32 target, s32 current, s32 limit) {
-    s32 step = limit;
+    s32 default_step = limit;

-    target -= current;
+    target = (u32)target - (u32)current;
     current = target;
     if ((s16)target < 0) {
-        current = target + 0x1000;
+        current = (u32)target + 0x1000;
     }
     target = (s16)current;
     if (target < 0x800) {
         if (target < (s16)limit) {
-            step = current;
+            limit = current;
         }
     } else {
         s32 signed_limit = (s16)limit;

-        step = current - 0x1000;
+        limit = (u32)current - 0x1000;
         if (0x1000 - target >= signed_limit) {
-            step = -limit;
+            limit = 0u - (u32)default_step;
         }
     }
-    return (s16)step;
+    return (s16)limit;
 }
```

### reverse-exit

Target 0x744 keeps the default in v1 while the reverse path still sign-extends a2 at 0x788. Separate the backwards distance or its sign from the clamp and use unsigned arithmetic for wrapping inputs.

Linked comparison: 24/2365, 116/112. Normal ELF: 0/29 words, 116/112 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ reverse-exit/src/main/game_80031618.c
@@ -1,23 +1,19 @@
 s32 Bearing_step_toward_angle(s32 target, s32 current, s32 limit) {
-    s32 step = limit;
+    u32 delta = (u32)target - (u32)current;
+    u32 step = limit;
+    s32 angle;

-    target -= current;
-    current = target;
-    if ((s16)target < 0) {
-        current = target + 0x1000;
+    if ((s16)delta < 0) {
+        delta += 0x1000;
     }
-    target = (s16)current;
-    if (target < 0x800) {
-        if (target < (s16)limit) {
-            step = current;
-        }
-    } else {
-        s32 signed_limit = (s16)limit;
+    angle = (s16)delta;

-        step = current - 0x1000;
-        if (0x1000 - target >= signed_limit) {
-            step = -limit;
-        }
+    if (angle >= 0x800) {
+        if (0x1000 - angle >= (s16)limit) return (s16)(0u - (u32)limit);
+        step = delta - 0x1000;
+    } else if (angle < (s16)limit) {
+        step = delta;
     }
+
     return (s16)step;
 }
```

### sign-after-clamp

Target 0x744 keeps the default in v1 while the reverse path still sign-extends a2 at 0x788. Separate the backwards distance or its sign from the clamp and use unsigned arithmetic for wrapping inputs.

Linked comparison: 22/1195, 108/112. Normal ELF: 0/28 words, 108/112 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ sign-after-clamp/src/main/game_80031618.c
@@ -1,23 +1,19 @@
 s32 Bearing_step_toward_angle(s32 target, s32 current, s32 limit) {
-    s32 step = limit;
+    u32 delta = (u32)target - (u32)current;
+    u32 step = limit;
+    s32 angle;

-    target -= current;
-    current = target;
-    if ((s16)target < 0) {
-        current = target + 0x1000;
+    if ((s16)delta < 0) {
+        delta += 0x1000;
     }
-    target = (s16)current;
-    if (target < 0x800) {
-        if (target < (s16)limit) {
-            step = current;
-        }
+    angle = (s16)delta;
+
+    if (angle < 0x800) {
+        if (angle < (s16)limit) step = delta;
     } else {
-        s32 signed_limit = (s16)limit;
+        if (0x1000 - angle < (s16)limit) step = 0x1000u - delta;
+        step = 0u - step;
+    }

-        step = current - 0x1000;
-        if (0x1000 - target >= signed_limit) {
-            step = -limit;
-        }
-    }
     return (s16)step;
 }
```

### signed-distance

Target 0x744 keeps the default in v1 while the reverse path still sign-extends a2 at 0x788. Separate the backwards distance or its sign from the clamp and use unsigned arithmetic for wrapping inputs.

Linked comparison: 24/1880, 108/112. Normal ELF: 0/28 words, 108/112 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ signed-distance/src/main/game_80031618.c
@@ -1,23 +1,19 @@
 s32 Bearing_step_toward_angle(s32 target, s32 current, s32 limit) {
-    s32 step = limit;
+    u32 delta = (u32)target - (u32)current;
+    u32 step = limit;
+    s32 angle;

-    target -= current;
-    current = target;
-    if ((s16)target < 0) {
-        current = target + 0x1000;
+    if ((s16)delta < 0) {
+        delta += 0x1000;
     }
-    target = (s16)current;
-    if (target < 0x800) {
-        if (target < (s16)limit) {
-            step = current;
-        }
-    } else {
-        s32 signed_limit = (s16)limit;
+    angle = (s16)delta;

-        step = current - 0x1000;
-        if (0x1000 - target >= signed_limit) {
-            step = -limit;
-        }
+    if (angle >= 0x800) {
+        s32 distance = 0x1000 - angle;
+        step = distance < (s16)step ? (u32)-distance : 0u - step;
+    } else if (angle < (s16)step) {
+        step = angle;
     }
+
     return (s16)step;
 }
```

### wrapped-residual

Share the saved default step in both signed comparison arms and separate the wrapped residual from the input register.

Linked comparison: 14/370, 108/112. Normal ELF: 0/28 words, 108/112 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ wrapped-residual/src/main/game_80031618.c
@@ -1,9 +1,9 @@
 s32 Bearing_step_toward_angle(s32 target, s32 current, s32 limit) {
+    s32 residual = (u32)target - (u32)current;
     s32 step = limit;

-    target -= current;
-    current = target;
-    if ((s16)target < 0) {
-        current = target + 0x1000;
+    current = residual;
+    if ((s16)residual < 0) {
+        current = (u32)residual + 0x1000;
     }
     target = (s16)current;
@@ -17,5 +17,5 @@
         step = current - 0x1000;
         if (0x1000 - target >= signed_limit) {
-            step = -limit;
+            step = 0u - (u32)step;
         }
     }
```

## Camera_scene_reset

### ascending-address

The bgez and -4 cursor step at 0x12c4/0x12c8 count down. Form the start or element in PS1 address space before translation to avoid subtracting 15 from the declared terminal word pointer. Compare the signed countdown and direction of the clear against the forward control.

Linked comparison: 6/235, 588/588. Normal ELF: 124/147 words, 588/588 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ ascending-address/src/main/game_80037534.c
@@ -58,6 +58,6 @@
     Camera_player_speed = 0;
     Camera_turn_rate = 0;
-    for (i = 0; i < 16; i++) {
-        (&PS1_RAM_REF(s32, D_8009A598[0]) - 15)[i] = 0;
+    for (i = 0; i < 16; ++i) {
+        *PS1_P(s32, PS1_A(D_8009A598) - 60 + i * 4) = 0;
     }
     D_80097D30 = 0x30;
```

### descending-address

The bgez and -4 cursor step at 0x12c4/0x12c8 count down. Form the start or element in PS1 address space before translation to avoid subtracting 15 from the declared terminal word pointer. Compare the signed countdown and direction of the clear against the forward control.

Linked comparison: 9/250, 588/588. Normal ELF: 122/147 words, 588/588 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ descending-address/src/main/game_80037534.c
@@ -58,6 +58,6 @@
     Camera_player_speed = 0;
     Camera_turn_rate = 0;
-    for (i = 0; i < 16; i++) {
-        (&PS1_RAM_REF(s32, D_8009A598[0]) - 15)[i] = 0;
+    for (i = 15; i >= 0; --i) {
+        *PS1_P(s32, PS1_A(D_8009A598) - i * 4) = 0;
     }
     D_80097D30 = 0x30;
```

### reverse-clear

The bgez and -4 cursor step at 0x12c4/0x12c8 count down. Form the start or element in PS1 address space before translation to avoid subtracting 15 from the declared terminal word pointer. Compare the signed countdown and direction of the clear against the forward control.

Linked comparison: 6/235, 588/588. Normal ELF: 124/147 words, 588/588 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ reverse-clear/src/main/game_80037534.c
@@ -58,6 +58,6 @@
     Camera_player_speed = 0;
     Camera_turn_rate = 0;
-    for (i = 0; i < 16; i++) {
-        (&PS1_RAM_REF(s32, D_8009A598[0]) - 15)[i] = 0;
+    for (i = 15; i >= 0; --i) {
+        *PS1_P(s32, PS1_A(D_8009A598) - 60 + i * 4) = 0;
     }
     D_80097D30 = 0x30;
```

### table-base

The bgez and -4 cursor step at 0x12c4/0x12c8 count down. Form the start or element in PS1 address space before translation to avoid subtracting 15 from the declared terminal word pointer. Compare the signed countdown and direction of the clear against the forward control.

Linked comparison: 6/235, 588/588. Normal ELF: 124/147 words, 588/588 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ table-base/src/main/game_80037534.c
@@ -58,6 +58,7 @@
     Camera_player_speed = 0;
     Camera_turn_rate = 0;
-    for (i = 0; i < 16; i++) {
-        (&PS1_RAM_REF(s32, D_8009A598[0]) - 15)[i] = 0;
+    {
+        s32 *table = PS1_P(s32, PS1_A(D_8009A598) - 60);
+        for (i = 0; i < 16; ++i) table[i] = 0;
     }
     D_80097D30 = 0x30;
```

## Boot_start_title_task

### clear-task-bytes

Use the existing 12-byte TaskRec declaration with its own fields and padding, leaving D1 settings unchanged. The three original stores at 1758–176c each materialize an absolute symbol address.

Linked comparison: 10/980, 60/64. Normal ELF: 1/16 words, 60/64 B, differs.

```diff
--- BASE/src/main/game.c
+++ clear-task-bytes/src/main/game.c
@@ -1,6 +1,4 @@
 void Boot_start_title_task(TaskStateRec *unused) {
-    *(s32 *)&Title_task_rec = 0; /* PS1-layout: the record's first word */
-    D_80098AAC = 0;
-    D_80098AB0 = 0;
+    memset(&Title_task_rec, 0, sizeof(Title_task_rec));
     Thread_request_reopen(Title_run_task);
 }
```

### quad-and-padding

Use the existing 12-byte TaskRec declaration with its own fields and padding, leaving D1 settings unchanged. The three original stores at 1758–176c each materialize an absolute symbol address.

Linked comparison: 4/120, 60/64. Normal ELF: 3/16 words, 60/64 B, differs.

```diff
--- BASE/src/main/game.c
+++ quad-and-padding/src/main/game.c
@@ -1,6 +1,6 @@
 void Boot_start_title_task(TaskStateRec *unused) {
-    *(s32 *)&Title_task_rec = 0; /* PS1-layout: the record's first word */
-    D_80098AAC = 0;
-    D_80098AB0 = 0;
+    PS1_SET_BYTE_QUAD(Title_task_rec.b.state, Title_task_rec.b.sub, Title_task_rec.b.pad2[0], Title_task_rec.b.pad2[1], 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(Title_task_rec.b.pad2[2], Title_task_rec.b.pad2[3], Title_task_rec.b.pad2[4], Title_task_rec.b.pad2[5], 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(Title_task_rec.b.pad2[6], Title_task_rec.b.pad2[7], Title_task_rec.b.pad2[8], Title_task_rec.b.pad2[9], 0, 0, 0, 0);
     Thread_request_reopen(Title_run_task);
 }
```

### quad-and-symbols

Use the existing 12-byte TaskRec declaration with its own fields and padding, leaving D1 settings unchanged. The three original stores at 1758–176c each materialize an absolute symbol address.

Linked comparison: 8/340, 52/64. Normal ELF: 3/16 words, 52/64 B, differs.

```diff
--- BASE/src/main/game.c
+++ quad-and-symbols/src/main/game.c
@@ -1,4 +1,4 @@
 void Boot_start_title_task(TaskStateRec *unused) {
-    *(s32 *)&Title_task_rec = 0; /* PS1-layout: the record's first word */
+    PS1_SET_BYTE_QUAD(Title_task_rec.b.state, Title_task_rec.b.sub, Title_task_rec.b.pad2[0], Title_task_rec.b.pad2[1], 0, 0, 0, 0);
     D_80098AAC = 0;
     D_80098AB0 = 0;
```

## Camera_scene_step

### scalar-position

Compare each published coordinate separately or pass an eight-byte snapshot to the probe. Both probe arguments refer to the same snapshot. Its fourth halfword comes from the image. This is diagnostic: equivalence also depends on aliasing and the untouched vector lane.

Linked comparison: 92/1815, 2648/2616. Normal ELF: link failed (undefined D_800B51DE).

```diff
--- BASE/src/main/game_80037534.c
+++ scalar-position/src/main/game_80037534.c
@@ -24,5 +24,5 @@
         if (cam->ticks >= 0) {
             if (Scene_work.f00 == 0) {
-                if (*(s32 *)D_800B51C4 != *(s32 *)D_800B51DC || D_800B51C8[0] != D_800B51E0[0]) {
+                if (D_800B51C4[0] != D_800B51DC[0] || D_800B51C6[0] != D_800B51DE[0] || D_800B51C8[0] != D_800B51E0[0]) {
                     cam->target.w[0] = D_800B51C4[0];
                     cam->target.w[1] = D_800B51C6[0] - cam->height;
```

### scalar-snapshot

Compare each published coordinate separately or pass an eight-byte snapshot to the probe. Both probe arguments refer to the same snapshot. Its fourth halfword comes from the image. This is diagnostic: equivalence also depends on aliasing and the untouched vector lane.

Linked comparison: 114/3007, 2680/2616. Normal ELF: link failed (undefined D_800B51DE).

```diff
--- BASE/src/main/game_80037534.c
+++ scalar-snapshot/src/main/game_80037534.c
@@ -24,5 +24,5 @@
         if (cam->ticks >= 0) {
             if (Scene_work.f00 == 0) {
-                if (*(s32 *)D_800B51C4 != *(s32 *)D_800B51DC || D_800B51C8[0] != D_800B51E0[0]) {
+                if (D_800B51C4[0] != D_800B51DC[0] || D_800B51C6[0] != D_800B51DE[0] || D_800B51C8[0] != D_800B51E0[0]) {
                     cam->target.w[0] = D_800B51C4[0];
                     cam->target.w[1] = D_800B51C6[0] - cam->height;
@@ -96,8 +96,10 @@
                 }
                 if (D_800B55FD[0] == 1) {
+                    s16 probe[4];
                     *PS1_P(s16, PS1_A(&Camera_probe_origin)) = cam->f98;
                     *PS1_P(s16, PS1_A(&D_80098662)) = cam->f9C;
                     *PS1_P(s16, PS1_A(&D_80098664)) = cam->fA0;
-                    if (func_80049C54(PS1_P(u8, PS1_A(&Camera_probe_origin)), PS1_P(u8, PS1_A(&Camera_probe_origin)), D_80097D60, 0xFFFF) == 0) {
+                    memcpy(probe, PS1_P(u8, PS1_A(&Camera_probe_origin)), sizeof(probe));
+                    if (func_80049C54((u8 *)probe, (u8 *)probe, D_80097D60, 0xFFFF) == 0) {
                         Camera_distance_hold = 0x3C;
                         Camera_follow_distance += 0xA;
```

### snapshot

Compare each published coordinate separately or pass an eight-byte snapshot to the probe. Both probe arguments refer to the same snapshot. Its fourth halfword comes from the image. This is diagnostic: equivalence also depends on aliasing and the untouched vector lane.

Linked comparison: 76/1697, 2652/2616. Normal ELF: 264/663 words, 2652/2616 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ snapshot/src/main/game_80037534.c
@@ -96,8 +96,10 @@
                 }
                 if (D_800B55FD[0] == 1) {
+                    s16 probe[4];
                     *PS1_P(s16, PS1_A(&Camera_probe_origin)) = cam->f98;
                     *PS1_P(s16, PS1_A(&D_80098662)) = cam->f9C;
                     *PS1_P(s16, PS1_A(&D_80098664)) = cam->fA0;
-                    if (func_80049C54(PS1_P(u8, PS1_A(&Camera_probe_origin)), PS1_P(u8, PS1_A(&Camera_probe_origin)), D_80097D60, 0xFFFF) == 0) {
+                    memcpy(probe, PS1_P(u8, PS1_A(&Camera_probe_origin)), sizeof(probe));
+                    if (func_80049C54((u8 *)probe, (u8 *)probe, D_80097D60, 0xFFFF) == 0) {
                         Camera_distance_hold = 0x3C;
                         Camera_follow_distance += 0xA;
```

## Model_draw_jointed_pools_unflagged

### address

At 0xe68-0xe74 the full end address is loaded before subtracting the stride. Move the subtraction to loop entry or compute the address from a bounded descending index. All three avoid forming a pointer before the first record after the final call.

Linked comparison: 46/3136, 232/144. Normal ELF: 1/58 words, 232/144 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ address/src/main/game_8002D004.c
@@ -2,20 +2,15 @@
     u8 *rec;
     s32 n;
-
-    rec = (u8 *)MEMMAP_PTR(JOINTREC_A_END) - 0x560; /* PS1-layout: the record stride */
     n = 4;
     do {
-        n--;
-        if (rec[0] & 2) /* PS1-layout: the record's flag byte */
-            Model_draw_jointed_unflagged(rec);
-        rec -= 0x560; /* PS1-layout */
+        --n;
+        rec = MEMMAP_PTR(JOINTREC_A_END - (4 - n) * 0x560);
+        if (rec[0] & 2) Model_draw_jointed_unflagged(rec);
     } while (n != 0);
-    rec = (u8 *)MEMMAP_PTR(JOINTREC_B_END) - 0x560; /* PS1-layout */
     n = 16;
     do {
-        n--;
-        if (rec[0] & 2) /* PS1-layout: the record's flag byte */
-            Model_draw_jointed_unflagged(rec);
-        rec -= 0x560; /* PS1-layout */
+        --n;
+        rec = MEMMAP_PTR(JOINTREC_B_END - (16 - n) * 0x560);
+        if (rec[0] & 2) Model_draw_jointed_unflagged(rec);
     } while (n != 0);
 }
```

### index

At 0xe68-0xe74 the full end address is loaded before subtracting the stride. Move the subtraction to loop entry or compute the address from a bounded descending index. All three avoid forming a pointer before the first record after the final call.

Linked comparison: 1/5, 144/144. Normal ELF: 34/36 words, 144/144 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ index/src/main/game_8002D004.c
@@ -2,20 +2,15 @@
     u8 *rec;
     s32 n;
-
-    rec = (u8 *)MEMMAP_PTR(JOINTREC_A_END) - 0x560; /* PS1-layout: the record stride */
     n = 4;
     do {
-        n--;
-        if (rec[0] & 2) /* PS1-layout: the record's flag byte */
-            Model_draw_jointed_unflagged(rec);
-        rec -= 0x560; /* PS1-layout */
+        --n;
+        rec = (u8 *)MEMMAP_PTR(JOINTREC_A_END - 4 * 0x560) + n * 0x560;
+        if (rec[0] & 2) Model_draw_jointed_unflagged(rec);
     } while (n != 0);
-    rec = (u8 *)MEMMAP_PTR(JOINTREC_B_END) - 0x560; /* PS1-layout */
     n = 16;
     do {
-        n--;
-        if (rec[0] & 2) /* PS1-layout: the record's flag byte */
-            Model_draw_jointed_unflagged(rec);
-        rec -= 0x560; /* PS1-layout */
+        --n;
+        rec = (u8 *)MEMMAP_PTR(JOINTREC_B_END - 16 * 0x560) + n * 0x560;
+        if (rec[0] & 2) Model_draw_jointed_unflagged(rec);
     } while (n != 0);
 }
```

### predec

At 0xe68-0xe74 the full end address is loaded before subtracting the stride. Move the subtraction to loop entry or compute the address from a bounded descending index. All three avoid forming a pointer before the first record after the final call.

Linked comparison: 1/5, 144/144. Normal ELF: 34/36 words, 144/144 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ predec/src/main/game_8002D004.c
@@ -2,20 +2,17 @@
     u8 *rec;
     s32 n;
-
-    rec = (u8 *)MEMMAP_PTR(JOINTREC_A_END) - 0x560; /* PS1-layout: the record stride */
     n = 4;
+    rec = MEMMAP_PTR(JOINTREC_A_END);
     do {
-        n--;
-        if (rec[0] & 2) /* PS1-layout: the record's flag byte */
-            Model_draw_jointed_unflagged(rec);
-        rec -= 0x560; /* PS1-layout */
+        rec -= 0x560;
+        --n;
+        if (rec[0] & 2) Model_draw_jointed_unflagged(rec);
     } while (n != 0);
-    rec = (u8 *)MEMMAP_PTR(JOINTREC_B_END) - 0x560; /* PS1-layout */
     n = 16;
+    rec = MEMMAP_PTR(JOINTREC_B_END);
     do {
-        n--;
-        if (rec[0] & 2) /* PS1-layout: the record's flag byte */
-            Model_draw_jointed_unflagged(rec);
-        rec -= 0x560; /* PS1-layout */
+        rec -= 0x560;
+        --n;
+        if (rec[0] & 2) Model_draw_jointed_unflagged(rec);
     } while (n != 0);
 }
```

## Player_start_hit_effect

### counter-pointer

The side arms join at the counter load at 0x3fc; cc1 instead merges both z stores. Bind the counter address, offset, value, or signed width at the join.

Linked comparison: 19/1070, 440/452. Normal ELF: 47/113 words, 440/452 B, differs.

```diff
--- BASE/src/main/game_8003545C.c
+++ counter-pointer/src/main/game_8003545C.c
@@ -4,5 +4,5 @@
     s32 hit_count;
     s8 nearobj_slot;
-    u8 *slot_base;
+    s16 *counter;
     s32 pad[4]; /* unused: the original's frame has these 16 bytes */

@@ -23,5 +23,5 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
+            counter = (s16 *)(rec + 0x4FA + hit_slot * 8);
         } else {
             hit_slot = *(s8 *)(rec + 0x171); /* PS1-layout: side 0 hit slot */
@@ -30,9 +30,9 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
+            counter = (s16 *)(rec + 0x4FA + hit_slot * 8);
         }
-        hit_count = *(s16 *)(slot_base + 0x4FA); /* PS1-layout: hit counter */
+        hit_count = *counter; /* PS1-layout: hit counter */
         if (hit_count != 0x7FFF && hit_slot != 4 && hit_slot != 7 && (u32)(hit_slot - 0xC) >= 2) {
-            *(s16 *)(slot_base + 0x4FA) = hit_count - 1; /* PS1-layout: hit counter */
+            *counter = hit_count - 1; /* PS1-layout: hit counter */
         }
         *(s16 *)(fx + 0x1A) = side;
```

### side-load

The side arms join at the counter load at 0x3fc; cc1 instead merges both z stores. Bind the counter address, offset, value, or signed width at the join.

Linked comparison: 17/1000, 432/452. Normal ELF: 50/113 words, 432/452 B, differs.

```diff
--- BASE/src/main/game_8003545C.c
+++ side-load/src/main/game_8003545C.c
@@ -24,4 +24,5 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
             slot_base = rec + hit_slot * 8;
+            hit_count = *(s16 *)(slot_base + 0x4FA);
         } else {
             hit_slot = *(s8 *)(rec + 0x171); /* PS1-layout: side 0 hit slot */
@@ -31,6 +32,6 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
             slot_base = rec + hit_slot * 8;
+            hit_count = *(s16 *)(slot_base + 0x4FA);
         }
-        hit_count = *(s16 *)(slot_base + 0x4FA); /* PS1-layout: hit counter */
         if (hit_count != 0x7FFF && hit_slot != 4 && hit_slot != 7 && (u32)(hit_slot - 0xC) >= 2) {
             *(s16 *)(slot_base + 0x4FA) = hit_count - 1; /* PS1-layout: hit counter */
```

### side-offset

The side arms join at the counter load at 0x3fc; cc1 instead merges both z stores. Bind the counter address, offset, value, or signed width at the join.

Linked comparison: 24/1000, 432/452. Normal ELF: 48/113 words, 432/452 B, differs.

```diff
--- BASE/src/main/game_8003545C.c
+++ side-offset/src/main/game_8003545C.c
@@ -4,5 +4,5 @@
     s32 hit_count;
     s8 nearobj_slot;
-    u8 *slot_base;
+    s32 slot_offset;
     s32 pad[4]; /* unused: the original's frame has these 16 bytes */

@@ -23,5 +23,5 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
+            slot_offset = hit_slot * 8;
         } else {
             hit_slot = *(s8 *)(rec + 0x171); /* PS1-layout: side 0 hit slot */
@@ -30,9 +30,9 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
+            slot_offset = hit_slot * 8;
         }
-        hit_count = *(s16 *)(slot_base + 0x4FA); /* PS1-layout: hit counter */
+        hit_count = *(s16 *)(rec + slot_offset + 0x4FA); /* PS1-layout: hit counter */
         if (hit_count != 0x7FFF && hit_slot != 4 && hit_slot != 7 && (u32)(hit_slot - 0xC) >= 2) {
-            *(s16 *)(slot_base + 0x4FA) = hit_count - 1; /* PS1-layout: hit counter */
+            *(s16 *)(rec + slot_offset + 0x4FA) = hit_count - 1; /* PS1-layout: hit counter */
         }
         *(s16 *)(fx + 0x1A) = side;
```

### signed-counter

The side arms join at the counter load at 0x3fc; cc1 instead merges both z stores. Bind the counter address, offset, value, or signed width at the join.

Linked comparison: 30/1003, 436/452. Normal ELF: 42/113 words, 436/452 B, differs.

```diff
--- BASE/src/main/game_8003545C.c
+++ signed-counter/src/main/game_8003545C.c
@@ -2,5 +2,5 @@
     u8 *fx = Pool_take_child_effect_slot();
     s32 hit_slot;
-    s32 hit_count;
+    s16 hit_count;
     s8 nearobj_slot;
     u8 *slot_base;
@@ -33,5 +33,5 @@
         }
         hit_count = *(s16 *)(slot_base + 0x4FA); /* PS1-layout: hit counter */
-        if (hit_count != 0x7FFF && hit_slot != 4 && hit_slot != 7 && (u32)(hit_slot - 0xC) >= 2) {
+        if (hit_count != 0x7FFF && (hit_slot != 4 && hit_slot != 7 && (u32)(hit_slot - 0xC) >= 2)) {
             *(s16 *)(slot_base + 0x4FA) = hit_count - 1; /* PS1-layout: hit counter */
         }
```

## Memory_copy_blocks16

### block-fields

Keep one read cursor and one write cursor across the block, preserving all reads before the first write.

Linked comparison: 18/930, 80/56. Normal ELF: 0/20 words, 80/56 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ block-fields/src/main/game_80017618.c
@@ -1,19 +1,20 @@
 void Memory_copy_blocks16(void *src, void *dst, s32 count) {
-    u32 *s = src;
-    u32 *d = dst;
+    typedef struct { u32 w[4]; } Block;
+    Block *s = src;
+    Block *d = dst;
     u32 w0, w1, w2, w3;

     do {
         /* a block is read whole before it is stored: the original does, and the ranges may overlap */
-        w0 = s[0];
-        w1 = s[1];
-        w2 = s[2];
-        w3 = s[3];
-        d[0] = w0;
-        d[1] = w1;
-        d[2] = w2;
-        d[3] = w3;
-        s += 4;
-        d += 4;
+        w0 = s->w[0];
+        w1 = s->w[1];
+        w2 = s->w[2];
+        w3 = s->w[3];
+        d->w[0] = w0;
+        d->w[1] = w1;
+        d->w[2] = w2;
+        d->w[3] = w3;
+        ++s;
+        ++d;
     } while (--count != 0);
 }
```

### block-snapshot

Keep one read cursor and one write cursor across the block, preserving all reads before the first write.

Linked comparison: 22/1280, 104/56. Normal ELF: 0/26 words, 104/56 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ block-snapshot/src/main/game_80017618.c
@@ -1,19 +1,9 @@
 void Memory_copy_blocks16(void *src, void *dst, s32 count) {
-    u32 *s = src;
-    u32 *d = dst;
-    u32 w0, w1, w2, w3;
-
+    typedef struct { u32 w[4]; } Block;
+    const Block *read = src;
+    Block *write = dst;
     do {
-        /* a block is read whole before it is stored: the original does, and the ranges may overlap */
-        w0 = s[0];
-        w1 = s[1];
-        w2 = s[2];
-        w3 = s[3];
-        d[0] = w0;
-        d[1] = w1;
-        d[2] = w2;
-        d[3] = w3;
-        s += 4;
-        d += 4;
+        Block snapshot = *read++;
+        *write++ = snapshot;
     } while (--count != 0);
 }
```

### word-cursors

Keep one read cursor and one write cursor across the block, preserving all reads before the first write.

Linked comparison: 19/1165, 88/56. Normal ELF: 0/22 words, 88/56 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ word-cursors/src/main/game_80017618.c
@@ -6,14 +6,12 @@
     do {
         /* a block is read whole before it is stored: the original does, and the ranges may overlap */
-        w0 = s[0];
-        w1 = s[1];
-        w2 = s[2];
-        w3 = s[3];
-        d[0] = w0;
-        d[1] = w1;
-        d[2] = w2;
-        d[3] = w3;
-        s += 4;
-        d += 4;
+        w0 = *s++;
+        w1 = *s++;
+        w2 = *s++;
+        w3 = *s++;
+        *d++ = w0;
+        *d++ = w1;
+        *d++ = w2;
+        *d++ = w3;
     } while (--count != 0);
 }
```

## Sound_stop_used_slots

### cursor-index

Walk access records and indexed sequence fields separately, limiting the address walk to four whole records.

Linked comparison: 17/694, 168/168. Normal ELF: 25/42 words, 168/168 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ cursor-index/src/main/game_80017618.c
@@ -1,12 +1,13 @@
 void Sound_stop_used_slots(void) {
     SepSlot *slots = (SepSlot *)D_80098AF8; /* PS1-layout */
+    SepSlot *slot = slots;
     s32 i;

-    for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
+    for (i = 0; i < 4; i++, slot++) {
+        if (slot->acc != -1 && slots[i].mode != -1) {
             if (slots[i].mode == 0) {
-                func_80070114(slots[i].acc);
+                func_80070114(slot->acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(slot->acc, slots[i].seq);
             }
         }
```

### end-index

Walk access records and indexed sequence fields separately, limiting the address walk to four whole records.

Linked comparison: 25/1763, 168/168. Normal ELF: 10/42 words, 168/168 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ end-index/src/main/game_80017618.c
@@ -1,12 +1,13 @@
 void Sound_stop_used_slots(void) {
     SepSlot *slots = (SepSlot *)D_80098AF8; /* PS1-layout */
+    SepSlot *slot = slots;
     s32 i;

-    for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
+    for (i = 0; slot != slots + 4; i++, slot++) {
+        if (slot->acc != -1 && slots[i].mode != -1) {
             if (slots[i].mode == 0) {
-                func_80070114(slots[i].acc);
+                func_80070114(slot->acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(slot->acc, slots[i].seq);
             }
         }
```

### last-slot

Walk access records and indexed sequence fields separately, limiting the address walk to four whole records.

Linked comparison: 24/1718, 176/168. Normal ELF: 3/44 words, 176/168 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ last-slot/src/main/game_80017618.c
@@ -1,14 +1,16 @@
 void Sound_stop_used_slots(void) {
     SepSlot *slots = (SepSlot *)D_80098AF8; /* PS1-layout */
+    SepSlot *slot = slots;
     s32 i;

-    for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
+    for (i = 0; ; i++, slot++) {
+        if (slot->acc != -1 && slots[i].mode != -1) {
             if (slots[i].mode == 0) {
-                func_80070114(slots[i].acc);
+                func_80070114(slot->acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(slot->acc, slots[i].seq);
             }
         }
+        if (i == 3) break;
     }
 }
```

### remaining

Walk access records and indexed sequence fields separately, limiting the address walk to four whole records.

Linked comparison: 31/1450, 176/168. Normal ELF: 2/44 words, 176/168 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ remaining/src/main/game_80017618.c
@@ -1,12 +1,13 @@
 void Sound_stop_used_slots(void) {
     SepSlot *slots = (SepSlot *)D_80098AF8; /* PS1-layout */
+    SepSlot *slot = slots;
     s32 i;

-    for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
-            if (slots[i].mode == 0) {
-                func_80070114(slots[i].acc);
+    for (i = 4; i != 0; --i, slot++) {
+        if (slot->acc != -1 && slots[4-i].mode != -1) {
+            if (slots[4-i].mode == 0) {
+                func_80070114(slot->acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(slot->acc, slots[4-i].seq);
             }
         }
```

## Start_bar_draw

### one-column-origin

Group the first packet texture fields with the tag and give the two packet columns distinct lifetimes.

Linked comparison: 38/695, 544/548. Normal ELF: 14/137 words, 544/548 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ one-column-origin/src/main/game_8005ECE0.c
@@ -4,5 +4,5 @@
     s32 row = y + which * 2;
     u32 col = ((u32)which * 8u + 0x90u) << 8;
-    u32 col2 = ((u32)which * 8u + 0x95u) << 8;
+    u32 col2 = col + (5u << 8);
     DispBuf *ot;

```

### packet-base

At 0x2db8 the second packet address takes the register used by the texture constants. Keep the typed first packet live through addPrims and derive its successors directly; test reusing its texture fields in packet two.

Linked comparison: 72/3100, 532/548. Normal ELF: 14/137 words, 532/548 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ packet-base/src/main/game_8005ECE0.c
@@ -1,5 +1,5 @@
 void Start_bar_draw(s32 x, s32 y, s32 width, s32 which) {
     Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
-    u32 *start;
+    Ft4H *first = prim;
     s32 row = y + which * 2;
     u32 col = ((u32)which * 8u + 0x90u) << 8;
@@ -7,18 +7,17 @@
     DispBuf *ot;

-    catPrimLen(prim, prim + 1, 9);
-    prim->x0 = prim->x2 = x;
-    prim->uv0 = col | 0x60;
-    prim->uv1 = col | 0x61;
-    prim->uv2 = col2 | 0x60;
-    prim->rgb = 0x2C808080;
-    prim->x1 = prim->x3 = x + width + 6;
-    prim->y0 = prim->y1 = row;
-    prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
-    prim->uv3 = col2 | 0x61;
-    start = (u32 *)prim;
-    prim++;
+    catPrimLen(first, &first[1], 9);
+    first->x0 = first->x2 = x;
+    first->uv0 = col | 0x60;
+    first->uv1 = col | 0x61;
+    first->uv2 = col2 | 0x60;
+    first->rgb = 0x2C808080;
+    first->x1 = first->x3 = x + width + 6;
+    first->y0 = first->y1 = row;
+    first->y2 = first->y3 = row + 5;
+    first->tpage = 0xC;
+    first->clut = 0x3E83;
+    first->uv3 = col2 | 0x61;
+    prim = &first[1];
     catPrimLen(prim, prim + 1, 9);
     prim->uv0 = col | 0x6F;
@@ -53,4 +52,4 @@
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(prim);
     ot = PS1_P(DispBuf, D_80098934[0]);
-    addPrims(&ot->ot, start, prim - 1);
+    addPrims(&ot->ot, first, prim - 1);
 }
```

### packet-indices

At 0x2db8 the second packet address takes the register used by the texture constants. Keep the typed first packet live through addPrims and derive its successors directly; test reusing its texture fields in packet two.

Linked comparison: 73/3110, 532/548. Normal ELF: 14/137 words, 532/548 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ packet-indices/src/main/game_8005ECE0.c
@@ -1,5 +1,5 @@
 void Start_bar_draw(s32 x, s32 y, s32 width, s32 which) {
     Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
-    u32 *start;
+    Ft4H *first = prim;
     s32 row = y + which * 2;
     u32 col = ((u32)which * 8u + 0x90u) << 8;
@@ -7,18 +7,17 @@
     DispBuf *ot;

-    catPrimLen(prim, prim + 1, 9);
-    prim->x0 = prim->x2 = x;
-    prim->uv0 = col | 0x60;
-    prim->uv1 = col | 0x61;
-    prim->uv2 = col2 | 0x60;
-    prim->rgb = 0x2C808080;
-    prim->x1 = prim->x3 = x + width + 6;
-    prim->y0 = prim->y1 = row;
-    prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
-    prim->uv3 = col2 | 0x61;
-    start = (u32 *)prim;
-    prim++;
+    catPrimLen(first, &first[1], 9);
+    first->x0 = first->x2 = x;
+    first->uv0 = col | 0x60;
+    first->uv1 = col | 0x61;
+    first->uv2 = col2 | 0x60;
+    first->rgb = 0x2C808080;
+    first->x1 = first->x3 = x + width + 6;
+    first->y0 = first->y1 = row;
+    first->y2 = first->y3 = row + 5;
+    first->tpage = 0xC;
+    first->clut = 0x3E83;
+    first->uv3 = col2 | 0x61;
+    prim = &first[1];
     catPrimLen(prim, prim + 1, 9);
     prim->uv0 = col | 0x6F;
@@ -33,5 +32,5 @@
     prim->uv2 = col2 | 0x6F;
     prim->uv3 = col2 | 0x73;
-    prim++;
+    prim = &first[2];
     if (which == 0) {
         if ((y != 0x46 && width == 0x46) || (y == 0x46 && width == 0x28)) {
@@ -48,9 +47,9 @@
             ((SprtW *)prim)->uvclut = 0x3E82F028;
             ((SprtW *)prim)->wh = 0x60018;
-            prim++;
+            prim = &first[3];
         }
     }
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(prim);
     ot = PS1_P(DispBuf, D_80098934[0]);
-    addPrims(&ot->ot, start, prim - 1);
+    addPrims(&ot->ot, first, prim - 1);
 }
```

### reuse-width-edge

Group the first packet texture fields with the tag and give the two packet columns distinct lifetimes.

Linked comparison: 20/900, 548/548. Normal ELF: 120/137 words, 548/548 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ reuse-width-edge/src/main/game_8005ECE0.c
@@ -5,4 +5,5 @@
     u32 col = ((u32)which * 8u + 0x90u) << 8;
     u32 col2 = ((u32)which * 8u + 0x95u) << 8;
+    s32 right = x + width + 6;
     DispBuf *ot;

@@ -13,5 +14,5 @@
     prim->uv2 = col2 | 0x60;
     prim->rgb = 0x2C808080;
-    prim->x1 = prim->x3 = x + width + 6;
+    prim->x1 = prim->x3 = right;
     prim->y0 = prim->y1 = row;
     prim->y2 = prim->y3 = row + 5;
@@ -24,6 +25,6 @@
     prim->uv0 = col | 0x6F;
     prim->rgb = 0x2C808080;
-    prim->x0 = prim->x2 = x + width + 6;
-    prim->x1 = prim->x3 = x + width + 10;
+    prim->x0 = prim->x2 = right;
+    prim->x1 = prim->x3 = right + 4;
     prim->y0 = prim->y1 = row;
     prim->y2 = prim->y3 = row + 5;
```

### texture-after-color

Group the first packet texture fields with the tag and give the two packet columns distinct lifetimes.

Linked comparison: 19/650, 548/548. Normal ELF: 120/137 words, 548/548 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ texture-after-color/src/main/game_8005ECE0.c
@@ -13,9 +13,9 @@
     prim->uv2 = col2 | 0x60;
     prim->rgb = 0x2C808080;
+    prim->tpage = 0xC;
+    prim->clut = 0x3E83;
     prim->x1 = prim->x3 = x + width + 6;
     prim->y0 = prim->y1 = row;
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
     prim->uv3 = col2 | 0x61;
     start = (u32 *)prim;
```

### texture-after-corners

Group the first packet texture fields with the tag and give the two packet columns distinct lifetimes.

Linked comparison: 21/440, 548/548. Normal ELF: 118/137 words, 548/548 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ texture-after-corners/src/main/game_8005ECE0.c
@@ -9,4 +9,6 @@
     catPrimLen(prim, prim + 1, 9);
     prim->x0 = prim->x2 = x;
+    prim->tpage = 0xC;
+    prim->clut = 0x3E83;
     prim->uv0 = col | 0x60;
     prim->uv1 = col | 0x61;
@@ -16,6 +18,4 @@
     prim->y0 = prim->y1 = row;
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
     prim->uv3 = col2 | 0x61;
     start = (u32 *)prim;
```

### texture-after-tag

Group the first packet texture fields with the tag and give the two packet columns distinct lifetimes.

Linked comparison: 21/440, 548/548. Normal ELF: 118/137 words, 548/548 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ texture-after-tag/src/main/game_8005ECE0.c
@@ -8,4 +8,6 @@

     catPrimLen(prim, prim + 1, 9);
+    prim->tpage = 0xC;
+    prim->clut = 0x3E83;
     prim->x0 = prim->x2 = x;
     prim->uv0 = col | 0x60;
@@ -16,6 +18,4 @@
     prim->y0 = prim->y1 = row;
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
     prim->uv3 = col2 | 0x61;
     start = (u32 *)prim;
```

### texture-before-tag

Group the first packet texture fields with the tag and give the two packet columns distinct lifetimes.

Linked comparison: 24/990, 548/548. Normal ELF: 115/137 words, 548/548 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ texture-before-tag/src/main/game_8005ECE0.c
@@ -7,4 +7,6 @@
     DispBuf *ot;

+    prim->tpage = 0xC;
+    prim->clut = 0x3E83;
     catPrimLen(prim, prim + 1, 9);
     prim->x0 = prim->x2 = x;
@@ -16,6 +18,4 @@
     prim->y0 = prim->y1 = row;
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
     prim->uv3 = col2 | 0x61;
     start = (u32 *)prim;
```

### texture-words

At 0x2db8 the second packet address takes the register used by the texture constants. Keep the typed first packet live through addPrims and derive its successors directly; test reusing its texture fields in packet two.

Linked comparison: 101/4975, 516/548. Normal ELF: 1/137 words, 516/548 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ texture-words/src/main/game_8005ECE0.c
@@ -1,5 +1,5 @@
 void Start_bar_draw(s32 x, s32 y, s32 width, s32 which) {
     Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
-    u32 *start;
+    Ft4H *first = prim;
     s32 row = y + which * 2;
     u32 col = ((u32)which * 8u + 0x90u) << 8;
@@ -7,18 +7,17 @@
     DispBuf *ot;

-    catPrimLen(prim, prim + 1, 9);
-    prim->x0 = prim->x2 = x;
-    prim->uv0 = col | 0x60;
-    prim->uv1 = col | 0x61;
-    prim->uv2 = col2 | 0x60;
-    prim->rgb = 0x2C808080;
-    prim->x1 = prim->x3 = x + width + 6;
-    prim->y0 = prim->y1 = row;
-    prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
-    prim->uv3 = col2 | 0x61;
-    start = (u32 *)prim;
-    prim++;
+    catPrimLen(first, &first[1], 9);
+    first->x0 = first->x2 = x;
+    first->uv0 = col | 0x60;
+    first->uv1 = col | 0x61;
+    first->uv2 = col2 | 0x60;
+    first->rgb = 0x2C808080;
+    first->x1 = first->x3 = x + width + 6;
+    first->y0 = first->y1 = row;
+    first->y2 = first->y3 = row + 5;
+    first->tpage = 0xC;
+    first->clut = 0x3E83;
+    first->uv3 = col2 | 0x61;
+    prim = &first[1];
     catPrimLen(prim, prim + 1, 9);
     prim->uv0 = col | 0x6F;
@@ -28,10 +27,10 @@
     prim->y0 = prim->y1 = row;
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = first->tpage;
+    prim->clut = first->clut;
     prim->uv1 = col | 0x73;
     prim->uv2 = col2 | 0x6F;
     prim->uv3 = col2 | 0x73;
-    prim++;
+    prim = &first[2];
     if (which == 0) {
         if ((y != 0x46 && width == 0x46) || (y == 0x46 && width == 0x28)) {
@@ -48,9 +47,9 @@
             ((SprtW *)prim)->uvclut = 0x3E82F028;
             ((SprtW *)prim)->wh = 0x60018;
-            prim++;
+            prim = &first[3];
         }
     }
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(prim);
     ot = PS1_P(DispBuf, D_80098934[0]);
-    addPrims(&ot->ot, start, prim - 1);
+    addPrims(&ot->ot, first, prim - 1);
 }
```

## StgFx_spray

### bounded-count-value

Make the live odds word distinct from the bounded count before the first call. The four normal-unit differences are the saved argument moves.

Linked comparison: 9/556, 764/764. Normal ELF: 182/191 words, 764/764 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ bounded-count-value/src/main/game_80043F34.c
@@ -9,14 +9,12 @@
     u32 type;
     u32 odds_v = odds;
+    u32 limit = count > 16 ? 16 : count;

-    if (count > 0x10) {
-        count = 0x10;
-    }
     if (row > 5) {
         row = 5;
     }
-    step = StgFx_spray_angle_steps[count];
+    step = StgFx_spray_angle_steps[limit];
     angle = rand() & 0xFFF;
-    for (i = 0; i < count; i++, angle += step) {
+    for (i = 0; i < limit; i++, angle += step) {
         rec = func_80031618();
         if (rec == NULL) {
```

### clamp-row-pointer

At 1db8–1dcc only the order of saving count, odds and row is wrong in the closest link. Give the clamped row a pointer lifetime or consume count as a countdown; a separate control reads the angle step at the end of the count clamp.

Linked comparison: 34/1441, 764/764. Normal ELF: 149/191 words, 764/764 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ clamp-row-pointer/src/main/game_80043F34.c
@@ -9,4 +9,5 @@
     u32 type;
     u32 odds_v = odds;
+    const u8 *types;

     if (count > 0x10) {
@@ -16,4 +17,5 @@
         row = 5;
     }
+    types = StgFx_spray_type_rows[row];
     step = StgFx_spray_angle_steps[count];
     angle = rand() & 0xFFF;
@@ -47,5 +49,5 @@
         memcpy(rec + 0x38, pos, 8); /* PS1-layout */
         r = rand();
-        type = StgFx_spray_type_rows[row][r & 0xF];
+        type = types[r & 0xF];
         rec[0xA] = type; /* PS1-layout */
         *(u16 *)(rec + 0x3E) = StgFx_spray_scales[type]; /* PS1-layout */
```

### count-row-odds

Separate incoming argument lifetimes from the clamped values and start them in the reference prologue order (0x1db8..0x1dcc) or in the control order.

Linked comparison: 4/46, 764/764. Normal ELF: 187/191 words, 764/764 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ count-row-odds/src/main/game_80043F34.c
@@ -1,3 +1,3 @@
-void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+void StgFx_spray(void *pos, u32 amount, u32 weights, u32 selection) {
     u32 step;
     u32 angle;
@@ -8,5 +8,10 @@
     u32 t;
     u32 type;
-    u32 odds_v = odds;
+    u32 odds_v;
+    u32 count;
+    u32 row;
+    count = amount;
+    row = selection;
+    odds_v = weights;

     if (count > 0x10) {
```

### end-angle-steps

At 1db8–1dcc only the order of saving count, odds and row is wrong in the closest link. Give the clamped row a pointer lifetime or consume count as a countdown; a separate control reads the angle step at the end of the count clamp.

Linked comparison: 41/876, 772/764. Normal ELF: 15/193 words, 772/764 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ end-angle-steps/src/main/game_80043F34.c
@@ -13,8 +13,8 @@
         count = 0x10;
     }
+    step = StgFx_spray_angle_steps[count];
     if (row > 5) {
         row = 5;
     }
-    step = StgFx_spray_angle_steps[count];
     angle = rand() & 0xFFF;
     for (i = 0; i < count; i++, angle += step) {
```

### odds-row-count

Separate incoming argument lifetimes from the clamped values and start them in the reference prologue order (0x1db8..0x1dcc) or in the control order.

Linked comparison: 6/101, 764/764. Normal ELF: 185/191 words, 764/764 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ odds-row-count/src/main/game_80043F34.c
@@ -1,3 +1,3 @@
-void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+void StgFx_spray(void *pos, u32 amount, u32 weights, u32 selection) {
     u32 step;
     u32 angle;
@@ -8,5 +8,10 @@
     u32 t;
     u32 type;
-    u32 odds_v = odds;
+    u32 odds_v;
+    u32 count;
+    u32 row;
+    odds_v = weights;
+    row = selection;
+    count = amount;

     if (count > 0x10) {
```

### os-countdown

At 1db8–1dcc only the order of saving count, odds and row is wrong in the closest link. Give the clamped row a pointer lifetime or consume count as a countdown; a separate control reads the angle step at the end of the count clamp.

Linked comparison: 64/1710, 752/764. Normal ELF: 8/191 words, 752/764 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ os-countdown/src/main/game_80043F34.c
@@ -18,5 +18,5 @@
     step = StgFx_spray_angle_steps[count];
     angle = rand() & 0xFFF;
-    for (i = 0; i < count; i++, angle += step) {
+    for (i = count; i != 0; i--, angle += step) {
         rec = func_80031618();
         if (rec == NULL) {
```

### row-odds-count

Separate incoming argument lifetimes from the clamped values and start them in the reference prologue order (0x1db8..0x1dcc) or in the control order.

Linked comparison: 6/101, 764/764. Normal ELF: 185/191 words, 764/764 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ row-odds-count/src/main/game_80043F34.c
@@ -1,3 +1,3 @@
-void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+void StgFx_spray(void *pos, u32 amount, u32 weights, u32 selection) {
     u32 step;
     u32 angle;
@@ -8,5 +8,10 @@
     u32 t;
     u32 type;
-    u32 odds_v = odds;
+    u32 odds_v;
+    u32 count;
+    u32 row;
+    row = selection;
+    odds_v = weights;
+    count = amount;

     if (count > 0x10) {
```

### row-pointer-countdown

At 1db8–1dcc only the order of saving count, odds and row is wrong in the closest link. Give the clamped row a pointer lifetime or consume count as a countdown; a separate control reads the angle step at the end of the count clamp.

Linked comparison: 74/2766, 752/764. Normal ELF: 0/191 words, 752/764 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ row-pointer-countdown/src/main/game_80043F34.c
@@ -9,4 +9,5 @@
     u32 type;
     u32 odds_v = odds;
+    const u8 *types;

     if (count > 0x10) {
@@ -16,7 +17,8 @@
         row = 5;
     }
+    types = StgFx_spray_type_rows[row];
     step = StgFx_spray_angle_steps[count];
     angle = rand() & 0xFFF;
-    for (i = 0; i < count; i++, angle += step) {
+    for (i = count; i != 0; i--, angle += step) {
         rec = func_80031618();
         if (rec == NULL) {
@@ -47,5 +49,5 @@
         memcpy(rec + 0x38, pos, 8); /* PS1-layout */
         r = rand();
-        type = StgFx_spray_type_rows[row][r & 0xF];
+        type = types[r & 0xF];
         rec[0xA] = type; /* PS1-layout */
         *(u16 *)(rec + 0x3E) = StgFx_spray_scales[type]; /* PS1-layout */
```

### separate-loop-index

Make the live odds word distinct from the bounded count before the first call. The four normal-unit differences are the saved argument moves.

Linked comparison: 32/975, 760/764. Normal ELF: 140/191 words, 760/764 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ separate-loop-index/src/main/game_80043F34.c
@@ -2,5 +2,5 @@
     u32 step;
     u32 angle;
-    u32 i;
+
     u8 *rec;
     u32 r;
@@ -9,4 +9,5 @@
     u32 type;
     u32 odds_v = odds;
+    u32 spawned;

     if (count > 0x10) {
@@ -18,5 +19,5 @@
     step = StgFx_spray_angle_steps[count];
     angle = rand() & 0xFFF;
-    for (i = 0; i < count; i++, angle += step) {
+    for (spawned = 0; spawned != count; ++spawned, angle += step) {
         rec = func_80031618();
         if (rec == NULL) {
```

### upper-byte-extracted-last

Make the live odds word distinct from the bounded count before the first call. The four normal-unit differences are the saved argument moves.

Linked comparison: 6/101, 764/764. Normal ELF: 185/191 words, 764/764 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ upper-byte-extracted-last/src/main/game_80043F34.c
@@ -8,5 +8,5 @@
     u32 t;
     u32 type;
-    u32 odds_v = odds;
+

     if (count > 0x10) {
@@ -27,15 +27,14 @@
         rec[2] = 0x86; /* PS1-layout */
         pick = rand() & 0xFF;
-        t = odds_v >> 24;
-        if (pick < t) {
+        if (pick < (t = odds >> 24)) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_0); /* PS1-layout */
             rec[9] = 0; /* PS1-layout */
-        } else if (pick < (t += (odds_v >> 16) & 0xFF)) {
+        } else if (pick < (t += (odds >> 16) & 0xFF)) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_1); /* PS1-layout */
             rec[9] = 1; /* PS1-layout */
-        } else if (pick < (t += (odds_v >> 8) & 0xFF)) {
+        } else if (pick < (t += (odds >> 8) & 0xFF)) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_2); /* PS1-layout */
             rec[9] = 2; /* PS1-layout */
-        } else if (pick < (t += odds_v & 0xFF)) {
+        } else if (pick < (t += odds & 0xFF)) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_3); /* PS1-layout */
             rec[9] = 3; /* PS1-layout */
```

### weights-argument

Make the live odds word distinct from the bounded count before the first call. The four normal-unit differences are the saved argument moves.

Linked comparison: 6/101, 764/764. Normal ELF: 185/191 words, 764/764 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ weights-argument/src/main/game_80043F34.c
@@ -8,11 +8,11 @@
     u32 t;
     u32 type;
-    u32 odds_v = odds;
+    u32 bounded_row = row;

     if (count > 0x10) {
         count = 0x10;
     }
-    if (row > 5) {
-        row = 5;
+    if (bounded_row > 5) {
+        bounded_row = 5;
     }
     step = StgFx_spray_angle_steps[count];
@@ -27,15 +27,15 @@
         rec[2] = 0x86; /* PS1-layout */
         pick = rand() & 0xFF;
-        t = odds_v >> 24;
+        t = odds >> 24;
         if (pick < t) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_0); /* PS1-layout */
             rec[9] = 0; /* PS1-layout */
-        } else if (pick < (t += (odds_v >> 16) & 0xFF)) {
+        } else if (pick < (t += (odds >> 16) & 0xFF)) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_1); /* PS1-layout */
             rec[9] = 1; /* PS1-layout */
-        } else if (pick < (t += (odds_v >> 8) & 0xFF)) {
+        } else if (pick < (t += (odds >> 8) & 0xFF)) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_2); /* PS1-layout */
             rec[9] = 2; /* PS1-layout */
-        } else if (pick < (t += odds_v & 0xFF)) {
+        } else if (pick < (t += odds & 0xFF)) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_3); /* PS1-layout */
             rec[9] = 3; /* PS1-layout */
@@ -47,5 +47,5 @@
         memcpy(rec + 0x38, pos, 8); /* PS1-layout */
         r = rand();
-        type = StgFx_spray_type_rows[row][r & 0xF];
+        type = StgFx_spray_type_rows[bounded_row][r & 0xF];
         rec[0xA] = type; /* PS1-layout */
         *(u16 *)(rec + 0x3E) = StgFx_spray_scales[type]; /* PS1-layout */
```

## Fade_draw_overlay

### frame-array

Use the known 0x18 frame, then alter OT / second primitive address lifetime or invert the initial guard to target the buffer-index register at 0x58c.

Linked comparison: 22/1195, 268/268. Normal ELF: 45/67 words, 268/268 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ frame-array/src/main/game_80017618.c
@@ -1,6 +1,8 @@
 void Fade_draw_overlay(void) {
     if (D_80098A70[0] != 0) {
+        s32 frame_gap[6];
         FadeDB *db;
         u8 buf;
+        DR_MODE *mode;

         D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].r0 = D_80098A76;
@@ -8,7 +10,8 @@
         D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].b0 = D_80098A76;
         buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
+        mode = D_80098A10 + buf;
         db = PS1_P(FadeDB, D_80098934[0]);
         addPrim(&db->ot1, &D_80098A28[buf]);
-        addPrim(&db->ot1, &D_80098A10[buf]);
+        addPrim(&db->ot1, mode);
     }
 }
```

### frame-early-exit

Use the known 0x18 frame, then alter OT / second primitive address lifetime or invert the initial guard to target the buffer-index register at 0x58c.

Linked comparison: 9/45, 268/268. Normal ELF: 58/67 words, 268/268 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ frame-early-exit/src/main/game_80017618.c
@@ -1,4 +1,6 @@
 void Fade_draw_overlay(void) {
-    if (D_80098A70[0] != 0) {
+    if (!D_80098A70[0]) return;
+    {
+        s32 frame_gap[6];
         FadeDB *db;
         u8 buf;
```

### frame-ot

Use the known 0x18 frame, then alter OT / second primitive address lifetime or invert the initial guard to target the buffer-index register at 0x58c.

Linked comparison: 9/45, 268/268. Normal ELF: 58/67 words, 268/268 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ frame-ot/src/main/game_80017618.c
@@ -1,6 +1,8 @@
 void Fade_draw_overlay(void) {
     if (D_80098A70[0] != 0) {
+        s32 frame_gap[6];
         FadeDB *db;
         u8 buf;
+        u32 *ot;

         D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].r0 = D_80098A76;
@@ -9,6 +11,7 @@
         buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
         db = PS1_P(FadeDB, D_80098934[0]);
-        addPrim(&db->ot1, &D_80098A28[buf]);
-        addPrim(&db->ot1, &D_80098A10[buf]);
+        ot = &db->ot1;
+        addPrim(ot, &D_80098A28[buf]);
+        addPrim(ot, &D_80098A10[buf]);
     }
 }
```

## Actor_aim_turn_step

### direction-sign

Separate right and left cases to keep the held mask alive across the branch paths.

Linked comparison: 34/1786, 216/192. Normal ELF: 4/54 words, 216/192 B, differs.

```diff
--- BASE/src/main/game_8003BE40.c
+++ direction-sign/src/main/game_8003BE40.c
@@ -5,5 +5,5 @@
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (((held & right) != 0) - ((held & left) != 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
```

### explicit-right-arm

Separate right and left cases to keep the held mask alive across the branch paths.

Linked comparison: 31/2122, 208/192. Normal ELF: 4/52 words, 208/192 B, differs.

```diff
--- BASE/src/main/game_8003BE40.c
+++ explicit-right-arm/src/main/game_8003BE40.c
@@ -5,10 +5,18 @@
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (held & right) {
+        if (held & left) goto idle;
+    } else if (!(held & left)) {
+        goto idle;
+    }
+    {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
             Actor_anim_request(rec, 0xD, 0, 0);
         }
-    } else {
+        return result;
+    }
+idle:
+    {
         if (force != 0) {
             Actor_anim_request(rec, 0, 0, 0);
```

### masked-held

Separate right and left cases to keep the held mask alive across the branch paths.

Linked comparison: 35/2142, 208/192. Normal ELF: 2/52 words, 208/192 B, differs.

```diff
--- BASE/src/main/game_8003BE40.c
+++ masked-held/src/main/game_8003BE40.c
@@ -5,5 +5,5 @@
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if ((held & right) ? !(held & left) : !!(held & left)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
```

## Start_down_menu_step

### choice-from-field

The store-test-field form restores the choice move and the 1256-byte size, but cc1 exchanges saved registers s1 (player) and s2 (list index) throughout. Change the index scope or width, use the stored byte for the test, or derive the player base at each use.

Linked comparison: 21/118, 1256/1256. Normal ELF: 231/314 words, 1256/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ choice-from-field/src/main/game_8005ECE0.c
@@ -80,9 +80,8 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            u32 choice = Start_choice_index;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            if ((ST(5) = ST(4)) != 0) {
                 ST(5) = choice + 1;
             }
```

### choice-in-each-arm

The target loads the choice into v1 at 0x1bf8 and stores a distinct live copy to byte 5 in the 0x1c0c branch slot. Test the stored byte as the condition or initialize the two menu fields in each choice arm.

Linked comparison: 52/953, 1260/1256. Normal ELF: 138/315 words, 1260/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ choice-in-each-arm/src/main/game_8005ECE0.c
@@ -81,9 +81,10 @@
         {
             u8 choice = Start_choice_index;
-
-            ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            if (choice) {
+                ST(4) = choice;
                 ST(5) = choice + 1;
+            } else {
+                ST(4) = choice;
+                ST(5) = choice;
             }
         }
```

### direct-player

The store-test-field form restores the choice move and the 1256-byte size, but cc1 exchanges saved registers s1 (player) and s2 (list index) throughout. Change the index scope or width, use the stored byte for the test, or derive the player base at each use.

Linked comparison: 84/2224, 1288/1256. Normal ELF: 10/322 words, 1288/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ direct-player/src/main/game_8005ECE0.c
@@ -1,5 +1,4 @@
 s32 Start_down_menu_step(u32 *state_word) {
     u32 list_pos;
-    PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
     s32 flags;
@@ -18,5 +17,5 @@
         }
         Cd_enqueue_7_file(0x16);
-        if (pl->f170 != 0) {
+        if (((PL_WORK *)D_800B51B0)->f170 != 0) {
             Moji_start_slot_message(0, START_TEXT, 0x5C);
         } else {
@@ -25,5 +24,5 @@
         if ((D_80098A58 & 0x04000000) == 0) {
             Moji_start_slot_message(1, START_TEXT, 0x2F);
-            if ((s8)pl->f172 == 0) {
+            if ((s8)((PL_WORK *)D_800B51B0)->f172 == 0) {
                 Screen_fx_start(0, 0x2001C);
             }
@@ -46,19 +45,19 @@
                 break;
             case 1: {
-                s32 slot = (s8)pl->f172;
+                s32 slot = (s8)((PL_WORK *)D_800B51B0)->f172;

                 if (slot == 0) {
                     Moji_start_slot_message(0, START_TEXT, 0x61);
-                } else if ((s8)pl->f44E <= 0) {
+                } else if ((s8)((PL_WORK *)D_800B51B0)->f44E <= 0) {
                     Moji_start_slot_message(0, START_TEXT, 0x60);
-                } else if (pl->f44F == 0) {
+                } else if (((PL_WORK *)D_800B51B0)->f44F == 0) {
                     Moji_set_call_index(slot + 0x80);
                     Moji_start_slot_message(0, START_TEXT, 0x5E);
-                    pl->f44F = 1;
-                    pl->f170 = pl->f172;
+                    ((PL_WORK *)D_800B51B0)->f44F = 1;
+                    ((PL_WORK *)D_800B51B0)->f170 = ((PL_WORK *)D_800B51B0)->f172;
                 } else {
                     Moji_start_slot_message(0, START_TEXT, 0x5F);
-                    pl->f44F = 0;
-                    pl->f170 = 0;
+                    ((PL_WORK *)D_800B51B0)->f44F = 0;
+                    ((PL_WORK *)D_800B51B0)->f170 = 0;
                 }
                 ST(1) += 3;
@@ -80,9 +79,8 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            u32 choice = Start_choice_index;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            if ((ST(5) = choice) != 0) {
                 ST(5) = choice + 1;
             }
@@ -91,5 +89,5 @@
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
+            if ((s8)((PL_WORK *)D_800B51B0)->f172 == list_pos) {
                 Screen_fx_start(0, 0x2001C);
             } else {
```

### position-after-player

The store-test-field form restores the choice move and the 1256-byte size, but cc1 exchanges saved registers s1 (player) and s2 (list index) throughout. Change the index scope or width, use the stored byte for the test, or derive the player base at each use.

Linked comparison: 21/118, 1256/1256. Normal ELF: 231/314 words, 1256/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ position-after-player/src/main/game_8005ECE0.c
@@ -1,5 +1,5 @@
 s32 Start_down_menu_step(u32 *state_word) {
+    PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u32 list_pos;
-    PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
     s32 flags;
@@ -80,9 +80,8 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            u32 choice = Start_choice_index;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            if ((ST(5) = choice) != 0) {
                 ST(5) = choice + 1;
             }
```

### position-as-word

The target loads the choice into v1 at 0x1bf8 and stores a distinct live copy to byte 5 in the 0x1c0c branch slot. Test the stored byte as the condition or initialize the two menu fields in each choice arm.

Linked comparison: 50/363, 1252/1256. Normal ELF: 124/314 words, 1252/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ position-as-word/src/main/game_8005ECE0.c
@@ -80,11 +80,8 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
-
-            ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
-                ST(5) = choice + 1;
-            }
+            list_pos = Start_choice_index;
+            ST(4) = list_pos;
+            ST(5) = list_pos;
+            if (ST(5) != 0) ST(5) = list_pos + 1;
         }
         list_pos = ST(5);
```

### s32

The store-test-field form restores the choice move and the 1256-byte size, but cc1 exchanges saved registers s1 (player) and s2 (list index) throughout. Change the index scope or width, use the stored byte for the test, or derive the player base at each use.

Linked comparison: 21/118, 1256/1256. Normal ELF: 231/314 words, 1256/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ s32/src/main/game_8005ECE0.c
@@ -80,9 +80,8 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            if ((ST(5) = choice) != 0) {
                 ST(5) = choice + 1;
             }
```

### scope

The store-test-field form restores the choice move and the 1256-byte size, but cc1 exchanges saved registers s1 (player) and s2 (list index) throughout. Change the index scope or width, use the stored byte for the test, or derive the player base at each use.

Linked comparison: 21/118, 1256/1256. Normal ELF: 231/314 words, 1256/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ scope/src/main/game_8005ECE0.c
@@ -1,4 +1,3 @@
 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -78,11 +77,11 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            u32 choice = Start_choice_index;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            if ((ST(5) = choice) != 0) {
                 ST(5) = choice + 1;
             }
@@ -125,4 +124,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### scope-position-byte

The store-test-field form restores the choice move and the 1256-byte size, but cc1 exchanges saved registers s1 (player) and s2 (list index) throughout. Change the index scope or width, use the stored byte for the test, or derive the player base at each use.

Linked comparison: 67/746, 1264/1256. Normal ELF: 3/316 words, 1264/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ scope-position-byte/src/main/game_8005ECE0.c
@@ -1,4 +1,3 @@
 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -78,11 +77,11 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u8 list_pos;
         {
-            u8 choice = Start_choice_index;
+            u32 choice = Start_choice_index;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            if ((ST(5) = choice) != 0) {
                 ST(5) = choice + 1;
             }
@@ -125,4 +124,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### scope-position-int

The store-test-field form restores the choice move and the 1256-byte size, but cc1 exchanges saved registers s1 (player) and s2 (list index) throughout. Change the index scope or width, use the stored byte for the test, or derive the player base at each use.

Linked comparison: 21/118, 1256/1256. Normal ELF: 231/314 words, 1256/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ scope-position-int/src/main/game_8005ECE0.c
@@ -1,4 +1,3 @@
 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -78,11 +77,11 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        s32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            u32 choice = Start_choice_index;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            if ((ST(5) = choice) != 0) {
                 ST(5) = choice + 1;
             }
@@ -125,4 +124,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### scope-u16

The store-test-field form restores the choice move and the 1256-byte size, but cc1 exchanges saved registers s1 (player) and s2 (list index) throughout. Change the index scope or width, use the stored byte for the test, or derive the player base at each use.

Linked comparison: 48/353, 1252/1256. Normal ELF: 124/314 words, 1252/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ scope-u16/src/main/game_8005ECE0.c
@@ -1,4 +1,3 @@
 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -78,11 +77,11 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            u16 choice = Start_choice_index;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            if ((ST(5) = choice) != 0) {
                 ST(5) = choice + 1;
             }
@@ -125,4 +124,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### scope-u8

The store-test-field form restores the choice move and the 1256-byte size, but cc1 exchanges saved registers s1 (player) and s2 (list index) throughout. Change the index scope or width, use the stored byte for the test, or derive the player base at each use.

Linked comparison: 28/240, 1252/1256. Normal ELF: 137/314 words, 1252/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ scope-u8/src/main/game_8005ECE0.c
@@ -1,4 +1,3 @@
 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -78,11 +77,11 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
             u8 choice = Start_choice_index;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            if ((ST(5) = choice) != 0) {
                 ST(5) = choice + 1;
             }
@@ -125,4 +124,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### store-read-field

The target loads the choice into v1 at 0x1bf8 and stores a distinct live copy to byte 5 in the 0x1c0c branch slot. Test the stored byte as the condition or initialize the two menu fields in each choice arm.

Linked comparison: 21/118, 1256/1256. Normal ELF: 231/314 words, 1256/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ store-read-field/src/main/game_8005ECE0.c
@@ -80,11 +80,8 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
-
+            u32 choice = Start_choice_index;
             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
-                ST(5) = choice + 1;
-            }
+            ST(5) = ST(4);
+            if (ST(5)) ST(5) = choice + 1;
         }
         list_pos = ST(5);
```

### store-test-field

The target loads the choice into v1 at 0x1bf8 and stores a distinct live copy to byte 5 in the 0x1c0c branch slot. Test the stored byte as the condition or initialize the two menu fields in each choice arm.

Linked comparison: 21/118, 1256/1256. Normal ELF: 231/314 words, 1256/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ store-test-field/src/main/game_8005ECE0.c
@@ -80,11 +80,7 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
-
+            u32 choice = Start_choice_index;
             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
-                ST(5) = choice + 1;
-            }
+            if ((ST(5) = choice) != 0) ST(5) = choice + 1;
         }
         list_pos = ST(5);
```

### u16

The store-test-field form restores the choice move and the 1256-byte size, but cc1 exchanges saved registers s1 (player) and s2 (list index) throughout. Change the index scope or width, use the stored byte for the test, or derive the player base at each use.

Linked comparison: 48/353, 1252/1256. Normal ELF: 124/314 words, 1252/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ u16/src/main/game_8005ECE0.c
@@ -80,9 +80,8 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            u16 choice = Start_choice_index;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            if ((ST(5) = choice) != 0) {
                 ST(5) = choice + 1;
             }
```

### u8

The store-test-field form restores the choice move and the 1256-byte size, but cc1 exchanges saved registers s1 (player) and s2 (list index) throughout. Change the index scope or width, use the stored byte for the test, or derive the player base at each use.

Linked comparison: 28/240, 1252/1256. Normal ELF: 137/314 words, 1252/1256 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ u8/src/main/game_8005ECE0.c
@@ -83,6 +83,5 @@

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            if ((ST(5) = choice) != 0) {
                 ST(5) = choice + 1;
             }
```

## func_800176DC

### block-fields

Keep one read cursor and one write cursor across the block, preserving all reads before the first write.

Linked comparison: 28/1150, 116/88. Normal ELF: 0/29 words, 116/88 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ block-fields/src/main/game_80017618.c
@@ -1,27 +1,28 @@
 void func_800176DC(void *src, void *dst, s32 blocks) {
-    u32 *s = src;
-    u32 *d = dst;
+    typedef struct { u32 w[8]; } Block;
+    Block *s = src;
+    Block *d = dst;
     u32 w0, w1, w2, w3, w4, w5, w6, w7;

     do {
         /* a block is read whole before it is stored: the original does, and the ranges may overlap */
-        w0 = s[0];
-        w1 = s[1];
-        w2 = s[2];
-        w3 = s[3];
-        w4 = s[4];
-        w5 = s[5];
-        w6 = s[6];
-        w7 = s[7];
-        d[0] = w0;
-        d[1] = w1;
-        d[2] = w2;
-        d[3] = w3;
-        d[4] = w4;
-        d[5] = w5;
-        d[6] = w6;
-        d[7] = w7;
-        s += 8;
-        d += 8;
+        w0 = s->w[0];
+        w1 = s->w[1];
+        w2 = s->w[2];
+        w3 = s->w[3];
+        w4 = s->w[4];
+        w5 = s->w[5];
+        w6 = s->w[6];
+        w7 = s->w[7];
+        d->w[0] = w0;
+        d->w[1] = w1;
+        d->w[2] = w2;
+        d->w[3] = w3;
+        d->w[4] = w4;
+        d->w[5] = w5;
+        d->w[6] = w6;
+        d->w[7] = w7;
+        ++s;
+        ++d;
     } while (--blocks != 0);
 }
```

### block-snapshot

Keep one read cursor and one write cursor across the block, preserving all reads before the first write.

Linked comparison: 39/2405, 168/88. Normal ELF: 0/42 words, 168/88 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ block-snapshot/src/main/game_80017618.c
@@ -1,27 +1,9 @@
 void func_800176DC(void *src, void *dst, s32 blocks) {
-    u32 *s = src;
-    u32 *d = dst;
-    u32 w0, w1, w2, w3, w4, w5, w6, w7;
-
+    typedef struct { u32 w[8]; } Block;
+    const Block *read = src;
+    Block *write = dst;
     do {
-        /* a block is read whole before it is stored: the original does, and the ranges may overlap */
-        w0 = s[0];
-        w1 = s[1];
-        w2 = s[2];
-        w3 = s[3];
-        w4 = s[4];
-        w5 = s[5];
-        w6 = s[6];
-        w7 = s[7];
-        d[0] = w0;
-        d[1] = w1;
-        d[2] = w2;
-        d[3] = w3;
-        d[4] = w4;
-        d[5] = w5;
-        d[6] = w6;
-        d[7] = w7;
-        s += 8;
-        d += 8;
+        Block snapshot = *read++;
+        *write++ = snapshot;
     } while (--blocks != 0);
 }
```

### word-cursors

Keep one read cursor and one write cursor across the block, preserving all reads before the first write.

Linked comparison: 37/2330, 156/88. Normal ELF: 0/39 words, 156/88 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ word-cursors/src/main/game_80017618.c
@@ -6,22 +6,20 @@
     do {
         /* a block is read whole before it is stored: the original does, and the ranges may overlap */
-        w0 = s[0];
-        w1 = s[1];
-        w2 = s[2];
-        w3 = s[3];
-        w4 = s[4];
-        w5 = s[5];
-        w6 = s[6];
-        w7 = s[7];
-        d[0] = w0;
-        d[1] = w1;
-        d[2] = w2;
-        d[3] = w3;
-        d[4] = w4;
-        d[5] = w5;
-        d[6] = w6;
-        d[7] = w7;
-        s += 8;
-        d += 8;
+        w0 = *s++;
+        w1 = *s++;
+        w2 = *s++;
+        w3 = *s++;
+        w4 = *s++;
+        w5 = *s++;
+        w6 = *s++;
+        w7 = *s++;
+        *d++ = w0;
+        *d++ = w1;
+        *d++ = w2;
+        *d++ = w3;
+        *d++ = w4;
+        *d++ = w5;
+        *d++ = w6;
+        *d++ = w7;
     } while (--blocks != 0);
 }
```

## Cd_read_buffer_start

### destination-address

At 0x5668-0x5694 the target retains destination and file offset, but the normal unit also retains the location buffer in s1. Change the live range of the file entry, byte count or translated destination. The size is still read after CdIntToPos and the destination and size stores still precede the ready callback.

Linked comparison: 28/1288, 232/228. Normal ELF: 1/58 words, 232/228 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ destination-address/src/main/game_80017618.c
@@ -1,3 +1,4 @@
 void Cd_read_buffer_start(s32 file, u8 *dest) {
+    u32 dest_addr = PS1_A(dest);
     s32 lba;

@@ -10,5 +11,5 @@
     D_80098A7C = lba;
     CdIntToPos(lba, D_80098814);
-    D_800987A4 = PS1_A(dest);
+    D_800987A4 = dest_addr;
     D_8009881C = Cd_file_table[file].size;
     CdReadyCallback(Cd_ready_cb_buffer);
```

### entry

At 0x5668-88 the target saves dest and a table displacement, while the unit holds the read position across CdIntToPos and CdReadyCallback. Apply the position lifetime of the matching Cd_ring_read_start sibling and try retaining the file record for its second field after the call.

Linked comparison: 37/2409, 228/228. Normal ELF: 19/57 words, 228/228 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ entry/src/main/game_80017618.c
@@ -1,6 +1,7 @@
 void Cd_read_buffer_start(s32 file, u8 *dest) {
+    CdFileEntry *entry = &Cd_file_table[file];
     s32 lba;

-    lba = Cd_file_table[file].lba;
+    lba = entry->lba;
     D_800988C0 = 1;
     D_80098B42 = 7;
@@ -11,5 +12,5 @@
     CdIntToPos(lba, D_80098814);
     D_800987A4 = PS1_A(dest);
-    D_8009881C = Cd_file_table[file].size;
+    D_8009881C = entry->size;
     CdReadyCallback(Cd_ready_cb_buffer);
     Cd_control_b_retry(2, D_80098814, Cd_result);
```

### entry-position-result

At 0x5668-88 the target saves dest and a table displacement, while the unit holds the read position across CdIntToPos and CdReadyCallback. Apply the position lifetime of the matching Cd_ring_read_start sibling and try retaining the file record for its second field after the call.

Linked comparison: 37/2409, 228/228. Normal ELF: 19/57 words, 228/228 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ entry-position-result/src/main/game_80017618.c
@@ -1,6 +1,9 @@
 void Cd_read_buffer_start(s32 file, u8 *dest) {
+    u8 *position = D_80098814;
+    CdFileEntry *entry = &Cd_file_table[file];
+    u8 *result;
     s32 lba;

-    lba = Cd_file_table[file].lba;
+    lba = entry->lba;
     D_800988C0 = 1;
     D_80098B42 = 7;
@@ -9,9 +12,10 @@
     D_80098964 = 0;
     D_80098A7C = lba;
-    CdIntToPos(lba, D_80098814);
+    CdIntToPos(lba, position);
     D_800987A4 = PS1_A(dest);
-    D_8009881C = Cd_file_table[file].size;
+    D_8009881C = entry->size;
     CdReadyCallback(Cd_ready_cb_buffer);
-    Cd_control_b_retry(2, D_80098814, Cd_result);
-    Cd_control_b_retry(6, NULL, Cd_result);
+    result = Cd_result;
+    Cd_control_b_retry(2, D_80098814, result);
+    Cd_control_b_retry(6, NULL, result);
 }
```

### position-first

At 0x5668-88 the target saves dest and a table displacement, while the unit holds the read position across CdIntToPos and CdReadyCallback. Apply the position lifetime of the matching Cd_ring_read_start sibling and try retaining the file record for its second field after the call.

Linked comparison: 28/1288, 232/228. Normal ELF: 1/58 words, 232/228 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ position-first/src/main/game_80017618.c
@@ -1,3 +1,4 @@
 void Cd_read_buffer_start(s32 file, u8 *dest) {
+    u8 *position = D_80098814;
     s32 lba;

@@ -9,5 +10,5 @@
     D_80098964 = 0;
     D_80098A7C = lba;
-    CdIntToPos(lba, D_80098814);
+    CdIntToPos(lba, position);
     D_800987A4 = PS1_A(dest);
     D_8009881C = Cd_file_table[file].size;
```

### size-after-callback

At 0x5668-0x5694 the target retains destination and file offset, but the normal unit also retains the location buffer in s1. Change the live range of the file entry, byte count or translated destination. The size is still read after CdIntToPos and the destination and size stores still precede the ready callback.

Linked comparison: 30/1403, 236/228. Normal ELF: 2/59 words, 236/228 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ size-after-callback/src/main/game_80017618.c
@@ -10,6 +10,7 @@
     D_80098A7C = lba;
     CdIntToPos(lba, D_80098814);
+    lba = Cd_file_table[file].size;
     D_800987A4 = PS1_A(dest);
-    D_8009881C = Cd_file_table[file].size;
+    D_8009881C = lba;
     CdReadyCallback(Cd_ready_cb_buffer);
     Cd_control_b_retry(2, D_80098814, Cd_result);
```

## Stage_pickup_spray

### both-guards

At 0x2c78 the zero count jumps over the shift and type-row address, while cc1 hoists them before the branch. Guard the address construction and loop together. The count at 0x2c04 is masked into a temporary before the saved-register move. Keep the decoded count separate through the clamp.

Linked comparison: 33/1405, 1036/1028. Normal ELF: 1/259 words, 1036/1028 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ both-guards/src/main/game_80043F34.c
@@ -20,43 +20,45 @@
     step = D_80097EFA[count];
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
-    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
-        rec = func_80031618();
-        if (rec == NULL) {
-            continue;
+    if (count != 0) {
+        types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
+        for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+            rec = func_80031618();
+            if (rec == NULL) {
+                continue;
+            }
+            rec[0] = 0x15;
+            rec[3] = 0;
+            rec[2] = 0x87;
+            rand();
+            rec[9] = 0;
+            memcpy(rec + 0x38, pos, 8); /* PS1-layout */
+            *(u16 *)(rec + 0x3A) -= 0x14;
+            type_roll = rand();
+            type = types_a[type_roll & 0xF];
+            if (type >= 5) {
+                func_80031988(rec);
+                continue;
+            }
+            rec[0xA] = type;
+            *(u32 *)(rec + 0x44) = PS1_A(D_8009A6C0 + type * 5); /* PS1-layout: the entries of D_8009A6C0 are 0x14 bytes (five words) apart */
+            *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
+            /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
+            *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
+            *(u16 *)(rec + 0xE) = type_roll >> 4;
+            *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
+            *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
+            *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
+            *(u16 *)(rec + 0x34) = 5;
+            *(u16 *)(rec + 0x32) = 0;
+            *(u16 *)(rec + 0x36) = 0;
+            *(u32 *)(rec + 0x40) = 0x02808080;
+            *(u16 *)(rec + 0x26) = 0;
+            *(u16 *)(rec + 0x24) = 0;
+            *(u16 *)(rec + 0x22) = 0;
+            *(u16 *)(rec + 0x1E) = 0;
+            *(u16 *)(rec + 0x1C) = 0;
+            *(u16 *)(rec + 0x1A) = 0;
+            *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x20) = *(u16 *)(rec + 0x28) = *(u16 *)(rec + 0x3E); /* PS1-layout: one +0x3E load stored to +0x28, +0x20, +0x18 */
         }
-        rec[0] = 0x15;
-        rec[3] = 0;
-        rec[2] = 0x87;
-        rand();
-        rec[9] = 0;
-        memcpy(rec + 0x38, pos, 8); /* PS1-layout */
-        *(u16 *)(rec + 0x3A) -= 0x14;
-        type_roll = rand();
-        type = types_a[type_roll & 0xF];
-        if (type >= 5) {
-            func_80031988(rec);
-            continue;
-        }
-        rec[0xA] = type;
-        *(u32 *)(rec + 0x44) = PS1_A(D_8009A6C0 + type * 5); /* PS1-layout: the entries of D_8009A6C0 are 0x14 bytes (five words) apart */
-        *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
-        /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
-        *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
-        *(u16 *)(rec + 0xE) = type_roll >> 4;
-        *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
-        *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
-        *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
-        *(u16 *)(rec + 0x34) = 5;
-        *(u16 *)(rec + 0x32) = 0;
-        *(u16 *)(rec + 0x36) = 0;
-        *(u32 *)(rec + 0x40) = 0x02808080;
-        *(u16 *)(rec + 0x26) = 0;
-        *(u16 *)(rec + 0x24) = 0;
-        *(u16 *)(rec + 0x22) = 0;
-        *(u16 *)(rec + 0x1E) = 0;
-        *(u16 *)(rec + 0x1C) = 0;
-        *(u16 *)(rec + 0x1A) = 0;
-        *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x20) = *(u16 *)(rec + 0x28) = *(u16 *)(rec + 0x3E); /* PS1-layout: one +0x3E load stored to +0x28, +0x20, +0x18 */
     }
     count = count_b;
@@ -66,35 +68,37 @@
     step = D_80097EFA[count];
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
-    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
-        rec = func_80031618();
-        if (rec == NULL) {
-            continue;
+    if (count != 0) {
+        types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
+        for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+            rec = func_80031618();
+            if (rec == NULL) {
+                continue;
+            }
+            rec[0] = 0x19;
+            rec[3] = 1;
+            rec[2] = 0x87;
+            rand();
+            *(u32 *)(rec + 0x44) = PS1_A(D_8009A710);
+            rec[9] = 0;
+            memcpy(rec + 0x38, pos, 8); /* PS1-layout */
+            type_roll = rand();
+            type = types_b[type_roll & 0xF];
+            if (type >= 5) {
+                func_80031988(rec);
+                continue;
+            }
+            rec[0xA] = type;
+            *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
+            /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
+            *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
+            *(u16 *)(rec + 0xE) = type_roll >> 4;
+            *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
+            *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
+            *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
+            *(u16 *)(rec + 0x32) = 0;
+            *(u16 *)(rec + 0x36) = 0;
+            *(u16 *)(rec + 0x34) = 5; /* PS1-layout */
+            *(u32 *)(rec + 0x40) = 0x02202020;
         }
-        rec[0] = 0x19;
-        rec[3] = 1;
-        rec[2] = 0x87;
-        rand();
-        *(u32 *)(rec + 0x44) = PS1_A(D_8009A710);
-        rec[9] = 0;
-        memcpy(rec + 0x38, pos, 8); /* PS1-layout */
-        type_roll = rand();
-        type = types_b[type_roll & 0xF];
-        if (type >= 5) {
-            func_80031988(rec);
-            continue;
-        }
-        rec[0xA] = type;
-        *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
-        /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
-        *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
-        *(u16 *)(rec + 0xE) = type_roll >> 4;
-        *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
-        *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
-        *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
-        *(u16 *)(rec + 0x32) = 0;
-        *(u16 *)(rec + 0x36) = 0;
-        *(u16 *)(rec + 0x34) = 5; /* PS1-layout */
-        *(u32 *)(rec + 0x40) = 0x02202020;
     }
 }
```

### do-while

At 0x2c78 the zero count jumps over the shift and type-row address, while cc1 hoists them before the branch. Guard the address construction and loop together. The count at 0x2c04 is masked into a temporary before the saved-register move. Keep the decoded count separate through the clamp.

Linked comparison: 50/1725, 1032/1028. Normal ELF: 104/258 words, 1032/1028 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ do-while/src/main/game_80043F34.c
@@ -20,43 +20,46 @@
     step = D_80097EFA[count];
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
-    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
-        rec = func_80031618();
-        if (rec == NULL) {
-            continue;
-        }
-        rec[0] = 0x15;
-        rec[3] = 0;
-        rec[2] = 0x87;
-        rand();
-        rec[9] = 0;
-        memcpy(rec + 0x38, pos, 8); /* PS1-layout */
-        *(u16 *)(rec + 0x3A) -= 0x14;
-        type_roll = rand();
-        type = types_a[type_roll & 0xF];
-        if (type >= 5) {
-            func_80031988(rec);
-            continue;
-        }
-        rec[0xA] = type;
-        *(u32 *)(rec + 0x44) = PS1_A(D_8009A6C0 + type * 5); /* PS1-layout: the entries of D_8009A6C0 are 0x14 bytes (five words) apart */
-        *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
-        /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
-        *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
-        *(u16 *)(rec + 0xE) = type_roll >> 4;
-        *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
-        *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
-        *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
-        *(u16 *)(rec + 0x34) = 5;
-        *(u16 *)(rec + 0x32) = 0;
-        *(u16 *)(rec + 0x36) = 0;
-        *(u32 *)(rec + 0x40) = 0x02808080;
-        *(u16 *)(rec + 0x26) = 0;
-        *(u16 *)(rec + 0x24) = 0;
-        *(u16 *)(rec + 0x22) = 0;
-        *(u16 *)(rec + 0x1E) = 0;
-        *(u16 *)(rec + 0x1C) = 0;
-        *(u16 *)(rec + 0x1A) = 0;
-        *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x20) = *(u16 *)(rec + 0x28) = *(u16 *)(rec + 0x3E); /* PS1-layout: one +0x3E load stored to +0x28, +0x20, +0x18 */
+    if (count != 0) {
+        types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
+        drop_index = 0;
+        do {
+            rec = func_80031618();
+            if (rec == NULL) {
+                continue;
+            }
+            rec[0] = 0x15;
+            rec[3] = 0;
+            rec[2] = 0x87;
+            rand();
+            rec[9] = 0;
+            memcpy(rec + 0x38, pos, 8); /* PS1-layout */
+            *(u16 *)(rec + 0x3A) -= 0x14;
+            type_roll = rand();
+            type = types_a[type_roll & 0xF];
+            if (type >= 5) {
+                func_80031988(rec);
+                continue;
+            }
+            rec[0xA] = type;
+            *(u32 *)(rec + 0x44) = PS1_A(D_8009A6C0 + type * 5); /* PS1-layout: the entries of D_8009A6C0 are 0x14 bytes (five words) apart */
+            *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
+            /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
+            *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
+            *(u16 *)(rec + 0xE) = type_roll >> 4;
+            *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
+            *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
+            *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
+            *(u16 *)(rec + 0x34) = 5;
+            *(u16 *)(rec + 0x32) = 0;
+            *(u16 *)(rec + 0x36) = 0;
+            *(u32 *)(rec + 0x40) = 0x02808080;
+            *(u16 *)(rec + 0x26) = 0;
+            *(u16 *)(rec + 0x24) = 0;
+            *(u16 *)(rec + 0x22) = 0;
+            *(u16 *)(rec + 0x1E) = 0;
+            *(u16 *)(rec + 0x1C) = 0;
+            *(u16 *)(rec + 0x1A) = 0;
+            *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x20) = *(u16 *)(rec + 0x28) = *(u16 *)(rec + 0x3E); /* PS1-layout: one +0x3E load stored to +0x28, +0x20, +0x18 */
+        } while (angle += step, ++drop_index < count);
     }
     count = count_b;
@@ -66,35 +69,38 @@
     step = D_80097EFA[count];
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
-    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
-        rec = func_80031618();
-        if (rec == NULL) {
-            continue;
-        }
-        rec[0] = 0x19;
-        rec[3] = 1;
-        rec[2] = 0x87;
-        rand();
-        *(u32 *)(rec + 0x44) = PS1_A(D_8009A710);
-        rec[9] = 0;
-        memcpy(rec + 0x38, pos, 8); /* PS1-layout */
-        type_roll = rand();
-        type = types_b[type_roll & 0xF];
-        if (type >= 5) {
-            func_80031988(rec);
-            continue;
-        }
-        rec[0xA] = type;
-        *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
-        /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
-        *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
-        *(u16 *)(rec + 0xE) = type_roll >> 4;
-        *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
-        *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
-        *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
-        *(u16 *)(rec + 0x32) = 0;
-        *(u16 *)(rec + 0x36) = 0;
-        *(u16 *)(rec + 0x34) = 5; /* PS1-layout */
-        *(u32 *)(rec + 0x40) = 0x02202020;
+    if (count != 0) {
+        types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
+        drop_index = 0;
+        do {
+            rec = func_80031618();
+            if (rec == NULL) {
+                continue;
+            }
+            rec[0] = 0x19;
+            rec[3] = 1;
+            rec[2] = 0x87;
+            rand();
+            *(u32 *)(rec + 0x44) = PS1_A(D_8009A710);
+            rec[9] = 0;
+            memcpy(rec + 0x38, pos, 8); /* PS1-layout */
+            type_roll = rand();
+            type = types_b[type_roll & 0xF];
+            if (type >= 5) {
+                func_80031988(rec);
+                continue;
+            }
+            rec[0xA] = type;
+            *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
+            /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
+            *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
+            *(u16 *)(rec + 0xE) = type_roll >> 4;
+            *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
+            *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
+            *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
+            *(u16 *)(rec + 0x32) = 0;
+            *(u16 *)(rec + 0x36) = 0;
+            *(u16 *)(rec + 0x34) = 5; /* PS1-layout */
+            *(u32 *)(rec + 0x40) = 0x02202020;
+        } while (angle += step, ++drop_index < count);
     }
 }
```

### first-guard

At 0x2c78 the zero count jumps over the shift and type-row address, while cc1 hoists them before the branch. Guard the address construction and loop together. The count at 0x2c04 is masked into a temporary before the saved-register move. Keep the decoded count separate through the clamp.

Linked comparison: 34/1310, 1032/1028. Normal ELF: 3/258 words, 1032/1028 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ first-guard/src/main/game_80043F34.c
@@ -20,43 +20,45 @@
     step = D_80097EFA[count];
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
-    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
-        rec = func_80031618();
-        if (rec == NULL) {
-            continue;
+    if (count != 0) {
+        types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
+        for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+            rec = func_80031618();
+            if (rec == NULL) {
+                continue;
+            }
+            rec[0] = 0x15;
+            rec[3] = 0;
+            rec[2] = 0x87;
+            rand();
+            rec[9] = 0;
+            memcpy(rec + 0x38, pos, 8); /* PS1-layout */
+            *(u16 *)(rec + 0x3A) -= 0x14;
+            type_roll = rand();
+            type = types_a[type_roll & 0xF];
+            if (type >= 5) {
+                func_80031988(rec);
+                continue;
+            }
+            rec[0xA] = type;
+            *(u32 *)(rec + 0x44) = PS1_A(D_8009A6C0 + type * 5); /* PS1-layout: the entries of D_8009A6C0 are 0x14 bytes (five words) apart */
+            *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
+            /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
+            *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
+            *(u16 *)(rec + 0xE) = type_roll >> 4;
+            *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
+            *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
+            *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
+            *(u16 *)(rec + 0x34) = 5;
+            *(u16 *)(rec + 0x32) = 0;
+            *(u16 *)(rec + 0x36) = 0;
+            *(u32 *)(rec + 0x40) = 0x02808080;
+            *(u16 *)(rec + 0x26) = 0;
+            *(u16 *)(rec + 0x24) = 0;
+            *(u16 *)(rec + 0x22) = 0;
+            *(u16 *)(rec + 0x1E) = 0;
+            *(u16 *)(rec + 0x1C) = 0;
+            *(u16 *)(rec + 0x1A) = 0;
+            *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x20) = *(u16 *)(rec + 0x28) = *(u16 *)(rec + 0x3E); /* PS1-layout: one +0x3E load stored to +0x28, +0x20, +0x18 */
         }
-        rec[0] = 0x15;
-        rec[3] = 0;
-        rec[2] = 0x87;
-        rand();
-        rec[9] = 0;
-        memcpy(rec + 0x38, pos, 8); /* PS1-layout */
-        *(u16 *)(rec + 0x3A) -= 0x14;
-        type_roll = rand();
-        type = types_a[type_roll & 0xF];
-        if (type >= 5) {
-            func_80031988(rec);
-            continue;
-        }
-        rec[0xA] = type;
-        *(u32 *)(rec + 0x44) = PS1_A(D_8009A6C0 + type * 5); /* PS1-layout: the entries of D_8009A6C0 are 0x14 bytes (five words) apart */
-        *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
-        /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
-        *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
-        *(u16 *)(rec + 0xE) = type_roll >> 4;
-        *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
-        *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
-        *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
-        *(u16 *)(rec + 0x34) = 5;
-        *(u16 *)(rec + 0x32) = 0;
-        *(u16 *)(rec + 0x36) = 0;
-        *(u32 *)(rec + 0x40) = 0x02808080;
-        *(u16 *)(rec + 0x26) = 0;
-        *(u16 *)(rec + 0x24) = 0;
-        *(u16 *)(rec + 0x22) = 0;
-        *(u16 *)(rec + 0x1E) = 0;
-        *(u16 *)(rec + 0x1C) = 0;
-        *(u16 *)(rec + 0x1A) = 0;
-        *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x20) = *(u16 *)(rec + 0x28) = *(u16 *)(rec + 0x3E); /* PS1-layout: one +0x3E load stored to +0x28, +0x20, +0x18 */
     }
     count = count_b;
```

### guard-and-clamp

At 0x2c78 the zero count jumps over the shift and type-row address, while cc1 hoists them before the branch. Guard the address construction and loop together. The count at 0x2c04 is masked into a temporary before the saved-register move. Keep the decoded count separate through the clamp.

Linked comparison: 30/1110, 1040/1028. Normal ELF: 30/260 words, 1040/1028 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ guard-and-clamp/src/main/game_80043F34.c
@@ -14,87 +14,93 @@
     u32 type;

-    count = count_a;
-    if (count > 0x10) {
+    if (count_a > 0x10) {
         count = 0x10;
+    } else {
+        count = count_a;
     }
     step = D_80097EFA[count];
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
-    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
-        rec = func_80031618();
-        if (rec == NULL) {
-            continue;
+    if (count != 0) {
+        types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
+        for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+            rec = func_80031618();
+            if (rec == NULL) {
+                continue;
+            }
+            rec[0] = 0x15;
+            rec[3] = 0;
+            rec[2] = 0x87;
+            rand();
+            rec[9] = 0;
+            memcpy(rec + 0x38, pos, 8); /* PS1-layout */
+            *(u16 *)(rec + 0x3A) -= 0x14;
+            type_roll = rand();
+            type = types_a[type_roll & 0xF];
+            if (type >= 5) {
+                func_80031988(rec);
+                continue;
+            }
+            rec[0xA] = type;
+            *(u32 *)(rec + 0x44) = PS1_A(D_8009A6C0 + type * 5); /* PS1-layout: the entries of D_8009A6C0 are 0x14 bytes (five words) apart */
+            *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
+            /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
+            *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
+            *(u16 *)(rec + 0xE) = type_roll >> 4;
+            *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
+            *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
+            *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
+            *(u16 *)(rec + 0x34) = 5;
+            *(u16 *)(rec + 0x32) = 0;
+            *(u16 *)(rec + 0x36) = 0;
+            *(u32 *)(rec + 0x40) = 0x02808080;
+            *(u16 *)(rec + 0x26) = 0;
+            *(u16 *)(rec + 0x24) = 0;
+            *(u16 *)(rec + 0x22) = 0;
+            *(u16 *)(rec + 0x1E) = 0;
+            *(u16 *)(rec + 0x1C) = 0;
+            *(u16 *)(rec + 0x1A) = 0;
+            *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x20) = *(u16 *)(rec + 0x28) = *(u16 *)(rec + 0x3E); /* PS1-layout: one +0x3E load stored to +0x28, +0x20, +0x18 */
         }
-        rec[0] = 0x15;
-        rec[3] = 0;
-        rec[2] = 0x87;
-        rand();
-        rec[9] = 0;
-        memcpy(rec + 0x38, pos, 8); /* PS1-layout */
-        *(u16 *)(rec + 0x3A) -= 0x14;
-        type_roll = rand();
-        type = types_a[type_roll & 0xF];
-        if (type >= 5) {
-            func_80031988(rec);
-            continue;
-        }
-        rec[0xA] = type;
-        *(u32 *)(rec + 0x44) = PS1_A(D_8009A6C0 + type * 5); /* PS1-layout: the entries of D_8009A6C0 are 0x14 bytes (five words) apart */
-        *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
-        /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
-        *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
-        *(u16 *)(rec + 0xE) = type_roll >> 4;
-        *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
-        *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
-        *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
-        *(u16 *)(rec + 0x34) = 5;
-        *(u16 *)(rec + 0x32) = 0;
-        *(u16 *)(rec + 0x36) = 0;
-        *(u32 *)(rec + 0x40) = 0x02808080;
-        *(u16 *)(rec + 0x26) = 0;
-        *(u16 *)(rec + 0x24) = 0;
-        *(u16 *)(rec + 0x22) = 0;
-        *(u16 *)(rec + 0x1E) = 0;
-        *(u16 *)(rec + 0x1C) = 0;
-        *(u16 *)(rec + 0x1A) = 0;
-        *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x20) = *(u16 *)(rec + 0x28) = *(u16 *)(rec + 0x3E); /* PS1-layout: one +0x3E load stored to +0x28, +0x20, +0x18 */
     }
-    count = count_b;
-    if (count > 0x10) {
+    if (count_b > 0x10) {
         count = 0x10;
+    } else {
+        count = count_b;
     }
     step = D_80097EFA[count];
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
-    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
-        rec = func_80031618();
-        if (rec == NULL) {
-            continue;
+    if (count != 0) {
+        types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
+        for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+            rec = func_80031618();
+            if (rec == NULL) {
+                continue;
+            }
+            rec[0] = 0x19;
+            rec[3] = 1;
+            rec[2] = 0x87;
+            rand();
+            *(u32 *)(rec + 0x44) = PS1_A(D_8009A710);
+            rec[9] = 0;
+            memcpy(rec + 0x38, pos, 8); /* PS1-layout */
+            type_roll = rand();
+            type = types_b[type_roll & 0xF];
+            if (type >= 5) {
+                func_80031988(rec);
+                continue;
+            }
+            rec[0xA] = type;
+            *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
+            /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
+            *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
+            *(u16 *)(rec + 0xE) = type_roll >> 4;
+            *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
+            *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
+            *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
+            *(u16 *)(rec + 0x32) = 0;
+            *(u16 *)(rec + 0x36) = 0;
+            *(u16 *)(rec + 0x34) = 5; /* PS1-layout */
+            *(u32 *)(rec + 0x40) = 0x02202020;
         }
-        rec[0] = 0x19;
-        rec[3] = 1;
-        rec[2] = 0x87;
-        rand();
-        *(u32 *)(rec + 0x44) = PS1_A(D_8009A710);
-        rec[9] = 0;
-        memcpy(rec + 0x38, pos, 8); /* PS1-layout */
-        type_roll = rand();
-        type = types_b[type_roll & 0xF];
-        if (type >= 5) {
-            func_80031988(rec);
-            continue;
-        }
-        rec[0xA] = type;
-        *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
-        /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
-        *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
-        *(u16 *)(rec + 0xE) = type_roll >> 4;
-        *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
-        *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
-        *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
-        *(u16 *)(rec + 0x32) = 0;
-        *(u16 *)(rec + 0x36) = 0;
-        *(u16 *)(rec + 0x34) = 5; /* PS1-layout */
-        *(u32 *)(rec + 0x40) = 0x02202020;
     }
 }
```

### second-guard

At 0x2c78 the zero count jumps over the shift and type-row address, while cc1 hoists them before the branch. Guard the address construction and loop together. The count at 0x2c04 is masked into a temporary before the saved-register move. Keep the decoded count separate through the clamp.

Linked comparison: 27/1240, 1028/1028. Normal ELF: 101/257 words, 1028/1028 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ second-guard/src/main/game_80043F34.c
@@ -66,35 +66,37 @@
     step = D_80097EFA[count];
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
-    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
-        rec = func_80031618();
-        if (rec == NULL) {
-            continue;
+    if (count != 0) {
+        types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
+        for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+            rec = func_80031618();
+            if (rec == NULL) {
+                continue;
+            }
+            rec[0] = 0x19;
+            rec[3] = 1;
+            rec[2] = 0x87;
+            rand();
+            *(u32 *)(rec + 0x44) = PS1_A(D_8009A710);
+            rec[9] = 0;
+            memcpy(rec + 0x38, pos, 8); /* PS1-layout */
+            type_roll = rand();
+            type = types_b[type_roll & 0xF];
+            if (type >= 5) {
+                func_80031988(rec);
+                continue;
+            }
+            rec[0xA] = type;
+            *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
+            /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
+            *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
+            *(u16 *)(rec + 0xE) = type_roll >> 4;
+            *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
+            *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
+            *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
+            *(u16 *)(rec + 0x32) = 0;
+            *(u16 *)(rec + 0x36) = 0;
+            *(u16 *)(rec + 0x34) = 5; /* PS1-layout */
+            *(u32 *)(rec + 0x40) = 0x02202020;
         }
-        rec[0] = 0x19;
-        rec[3] = 1;
-        rec[2] = 0x87;
-        rand();
-        *(u32 *)(rec + 0x44) = PS1_A(D_8009A710);
-        rec[9] = 0;
-        memcpy(rec + 0x38, pos, 8); /* PS1-layout */
-        type_roll = rand();
-        type = types_b[type_roll & 0xF];
-        if (type >= 5) {
-            func_80031988(rec);
-            continue;
-        }
-        rec[0xA] = type;
-        *(u16 *)(rec + 0x3E) = Stage_pickup_base_scales[type];
-        /* PS1-layout: rotation halfwords at +0xC and +0xE, velocity at +0x2C and +0x2E. */
-        *(u16 *)(rec + 0xC) = type_roll & 0xFFF;
-        *(u16 *)(rec + 0xE) = type_roll >> 4;
-        *(u16 *)(rec + 0x2C) = (rcos(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12;
-        *(u16 *)(rec + 0x2E) = D_80097F24[type] + (type_roll & 3);
-        *(u16 *)(rec + 0x30) = (rsin(angle) * (D_80097F1C[type] + (type_roll & 3))) >> 12; /* PS1-layout */
-        *(u16 *)(rec + 0x32) = 0;
-        *(u16 *)(rec + 0x36) = 0;
-        *(u16 *)(rec + 0x34) = 5; /* PS1-layout */
-        *(u32 *)(rec + 0x40) = 0x02202020;
     }
 }
```

### separate-clamp

At 0x2c78 the zero count jumps over the shift and type-row address, while cc1 hoists them before the branch. Guard the address construction and loop together. The count at 0x2c04 is masked into a temporary before the saved-register move. Keep the decoded count separate through the clamp.

Linked comparison: 14/645, 1028/1028. Normal ELF: 242/257 words, 1028/1028 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ separate-clamp/src/main/game_80043F34.c
@@ -14,7 +14,8 @@
     u32 type;

-    count = count_a;
-    if (count > 0x10) {
+    if (count_a > 0x10) {
         count = 0x10;
+    } else {
+        count = count_a;
     }
     step = D_80097EFA[count];
@@ -60,7 +61,8 @@
         *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x20) = *(u16 *)(rec + 0x28) = *(u16 *)(rec + 0x3E); /* PS1-layout: one +0x3E load stored to +0x28, +0x20, +0x18 */
     }
-    count = count_b;
-    if (count > 0x10) {
+    if (count_b > 0x10) {
         count = 0x10;
+    } else {
+        count = count_b;
     }
     step = D_80097EFA[count];
```

## Cd_supervise

### guard-state

The second command path at 0x53d4-0x53ec reloads the result address. Branch to common dispatch before the command, or consume the status byte just published at 0x53d0, to separate address uses without a scalar redeclaration.

Linked comparison: 20/800, 340/336. Normal ELF: 30/85 words, 340/336 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ guard-state/src/main/game_80017618.c
@@ -11,5 +11,6 @@
         }
     }
-    if (D_800988D0 == 2) {
+    if (D_800988D0 != 2) goto dispatch;
+    {
         Cd_control_b_retry(1, NULL, Cd_result);
         Cd_last_status[0] = Cd_result[0];
@@ -26,4 +27,5 @@
         }
     }
+dispatch:
     PS1_FN(CdStateFn, D_80087680[CD_CUR()->kind])(); /* the table holds code addresses (C1) */
 }
```

### guard-status

The second command path at 0x53d4-0x53ec reloads the result address. Branch to common dispatch before the command, or consume the status byte just published at 0x53d0, to separate address uses without a scalar redeclaration.

Linked comparison: 20/800, 340/336. Normal ELF: 30/85 words, 340/336 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ guard-status/src/main/game_80017618.c
@@ -14,5 +14,6 @@
         Cd_control_b_retry(1, NULL, Cd_result);
         Cd_last_status[0] = Cd_result[0];
-        if (Cd_result[0] & 0x20) {
+        if (!(Cd_last_status[0] & 0x20)) goto dispatch;
+        {
             Cd_control_b_retry(0x11, NULL, Cd_result);
             D_800989D8 = CdPosToInt(D_80098A9D);
@@ -26,4 +27,5 @@
         }
     }
+dispatch:
     PS1_FN(CdStateFn, D_80087680[CD_CUR()->kind])(); /* the table holds code addresses (C1) */
 }
```

### test-published

The second command path at 0x53d4-0x53ec reloads the result address. Branch to common dispatch before the command, or consume the status byte just published at 0x53d0, to separate address uses without a scalar redeclaration.

Linked comparison: 20/800, 340/336. Normal ELF: 30/85 words, 340/336 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ test-published/src/main/game_80017618.c
@@ -14,5 +14,5 @@
         Cd_control_b_retry(1, NULL, Cd_result);
         Cd_last_status[0] = Cd_result[0];
-        if (Cd_result[0] & 0x20) {
+        if (Cd_last_status[0] & 0x20) {
             Cd_control_b_retry(0x11, NULL, Cd_result);
             D_800989D8 = CdPosToInt(D_80098A9D);
```

## Sound_init

### index

At 0x28f4-0x2914 the second initialization loop clears two byte lanes eight bytes apart. Address them as SepSlot.mode and SeqSlot.id, varying the counter versus typed cursor termination. This removes the cross-record byte walk.

Linked comparison: 23/825, 436/436. Normal ELF: 80/109 words, 436/436 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ index/src/main/game_80017618.c
@@ -29,7 +29,7 @@
         D_800C1CC8[i].id = 0xFF;
     }
-    for (i = 0; i < 0x20; i += 8) { /* i: the slot's byte offset */
-        D_80098AFA[i] = -1;
-        ((u8 *)&D_80098AD0)[i] = 0xFF; /* PS1-layout */
+    for (i = 0; i < 4; ++i) {
+        D_80098AF8[i].mode = -1;
+        D_80098AD0[i].id = 0xFF;
     }
     D_80098A50 = PS1_A(D_800B51B0);
```

### players

At 0x28f4-0x2914 the second initialization loop clears two byte lanes eight bytes apart. Address them as SepSlot.mode and SeqSlot.id, varying the counter versus typed cursor termination. This removes the cross-record byte walk.

Linked comparison: 39/2145, 436/436. Normal ELF: 66/109 words, 436/436 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ players/src/main/game_80017618.c
@@ -29,7 +29,13 @@
         D_800C1CC8[i].id = 0xFF;
     }
-    for (i = 0; i < 0x20; i += 8) { /* i: the slot's byte offset */
-        D_80098AFA[i] = -1;
-        ((u8 *)&D_80098AD0)[i] = 0xFF; /* PS1-layout */
+    {
+        SepSlot *player = D_80098AF8;
+        SeqSlot *seq = D_80098AD0;
+        for (i = 0; i < 4; ++i) {
+            player->mode = -1;
+            seq->id = 0xFF;
+            ++player;
+            ++seq;
+        }
     }
     D_80098A50 = PS1_A(D_800B51B0);
```

### seq-end

At 0x28f4-0x2914 the second initialization loop clears two byte lanes eight bytes apart. Address them as SepSlot.mode and SeqSlot.id, varying the counter versus typed cursor termination. This removes the cross-record byte walk.

Linked comparison: 37/3050, 436/436. Normal ELF: 67/109 words, 436/436 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ seq-end/src/main/game_80017618.c
@@ -29,7 +29,13 @@
         D_800C1CC8[i].id = 0xFF;
     }
-    for (i = 0; i < 0x20; i += 8) { /* i: the slot's byte offset */
-        D_80098AFA[i] = -1;
-        ((u8 *)&D_80098AD0)[i] = 0xFF; /* PS1-layout */
+    {
+        SepSlot *player = D_80098AF8;
+        SeqSlot *seq = D_80098AD0;
+        for (i = 0; seq != D_80098AD0 + 4; ++i) {
+            player->mode = -1;
+            seq->id = 0xFF;
+            ++player;
+            ++seq;
+        }
     }
     D_80098A50 = PS1_A(D_800B51B0);
```

## Cd_flush_marked_image_pages

### byte-copy

The page loop ends by comparing the advanced page against the source end at 0x198. Inside it 0x14c-0x188 loads eight words before storing at +0x4000. Use one byte cursor within the known buffer and a registered byte-quad snapshot, or copy the disjoint pages bytewise.

Linked comparison: 37/3680, 116/152. Normal ELF: 0/38 words, 116/152 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ byte-copy/src/main/game_80017618.c
@@ -2,13 +2,16 @@
     u32 mask = D_80098868;
     u8 *page = D_800AD168;
-    s32 i;
-
-    for (i = 0; i < 32; i++) {
+    do {
         if (mask & 1) {
-            func_800176DC(page, page + 0x4000, 0x10);
+            u8 *block = page;
+            do {
+                unsigned i;
+                for (i = 0; i < 32; ++i) block[0x4000 + i] = block[i];
+                block += 32;
+            } while (block != page + 0x200);
         }
         page += 0x200;
         mask >>= 1;
-    }
+    } while (page != D_800AD168 + 0x4000);
     D_80098868 = 0;
 }
```

### last-block

The page loop ends by comparing the advanced page against the source end at 0x198. Inside it 0x14c-0x188 loads eight words before storing at +0x4000. Use one byte cursor within the known buffer and a registered byte-quad snapshot, or copy the disjoint pages bytewise.

Linked comparison: 39/1435, 148/152. Normal ELF: 0/38 words, 148/152 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ last-block/src/main/game_80017618.c
@@ -2,13 +2,29 @@
     u32 mask = D_80098868;
     u8 *page = D_800AD168;
-    s32 i;
-
-    for (i = 0; i < 32; i++) {
+    do {
         if (mask & 1) {
-            func_800176DC(page, page + 0x4000, 0x10);
+            u8 *block = page;
+            do {
+            u32 w0 = PS1_GET_BYTE_QUAD_WORD(block[0], block[1], block[2], block[3]);
+            u32 w1 = PS1_GET_BYTE_QUAD_WORD(block[4], block[5], block[6], block[7]);
+            u32 w2 = PS1_GET_BYTE_QUAD_WORD(block[8], block[9], block[10], block[11]);
+            u32 w3 = PS1_GET_BYTE_QUAD_WORD(block[12], block[13], block[14], block[15]);
+            u32 w4 = PS1_GET_BYTE_QUAD_WORD(block[16], block[17], block[18], block[19]);
+            u32 w5 = PS1_GET_BYTE_QUAD_WORD(block[20], block[21], block[22], block[23]);
+            u32 w6 = PS1_GET_BYTE_QUAD_WORD(block[24], block[25], block[26], block[27]);
+            u32 w7 = PS1_GET_BYTE_QUAD_WORD(block[28], block[29], block[30], block[31]);
+            PS1_SET_BYTE_QUAD_WORD(block[16384], block[16385], block[16386], block[16387], w0);
+            PS1_SET_BYTE_QUAD_WORD(block[16388], block[16389], block[16390], block[16391], w1);
+            PS1_SET_BYTE_QUAD_WORD(block[16392], block[16393], block[16394], block[16395], w2);
+            PS1_SET_BYTE_QUAD_WORD(block[16396], block[16397], block[16398], block[16399], w3);
+            PS1_SET_BYTE_QUAD_WORD(block[16400], block[16401], block[16402], block[16403], w4);
+            PS1_SET_BYTE_QUAD_WORD(block[16404], block[16405], block[16406], block[16407], w5);
+            PS1_SET_BYTE_QUAD_WORD(block[16408], block[16409], block[16410], block[16411], w6);
+            PS1_SET_BYTE_QUAD_WORD(block[16412], block[16413], block[16414], block[16415], w7);
+            } while ((block += 32) - 32 != page + 0x1e0);
         }
         page += 0x200;
         mask >>= 1;
-    }
+    } while (page != D_800AD168 + 0x4000);
     D_80098868 = 0;
 }
```

### registered

The page loop ends by comparing the advanced page against the source end at 0x198. Inside it 0x14c-0x188 loads eight words before storing at +0x4000. Use one byte cursor within the known buffer and a registered byte-quad snapshot, or copy the disjoint pages bytewise.

Linked comparison: 39/1440, 148/152. Normal ELF: 0/38 words, 148/152 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ registered/src/main/game_80017618.c
@@ -2,13 +2,30 @@
     u32 mask = D_80098868;
     u8 *page = D_800AD168;
-    s32 i;
-
-    for (i = 0; i < 32; i++) {
+    do {
         if (mask & 1) {
-            func_800176DC(page, page + 0x4000, 0x10);
+            u8 *block = page;
+            do {
+            u32 w0 = PS1_GET_BYTE_QUAD_WORD(block[0], block[1], block[2], block[3]);
+            u32 w1 = PS1_GET_BYTE_QUAD_WORD(block[4], block[5], block[6], block[7]);
+            u32 w2 = PS1_GET_BYTE_QUAD_WORD(block[8], block[9], block[10], block[11]);
+            u32 w3 = PS1_GET_BYTE_QUAD_WORD(block[12], block[13], block[14], block[15]);
+            u32 w4 = PS1_GET_BYTE_QUAD_WORD(block[16], block[17], block[18], block[19]);
+            u32 w5 = PS1_GET_BYTE_QUAD_WORD(block[20], block[21], block[22], block[23]);
+            u32 w6 = PS1_GET_BYTE_QUAD_WORD(block[24], block[25], block[26], block[27]);
+            u32 w7 = PS1_GET_BYTE_QUAD_WORD(block[28], block[29], block[30], block[31]);
+            PS1_SET_BYTE_QUAD_WORD(block[16384], block[16385], block[16386], block[16387], w0);
+            PS1_SET_BYTE_QUAD_WORD(block[16388], block[16389], block[16390], block[16391], w1);
+            PS1_SET_BYTE_QUAD_WORD(block[16392], block[16393], block[16394], block[16395], w2);
+            PS1_SET_BYTE_QUAD_WORD(block[16396], block[16397], block[16398], block[16399], w3);
+            PS1_SET_BYTE_QUAD_WORD(block[16400], block[16401], block[16402], block[16403], w4);
+            PS1_SET_BYTE_QUAD_WORD(block[16404], block[16405], block[16406], block[16407], w5);
+            PS1_SET_BYTE_QUAD_WORD(block[16408], block[16409], block[16410], block[16411], w6);
+            PS1_SET_BYTE_QUAD_WORD(block[16412], block[16413], block[16414], block[16415], w7);
+                block += 32;
+            } while (block != page + 0x200);
         }
         page += 0x200;
         mask >>= 1;
-    }
+    } while (page != D_800AD168 + 0x4000);
     D_80098868 = 0;
 }
```

## Camera_build_orbit_matrix

### keep-memcpy

At 0xce0-0xd0c the original copies the previous four-word camera vector in two load/store pairs. Try the adjacent orbit helper’s 16-byte memcpy and an explicit pair sequence, keeping the multiplications and narrowed negations unchanged.

Linked comparison: 40/1050, 880/880. Normal ELF: 169/220 words, 880/880 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ keep-memcpy/src/main/game_80037534.c
@@ -25,5 +25,5 @@
     p.vy = MUL12(cam_dist, rsin(pitch)) - (u32)vec[1];
     p.vz = MUL12(MUL12(cam_dist, rcos(yaw)), rcos(pitch)) - (u32)vec[2];
-    *(VECTOR *)Camera_position_snapshot = *(VECTOR *)Camera_position_block;
+    memcpy(Camera_position_snapshot, Camera_position_block, 16);
     neg[0] = (0u - (u32)p.vx);
     neg[1] = (0u - (u32)p.vy);
```

### keep-pairs

At 0xce0-0xd0c the original copies the previous four-word camera vector in two load/store pairs. Try the adjacent orbit helper’s 16-byte memcpy and an explicit pair sequence, keeping the multiplications and narrowed negations unchanged.

Linked comparison: 74/2523, 892/880. Normal ELF: 96/223 words, 892/880 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ keep-pairs/src/main/game_80037534.c
@@ -25,5 +25,16 @@
     p.vy = MUL12(cam_dist, rsin(pitch)) - (u32)vec[1];
     p.vz = MUL12(MUL12(cam_dist, rcos(yaw)), rcos(pitch)) - (u32)vec[2];
-    *(VECTOR *)Camera_position_snapshot = *(VECTOR *)Camera_position_block;
+    {
+        s32 first = Camera_position_block[0];
+        s32 second = Camera_position_block[1];
+            Camera_position_snapshot[0] = first;
+        Camera_position_snapshot[1] = second;
+    }
+    {
+        s32 first = Camera_position_block[2];
+        s32 second = Camera_position_block[3];
+            Camera_position_snapshot[2] = first;
+        Camera_position_snapshot[3] = second;
+    }
     neg[0] = (0u - (u32)p.vx);
     neg[1] = (0u - (u32)p.vy);
```

### memcpy-memcpy

At 0xce0-0xd0c the original copies the previous four-word camera vector in two load/store pairs. Try the adjacent orbit helper’s 16-byte memcpy and an explicit pair sequence, keeping the multiplications and narrowed negations unchanged.

Linked comparison: 40/1050, 880/880. Normal ELF: 169/220 words, 880/880 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ memcpy-memcpy/src/main/game_80037534.c
@@ -7,5 +7,5 @@
     s16 *neg = MEMMAP_PTR(SCRATCHPAD(0x28));

-    *(VECTOR *)D_80098678 = *(VECTOR *)vec;
+    memcpy(D_80098678, vec, 16);
     Camera_view_angles[0].vx = (0u - (u32)pitch) & 0xFFF;
     D_80098688 = cam_dist;
@@ -25,5 +25,5 @@
     p.vy = MUL12(cam_dist, rsin(pitch)) - (u32)vec[1];
     p.vz = MUL12(MUL12(cam_dist, rcos(yaw)), rcos(pitch)) - (u32)vec[2];
-    *(VECTOR *)Camera_position_snapshot = *(VECTOR *)Camera_position_block;
+    memcpy(Camera_position_snapshot, Camera_position_block, 16);
     neg[0] = (0u - (u32)p.vx);
     neg[1] = (0u - (u32)p.vy);
```

### memcpy-pairs

At 0xce0-0xd0c the original copies the previous four-word camera vector in two load/store pairs. Try the adjacent orbit helper’s 16-byte memcpy and an explicit pair sequence, keeping the multiplications and narrowed negations unchanged.

Linked comparison: 74/2523, 892/880. Normal ELF: 96/223 words, 892/880 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ memcpy-pairs/src/main/game_80037534.c
@@ -7,5 +7,5 @@
     s16 *neg = MEMMAP_PTR(SCRATCHPAD(0x28));

-    *(VECTOR *)D_80098678 = *(VECTOR *)vec;
+    memcpy(D_80098678, vec, 16);
     Camera_view_angles[0].vx = (0u - (u32)pitch) & 0xFFF;
     D_80098688 = cam_dist;
@@ -25,5 +25,16 @@
     p.vy = MUL12(cam_dist, rsin(pitch)) - (u32)vec[1];
     p.vz = MUL12(MUL12(cam_dist, rcos(yaw)), rcos(pitch)) - (u32)vec[2];
-    *(VECTOR *)Camera_position_snapshot = *(VECTOR *)Camera_position_block;
+    {
+        s32 first = Camera_position_block[0];
+        s32 second = Camera_position_block[1];
+            Camera_position_snapshot[0] = first;
+        Camera_position_snapshot[1] = second;
+    }
+    {
+        s32 first = Camera_position_block[2];
+        s32 second = Camera_position_block[3];
+            Camera_position_snapshot[2] = first;
+        Camera_position_snapshot[3] = second;
+    }
     neg[0] = (0u - (u32)p.vx);
     neg[1] = (0u - (u32)p.vy);
```

## Pool_flush_pending_frees

### keep-masks

At 0x4cc the target begins reading the in-use bank before clearing the pending bits. Snapshot the resulting in-use values or compute complemented keep masks at acquisition, keeping the subsequent publication order.

Linked comparison: 42/1510, 328/328. Normal ELF: 32/82 words, 328/328 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ keep-masks/src/main/game_80031618.c
@@ -1,6 +1,11 @@
 void Pool_flush_pending_frees(void) {
-    u32 pending_16x10c = D_80098A60, pending_3c0 = D_8009880C, pending_5a4 = D_80098B64, pending_32x10c = D_80098808;
-    u32 pending_48_bank0 = D_800988C8[0], pending_48_bank1 = D_800988CC, pending_24 = Pool_classC0_pending, pending_50 = Pool_classE0_pending;
-
+    u32 remove0 = ~D_80098A60;
+    u32 remove1 = ~D_8009880C;
+    u32 remove2 = ~D_80098B64;
+    u32 remove3 = ~D_80098808;
+    u32 remove4 = ~D_800988C8[0];
+    u32 remove5 = ~D_800988CC;
+    u32 remove6 = ~Pool_classC0_pending;
+    u32 remove7 = ~Pool_classE0_pending;
     D_80098A60 = 0;
     D_8009880C = 0;
@@ -11,11 +16,11 @@
     Pool_classC0_pending = 0;
     Pool_classE0_pending = 0;
-    Pool_child_effect_in_use &= ~pending_16x10c;
-    Pool_class20_in_use &= ~pending_3c0;
-    Pool_class40_in_use &= ~pending_5a4;
-    Pool_class60_in_use &= ~pending_32x10c;
-    Pool_class80_in_use[0] &= ~pending_48_bank0;
-    D_8009883C &= ~pending_48_bank1;
-    Pool_classC0_in_use &= ~pending_24;
-    Pool_classE0_in_use &= ~pending_50;
+    Pool_child_effect_in_use &= remove0;
+    Pool_class20_in_use &= remove1;
+    Pool_class40_in_use &= remove2;
+    Pool_class60_in_use &= remove3;
+    Pool_class80_in_use[0] &= remove4;
+    D_8009883C &= remove5;
+    Pool_classC0_in_use &= remove6;
+    Pool_classE0_in_use &= remove7;
 }
```

### snapshot-used

At 0x4cc the target begins reading the in-use bank before clearing the pending bits. Snapshot the resulting in-use values or compute complemented keep masks at acquisition, keeping the subsequent publication order.

Linked comparison: 42/1510, 328/328. Normal ELF: 32/82 words, 328/328 B, differs.

```diff
--- BASE/src/main/game_80031618.c
+++ snapshot-used/src/main/game_80031618.c
@@ -1,6 +1,11 @@
 void Pool_flush_pending_frees(void) {
-    u32 pending_16x10c = D_80098A60, pending_3c0 = D_8009880C, pending_5a4 = D_80098B64, pending_32x10c = D_80098808;
-    u32 pending_48_bank0 = D_800988C8[0], pending_48_bank1 = D_800988CC, pending_24 = Pool_classC0_pending, pending_50 = Pool_classE0_pending;
-
+    u32 keep0 = Pool_child_effect_in_use & ~D_80098A60;
+    u32 keep1 = Pool_class20_in_use & ~D_8009880C;
+    u32 keep2 = Pool_class40_in_use & ~D_80098B64;
+    u32 keep3 = Pool_class60_in_use & ~D_80098808;
+    u32 keep4 = Pool_class80_in_use[0] & ~D_800988C8[0];
+    u32 keep5 = D_8009883C & ~D_800988CC;
+    u32 keep6 = Pool_classC0_in_use & ~Pool_classC0_pending;
+    u32 keep7 = Pool_classE0_in_use & ~Pool_classE0_pending;
     D_80098A60 = 0;
     D_8009880C = 0;
@@ -11,11 +16,11 @@
     Pool_classC0_pending = 0;
     Pool_classE0_pending = 0;
-    Pool_child_effect_in_use &= ~pending_16x10c;
-    Pool_class20_in_use &= ~pending_3c0;
-    Pool_class40_in_use &= ~pending_5a4;
-    Pool_class60_in_use &= ~pending_32x10c;
-    Pool_class80_in_use[0] &= ~pending_48_bank0;
-    D_8009883C &= ~pending_48_bank1;
-    Pool_classC0_in_use &= ~pending_24;
-    Pool_classE0_in_use &= ~pending_50;
+    Pool_child_effect_in_use = keep0;
+    Pool_class20_in_use = keep1;
+    Pool_class40_in_use = keep2;
+    Pool_class60_in_use = keep3;
+    Pool_class80_in_use[0] = keep4;
+    D_8009883C = keep5;
+    Pool_classC0_in_use = keep6;
+    Pool_classE0_in_use = keep7;
 }
```

## StgFx_step_effect

### bound-first

At 350-3bc the three squared deltas use distinct result registers before the radius comparison. Materialize the unsigned distance before the radius, then test a reversed comparison or accumulate each term immediately after its delta.

Linked comparison: 43/1335, 576/592. Normal ELF: 19/148 words, 576/592 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ bound-first/src/main/game_80043F34.c
@@ -3,4 +3,5 @@
     s32 color_or_increment;
     s32 dx, dy, dz, radius;
+    u32 distance;

     PS1_FN(ObjFn, D_8008A214[fx->f09])(rec);
@@ -15,6 +16,7 @@
                 dy = D_800B51C6[0] - fx->f38.y;
                 dz = D_800B51C8[0] - fx->f38.z;
+                distance = ((u32)dx * dx + (u32)dy * dy + (u32)dz * dz);
                 radius = fx->f38.w / 2;
-                if ((u32)(radius * radius) >= ((u32)dx * dx + (u32)dy * dy + (u32)dz * dz) && D_800B5224[0] == 0) {
+                if ((u32)(radius * radius) >= distance && D_800B5224[0] == 0) {
                     D_800B5338[0] |= 0x10000000;
                     switch (fx->f0F) {
```

### distance-first

At 350-3bc the three squared deltas use distinct result registers before the radius comparison. Materialize the unsigned distance before the radius, then test a reversed comparison or accumulate each term immediately after its delta.

Linked comparison: 43/1335, 576/592. Normal ELF: 19/148 words, 576/592 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ distance-first/src/main/game_80043F34.c
@@ -3,4 +3,5 @@
     s32 color_or_increment;
     s32 dx, dy, dz, radius;
+    u32 distance;

     PS1_FN(ObjFn, D_8008A214[fx->f09])(rec);
@@ -15,6 +16,7 @@
                 dy = D_800B51C6[0] - fx->f38.y;
                 dz = D_800B51C8[0] - fx->f38.z;
+                distance = ((u32)dx * dx + (u32)dy * dy + (u32)dz * dz);
                 radius = fx->f38.w / 2;
-                if ((u32)(radius * radius) >= ((u32)dx * dx + (u32)dy * dy + (u32)dz * dz) && D_800B5224[0] == 0) {
+                if (distance <= (u32)(radius * radius) && D_800B5224[0] == 0) {
                     D_800B5338[0] |= 0x10000000;
                     switch (fx->f0F) {
```

### running-sum

At 350-3bc the three squared deltas use distinct result registers before the radius comparison. Materialize the unsigned distance before the radius, then test a reversed comparison or accumulate each term immediately after its delta.

Linked comparison: 46/1560, 576/592. Normal ELF: 19/148 words, 576/592 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ running-sum/src/main/game_80043F34.c
@@ -3,4 +3,5 @@
     s32 color_or_increment;
     s32 dx, dy, dz, radius;
+    u32 distance;

     PS1_FN(ObjFn, D_8008A214[fx->f09])(rec);
@@ -13,8 +14,11 @@
             if (fx->f0F != 0) {
                 dx = D_800B51C4[0] - fx->f38.x;
+                distance = (u32)dx * dx;
                 dy = D_800B51C6[0] - fx->f38.y;
+                distance += (u32)dy * dy;
                 dz = D_800B51C8[0] - fx->f38.z;
+                distance += (u32)dz * dz;
                 radius = fx->f38.w / 2;
-                if ((u32)(radius * radius) >= ((u32)dx * dx + (u32)dy * dy + (u32)dz * dz) && D_800B5224[0] == 0) {
+                if ((u32)(radius * radius) >= distance && D_800B5224[0] == 0) {
                     D_800B5338[0] |= 0x10000000;
                     switch (fx->f0F) {
```

## Actor_test_pool_room

### indexed

Replace the sixteen iteration zero loop at 0x1b60 with four registered stores spanning exactly the sixteen existing count bytes. Use a byte offset for the two indexed reads at 0x1b78/1b94 and separate the row calculation at 0x1c18. The signed lower-bound issue remains.

Linked comparison: 35/890, 256/244. Normal ELF: 6/64 words, 256/244 B, differs.

```diff
--- BASE/src/main/game_800358F0.c
+++ indexed/src/main/game_800358F0.c
@@ -4,13 +4,14 @@
     s32 limit_row;
     s32 mode;
-    u8 *slot = Pool_child_effect_records;
+    s32 offset = 0;

-    for (i = 0; i < 16; i++) {
-        D_8009856C[i] = 0;
-    }
+    PS1_SET_BYTE_QUAD(D_8009856C[0], D_8009856C[1], D_8009856C[2], D_8009856C[3], 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(D_8009856C[4], D_8009856C[5], D_8009856C[6], D_8009856C[7], 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(D_8009856C[8], D_8009856C[9], D_8009856C[10], D_8009856C[11], 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(D_8009856C[12], D_8009856C[13], D_8009856C[14], D_8009856C[15], 0, 0, 0, 0);
     mode = D_800B5320[0];
-    for (i = 0; i < 16; i++, slot += 0x10C) {
-        if (slot[0] & 1) {
-            id = slot[2] - 0x80;
+    for (i = 0; i < 16; i++, offset += 0x10C) {
+        if (Pool_child_effect_records[offset] & 1) {
+            id = Pool_child_effect_records[offset + 2] - 0x80;
             if (id < 0x10) {
                 D_8009856C[id]++;
```

### indexed-limit

Replace the sixteen iteration zero loop at 0x1b60 with four registered stores spanning exactly the sixteen existing count bytes. Use a byte offset for the two indexed reads at 0x1b78/1b94 and separate the row calculation at 0x1c18. The signed lower-bound issue remains.

Linked comparison: 29/750, 260/244. Normal ELF: 4/65 words, 260/244 B, differs.

```diff
--- BASE/src/main/game_800358F0.c
+++ indexed-limit/src/main/game_800358F0.c
@@ -4,13 +4,14 @@
     s32 limit_row;
     s32 mode;
-    u8 *slot = Pool_child_effect_records;
+    s32 offset = 0;

-    for (i = 0; i < 16; i++) {
-        D_8009856C[i] = 0;
-    }
+    PS1_SET_BYTE_QUAD(D_8009856C[0], D_8009856C[1], D_8009856C[2], D_8009856C[3], 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(D_8009856C[4], D_8009856C[5], D_8009856C[6], D_8009856C[7], 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(D_8009856C[8], D_8009856C[9], D_8009856C[10], D_8009856C[11], 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(D_8009856C[12], D_8009856C[13], D_8009856C[14], D_8009856C[15], 0, 0, 0, 0);
     mode = D_800B5320[0];
-    for (i = 0; i < 16; i++, slot += 0x10C) {
-        if (slot[0] & 1) {
-            id = slot[2] - 0x80;
+    for (i = 0; i < 16; i++, offset += 0x10C) {
+        if (Pool_child_effect_records[offset] & 1) {
+            id = Pool_child_effect_records[offset + 2] - 0x80;
             if (id < 0x10) {
                 D_8009856C[id]++;
@@ -26,4 +27,7 @@
         limit_row = 3;
     }
-    return D_8009856C[mode] < D_800899E0[limit_row * 16 + mode];
+    {
+        const u8 *limits = D_800899E0 + limit_row * 16;
+        return limits[mode] > D_8009856C[mode];
+    }
 }
```

### quad

Replace the sixteen iteration zero loop at 0x1b60 with four registered stores spanning exactly the sixteen existing count bytes. Use a byte offset for the two indexed reads at 0x1b78/1b94 and separate the row calculation at 0x1c18. The signed lower-bound issue remains.

Linked comparison: 40/1600, 244/244. Normal ELF: 2/61 words, 244/244 B, differs.

```diff
--- BASE/src/main/game_800358F0.c
+++ quad/src/main/game_800358F0.c
@@ -6,7 +6,8 @@
     u8 *slot = Pool_child_effect_records;

-    for (i = 0; i < 16; i++) {
-        D_8009856C[i] = 0;
-    }
+    PS1_SET_BYTE_QUAD(D_8009856C[0], D_8009856C[1], D_8009856C[2], D_8009856C[3], 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(D_8009856C[4], D_8009856C[5], D_8009856C[6], D_8009856C[7], 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(D_8009856C[8], D_8009856C[9], D_8009856C[10], D_8009856C[11], 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(D_8009856C[12], D_8009856C[13], D_8009856C[14], D_8009856C[15], 0, 0, 0, 0);
     mode = D_800B5320[0];
     for (i = 0; i < 16; i++, slot += 0x10C) {
```

## Sound_mixer_step

### end-snapshot

At 0x3cac the reference writes the original reverb address still in s0. Keep the loaded raw address across the SDK calls; translate it only for reads. Compare slot member bases at 0x3b28 and 0x3ba0.

Linked comparison: 78/1513, 1020/1024. Normal ELF: 64/256 words, 1020/1024 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ end-snapshot/src/main/game_80017618.c
@@ -4,4 +4,5 @@
     s32 i;
     u8 *rev;
+    u32 reverb_addr;
     SepSlot *sl;
     u8 bits;
@@ -49,9 +50,8 @@
         SsSetStereo();
     }
-    sl = D_80098AF8;
-    for (i = 0; i < 4; i++, sl++) {
-        if (sl->acc != -1 && D_80098AFA[i * 8] != -1) {
+    for (sl = D_80098AF8; sl != D_80098AF8 + 4; sl++) {
+        if (sl->acc != -1 && sl->mode != -1) {
             v = (s16)s->levelA * (s16)s->fade12 / 127;
-            if (D_80098AFA[i * 8] == 0) {
+            if (sl->mode == 0) {
                 func_80070634(sl->acc, v, v);
             } else {
@@ -66,8 +66,9 @@
     }
     s->reservedPrev = s->reserved;
-    rev = PS1_KUSEG_P(u8, s->reverb); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
+    reverb_addr = s->reverb;
+    rev = PS1_KUSEG_P(u8, reverb_addr); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
     switch (s->reverbStep) {
     case 0:
-        if (s->reverb != s->reverbCur) {
+        if (reverb_addr != s->reverbCur) {
             SsUtSetReverbType(rev[0]);
             SsUtReverbOn();
@@ -84,5 +85,5 @@
             }
             s->reverbStep = 0;
-            s->reverbCur = s->reverb;
+            s->reverbCur = reverb_addr;
         }
         break;
```

### indexed-snapshot

At 0x3cac the reference writes the original reverb address still in s0. Keep the loaded raw address across the SDK calls; translate it only for reads. Compare slot member bases at 0x3b28 and 0x3ba0.

Linked comparison: 66/1923, 1000/1024. Normal ELF: 9/256 words, 1000/1024 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ indexed-snapshot/src/main/game_80017618.c
@@ -4,4 +4,5 @@
     s32 i;
     u8 *rev;
+    u32 reverb_addr;
     SepSlot *sl;
     u8 bits;
@@ -49,9 +50,9 @@
         SsSetStereo();
     }
-    sl = D_80098AF8;
-    for (i = 0; i < 4; i++, sl++) {
-        if (sl->acc != -1 && D_80098AFA[i * 8] != -1) {
+    for (i = 0; i < 4; i++) {
+        sl = &D_80098AF8[i];
+        if (sl->acc != -1 && sl->mode != -1) {
             v = (s16)s->levelA * (s16)s->fade12 / 127;
-            if (D_80098AFA[i * 8] == 0) {
+            if (sl->mode == 0) {
                 func_80070634(sl->acc, v, v);
             } else {
@@ -66,8 +67,9 @@
     }
     s->reservedPrev = s->reserved;
-    rev = PS1_KUSEG_P(u8, s->reverb); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
+    reverb_addr = s->reverb;
+    rev = PS1_KUSEG_P(u8, reverb_addr); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
     switch (s->reverbStep) {
     case 0:
-        if (s->reverb != s->reverbCur) {
+        if (reverb_addr != s->reverbCur) {
             SsUtSetReverbType(rev[0]);
             SsUtReverbOn();
@@ -84,5 +86,5 @@
             }
             s->reverbStep = 0;
-            s->reverbCur = s->reverb;
+            s->reverbCur = reverb_addr;
         }
         break;
```

### original-snapshot

At 0x3cac the reference writes the original reverb address still in s0. Keep the loaded raw address across the SDK calls; translate it only for reads. Compare slot member bases at 0x3b28 and 0x3ba0.

Linked comparison: 13/110, 1024/1024. Normal ELF: 243/256 words, 1024/1024 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ original-snapshot/src/main/game_80017618.c
@@ -4,4 +4,5 @@
     s32 i;
     u8 *rev;
+    u32 reverb_addr;
     SepSlot *sl;
     u8 bits;
@@ -66,8 +67,9 @@
     }
     s->reservedPrev = s->reserved;
-    rev = PS1_KUSEG_P(u8, s->reverb); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
+    reverb_addr = s->reverb;
+    rev = PS1_KUSEG_P(u8, reverb_addr); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
     switch (s->reverbStep) {
     case 0:
-        if (s->reverb != s->reverbCur) {
+        if (reverb_addr != s->reverbCur) {
             SsUtSetReverbType(rev[0]);
             SsUtReverbOn();
@@ -84,5 +86,5 @@
             }
             s->reverbStep = 0;
-            s->reverbCur = s->reverb;
+            s->reverbCur = reverb_addr;
         }
         break;
```

### record

At 0x3cac the reference writes the original reverb address still in s0. Keep the loaded raw address across the SDK calls; translate it only for reads. Compare slot member bases at 0x3b28 and 0x3ba0.

Linked comparison: 55/528, 1024/1024. Normal ELF: 133/256 words, 1024/1024 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ record/src/main/game_80017618.c
@@ -51,7 +51,7 @@
     sl = D_80098AF8;
     for (i = 0; i < 4; i++, sl++) {
-        if (sl->acc != -1 && D_80098AFA[i * 8] != -1) {
+        if (sl->acc != -1 && sl->mode != -1) {
             v = (s16)s->levelA * (s16)s->fade12 / 127;
-            if (D_80098AFA[i * 8] == 0) {
+            if (sl->mode == 0) {
                 func_80070634(sl->acc, v, v);
             } else {
```

### record-snapshot

At 0x3cac the reference writes the original reverb address still in s0. Keep the loaded raw address across the SDK calls; translate it only for reads. Compare slot member bases at 0x3b28 and 0x3ba0.

Linked comparison: 56/433, 1020/1024. Normal ELF: 101/256 words, 1020/1024 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ record-snapshot/src/main/game_80017618.c
@@ -4,4 +4,5 @@
     s32 i;
     u8 *rev;
+    u32 reverb_addr;
     SepSlot *sl;
     u8 bits;
@@ -51,7 +52,7 @@
     sl = D_80098AF8;
     for (i = 0; i < 4; i++, sl++) {
-        if (sl->acc != -1 && D_80098AFA[i * 8] != -1) {
+        if (sl->acc != -1 && sl->mode != -1) {
             v = (s16)s->levelA * (s16)s->fade12 / 127;
-            if (D_80098AFA[i * 8] == 0) {
+            if (sl->mode == 0) {
                 func_80070634(sl->acc, v, v);
             } else {
@@ -66,8 +67,9 @@
     }
     s->reservedPrev = s->reserved;
-    rev = PS1_KUSEG_P(u8, s->reverb); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
+    reverb_addr = s->reverb;
+    rev = PS1_KUSEG_P(u8, reverb_addr); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
     switch (s->reverbStep) {
     case 0:
-        if (s->reverb != s->reverbCur) {
+        if (reverb_addr != s->reverbCur) {
             SsUtSetReverbType(rev[0]);
             SsUtReverbOn();
@@ -84,5 +86,5 @@
             }
             s->reverbStep = 0;
-            s->reverbCur = s->reverb;
+            s->reverbCur = reverb_addr;
         }
         break;
```

### seq-index-snapshot

At 0x3cac the reference writes the original reverb address still in s0. Keep the loaded raw address across the SDK calls; translate it only for reads. Compare slot member bases at 0x3b28 and 0x3ba0.

Linked comparison: 13/95, 1024/1024. Normal ELF: 243/256 words, 1024/1024 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ seq-index-snapshot/src/main/game_80017618.c
@@ -4,4 +4,5 @@
     s32 i;
     u8 *rev;
+    u32 reverb_addr;
     SepSlot *sl;
     u8 bits;
@@ -51,10 +52,10 @@
     sl = D_80098AF8;
     for (i = 0; i < 4; i++, sl++) {
-        if (sl->acc != -1 && D_80098AFA[i * 8] != -1) {
+        if (sl->acc != -1 && sl->mode != -1) {
             v = (s16)s->levelA * (s16)s->fade12 / 127;
-            if (D_80098AFA[i * 8] == 0) {
+            if (sl->mode == 0) {
                 func_80070634(sl->acc, v, v);
             } else {
-                func_80070694(sl->acc, sl->seq, v, v);
+                func_80070694(sl->acc, D_80098AFC[i * 8], v, v);
             }
         }
@@ -66,8 +67,9 @@
     }
     s->reservedPrev = s->reserved;
-    rev = PS1_KUSEG_P(u8, s->reverb); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
+    reverb_addr = s->reverb;
+    rev = PS1_KUSEG_P(u8, reverb_addr); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
     switch (s->reverbStep) {
     case 0:
-        if (s->reverb != s->reverbCur) {
+        if (reverb_addr != s->reverbCur) {
             SsUtSetReverbType(rev[0]);
             SsUtReverbOn();
@@ -84,5 +86,5 @@
             }
             s->reverbStep = 0;
-            s->reverbCur = s->reverb;
+            s->reverbCur = reverb_addr;
         }
         break;
```

## Nearobj_collide_pairs

### pointer-pair

At fc-114 the target compares the object IDs with a word XOR and high-byte mask. Access the declared NearRec flags/link members and test the mask, then bind record pointers on each inner iteration so the helper can still change either index.

Linked comparison: 58/2489, 412/416. Normal ELF: 17/104 words, 412/416 B, differs.

```diff
--- BASE/src/main/game_8003450C.c
+++ pointer-pair/src/main/game_8003450C.c
@@ -16,11 +16,13 @@
     for (i = 0; i < n - 1; i++) {
         for (j = i + 1; j < n; j++) {
-            u32 ci = *(u16 *)(D_800A2F4E + i * 12) >> 13; /* PS1-layout */
-            u32 cj = *(u16 *)(D_800A2F4E + j * 12) >> 13;
+            const NearRec *a = &Nearobj_table[i];
+            const NearRec *b = &Nearobj_table[j];
+            u32 ci = a->flags >> 13; /* PS1-layout */
+            u32 cj = b->flags >> 13;

             if (((D_80097D00[ci] << cj) & 0x80) == 0) {
                 continue;
             }
-            if ((*(u32 *)(D_800A2F4E + 2 + i * 12) >> 24) == (*(u32 *)(D_800A2F4E + 2 + j * 12) >> 24)) {
+            if (((a->link ^ b->link) & 0xff000000u) == 0) {
                 continue;
             }
```

### record-fields

At fc-114 the target compares the object IDs with a word XOR and high-byte mask. Access the declared NearRec flags/link members and test the mask, then bind record pointers on each inner iteration so the helper can still change either index.

Linked comparison: 55/2924, 416/416. Normal ELF: 9/104 words, 416/416 B, differs.

```diff
--- BASE/src/main/game_8003450C.c
+++ record-fields/src/main/game_8003450C.c
@@ -16,11 +16,11 @@
     for (i = 0; i < n - 1; i++) {
         for (j = i + 1; j < n; j++) {
-            u32 ci = *(u16 *)(D_800A2F4E + i * 12) >> 13; /* PS1-layout */
-            u32 cj = *(u16 *)(D_800A2F4E + j * 12) >> 13;
+            u32 ci = Nearobj_table[i].flags >> 13; /* PS1-layout */
+            u32 cj = Nearobj_table[j].flags >> 13;

             if (((D_80097D00[ci] << cj) & 0x80) == 0) {
                 continue;
             }
-            if ((*(u32 *)(D_800A2F4E + 2 + i * 12) >> 24) == (*(u32 *)(D_800A2F4E + 2 + j * 12) >> 24)) {
+            if ((Nearobj_table[i].link >> 24) == (Nearobj_table[j].link >> 24)) {
                 continue;
             }
```

### record-xor

At fc-114 the target compares the object IDs with a word XOR and high-byte mask. Access the declared NearRec flags/link members and test the mask, then bind record pointers on each inner iteration so the helper can still change either index.

Linked comparison: 56/2239, 428/416. Normal ELF: 6/107 words, 428/416 B, differs.

```diff
--- BASE/src/main/game_8003450C.c
+++ record-xor/src/main/game_8003450C.c
@@ -16,11 +16,11 @@
     for (i = 0; i < n - 1; i++) {
         for (j = i + 1; j < n; j++) {
-            u32 ci = *(u16 *)(D_800A2F4E + i * 12) >> 13; /* PS1-layout */
-            u32 cj = *(u16 *)(D_800A2F4E + j * 12) >> 13;
+            u32 ci = Nearobj_table[i].flags >> 13; /* PS1-layout */
+            u32 cj = Nearobj_table[j].flags >> 13;

             if (((D_80097D00[ci] << cj) & 0x80) == 0) {
                 continue;
             }
-            if ((*(u32 *)(D_800A2F4E + 2 + i * 12) >> 24) == (*(u32 *)(D_800A2F4E + 2 + j * 12) >> 24)) {
+            if (((Nearobj_table[i].link ^ Nearobj_table[j].link) & 0xff000000u) == 0) {
                 continue;
             }
```

## Stage_idx_apply_choices

### pair

Use the M36 request-byte load at 37e4 and the declared +6 member alongside node.

Linked comparison: 42/237, 1068/1068. Normal ELF: 251/267 words, 1068/1068 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ pair/src/main/game_80037534.c
@@ -5,5 +5,5 @@
     s32 *base;

-    if (Stage_downtown_setup_request[0] != 0 || Stage_city_hall_setup_request[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
     }
```

### pair-cursor

Use the M36 request-byte load at 37e4 and the declared +6 member alongside node.

Linked comparison: 109/4012, 1048/1068. Normal ELF: 110/267 words, 1048/1068 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ pair-cursor/src/main/game_80037534.c
@@ -5,5 +5,5 @@
     s32 *base;

-    if (Stage_downtown_setup_request[0] != 0 || Stage_city_hall_setup_request[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
     }
@@ -46,5 +46,6 @@
         bits = base[i >> 4];
         for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+            IdxRecord *record = &((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j];
+            if (record->node == 0) {
                 return;
             }
@@ -52,24 +53,24 @@
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    record->d = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    record->d = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, record->node) & 0xFFFF0000) == 0x81000000) {
+                        record->node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, record->node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        record->node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, record->node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
                     break;
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    record->d = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, record->node) & 0xFFFF0000) == 0x81000000) {
+                        record->node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, record->node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        record->node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, record->node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
                     break;
```

### pair-typed

Use the M36 request-byte load at 37e4 and the declared +6 member alongside node.

Linked comparison: 82/2402, 1084/1068. Normal ELF: 95/271 words, 1084/1068 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ pair-typed/src/main/game_80037534.c
@@ -5,5 +5,5 @@
     s32 *base;

-    if (Stage_downtown_setup_request[0] != 0 || Stage_city_hall_setup_request[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
     }
@@ -52,8 +52,8 @@
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
+                    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d = 100;
                     if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                         ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
@@ -65,5 +65,5 @@
                     break;
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
+                    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d = 200;
                     if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                         ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
```

### typed

Use the M36 request-byte load at 37e4 and the declared +6 member alongside node.

Linked comparison: 92/3172, 1104/1068. Normal ELF: 18/276 words, 1104/1068 B, differs.

```diff
--- BASE/src/main/game_80037534.c
+++ typed/src/main/game_80037534.c
@@ -52,8 +52,8 @@
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
+                    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d = 100;
                     if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                         ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
@@ -65,5 +65,5 @@
                     break;
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
+                    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d = 200;
                     if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                         ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
```

## Start_pair_digits_draw

### guard-do

At the digit-loop entry (pair 0x359c-0x35d0, strip 0x3348-0x3388), the target branches before scaling the digit position and holds the working value across the reciprocal multiply. Guard the entire loop before computing position, share the quotient between the remainder and next iteration, or test visibility starting with the current value. Keep packet primitives and return address intact.

Linked comparison: 54/4010, 248/236. Normal ELF: 0/62 words, 248/236 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ guard-do/src/main/game_8005ECE0.c
@@ -2,6 +2,9 @@
     s32 rightmost = (flags & 0xFF) - 1;
     s32 i;
-    u32 position = xy + (u32)rightmost * 7;
-    for (i = rightmost; i >= 0; i--) {
+    u32 position;
+    if (rightmost < 0) return prim;
+    position = xy + (u32)rightmost * 7;
+    i = rightmost;
+    do {
         s32 digit = value % 10;
         if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
@@ -17,5 +20,5 @@
         position -= 7;
         value /= 10;
-    }
+    } while (--i >= 0);
     return prim;
 }
```

### guard-quotient

At the digit-loop entry (pair 0x359c-0x35d0, strip 0x3348-0x3388), the target branches before scaling the digit position and holds the working value across the reciprocal multiply. Guard the entire loop before computing position, share the quotient between the remainder and next iteration, or test visibility starting with the current value. Keep packet primitives and return address intact.

Linked comparison: 58/5785, 260/236. Normal ELF: 0/65 words, 260/236 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ guard-quotient/src/main/game_8005ECE0.c
@@ -2,7 +2,11 @@
     s32 rightmost = (flags & 0xFF) - 1;
     s32 i;
-    u32 position = xy + (u32)rightmost * 7;
-    for (i = rightmost; i >= 0; i--) {
-        s32 digit = value % 10;
+    u32 position;
+    if (rightmost < 0) return prim;
+    position = xy + (u32)rightmost * 7;
+    i = rightmost;
+    do {
+        s32 quotient = value / 10;
+        s32 digit = value - quotient * 10;
         if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
             u32 *packet = PS1_P(u32, prim);
@@ -16,6 +20,6 @@
         }
         position -= 7;
-        value /= 10;
-    }
+        value = quotient;
+    } while (--i >= 0);
     return prim;
 }
```

### quotient

At the digit-loop entry (pair 0x359c-0x35d0, strip 0x3348-0x3388), the target branches before scaling the digit position and holds the working value across the reciprocal multiply. Guard the entire loop before computing position, share the quotient between the remainder and next iteration, or test visibility starting with the current value. Keep packet primitives and return address intact.

Linked comparison: 58/5980, 260/236. Normal ELF: 0/65 words, 260/236 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ quotient/src/main/game_8005ECE0.c
@@ -4,5 +4,6 @@
     u32 position = xy + (u32)rightmost * 7;
     for (i = rightmost; i >= 0; i--) {
-        s32 digit = value % 10;
+        s32 quotient = value / 10;
+        s32 digit = value - quotient * 10;
         if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
             u32 *packet = PS1_P(u32, prim);
@@ -16,5 +17,5 @@
         }
         position -= 7;
-        value /= 10;
+        value = quotient;
     }
     return prim;
```

### visible

At the digit-loop entry (pair 0x359c-0x35d0, strip 0x3348-0x3388), the target branches before scaling the digit position and holds the working value across the reciprocal multiply. Guard the entire loop before computing position, share the quotient between the remainder and next iteration, or test visibility starting with the current value. Keep packet primitives and return address intact.

Linked comparison: 54/4590, 248/236. Normal ELF: 1/62 words, 248/236 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ visible/src/main/game_8005ECE0.c
@@ -5,5 +5,5 @@
     for (i = rightmost; i >= 0; i--) {
         s32 digit = value % 10;
-        if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
+        if (value != 0 || !(flags & 0x100) || (i == rightmost && !(flags & 0x200))) {
             u32 *packet = PS1_P(u32, prim);
             catPrim(packet, packet + 5);
```

## Actor_pools_update_distances

### base-count

At 784-78c the target retains the first pool address across players. At 7e8-7fc it advances the record before the flags load and increments the counter in the branch slot. Express each lifetime independently, then together.

Linked comparison: 45/1950, 524/552. Normal ELF: 3/138 words, 524/552 B, differs.

```diff
--- BASE/src/main/game_800358F0.c
+++ base-count/src/main/game_800358F0.c
@@ -7,11 +7,13 @@
     PS1_LAYOUT(Pool32, 0x10C);
     PL_WORK *players = (PL_WORK *)D_800B51B0;
+    Pool16 *first = (Pool16 *)D_8009F108;
     s32 p, i;
     for (p = 0; p < 2; ++p) {
         StgPos at = players[p].pos;
         {
-            Pool16 *next = (Pool16 *)D_8009F108;
-            for (i = 0; i < 16; i++) {
+            Pool16 *next = first;
+            for (i = 0; i < 16;) {
                 Pool16 *r = next++;
+                ++i;
                 if (r->flags | 1) {
                     s32 dx = (r->pos.x - at.x) >> 1;
@@ -25,6 +27,7 @@
         {
             Pool4 *next = (Pool4 *)Pool_class40_records;
-            for (i = 0; i < 4; i++) {
+            for (i = 0; i < 4;) {
                 Pool4 *r = next++;
+                ++i;
                 if (r->flags | 1) {
                     s32 dx = (r->pos.x - at.x) >> 1;
@@ -38,6 +41,7 @@
         {
             Pool32 *next = (Pool32 *)Pool_class60_records;
-            for (i = 0; i < 32; i++) {
+            for (i = 0; i < 32;) {
                 Pool32 *r = next++;
+                ++i;
                 if (r->flags | 1) {
                     s32 dx = (r->pos.x - at.x) >> 1;
```

### early-count

At 784-78c the target retains the first pool address across players. At 7e8-7fc it advances the record before the flags load and increments the counter in the branch slot. Express each lifetime independently, then together.

Linked comparison: 46/2385, 520/552. Normal ELF: 1/138 words, 520/552 B, differs.

```diff
--- BASE/src/main/game_800358F0.c
+++ early-count/src/main/game_800358F0.c
@@ -12,6 +12,7 @@
         {
             Pool16 *next = (Pool16 *)D_8009F108;
-            for (i = 0; i < 16; i++) {
+            for (i = 0; i < 16;) {
                 Pool16 *r = next++;
+                ++i;
                 if (r->flags | 1) {
                     s32 dx = (r->pos.x - at.x) >> 1;
@@ -25,6 +26,7 @@
         {
             Pool4 *next = (Pool4 *)Pool_class40_records;
-            for (i = 0; i < 4; i++) {
+            for (i = 0; i < 4;) {
                 Pool4 *r = next++;
+                ++i;
                 if (r->flags | 1) {
                     s32 dx = (r->pos.x - at.x) >> 1;
@@ -38,6 +40,7 @@
         {
             Pool32 *next = (Pool32 *)Pool_class60_records;
-            for (i = 0; i < 32; i++) {
+            for (i = 0; i < 32;) {
                 Pool32 *r = next++;
+                ++i;
                 if (r->flags | 1) {
                     s32 dx = (r->pos.x - at.x) >> 1;
```

### first-base

At 784-78c the target retains the first pool address across players. At 7e8-7fc it advances the record before the flags load and increments the counter in the branch slot. Express each lifetime independently, then together.

Linked comparison: 57/2640, 524/552. Normal ELF: 3/138 words, 524/552 B, differs.

```diff
--- BASE/src/main/game_800358F0.c
+++ first-base/src/main/game_800358F0.c
@@ -7,9 +7,10 @@
     PS1_LAYOUT(Pool32, 0x10C);
     PL_WORK *players = (PL_WORK *)D_800B51B0;
+    Pool16 *first = (Pool16 *)D_8009F108;
     s32 p, i;
     for (p = 0; p < 2; ++p) {
         StgPos at = players[p].pos;
         {
-            Pool16 *next = (Pool16 *)D_8009F108;
+            Pool16 *next = first;
             for (i = 0; i < 16; i++) {
                 Pool16 *r = next++;
```

## Start_strip_digits_draw

### guard-do

At the digit-loop entry (pair 0x359c-0x35d0, strip 0x3348-0x3388), the target branches before scaling the digit position and holds the working value across the reciprocal multiply. Guard the entire loop before computing position, share the quotient between the remainder and next iteration, or test visibility starting with the current value. Keep packet primitives and return address intact.

Linked comparison: 61/3685, 252/240. Normal ELF: 0/63 words, 252/240 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ guard-do/src/main/game_8005ECE0.c
@@ -4,5 +4,7 @@
     s32 i;

-    for (i = n; i >= 0; i--) {
+    if (n < 0) return prim;
+    i = n;
+    do {
         s32 digit = value % 10;

@@ -17,5 +19,5 @@
         }
         value /= 10;
-    }
+    } while (--i >= 0);
     return PS1_A(prim_ptr);
 }
```

### guard-quotient

At the digit-loop entry (pair 0x359c-0x35d0, strip 0x3348-0x3388), the target branches before scaling the digit position and holds the working value across the reciprocal multiply. Guard the entire loop before computing position, share the quotient between the remainder and next iteration, or test visibility starting with the current value. Keep packet primitives and return address intact.

Linked comparison: 59/4810, 264/240. Normal ELF: 1/66 words, 264/240 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ guard-quotient/src/main/game_8005ECE0.c
@@ -4,6 +4,9 @@
     s32 i;

-    for (i = n; i >= 0; i--) {
-        s32 digit = value % 10;
+    if (n < 0) return prim;
+    i = n;
+    do {
+        s32 quotient = value / 10;
+        s32 digit = value - quotient * 10;

         if (!((i != n || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
@@ -16,6 +19,6 @@
             prim_ptr += 5;
         }
-        value /= 10;
-    }
+        value = quotient;
+    } while (--i >= 0);
     return PS1_A(prim_ptr);
 }
```

### quotient

At the digit-loop entry (pair 0x359c-0x35d0, strip 0x3348-0x3388), the target branches before scaling the digit position and holds the working value across the reciprocal multiply. Guard the entire loop before computing position, share the quotient between the remainder and next iteration, or test visibility starting with the current value. Keep packet primitives and return address intact.

Linked comparison: 59/5005, 264/240. Normal ELF: 1/66 words, 264/240 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ quotient/src/main/game_8005ECE0.c
@@ -5,5 +5,6 @@

     for (i = n; i >= 0; i--) {
-        s32 digit = value % 10;
+        s32 quotient = value / 10;
+        s32 digit = value - quotient * 10;

         if (!((i != n || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
@@ -16,5 +17,5 @@
             prim_ptr += 5;
         }
-        value /= 10;
+        value = quotient;
     }
     return PS1_A(prim_ptr);
```

### visible

At the digit-loop entry (pair 0x359c-0x35d0, strip 0x3348-0x3388), the target branches before scaling the digit position and holds the working value across the reciprocal multiply. Guard the entire loop before computing position, share the quotient between the remainder and next iteration, or test visibility starting with the current value. Keep packet primitives and return address intact.

Linked comparison: 60/3920, 252/240. Normal ELF: 1/63 words, 252/240 B, differs.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ visible/src/main/game_8005ECE0.c
@@ -7,5 +7,5 @@
         s32 digit = value % 10;

-        if (!((i != n || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
+        if (value != 0 || !(flags & 0x100) || (i == n && !(flags & 0x200))) {
             catPrim(prim_ptr, prim_ptr + 5);
             setlen(prim_ptr, 4);
```

## Cd_state_read_range

### file-record

At 0x4418-4454 three control calls and a byte read disagree on the saved result pointer. Introduce a cursor at the first result-producing call and change the live request/file address at CdIntToPos.

Linked comparison: 56/2200, 660/688. Normal ELF: 46/172 words, 660/688 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ file-record/src/main/game_80017618.c
@@ -41,10 +41,11 @@
     if (D_80098B42 != 2) {
         CdRequest *req = CD_CUR();
+        CdFileEntry *entry = &Cd_file_table[req->file];

         filter[0] = 1;
         filter[1] = ((u32)req->arg8 >> 24) & 0x1F; /* the 5-bit filter: byte +0xB */
         /* the offsets are the low 24 bits of +8 and +C: masked, so never negative */
-        D_800989B0 = Cd_file_table[req->file].lba + (req->argC & 0xFFFFFF);
-        CdIntToPos(Cd_file_table[req->file].lba + (req->arg8 & 0xFFFFFF), pos);
+        D_800989B0 = entry->lba + (req->argC & 0xFFFFFF);
+        CdIntToPos(entry->lba + (req->arg8 & 0xFFFFFF), pos);
         Cd_control_b_retry(0xD, filter, Cd_result);
         Cd_control_b_retry(2, pos, Cd_result);
```

### output-cursor

At 0x4418-4454 three control calls and a byte read disagree on the saved result pointer. Introduce a cursor at the first result-producing call and change the live request/file address at CdIntToPos.

Linked comparison: 35/1030, 680/688. Normal ELF: 77/172 words, 680/688 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ output-cursor/src/main/game_80017618.c
@@ -41,4 +41,5 @@
     if (D_80098B42 != 2) {
         CdRequest *req = CD_CUR();
+        u8 *output;

         filter[0] = 1;
@@ -47,9 +48,10 @@
         D_800989B0 = Cd_file_table[req->file].lba + (req->argC & 0xFFFFFF);
         CdIntToPos(Cd_file_table[req->file].lba + (req->arg8 & 0xFFFFFF), pos);
-        Cd_control_b_retry(0xD, filter, Cd_result);
-        Cd_control_b_retry(2, pos, Cd_result);
-        Cd_control_b_retry(0x1B, NULL, Cd_result);
+        output = Cd_result;
+        Cd_control_b_retry(0xD, filter, output);
+        Cd_control_b_retry(2, pos, output);
+        Cd_control_b_retry(0x1B, NULL, output);
         Cd_state_ticks = 0;
-        Cd_last_status[0] = Cd_result[0];
+        Cd_last_status[0] = *output;
     }
     Cd_state += 1;
```

### record-output

At 0x4418-4454 three control calls and a byte read disagree on the saved result pointer. Introduce a cursor at the first result-producing call and change the live request/file address at CdIntToPos.

Linked comparison: 56/2200, 660/688. Normal ELF: 46/172 words, 660/688 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ record-output/src/main/game_80017618.c
@@ -41,15 +41,18 @@
     if (D_80098B42 != 2) {
         CdRequest *req = CD_CUR();
+        u8 *output;
+        CdFileEntry *entry = &Cd_file_table[req->file];

         filter[0] = 1;
         filter[1] = ((u32)req->arg8 >> 24) & 0x1F; /* the 5-bit filter: byte +0xB */
         /* the offsets are the low 24 bits of +8 and +C: masked, so never negative */
-        D_800989B0 = Cd_file_table[req->file].lba + (req->argC & 0xFFFFFF);
-        CdIntToPos(Cd_file_table[req->file].lba + (req->arg8 & 0xFFFFFF), pos);
-        Cd_control_b_retry(0xD, filter, Cd_result);
-        Cd_control_b_retry(2, pos, Cd_result);
-        Cd_control_b_retry(0x1B, NULL, Cd_result);
+        D_800989B0 = entry->lba + (req->argC & 0xFFFFFF);
+        CdIntToPos(entry->lba + (req->arg8 & 0xFFFFFF), pos);
+        output = Cd_result;
+        Cd_control_b_retry(0xD, filter, output);
+        Cd_control_b_retry(2, pos, output);
+        Cd_control_b_retry(0x1B, NULL, output);
         Cd_state_ticks = 0;
-        Cd_last_status[0] = Cd_result[0];
+        Cd_last_status[0] = *output;
     }
     Cd_state += 1;
```

## func_8002C8CC

### height-copy

Read the last actor halfword by representation copy before publishing the scalar queue length so aliasing the count remains observable. Compare one typed queue-slot address live across the height probe against the separate array symbols. Also test copying the updated count by representation.

Linked comparison: 62/2136, 328/324. Normal ELF: 2/82 words, 328/324 B, differs.

```diff
--- BASE/src/main/game_8002C794.c
+++ height-copy/src/main/game_8002C794.c
@@ -1,4 +1,5 @@
 void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2) {
-    u32 n = D_800987D8_view[0];
+    u16 actor_height;
+    u32 n = D_800987D8;
     s32 h, cnt;
     u32 w56, w16;
@@ -21,8 +22,9 @@
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
         D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
-        cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
-        w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
-        D_800987D8_view[0] = cnt + 1;
+        cnt = D_800987D8;
+        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((u32)(div64 >> 6) << 12);
+        __builtin_memcpy(&actor_height, actor + 0x16, sizeof actor_height);
+        w16 = actor_height; /* PS1-layout */
+        D_800987D8 = cnt + 1;
         D_800ACE0A[n * 6] = h - w16;
     }
```

### slot-count-copy

Read the last actor halfword by representation copy before publishing the scalar queue length so aliasing the count remains observable. Compare one typed queue-slot address live across the height probe against the separate array symbols. Also test copying the updated count by representation.

Linked comparison: 68/3495, 296/324. Normal ELF: 8/81 words, 296/324 B, differs.

```diff
--- BASE/src/main/game_8002C794.c
+++ slot-count-copy/src/main/game_8002C794.c
@@ -1,9 +1,11 @@
 void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2) {
-    u32 n = D_800987D8_view[0];
+    u16 actor_height;
+    u32 n = D_800987D8;
     s32 h, cnt;
     u32 w56, w16;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        QueueRec *slot = &D_800ACE00[n];
+        slot->f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
             h = *(s16 *)(actor + 0x16); /* PS1-layout */
@@ -17,13 +19,15 @@
             }
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        slot->f2 = h;
+        slot->f4 = *(u16 *)(actor + 0x18); /* PS1-layout */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
-        cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
-        w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
-        D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        slot->f8 = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
+        cnt = D_800987D8;
+        slot->f6 = (w56 & 0xFFF) | ((u32)(div64 >> 6) << 12);
+        __builtin_memcpy(&actor_height, actor + 0x16, sizeof actor_height);
+        w16 = actor_height; /* PS1-layout */
+        cnt = (s32)((u32)cnt + 1);
+        __builtin_memcpy(&D_800987D8, &cnt, sizeof cnt);
+        slot->fA = h - w16;
     }
 }
```

### slot-height-copy

Read the last actor halfword by representation copy before publishing the scalar queue length so aliasing the count remains observable. Compare one typed queue-slot address live across the height probe against the separate array symbols. Also test copying the updated count by representation.

Linked comparison: 69/3150, 288/324. Normal ELF: 8/81 words, 288/324 B, differs.

```diff
--- BASE/src/main/game_8002C794.c
+++ slot-height-copy/src/main/game_8002C794.c
@@ -1,9 +1,11 @@
 void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2) {
-    u32 n = D_800987D8_view[0];
+    u16 actor_height;
+    u32 n = D_800987D8;
     s32 h, cnt;
     u32 w56, w16;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        QueueRec *slot = &D_800ACE00[n];
+        slot->f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
             h = *(s16 *)(actor + 0x16); /* PS1-layout */
@@ -17,13 +19,14 @@
             }
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        slot->f2 = h;
+        slot->f4 = *(u16 *)(actor + 0x18); /* PS1-layout */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
-        cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
-        w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
-        D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        slot->f8 = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
+        cnt = D_800987D8;
+        slot->f6 = (w56 & 0xFFF) | ((u32)(div64 >> 6) << 12);
+        __builtin_memcpy(&actor_height, actor + 0x16, sizeof actor_height);
+        w16 = actor_height; /* PS1-layout */
+        D_800987D8 = cnt + 1;
+        slot->fA = h - w16;
     }
 }
```

## Camera_build_eye

### ordered-wrap

The fourth eye word has no original store; the registered residue macro retains the PC value. At 0x7a0-0x7d4 the target stores each shifted sum before the following axis completes. Compare typed camera and actor fields, then store the modulo-word sums directly.

Linked comparison: 65/3519, 352/368. Normal ELF: 9/92 words, 352/368 B, differs.

```diff
--- BASE/src/main/game_8001DDE4.c
+++ ordered-wrap/src/main/game_8001DDE4.c
@@ -3,36 +3,46 @@
     s32 target[3];
     s32 eye_z_fixed, target_z_offset;
-    u8 *obj = Camera_eye_object;
+    typedef struct {
+        u8 reserved00[8], aim;
+        u8 reserved09[0x39];
+        s16 angle42, reserved44, angle46, reserved48, angle4a;
+        u8 reserved4c[0x24];
+        s32 target[3];
+        u8 reserved7c[0x24];
+        s32 offset[3];
+    } EyeCamera;
+    typedef struct {
+        u8 header[0x1c];
+        s32 position[3];
+    } EyeActor;
+    EyeCamera *obj = (EyeCamera *)Camera_eye_object;

     /* The original leaves this fourth stack word uninitialised, so eye[3] reaches Camera_follow_position / D_80098678[3] with whatever the stack held;
      * zero here is a deliberate value, and the boot RAM compare may see that word differ. */
-    eye[3] = 0;
+    PS1_RESIDUE(eye[3]);

     if (Camera_follow_actor == 0) {
-        s32 x = Camera_motion_pos_x + Camera_view_offset_x;
-        s32 y = Camera_motion_pos_y[0] + D_800BC7D4;
-
-        eye[0] = x >> 16;
-        eye[1] = y >> 16;
+        eye[0] = (s32)((u32)Camera_motion_pos_x + Camera_view_offset_x) >> 16;
+        eye[1] = (s32)((u32)Camera_motion_pos_y[0] + D_800BC7D4) >> 16;
         eye_z_fixed = Camera_motion_pos_z + Camera_view_offset_z;
     } else {
-        u8 *t = PS1_P(u8, Scene_slot_actors[Camera_follow_slot]);
+        EyeActor *t = PS1_P(EyeActor, Scene_slot_actors[Camera_follow_slot]);

-        Camera_motion_pos_x = *(s32 *)(t + 0x1C) + Camera_follow_offset_x; /* PS1-layout */
-        Camera_motion_pos_y[0] = *(s32 *)(t + 0x20) + Camera_follow_offset_y;
+        Camera_motion_pos_x = t->position[0] + Camera_follow_offset_x; /* PS1-layout */
+        Camera_motion_pos_y[0] = t->position[1] + Camera_follow_offset_y;
         eye[0] = Camera_motion_pos_x >> 16;
         eye[1] = Camera_motion_pos_y[0] >> 16;
-        eye_z_fixed = *(s32 *)(t + 0x24) + Camera_follow_offset_z; /* PS1-layout */
+        eye_z_fixed = t->position[2] + Camera_follow_offset_z; /* PS1-layout */
         Camera_motion_pos_z = eye_z_fixed;
     }
     eye[2] = eye_z_fixed >> 16;
-    if (obj[8] == 0) {
-        Camera_set_orbit_view(eye, *(s16 *)(obj + 0x4A), *(s16 *)(obj + 0x42), *(s16 *)(obj + 0x46)); /* PS1-layout */
+    if (obj->aim == 0) {
+        Camera_set_orbit_view(eye, obj->angle4a, obj->angle42, obj->angle46); /* PS1-layout */
         return;
     }
-    target[0] = (*(s32 *)(obj + 0x70) + *(s32 *)(obj + 0xA0)) >> 16;
-    target[1] = (*(s32 *)(obj + 0x74) + *(s32 *)(obj + 0xA4)) >> 16;
-    target_z_offset = *(s32 *)(obj + 0xA8);
-    target[2] = (*(s32 *)(obj + 0x78) + target_z_offset) >> 16;
-    Camera_aim_scene_at_point(eye, target, target_z_offset, obj);
+    target[0] = (obj->target[0] + obj->offset[0]) >> 16;
+    target[1] = (obj->target[1] + obj->offset[1]) >> 16;
+    target_z_offset = obj->offset[2];
+    target[2] = (obj->target[2] + target_z_offset) >> 16;
+    Camera_aim_scene_at_point(eye, target, target_z_offset, (u8 *)obj);
 }
```

### residue-control

The fourth eye word has no original store; the registered residue macro retains the PC value. At 0x7a0-0x7d4 the target stores each shifted sum before the following axis completes. Compare typed camera and actor fields, then store the modulo-word sums directly.

Linked comparison: 61/2373, 360/368. Normal ELF: 14/92 words, 360/368 B, differs.

```diff
--- BASE/src/main/game_8001DDE4.c
+++ residue-control/src/main/game_8001DDE4.c
@@ -7,5 +7,5 @@
     /* The original leaves this fourth stack word uninitialised, so eye[3] reaches Camera_follow_position / D_80098678[3] with whatever the stack held;
      * zero here is a deliberate value, and the boot RAM compare may see that word differ. */
-    eye[3] = 0;
+    PS1_RESIDUE(eye[3]);

     if (Camera_follow_actor == 0) {
```

### typed-residue

The fourth eye word has no original store; the registered residue macro retains the PC value. At 0x7a0-0x7d4 the target stores each shifted sum before the following axis completes. Compare typed camera and actor fields, then store the modulo-word sums directly.

Linked comparison: 65/3519, 352/368. Normal ELF: 9/92 words, 352/368 B, differs.

```diff
--- BASE/src/main/game_8001DDE4.c
+++ typed-residue/src/main/game_8001DDE4.c
@@ -3,9 +3,22 @@
     s32 target[3];
     s32 eye_z_fixed, target_z_offset;
-    u8 *obj = Camera_eye_object;
+    typedef struct {
+        u8 reserved00[8], aim;
+        u8 reserved09[0x39];
+        s16 angle42, reserved44, angle46, reserved48, angle4a;
+        u8 reserved4c[0x24];
+        s32 target[3];
+        u8 reserved7c[0x24];
+        s32 offset[3];
+    } EyeCamera;
+    typedef struct {
+        u8 header[0x1c];
+        s32 position[3];
+    } EyeActor;
+    EyeCamera *obj = (EyeCamera *)Camera_eye_object;

     /* The original leaves this fourth stack word uninitialised, so eye[3] reaches Camera_follow_position / D_80098678[3] with whatever the stack held;
      * zero here is a deliberate value, and the boot RAM compare may see that word differ. */
-    eye[3] = 0;
+    PS1_RESIDUE(eye[3]);

     if (Camera_follow_actor == 0) {
@@ -17,22 +30,22 @@
         eye_z_fixed = Camera_motion_pos_z + Camera_view_offset_z;
     } else {
-        u8 *t = PS1_P(u8, Scene_slot_actors[Camera_follow_slot]);
+        EyeActor *t = PS1_P(EyeActor, Scene_slot_actors[Camera_follow_slot]);

-        Camera_motion_pos_x = *(s32 *)(t + 0x1C) + Camera_follow_offset_x; /* PS1-layout */
-        Camera_motion_pos_y[0] = *(s32 *)(t + 0x20) + Camera_follow_offset_y;
+        Camera_motion_pos_x = t->position[0] + Camera_follow_offset_x; /* PS1-layout */
+        Camera_motion_pos_y[0] = t->position[1] + Camera_follow_offset_y;
         eye[0] = Camera_motion_pos_x >> 16;
         eye[1] = Camera_motion_pos_y[0] >> 16;
-        eye_z_fixed = *(s32 *)(t + 0x24) + Camera_follow_offset_z; /* PS1-layout */
+        eye_z_fixed = t->position[2] + Camera_follow_offset_z; /* PS1-layout */
         Camera_motion_pos_z = eye_z_fixed;
     }
     eye[2] = eye_z_fixed >> 16;
-    if (obj[8] == 0) {
-        Camera_set_orbit_view(eye, *(s16 *)(obj + 0x4A), *(s16 *)(obj + 0x42), *(s16 *)(obj + 0x46)); /* PS1-layout */
+    if (obj->aim == 0) {
+        Camera_set_orbit_view(eye, obj->angle4a, obj->angle42, obj->angle46); /* PS1-layout */
         return;
     }
-    target[0] = (*(s32 *)(obj + 0x70) + *(s32 *)(obj + 0xA0)) >> 16;
-    target[1] = (*(s32 *)(obj + 0x74) + *(s32 *)(obj + 0xA4)) >> 16;
-    target_z_offset = *(s32 *)(obj + 0xA8);
-    target[2] = (*(s32 *)(obj + 0x78) + target_z_offset) >> 16;
-    Camera_aim_scene_at_point(eye, target, target_z_offset, obj);
+    target[0] = (obj->target[0] + obj->offset[0]) >> 16;
+    target[1] = (obj->target[1] + obj->offset[1]) >> 16;
+    target_z_offset = obj->offset[2];
+    target[2] = (obj->target[2] + target_z_offset) >> 16;
+    Camera_aim_scene_at_point(eye, target, target_z_offset, (u8 *)obj);
 }
```

## Shadow_queue_actor_unclamped

### height-copy

Read the last actor halfword by representation copy before publishing the scalar queue length so aliasing the count remains observable. Compare one typed queue-slot address live across the height probe against the separate array symbols. Also test copying the updated count by representation.

Linked comparison: 66/2146, 320/312. Normal ELF: 1/80 words, 320/312 B, differs.

```diff
--- BASE/src/main/game_8002C794.c
+++ height-copy/src/main/game_8002C794.c
@@ -1,4 +1,5 @@
 void Shadow_queue_actor_unclamped(u8 *actor, s32 flags8, s32 div64, s32 top2) {
-    u32 n = D_800987D8_view[0];
+    u16 actor_height;
+    u32 n = D_800987D8;
     s32 h, cnt;
     u32 w56, w116, w16;
@@ -18,8 +19,9 @@
         w116 = *(u16 *)(actor + 0x116); /* PS1-layout */
         D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
-        cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
-        w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
-        D_800987D8_view[0] = cnt + 1;
+        cnt = D_800987D8;
+        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((u32)(div64 >> 6) << 12);
+        __builtin_memcpy(&actor_height, actor + 0x16, sizeof actor_height);
+        w16 = actor_height; /* PS1-layout */
+        D_800987D8 = cnt + 1;
         D_800ACE0A[n * 6] = h - w16;
     }
```

### slot-count-copy

Read the last actor halfword by representation copy before publishing the scalar queue length so aliasing the count remains observable. Compare one typed queue-slot address live across the height probe against the separate array symbols. Also test copying the updated count by representation.

Linked comparison: 69/3505, 284/312. Normal ELF: 4/78 words, 284/312 B, differs.

```diff
--- BASE/src/main/game_8002C794.c
+++ slot-count-copy/src/main/game_8002C794.c
@@ -1,9 +1,11 @@
 void Shadow_queue_actor_unclamped(u8 *actor, s32 flags8, s32 div64, s32 top2) {
-    u32 n = D_800987D8_view[0];
+    u16 actor_height;
+    u32 n = D_800987D8;
     s32 h, cnt;
     u32 w56, w116, w16;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        QueueRec *slot = &D_800ACE00[n];
+        slot->f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
             h = *(s16 *)(actor + 0x16); /* PS1-layout */
@@ -11,16 +13,18 @@
             h = func_80048E6C(actor);
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        slot->f2 = h;
+        slot->f4 = *(u16 *)(actor + 0x18); /* PS1-layout */
         /* the original's order of loads and stores (they can overlap when actor lies in the queue or on the count): +0x56 and +0x116 before the store
          * of +8, the count read before the store of +6, +0x16 read after it and before the count's store */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
         w116 = *(u16 *)(actor + 0x116); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
-        cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
-        w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
-        D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        slot->f8 = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
+        cnt = D_800987D8;
+        slot->f6 = ((w56 - w116) & 0xFFF) | ((u32)(div64 >> 6) << 12);
+        __builtin_memcpy(&actor_height, actor + 0x16, sizeof actor_height);
+        w16 = actor_height; /* PS1-layout */
+        cnt = (s32)((u32)cnt + 1);
+        __builtin_memcpy(&D_800987D8, &cnt, sizeof cnt);
+        slot->fA = h - w16;
     }
 }
```

### slot-height-copy

Read the last actor halfword by representation copy before publishing the scalar queue length so aliasing the count remains observable. Compare one typed queue-slot address live across the height probe against the separate array symbols. Also test copying the updated count by representation.

Linked comparison: 71/3170, 276/312. Normal ELF: 4/78 words, 276/312 B, differs.

```diff
--- BASE/src/main/game_8002C794.c
+++ slot-height-copy/src/main/game_8002C794.c
@@ -1,9 +1,11 @@
 void Shadow_queue_actor_unclamped(u8 *actor, s32 flags8, s32 div64, s32 top2) {
-    u32 n = D_800987D8_view[0];
+    u16 actor_height;
+    u32 n = D_800987D8;
     s32 h, cnt;
     u32 w56, w116, w16;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        QueueRec *slot = &D_800ACE00[n];
+        slot->f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
             h = *(s16 *)(actor + 0x16); /* PS1-layout */
@@ -11,16 +13,17 @@
             h = func_80048E6C(actor);
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        slot->f2 = h;
+        slot->f4 = *(u16 *)(actor + 0x18); /* PS1-layout */
         /* the original's order of loads and stores (they can overlap when actor lies in the queue or on the count): +0x56 and +0x116 before the store
          * of +8, the count read before the store of +6, +0x16 read after it and before the count's store */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
         w116 = *(u16 *)(actor + 0x116); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
-        cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
-        w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
-        D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        slot->f8 = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
+        cnt = D_800987D8;
+        slot->f6 = ((w56 - w116) & 0xFFF) | ((u32)(div64 >> 6) << 12);
+        __builtin_memcpy(&actor_height, actor + 0x16, sizeof actor_height);
+        w16 = actor_height; /* PS1-layout */
+        D_800987D8 = cnt + 1;
+        slot->fA = h - w16;
     }
 }
```

## func_8002EA50

### base

At 1b94-1ba8 the two builds bias the player pointer differently. Use player-relative field offsets and compute the second-player index directly from the spawn flag.

Linked comparison: 66/2225, 1096/1088. Normal ELF: 56/274 words, 1096/1088 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ base/src/main/game_8002D004.c
@@ -14,20 +14,20 @@
                     pl -= 0x5F4;
                 }
-                q = pl + 0x58; /* PS1-layout: the asm addresses the record from its +0x58 on */
+                q = pl; /* PS1-layout: the asm addresses the record from its +0x58 on */
                 pl[0] = r->flag; /* PS1-layout */
-                *(u16 *)(q - 0x56) = r->h2.h;
-                *(u16 *)(q - 0x54) = r->h4;
-                *(u32 *)(q - 0x50) = 0;
-                *(u32 *)(q - 0x4C) = r->w8;
-                *(s32 *)(q - 0x3C) = *(s32 *)(q - 0x24) = (u32)r->v.vx << 16;
-                *(s32 *)(q - 0x38) = *(s32 *)(q - 0x20) = (u32)r->v.vy << 16;
-                *(s32 *)(q - 0x34) = *(s32 *)(q - 0x1C) = (u32)r->v.vz << 16;
-                *(SVECTOR *)(q - 0x2C) = r->v;
-                *(SVECTOR *)(q - 0x44) = *(SVECTOR *)(q - 0x2C);
-                *(s16 *)(q + 4) = 0;
-                *(s16 *)(q - 4) = 0;
-                *(s16 *)(q + 8) = 0;
-                *(s16 *)q = 0;
-                *(s16 *)(q + 6) = *(s16 *)(q - 2) = r->b7 << 4;
+                *(u16 *)(q + 0x2) = r->h2.h;
+                *(u16 *)(q + 0x4) = r->h4;
+                *(u32 *)(q + 0x8) = 0;
+                *(u32 *)(q + 0xC) = r->w8;
+                *(s32 *)(q + 0x1C) = *(s32 *)(q + 0x34) = (u32)r->v.vx << 16;
+                *(s32 *)(q + 0x20) = *(s32 *)(q + 0x38) = (u32)r->v.vy << 16;
+                *(s32 *)(q + 0x24) = *(s32 *)(q + 0x3C) = (u32)r->v.vz << 16;
+                *(SVECTOR *)(q + 0x2C) = r->v;
+                *(SVECTOR *)(q + 0x14) = *(SVECTOR *)(q + 0x2C);
+                *(s16 *)(q + 0x5C) = 0;
+                *(s16 *)(q + 0x54) = 0;
+                *(s16 *)(q + 0x60) = 0;
+                *(s16 *)(q + 0x58) = 0;
+                *(s16 *)(q + 0x5E) = *(s16 *)(q + 0x56) = r->b7 << 4;
             }
             break;
```

### base-index

At 1b94-1ba8 the two builds bias the player pointer differently. Use player-relative field offsets and compute the second-player index directly from the spawn flag.

Linked comparison: 67/2440, 1096/1088. Normal ELF: 55/274 words, 1096/1088 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ base-index/src/main/game_8002D004.c
@@ -10,24 +10,21 @@
             if (place != 0) {
                 Pool_player_in_use[0] |= (1u << 31) >> r->h2.b[1];
-                pl = D_800B51B0 + 0x5F4; /* PS1-layout: the second player record */
-                if (r->h2.b[1] == 0) {
-                    pl -= 0x5F4;
-                }
-                q = pl + 0x58; /* PS1-layout: the asm addresses the record from its +0x58 on */
+                pl = D_800B51B0 + (r->h2.b[1] != 0) * 0x5F4;
+                q = pl; /* PS1-layout: the asm addresses the record from its +0x58 on */
                 pl[0] = r->flag; /* PS1-layout */
-                *(u16 *)(q - 0x56) = r->h2.h;
-                *(u16 *)(q - 0x54) = r->h4;
-                *(u32 *)(q - 0x50) = 0;
-                *(u32 *)(q - 0x4C) = r->w8;
-                *(s32 *)(q - 0x3C) = *(s32 *)(q - 0x24) = (u32)r->v.vx << 16;
-                *(s32 *)(q - 0x38) = *(s32 *)(q - 0x20) = (u32)r->v.vy << 16;
-                *(s32 *)(q - 0x34) = *(s32 *)(q - 0x1C) = (u32)r->v.vz << 16;
-                *(SVECTOR *)(q - 0x2C) = r->v;
-                *(SVECTOR *)(q - 0x44) = *(SVECTOR *)(q - 0x2C);
-                *(s16 *)(q + 4) = 0;
-                *(s16 *)(q - 4) = 0;
-                *(s16 *)(q + 8) = 0;
-                *(s16 *)q = 0;
-                *(s16 *)(q + 6) = *(s16 *)(q - 2) = r->b7 << 4;
+                *(u16 *)(q + 0x2) = r->h2.h;
+                *(u16 *)(q + 0x4) = r->h4;
+                *(u32 *)(q + 0x8) = 0;
+                *(u32 *)(q + 0xC) = r->w8;
+                *(s32 *)(q + 0x1C) = *(s32 *)(q + 0x34) = (u32)r->v.vx << 16;
+                *(s32 *)(q + 0x20) = *(s32 *)(q + 0x38) = (u32)r->v.vy << 16;
+                *(s32 *)(q + 0x24) = *(s32 *)(q + 0x3C) = (u32)r->v.vz << 16;
+                *(SVECTOR *)(q + 0x2C) = r->v;
+                *(SVECTOR *)(q + 0x14) = *(SVECTOR *)(q + 0x2C);
+                *(s16 *)(q + 0x5C) = 0;
+                *(s16 *)(q + 0x54) = 0;
+                *(s16 *)(q + 0x60) = 0;
+                *(s16 *)(q + 0x58) = 0;
+                *(s16 *)(q + 0x5E) = *(s16 *)(q + 0x56) = r->b7 << 4;
             }
             break;
```

### index

At 1b94-1ba8 the two builds bias the player pointer differently. Use player-relative field offsets and compute the second-player index directly from the spawn flag.

Linked comparison: 67/2440, 1096/1088. Normal ELF: 55/274 words, 1096/1088 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ index/src/main/game_8002D004.c
@@ -10,8 +10,5 @@
             if (place != 0) {
                 Pool_player_in_use[0] |= (1u << 31) >> r->h2.b[1];
-                pl = D_800B51B0 + 0x5F4; /* PS1-layout: the second player record */
-                if (r->h2.b[1] == 0) {
-                    pl -= 0x5F4;
-                }
+                pl = D_800B51B0 + (r->h2.b[1] != 0) * 0x5F4;
                 q = pl + 0x58; /* PS1-layout: the asm addresses the record from its +0x58 on */
                 pl[0] = r->flag; /* PS1-layout */
```

## Effect_scale_start

### scalar-snapshots

Frame size at 0x3c is 48 rather than 40 bytes. Share the child position snapshot across allocations, then isolate the two aligned local words or factor the common colour store out of the switch. Both parent reads still precede both child position writes.

Linked comparison: 84/4353, 900/848. Normal ELF: 32/225 words, 900/848 B, differs.

```diff
--- BASE/src/main/game_80047318.c
+++ scalar-snapshots/src/main/game_80047318.c
@@ -70,4 +70,5 @@
         func_8002F9C4(rec, (u8 *)&entry);
     } else if (rec[3] & 0x20) { /* PS1-layout: kind byte +3 */
+        u32 first, second;
         entry = 2;
         func_8002F9C4(rec, (u8 *)&entry);
@@ -75,18 +76,20 @@
         {
             u8 *child = func_80031618();
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
             if (child != 0) {
                 child[0] = 5; child[2] = 0x80; child[3] = 5;
-                memcpy(position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
-                memcpy(child + 0x38, position, 8); /* PS1-layout: child position +0x38 */
+                memcpy(&first, rec + 0x38, 4);
+                memcpy(&second, rec + 0x3C, 4); /* PS1-layout: parent position +0x38 */
+                memcpy(child + 0x38, &first, 4);
+                memcpy(child + 0x3C, &second, 4); /* PS1-layout: child position +0x38 */
             }
         }
         {
             u8 *child = func_80031618();
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
             if (child != 0) {
                 child[0] = 5; child[2] = 0x80; child[3] = 6;
-                memcpy(position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
-                memcpy(child + 0x38, position, 8); /* PS1-layout: child position +0x38 */
+                memcpy(&first, rec + 0x38, 4);
+                memcpy(&second, rec + 0x3C, 4); /* PS1-layout: parent position +0x38 */
+                memcpy(child + 0x38, &first, 4);
+                memcpy(child + 0x3C, &second, 4); /* PS1-layout: child position +0x38 */
             }
         }
```

### shared-colour

Frame size at 0x3c is 48 rather than 40 bytes. Share the child position snapshot across allocations, then isolate the two aligned local words or factor the common colour store out of the switch. Both parent reads still precede both child position writes.

Linked comparison: 106/6448, 804/848. Normal ELF: 34/212 words, 804/848 B, differs.

```diff
--- BASE/src/main/game_80047318.c
+++ shared-colour/src/main/game_80047318.c
@@ -25,33 +25,28 @@
             vel[0] = 55;
             vel[1] = -5;
-            *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
             break;
         case 1:
             vel[0] = 55;
             vel[1] = -5;
-            *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
             break;
         case 2:
             vel[0] = 70;
             vel[1] = -5;
-            *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
             break;
         case 4:
             vel[0] = 140;
             vel[1] = -5;
-            *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
             break;
         case 5:
             vel[0] = 174;
             vel[1] = -6;
-            *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
             break;
         case 6:
             vel[0] = 280;
             vel[1] = 0;
-            *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
             break;
         }
     }
+    *(u32 *)(rec + 0x40) = 0x02808080; /* PS1-layout: effect color word +0x40. */
     rec[0xA] = 0;
     *(s16 *)(rec + 0x3E) = 0;
@@ -70,4 +65,5 @@
         func_8002F9C4(rec, (u8 *)&entry);
     } else if (rec[3] & 0x20) { /* PS1-layout: kind byte +3 */
+        u32 position[2];
         entry = 2;
         func_8002F9C4(rec, (u8 *)&entry);
@@ -75,5 +71,4 @@
         {
             u8 *child = func_80031618();
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
             if (child != 0) {
                 child[0] = 5; child[2] = 0x80; child[3] = 5;
@@ -84,5 +79,4 @@
         {
             u8 *child = func_80031618();
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
             if (child != 0) {
                 child[0] = 5; child[2] = 0x80; child[3] = 6;
```

### shared-snapshot

Frame size at 0x3c is 48 rather than 40 bytes. Share the child position snapshot across allocations, then isolate the two aligned local words or factor the common colour store out of the switch. Both parent reads still precede both child position writes.

Linked comparison: 71/3948, 868/848. Normal ELF: 33/217 words, 868/848 B, differs.

```diff
--- BASE/src/main/game_80047318.c
+++ shared-snapshot/src/main/game_80047318.c
@@ -70,4 +70,5 @@
         func_8002F9C4(rec, (u8 *)&entry);
     } else if (rec[3] & 0x20) { /* PS1-layout: kind byte +3 */
+        u32 position[2];
         entry = 2;
         func_8002F9C4(rec, (u8 *)&entry);
@@ -75,5 +76,4 @@
         {
             u8 *child = func_80031618();
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
             if (child != 0) {
                 child[0] = 5; child[2] = 0x80; child[3] = 5;
@@ -84,5 +84,4 @@
         {
             u8 *child = func_80031618();
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
             if (child != 0) {
                 child[0] = 5; child[2] = 0x80; child[3] = 6;
```

## Effect_scale_step_fade

### shared-motion

The paired loads and sum at 0x55c-578 exchange registers. Every mode updates speed and scale before testing them. Share those updates before dispatch or add the signed halfwords in s32 before narrowing back to their fields.

Linked comparison: 122/9405, 876/1064. Normal ELF: 10/266 words, 876/1064 B, differs.

```diff
--- BASE/src/main/game_80047318.c
+++ shared-motion/src/main/game_80047318.c
@@ -7,4 +7,6 @@
     u32 *matrix;

+    motion->speed = (u16)motion->speed + (u16)motion->accel;
+    fx->scale = (u16)fx->scale + (u16)motion->speed;
     switch (mode) {
     default:
@@ -12,6 +14,4 @@
     case 3:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
         if (motion->speed <= 0) {
             if (fx->scale < 100) {
@@ -29,6 +29,4 @@
     case 1:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
         if (fx->scale < 0) {
             fx->scale = 0;
@@ -42,6 +40,4 @@
     case 2:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
         if (motion->speed <= 0) {
             fx->scale = 0;
@@ -57,6 +53,4 @@
     case 4:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
         if (motion->speed <= 0) {
             if (fx->scale < 100) {
@@ -73,6 +67,4 @@
         break;
     case 5:
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
         if (motion->speed < 0x82)
             fx->fade++;
@@ -87,6 +79,4 @@
     case 6:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
         if (fx->scale > 0x800) {
             fx->fade += 10;
```

### shared-signed-motion

The paired loads and sum at 0x55c-578 exchange registers. Every mode updates speed and scale before testing them. Share those updates before dispatch or add the signed halfwords in s32 before narrowing back to their fields.

Linked comparison: 122/9405, 876/1064. Normal ELF: 10/266 words, 876/1064 B, differs.

```diff
--- BASE/src/main/game_80047318.c
+++ shared-signed-motion/src/main/game_80047318.c
@@ -7,4 +7,6 @@
     u32 *matrix;

+    motion->speed = motion->speed + motion->accel;
+    fx->scale = fx->scale + motion->speed;
     switch (mode) {
     default:
@@ -12,6 +14,4 @@
     case 3:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
         if (motion->speed <= 0) {
             if (fx->scale < 100) {
@@ -29,6 +29,4 @@
     case 1:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
         if (fx->scale < 0) {
             fx->scale = 0;
@@ -42,6 +40,4 @@
     case 2:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
         if (motion->speed <= 0) {
             fx->scale = 0;
@@ -57,6 +53,4 @@
     case 4:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
         if (motion->speed <= 0) {
             if (fx->scale < 100) {
@@ -73,6 +67,4 @@
         break;
     case 5:
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
         if (motion->speed < 0x82)
             fx->fade++;
@@ -87,6 +79,4 @@
     case 6:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
         if (fx->scale > 0x800) {
             fx->fade += 10;
```

### signed-motion

The paired loads and sum at 0x55c-578 exchange registers. Every mode updates speed and scale before testing them. Share those updates before dispatch or add the signed halfwords in s32 before narrowing back to their fields.

Linked comparison: 72/3220, 1064/1064. Normal ELF: 10/266 words, 1064/1064 B, differs.

```diff
--- BASE/src/main/game_80047318.c
+++ signed-motion/src/main/game_80047318.c
@@ -12,6 +12,6 @@
     case 3:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
+        motion->speed = motion->speed + motion->accel;
+        fx->scale = fx->scale + motion->speed;
         if (motion->speed <= 0) {
             if (fx->scale < 100) {
@@ -29,6 +29,6 @@
     case 1:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
+        motion->speed = motion->speed + motion->accel;
+        fx->scale = fx->scale + motion->speed;
         if (fx->scale < 0) {
             fx->scale = 0;
@@ -42,6 +42,6 @@
     case 2:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
+        motion->speed = motion->speed + motion->accel;
+        fx->scale = fx->scale + motion->speed;
         if (motion->speed <= 0) {
             fx->scale = 0;
@@ -57,6 +57,6 @@
     case 4:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
+        motion->speed = motion->speed + motion->accel;
+        fx->scale = fx->scale + motion->speed;
         if (motion->speed <= 0) {
             if (fx->scale < 100) {
@@ -73,6 +73,6 @@
         break;
     case 5:
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
+        motion->speed = motion->speed + motion->accel;
+        fx->scale = fx->scale + motion->speed;
         if (motion->speed < 0x82)
             fx->fade++;
@@ -87,6 +87,6 @@
     case 6:
         grey = 0x80;
-        motion->speed = (u16)motion->speed + (u16)motion->accel;
-        fx->scale = (u16)fx->scale + (u16)motion->speed;
+        motion->speed = motion->speed + motion->accel;
+        fx->scale = fx->scale + motion->speed;
         if (fx->scale > 0x800) {
             fx->fade += 10;
```

## Screen_curtain_draw

### advance-before-link

At 1988 and 19fc the target advances a single packet cursor before each link call. Test advancing the numeric address at publication and separately scheduling the second edge read before the colour stores (1958, 19c4). Compare a bounded walk of both packets.

Linked comparison: 69/3566, 332/324. Normal ELF: 1/83 words, 332/324 B, differs.

```diff
--- BASE/src/main/game_800155A4.c
+++ advance-before-link/src/main/game_800155A4.c
@@ -17,6 +17,7 @@
     bar->y3 = 0x78 - D_800C1B18;
     disp_buf = PS1_P(BarDB, D_80098934[0]);
+    prim_addr += 0x28;
     AddPrim(&disp_buf->ot1, bar);
-    bar = PS1_P(POLY_F4, prim_addr + 0x28); /* the packets are 0x28 bytes apart whatever their size */
+    bar = PS1_P(POLY_F4, prim_addr); /* the packets are 0x28 bytes apart whatever their size */

     setlen(bar, 5);
@@ -33,6 +34,7 @@
     bar->y1 = D_800C1B18 + 0x77;
     disp_buf = PS1_P(BarDB, D_80098934[0]);
+    prim_addr += 0x28;
     AddPrim(&disp_buf->ot1, bar);

-    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = prim_addr + 0x50;
+    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = prim_addr;
 }
```

### advance-edge

At 1988 and 19fc the target advances a single packet cursor before each link call. Test advancing the numeric address at publication and separately scheduling the second edge read before the colour stores (1958, 19c4). Compare a bounded walk of both packets.

Linked comparison: 72/3801, 308/324. Normal ELF: 3/81 words, 308/324 B, differs.

```diff
--- BASE/src/main/game_800155A4.c
+++ advance-edge/src/main/game_800155A4.c
@@ -3,4 +3,5 @@
     POLY_F4 *bar = PS1_P(POLY_F4, prim_addr);
     BarDB *disp_buf;
+    s16 edge;

     setlen(bar, 5);
@@ -13,10 +14,12 @@
     bar->x3 = 0x140;
     bar->y2 = 0x78 - D_800C1B18;
+    edge = 0x78 - D_800C1B18;
     setRGB0(bar, 0, 0, 0);
     setSemiTrans(bar, 0);
-    bar->y3 = 0x78 - D_800C1B18;
+    bar->y3 = edge;
     disp_buf = PS1_P(BarDB, D_80098934[0]);
+    prim_addr += 0x28;
     AddPrim(&disp_buf->ot1, bar);
-    bar = PS1_P(POLY_F4, prim_addr + 0x28); /* the packets are 0x28 bytes apart whatever their size */
+    bar = PS1_P(POLY_F4, prim_addr); /* the packets are 0x28 bytes apart whatever their size */

     setlen(bar, 5);
@@ -25,4 +28,5 @@
     bar->x1 = 0x140;
     bar->y0 = D_800C1B18 + 0x77;
+    edge = D_800C1B18 + 0x77;
     setSemiTrans(bar, 0);
     bar->x2 = 0;
@@ -31,8 +35,9 @@
     bar->y3 = 0xF0;
     setRGB0(bar, 0, 0, 0);
-    bar->y1 = D_800C1B18 + 0x77;
+    bar->y1 = edge;
     disp_buf = PS1_P(BarDB, D_80098934[0]);
+    prim_addr += 0x28;
     AddPrim(&disp_buf->ot1, bar);

-    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = prim_addr + 0x50;
+    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = prim_addr;
 }
```

### second-edge

At 1988 and 19fc the target advances a single packet cursor before each link call. Test advancing the numeric address at publication and separately scheduling the second edge read before the colour stores (1958, 19c4). Compare a bounded walk of both packets.

Linked comparison: 72/4261, 304/324. Normal ELF: 3/81 words, 304/324 B, differs.

```diff
--- BASE/src/main/game_800155A4.c
+++ second-edge/src/main/game_800155A4.c
@@ -3,4 +3,5 @@
     POLY_F4 *bar = PS1_P(POLY_F4, prim_addr);
     BarDB *disp_buf;
+    s16 edge;

     setlen(bar, 5);
@@ -13,7 +14,8 @@
     bar->x3 = 0x140;
     bar->y2 = 0x78 - D_800C1B18;
+    edge = 0x78 - D_800C1B18;
     setRGB0(bar, 0, 0, 0);
     setSemiTrans(bar, 0);
-    bar->y3 = 0x78 - D_800C1B18;
+    bar->y3 = edge;
     disp_buf = PS1_P(BarDB, D_80098934[0]);
     AddPrim(&disp_buf->ot1, bar);
@@ -25,4 +27,5 @@
     bar->x1 = 0x140;
     bar->y0 = D_800C1B18 + 0x77;
+    edge = D_800C1B18 + 0x77;
     setSemiTrans(bar, 0);
     bar->x2 = 0;
@@ -31,5 +34,5 @@
     bar->y3 = 0xF0;
     setRGB0(bar, 0, 0, 0);
-    bar->y1 = D_800C1B18 + 0x77;
+    bar->y1 = edge;
     disp_buf = PS1_P(BarDB, D_80098934[0]);
     AddPrim(&disp_buf->ot1, bar);
```

### two-packets

At 1988 and 19fc the target advances a single packet cursor before each link call. Test advancing the numeric address at publication and separately scheduling the second edge read before the colour stores (1958, 19c4). Compare a bounded walk of both packets.

Linked comparison: 74/5408, 264/324. Normal ELF: 2/81 words, 264/324 B, differs.

```diff
--- BASE/src/main/game_800155A4.c
+++ two-packets/src/main/game_800155A4.c
@@ -4,35 +4,26 @@
     BarDB *disp_buf;

-    setlen(bar, 5);
-    setcode(bar, 0x28);
-    bar->x0 = 0;
-    bar->y0 = 0;
-    bar->x1 = 0x140;
-    bar->y1 = 0;
-    bar->x2 = 0;
-    bar->x3 = 0x140;
-    bar->y2 = 0x78 - D_800C1B18;
-    setRGB0(bar, 0, 0, 0);
-    setSemiTrans(bar, 0);
-    bar->y3 = 0x78 - D_800C1B18;
-    disp_buf = PS1_P(BarDB, D_80098934[0]);
-    AddPrim(&disp_buf->ot1, bar);
-    bar = PS1_P(POLY_F4, prim_addr + 0x28); /* the packets are 0x28 bytes apart whatever their size */
-
-    setlen(bar, 5);
-    setcode(bar, 0x28);
-    bar->x0 = 0;
-    bar->x1 = 0x140;
-    bar->y0 = D_800C1B18 + 0x77;
-    setSemiTrans(bar, 0);
-    bar->x2 = 0;
-    bar->y2 = 0xF0;
-    bar->x3 = 0x140;
-    bar->y3 = 0xF0;
-    setRGB0(bar, 0, 0, 0);
-    bar->y1 = D_800C1B18 + 0x77;
-    disp_buf = PS1_P(BarDB, D_80098934[0]);
-    AddPrim(&disp_buf->ot1, bar);
-
-    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = prim_addr + 0x50;
+    unsigned int lower;
+    for (lower = 0; lower < 2; ++lower) {
+        bar = PS1_P(POLY_F4, prim_addr);
+        setlen(bar, 5);
+        setcode(bar, 0x28);
+        bar->x0 = bar->x2 = 0;
+        bar->x1 = bar->x3 = 0x140;
+        if (lower) {
+            bar->y2 = bar->y3 = 0xf0;
+            bar->y0 = D_800C1B18 + 0x77;
+            bar->y1 = D_800C1B18 + 0x77;
+        } else {
+            bar->y0 = bar->y1 = 0;
+            bar->y2 = 0x78 - D_800C1B18;
+            bar->y3 = 0x78 - D_800C1B18;
+        }
+        setRGB0(bar, 0, 0, 0);
+        setSemiTrans(bar, 0);
+        disp_buf = PS1_P(BarDB, D_80098934[0]);
+        prim_addr += 0x28;
+        AddPrim(&disp_buf->ot1, bar);
+    }
+    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = prim_addr;
 }
```

## Effect_draw_queued_sprites

### centre

At 0x508 the target frame is eight bytes larger. Give the two centre words consumed by MVMVA their own lifetime separate from the RTPT corners, and independently advance a queue pointer while consuming the saved count (0x514-530).

Linked comparison: 55/871, 1192/1172. Normal ELF: 68/298 words, 1192/1172 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ centre/src/main/game_8002D004.c
@@ -12,4 +12,5 @@
     s32 r, x, y, z;
     u32 xy, zw;
+    u32 centre[2];

     n = Effect_sprite_queue_count;
@@ -31,8 +32,8 @@
             xy = *(u32 *)(rec + 8); /* PS1-layout */
             zw = *(u32 *)(rec + 0x10); /* PS1-layout */
-            *(u32 *)&v[0] = xy;
-            *(u32 *)&v[0].vz = zw;
-            gte_lwc2(0, v, 0);
-            gte_lwc2(1, v, 4);
+            centre[0] = xy;
+            centre[1] = zw;
+            gte_lwc2(0, centre, 0);
+            gte_lwc2(1, centre, 4);
             gte_ld_wait();
             gte_mvmva(1, 0, 0, 0, 0);
```

### centre-cursor

At 0x508 the target frame is eight bytes larger. Give the two centre words consumed by MVMVA their own lifetime separate from the RTPT corners, and independently advance a queue pointer while consuming the saved count (0x514-530).

Linked comparison: 68/2017, 1180/1172. Normal ELF: 74/295 words, 1180/1172 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ centre-cursor/src/main/game_8002D004.c
@@ -6,5 +6,5 @@
     u32 rgb;      /* the depth-cued colour */
     u32 n;
-    u32 i;
+    u32 *queued;
     u32 *id;
     u8 *rec;
@@ -12,4 +12,5 @@
     s32 r, x, y, z;
     u32 xy, zw;
+    u32 centre[2];

     n = Effect_sprite_queue_count;
@@ -26,13 +27,13 @@
     gte_ctc2_rt(SPAD(8));
     gte_ctc2_tr(SPAD(8));
-    for (i = 0; i < n; i++) {
-        rec = PS1_P(u8, Effect_sprite_queue[i]);
+    for (queued = Effect_sprite_queue; n != 0; n--, queued++) {
+        rec = PS1_P(u8, *queued);
         if ((rec[7] >> 5) == 1) {
             xy = *(u32 *)(rec + 8); /* PS1-layout */
             zw = *(u32 *)(rec + 0x10); /* PS1-layout */
-            *(u32 *)&v[0] = xy;
-            *(u32 *)&v[0].vz = zw;
-            gte_lwc2(0, v, 0);
-            gte_lwc2(1, v, 4);
+            centre[0] = xy;
+            centre[1] = zw;
+            gte_lwc2(0, centre, 0);
+            gte_lwc2(1, centre, 4);
             gte_ld_wait();
             gte_mvmva(1, 0, 0, 0, 0);
```

### cursor

At 0x508 the target frame is eight bytes larger. Give the two centre words consumed by MVMVA their own lifetime separate from the RTPT corners, and independently advance a queue pointer while consuming the saved count (0x514-530).

Linked comparison: 92/2421, 1168/1172. Normal ELF: 4/293 words, 1168/1172 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ cursor/src/main/game_8002D004.c
@@ -6,5 +6,5 @@
     u32 rgb;      /* the depth-cued colour */
     u32 n;
-    u32 i;
+    u32 *queued;
     u32 *id;
     u8 *rec;
@@ -26,6 +26,6 @@
     gte_ctc2_rt(SPAD(8));
     gte_ctc2_tr(SPAD(8));
-    for (i = 0; i < n; i++) {
-        rec = PS1_P(u8, Effect_sprite_queue[i]);
+    for (queued = Effect_sprite_queue; n != 0; n--, queued++) {
+        rec = PS1_P(u8, *queued);
         if ((rec[7] >> 5) == 1) {
             xy = *(u32 *)(rec + 8); /* PS1-layout */
```

## Score_records_init

### input-record-cursors

At 0x3e44-0x3e74 the target independently advances the word input, the interleaved pair and two destination field addresses. Compare input and whole-record induction separately, retaining the true Rec16 extent and ordered stores.

Linked comparison: 91/6215, 304/396. Normal ELF: 2/99 words, 304/396 B, differs.

```diff
--- BASE/src/main/game_80064060.c
+++ input-record-cursors/src/main/game_80064060.c
@@ -1,28 +1,37 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    Rec16 *record;
+    Rec16 *tail;
+    const u32 *values;
+    const u32 *pairs;

     if (restore == 0) {
-        for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[i] + 4);
-            Score_records[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
-            Score_records[i].zero = 0;
+        record = &Score_records[0];
+        values = D_8008FF64;
+        pairs = D_8008D034;
+        for (i = 0; i < 9; ++i) {
+            record->a = *values++;
+            record->b = pairs[0];
+            record->c = pairs[1];
+            record->zero = 0;
+            pairs += 2;
+            ++record;
         }
-        for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&Score_records[12 + i] + 4);
-            Score_records[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
-            Score_records[9 + i].zero = 0;
-            Score_records[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
-            Score_records[12 + i].zero = 0;
+        record = &Score_records[9];
+        tail = &Score_records[12];
+        values = D_8009813C;
+        pairs = D_8008D07C;
+        for (i = 0; i < 3; ++i) {
+            record->a = *values++;
+            record->b = pairs[0];
+            record->c = pairs[1];
+            record->zero = 0;
+            tail->a = D_80098148[i];
+            tail->b = pairs[6];
+            tail->c = pairs[7];
+            tail->zero = 0;
+            pairs += 2;
+            ++record;
+            ++tail;
         }
     } else {
```

### paired-input

At 0x3e44-0x3e74 the target independently advances the word input, the interleaved pair and two destination field addresses. Compare input and whole-record induction separately, retaining the true Rec16 extent and ordered stores.

Linked comparison: 91/6030, 348/396. Normal ELF: 2/99 words, 348/396 B, differs.

```diff
--- BASE/src/main/game_80064060.c
+++ paired-input/src/main/game_80064060.c
@@ -1,28 +1,29 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    const u32 *values;
+    const u32 *pairs;

     if (restore == 0) {
-        for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[i] + 4);
-            Score_records[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
-            Score_records[i].zero = 0;
+        values = D_8008FF64;
+        pairs = D_8008D034;
+        for (i = 0; i < 9; ++i) {
+            Score_records[i + 0].a = *values++;
+            Score_records[i + 0].b = pairs[0];
+            Score_records[i + 0].c = pairs[1];
+            Score_records[i + 0].zero = 0;
+            pairs += 2;
         }
-        for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&Score_records[12 + i] + 4);
-            Score_records[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
-            Score_records[9 + i].zero = 0;
-            Score_records[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
-            Score_records[12 + i].zero = 0;
+        values = D_8009813C;
+        pairs = D_8008D07C;
+        for (i = 0; i < 3; ++i) {
+            Score_records[i + 9].a = *values++;
+            Score_records[i + 9].b = pairs[0];
+            Score_records[i + 9].c = pairs[1];
+            Score_records[i + 9].zero = 0;
+            Score_records[i + 12].a = D_80098148[i];
+            Score_records[i + 12].b = pairs[6];
+            Score_records[i + 12].c = pairs[7];
+            Score_records[i + 12].zero = 0;
+            pairs += 2;
         }
     } else {
```

### record-cursors

At 0x3e44-0x3e74 the target independently advances the word input, the interleaved pair and two destination field addresses. Compare input and whole-record induction separately, retaining the true Rec16 extent and ordered stores.

Linked comparison: 87/4995, 336/396. Normal ELF: 2/99 words, 336/396 B, differs.

```diff
--- BASE/src/main/game_80064060.c
+++ record-cursors/src/main/game_80064060.c
@@ -1,28 +1,29 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    Rec16 *record;
+    Rec16 *tail;

     if (restore == 0) {
-        for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[i] + 4);
-            Score_records[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
-            Score_records[i].zero = 0;
+        record = &Score_records[0];
+        for (i = 0; i < 9; ++i) {
+            record->a = D_8008FF64[i];
+            record->b = D_8008D034[i * 2 + 0];
+            record->c = D_8008D034[i * 2 + 1];
+            record->zero = 0;
+            ++record;
         }
-        for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&Score_records[12 + i] + 4);
-            Score_records[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
-            Score_records[9 + i].zero = 0;
-            Score_records[12 + i].a = D_80098148[i];
+        record = &Score_records[9];
+        tail = &Score_records[12];
+        for (i = 0; i < 3; ++i) {
+            record->a = D_8009813C[i];
+            record->b = D_8008D07C[i * 2 + 0];
+            record->c = D_8008D07C[i * 2 + 1];
+            record->zero = 0;
+            tail->a = D_80098148[i];
             tail->b = D_8008D07C[i * 2 + 6];
             tail->c = D_8008D07C[i * 2 + 7];
-            Score_records[12 + i].zero = 0;
+            tail->zero = 0;
+            ++record;
+            ++tail;
         }
     } else {
```

## Math_steer_direction

### candidate-pointer

At 800340E8-80034104 the first score lives over ApplyMatrix. At 80034150-5C the first candidate pointer survives as the default and only the losing branch replaces it. Try typed candidate pointer lifetimes and share the eight-byte output copy across the threshold exits.

Linked comparison: 92/3888, 780/696. Normal ELF: 22/195 words, 780/696 B, differs.

```diff
--- BASE/src/main/actor_anim.c
+++ candidate-pointer/src/main/actor_anim.c
@@ -3,4 +3,7 @@
     u32 dot2;
     s16 hi;
+    VECTOR *first = &D_8009860C;
+    VECTOR *second = &D_8009861C;
+    VECTOR *selected;

     if ((s32)(((u32)(dir->vx * cur->vx) + (u32)(dir->vy * cur->vy) + (u32)(dir->vz * cur->vz)) << 4) >= b) {
@@ -32,9 +35,11 @@
     D_8009857C.m[1][0] = D_8009864C.vy;
     D_8009857C.m[2][0] = D_8009864C.vz;
-    ApplyMatrix(&D_8009857C, &D_800985FC, &D_8009860C);
-    dot1 = (u32)dir->vx * (u32)D_8009860C.vx + (u32)dir->vy * (u32)D_8009860C.vy + (u32)dir->vz * (u32)D_8009860C.vz;
-    ApplyMatrix(&D_8009857C, &D_80098604, &D_8009861C);
-    dot2 = (u32)dir->vx * (u32)D_8009861C.vx + (u32)dir->vy * (u32)D_8009861C.vy + (u32)dir->vz * (u32)D_8009861C.vz;
-    VectorNormalS((s32)dot2 < (s32)dot1 ? &D_8009860C : &D_8009861C, &D_800985FC);
+    ApplyMatrix(&D_8009857C, &D_800985FC, first);
+    dot1 = (u32)dir->vx * (u32)first->vx + (u32)dir->vy * (u32)first->vy + (u32)dir->vz * (u32)first->vz;
+    ApplyMatrix(&D_8009857C, &D_80098604, second);
+    dot2 = (u32)dir->vx * (u32)second->vx + (u32)dir->vy * (u32)second->vy + (u32)dir->vz * (u32)second->vz;
+    selected = first;
+    if ((s32)dot2 >= (s32)dot1) selected = second;
+    VectorNormalS(selected, &D_800985FC);
     *out = D_800985FC;
     return out;
```

### candidate-single-copy

At 800340E8-80034104 the first score lives over ApplyMatrix. At 80034150-5C the first candidate pointer survives as the default and only the losing branch replaces it. Try typed candidate pointer lifetimes and share the eight-byte output copy across the threshold exits.

Linked comparison: 106/5604, 736/696. Normal ELF: 10/184 words, 736/696 B, differs.

```diff
--- BASE/src/main/actor_anim.c
+++ candidate-single-copy/src/main/actor_anim.c
@@ -3,9 +3,10 @@
     u32 dot2;
     s16 hi;
+    VECTOR *first = &D_8009860C;
+    VECTOR *second = &D_8009861C;
+    VECTOR *selected;

-    if ((s32)(((u32)(dir->vx * cur->vx) + (u32)(dir->vy * cur->vy) + (u32)(dir->vz * cur->vz)) << 4) >= b) {
-        *out = *dir;
-        return out;
-    }
+    SVECTOR *result = dir;
+    if ((s32)(((u32)(dir->vx * cur->vx) + (u32)(dir->vy * cur->vy) + (u32)(dir->vz * cur->vz)) << 4) < b) {
     D_8009857C.m[0][2] = cur->vx;
     D_8009857C.m[1][2] = cur->vy;
@@ -32,10 +33,14 @@
     D_8009857C.m[1][0] = D_8009864C.vy;
     D_8009857C.m[2][0] = D_8009864C.vz;
-    ApplyMatrix(&D_8009857C, &D_800985FC, &D_8009860C);
-    dot1 = (u32)dir->vx * (u32)D_8009860C.vx + (u32)dir->vy * (u32)D_8009860C.vy + (u32)dir->vz * (u32)D_8009860C.vz;
-    ApplyMatrix(&D_8009857C, &D_80098604, &D_8009861C);
-    dot2 = (u32)dir->vx * (u32)D_8009861C.vx + (u32)dir->vy * (u32)D_8009861C.vy + (u32)dir->vz * (u32)D_8009861C.vz;
-    VectorNormalS((s32)dot2 < (s32)dot1 ? &D_8009860C : &D_8009861C, &D_800985FC);
-    *out = D_800985FC;
+    ApplyMatrix(&D_8009857C, &D_800985FC, first);
+    dot1 = (u32)dir->vx * (u32)first->vx + (u32)dir->vy * (u32)first->vy + (u32)dir->vz * (u32)first->vz;
+    ApplyMatrix(&D_8009857C, &D_80098604, second);
+    dot2 = (u32)dir->vx * (u32)second->vx + (u32)dir->vy * (u32)second->vy + (u32)dir->vz * (u32)second->vz;
+    selected = first;
+    if ((s32)dot2 >= (s32)dot1) selected = second;
+    VectorNormalS(selected, &D_800985FC);
+    result = &D_800985FC;
+    }
+    *out = *result;
     return out;
 }
```

### single-copy

At 800340E8-80034104 the first score lives over ApplyMatrix. At 80034150-5C the first candidate pointer survives as the default and only the losing branch replaces it. Try typed candidate pointer lifetimes and share the eight-byte output copy across the threshold exits.

Linked comparison: 118/5237, 736/696. Normal ELF: 6/184 words, 736/696 B, differs.

```diff
--- BASE/src/main/actor_anim.c
+++ single-copy/src/main/actor_anim.c
@@ -4,8 +4,6 @@
     s16 hi;

-    if ((s32)(((u32)(dir->vx * cur->vx) + (u32)(dir->vy * cur->vy) + (u32)(dir->vz * cur->vz)) << 4) >= b) {
-        *out = *dir;
-        return out;
-    }
+    SVECTOR *result = dir;
+    if ((s32)(((u32)(dir->vx * cur->vx) + (u32)(dir->vy * cur->vy) + (u32)(dir->vz * cur->vz)) << 4) < b) {
     D_8009857C.m[0][2] = cur->vx;
     D_8009857C.m[1][2] = cur->vy;
@@ -37,5 +35,7 @@
     dot2 = (u32)dir->vx * (u32)D_8009861C.vx + (u32)dir->vy * (u32)D_8009861C.vy + (u32)dir->vz * (u32)D_8009861C.vz;
     VectorNormalS((s32)dot2 < (s32)dot1 ? &D_8009860C : &D_8009861C, &D_800985FC);
-    *out = D_800985FC;
+    result = &D_800985FC;
+    }
+    *out = *result;
     return out;
 }
```

## Stage_fade_step

### cursor

At 508 the reference retains the +44 rate pointer in a0 and at 558 places the default level in a2. Test per-arm level lifetime, direct input-relative rate address with unsigned halfword addition, and a common colour exit.

Linked comparison: 99/1330, 1308/1296. Normal ELF: 127/327 words, 1308/1296 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ cursor/src/main/game_80043F34.c
@@ -1,5 +1,5 @@
 void Stage_fade_step(u8 *rec) {
     StgInitRec *fx = (StgInitRec *)rec;
-    s16 *fade_rates = (s16 *)((u8 *)fx + 0x44); /* PS1-layout: f44, then f46 */
+    s16 *fade_rates = (s16 *)(rec + 0x44); /* PS1-layout: f44, then f46 */
     s32 level, intensity_nibble;

@@ -7,5 +7,5 @@
     case 0:
     default:
-        fade_rates[0] += fade_rates[1];
+        *fade_rates = (s16)((u16)fade_rates[1] + (u16)*fade_rates);
         fx->f38.w += fade_rates[0];
         level = 0x80;
@@ -29,5 +29,5 @@
         break;
     case 1:
-        fade_rates[0] += fade_rates[1];
+        *fade_rates = (s16)((u16)fade_rates[1] + (u16)*fade_rates);
         fx->f38.w += fade_rates[0];
         if (fx->f38.w <= 0) {
@@ -49,5 +49,5 @@
         break;
     case 2:
-        fade_rates[0] += fade_rates[1];
+        *fade_rates = (s16)((u16)fade_rates[1] + (u16)*fade_rates);
         fx->f38.w += fade_rates[0];
         if (fade_rates[0] <= 0) {
@@ -66,5 +66,5 @@
         break;
     case 4:
-        fade_rates[0] += fade_rates[1];
+        *fade_rates = (s16)((u16)fade_rates[1] + (u16)*fade_rates);
         fx->f38.w += fade_rates[0];
         level = 0x80;
@@ -84,5 +84,5 @@
         break;
     case 5:
-        fade_rates[0] += fade_rates[1];
+        *fade_rates = (s16)((u16)fade_rates[1] + (u16)*fade_rates);
         fx->f38.w += fade_rates[0];
         if (fade_rates[0] < 0x82) {
@@ -97,5 +97,5 @@
         break;
     case 6:
-        fade_rates[0] += fade_rates[1];
+        *fade_rates = (s16)((u16)fade_rates[1] + (u16)*fade_rates);
         fx->f38.w += fade_rates[0];
         if (fx->f38.w > 0x800) {
```

### scope

At 508 the reference retains the +44 rate pointer in a0 and at 558 places the default level in a2. Test per-arm level lifetime, direct input-relative rate address with unsigned halfword addition, and a common colour exit.

Linked comparison: 61/1610, 1316/1296. Normal ELF: 149/329 words, 1316/1296 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ scope/src/main/game_80043F34.c
@@ -2,9 +2,10 @@
     StgInitRec *fx = (StgInitRec *)rec;
     s16 *fade_rates = (s16 *)((u8 *)fx + 0x44); /* PS1-layout: f44, then f46 */
-    s32 level, intensity_nibble;
+    s32 intensity_nibble;

     switch (fx->f03 & 0xF) {
     case 0:
-    default:
+    default: {
+        s32 level;
         fade_rates[0] += fade_rates[1];
         fx->f38.w += fade_rates[0];
@@ -28,5 +29,7 @@
         fx->f40 = Stg_fx_color(level);
         break;
-    case 1:
+    }
+    case 1: {
+        s32 level;
         fade_rates[0] += fade_rates[1];
         fx->f38.w += fade_rates[0];
@@ -48,5 +51,7 @@
         fx->f40 = Stg_fx_color(level);
         break;
-    case 2:
+    }
+    case 2: {
+        s32 level;
         fade_rates[0] += fade_rates[1];
         fx->f38.w += fade_rates[0];
@@ -65,5 +70,7 @@
         fx->f40 = Stg_fx_color(level);
         break;
-    case 4:
+    }
+    case 4: {
+        s32 level;
         fade_rates[0] += fade_rates[1];
         fx->f38.w += fade_rates[0];
@@ -83,4 +90,5 @@
         fx->f40 = Stg_fx_color(level);
         break;
+    }
     case 5:
         fade_rates[0] += fade_rates[1];
@@ -96,5 +104,6 @@
         fx->f40 = ((u32)intensity_nibble << 12) | (0x02000000 | ((u32)intensity_nibble << 4)) | ((u32)intensity_nibble << 20);
         break;
-    case 6:
+    case 6: {
+        s32 level;
         fade_rates[0] += fade_rates[1];
         fx->f38.w += fade_rates[0];
@@ -112,4 +121,5 @@
         break;
     }
+    }
     Stg_fx_matrix(fx);
 }
```

### scope-cursor

At 508 the reference retains the +44 rate pointer in a0 and at 558 places the default level in a2. Test per-arm level lifetime, direct input-relative rate address with unsigned halfword addition, and a common colour exit.

Linked comparison: 73/1670, 1316/1296. Normal ELF: 143/329 words, 1316/1296 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ scope-cursor/src/main/game_80043F34.c
@@ -1,11 +1,12 @@
 void Stage_fade_step(u8 *rec) {
     StgInitRec *fx = (StgInitRec *)rec;
-    s16 *fade_rates = (s16 *)((u8 *)fx + 0x44); /* PS1-layout: f44, then f46 */
-    s32 level, intensity_nibble;
+    s16 *fade_rates = (s16 *)(rec + 0x44); /* PS1-layout: f44, then f46 */
+    s32 intensity_nibble;

     switch (fx->f03 & 0xF) {
     case 0:
-    default:
-        fade_rates[0] += fade_rates[1];
+    default: {
+        s32 level;
+        *fade_rates = (s16)((u16)fade_rates[1] + (u16)*fade_rates);
         fx->f38.w += fade_rates[0];
         level = 0x80;
@@ -28,6 +29,8 @@
         fx->f40 = Stg_fx_color(level);
         break;
-    case 1:
-        fade_rates[0] += fade_rates[1];
+    }
+    case 1: {
+        s32 level;
+        *fade_rates = (s16)((u16)fade_rates[1] + (u16)*fade_rates);
         fx->f38.w += fade_rates[0];
         if (fx->f38.w <= 0) {
@@ -48,6 +51,8 @@
         fx->f40 = Stg_fx_color(level);
         break;
-    case 2:
-        fade_rates[0] += fade_rates[1];
+    }
+    case 2: {
+        s32 level;
+        *fade_rates = (s16)((u16)fade_rates[1] + (u16)*fade_rates);
         fx->f38.w += fade_rates[0];
         if (fade_rates[0] <= 0) {
@@ -65,6 +70,8 @@
         fx->f40 = Stg_fx_color(level);
         break;
-    case 4:
-        fade_rates[0] += fade_rates[1];
+    }
+    case 4: {
+        s32 level;
+        *fade_rates = (s16)((u16)fade_rates[1] + (u16)*fade_rates);
         fx->f38.w += fade_rates[0];
         level = 0x80;
@@ -83,6 +90,7 @@
         fx->f40 = Stg_fx_color(level);
         break;
+    }
     case 5:
-        fade_rates[0] += fade_rates[1];
+        *fade_rates = (s16)((u16)fade_rates[1] + (u16)*fade_rates);
         fx->f38.w += fade_rates[0];
         if (fade_rates[0] < 0x82) {
@@ -96,6 +104,7 @@
         fx->f40 = ((u32)intensity_nibble << 12) | (0x02000000 | ((u32)intensity_nibble << 4)) | ((u32)intensity_nibble << 20);
         break;
-    case 6:
-        fade_rates[0] += fade_rates[1];
+    case 6: {
+        s32 level;
+        *fade_rates = (s16)((u16)fade_rates[1] + (u16)*fade_rates);
         fx->f38.w += fade_rates[0];
         if (fx->f38.w > 0x800) {
@@ -112,4 +121,5 @@
         break;
     }
+    }
     Stg_fx_matrix(fx);
 }
```

### shared-colour

At 508 the reference retains the +44 rate pointer in a0 and at 558 places the default level in a2. Test per-arm level lifetime, direct input-relative rate address with unsigned halfword addition, and a common colour exit.

Linked comparison: 128/4705, 1224/1296. Normal ELF: 60/324 words, 1224/1296 B, differs.

```diff
--- BASE/src/main/game_80043F34.c
+++ shared-colour/src/main/game_80043F34.c
@@ -26,6 +26,5 @@
             level = 0;
         }
-        fx->f40 = Stg_fx_color(level);
-        break;
+        goto colour;
     case 1:
         fade_rates[0] += fade_rates[1];
@@ -46,6 +45,5 @@
             level = 0;
         }
-        fx->f40 = Stg_fx_color(level);
-        break;
+        goto colour;
     case 2:
         fade_rates[0] += fade_rates[1];
@@ -63,6 +61,5 @@
             level = 0x80;
         }
-        fx->f40 = Stg_fx_color(level);
-        break;
+        goto colour;
     case 4:
         fade_rates[0] += fade_rates[1];
@@ -81,6 +78,5 @@
             }
         }
-        fx->f40 = Stg_fx_color(level);
-        break;
+        goto colour;
     case 5:
         fade_rates[0] += fade_rates[1];
@@ -112,4 +108,8 @@
         break;
     }
+    goto matrix;
+colour:
+    fx->f40 = Stg_fx_color(level);
+matrix:
     Stg_fx_matrix(fx);
 }
```

## Pool_reset_actor_pools

### index-advance

At 0x17b4 the target initializes the pool class before clearing player memory. At 0x19f4-0x1a10 class, slot index and byte displacement are separate. Advance the class through all seven pool types and test a separate byte induction variable with the declared record stride.

Linked comparison: 131/6415, 592/680. Normal ELF: 4/170 words, 592/680 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ index-advance/src/main/game_8002D004.c
@@ -1,4 +1,5 @@
 void Pool_reset_actor_pools(s32 with_players) {
     u32 i;
+    u32 kind = 0;
     if (with_players != 0) {
         PL_WORK *players = (PL_WORK *)D_800B51B0;
@@ -6,5 +7,5 @@
         for (i = 0; i < 0x2; i++) {
             /* Byte +1 is the player slot index, within PL_WORK.pad01. */
-            players[i].pad01[0] = i;
+            players[i].pad01[0] = kind | i;
         }
     }
@@ -12,24 +13,28 @@
     Pool_child_effect_in_use[0] = 0;
     D_80098A60 = 0;
-    for (i = 0; i < 0x10; i++) {
-        ((PoolSlot10C *)Pool_child_effect_records)[i].slot = 0x10 | i;
+    kind += 0x10;
+    for (i = 0; i < 0x10; ++i) {
+        ((PoolSlot10C *)Pool_child_effect_records)[i].slot = kind | i;
     }
     Memory_range_zero(D_8009F108, D_8009F108 + 0x3BFC);
     Pool_class20_in_use[0] = 0;
     D_8009880C = 0;
-    for (i = 0; i < 0x10; i++) {
-        ((PoolSlot3C0 *)D_8009F108)[i].slot = 0x20 | i;
+    kind += 0x10;
+    for (i = 0; i < 0x10; ++i) {
+        ((PoolSlot3C0 *)D_8009F108)[i].slot = kind | i;
     }
     Memory_range_zero(Pool_class40_records, Pool_class40_records + 0x168C);
     Pool_class40_in_use[0] = 0;
     D_80098B64 = 0;
-    for (i = 0; i < 0x4; i++) {
-        ((PoolSlot5A4 *)Pool_class40_records)[i].slot = 0x40 | i;
+    kind += 0x20;
+    for (i = 0; i < 0x4; ++i) {
+        ((PoolSlot5A4 *)Pool_class40_records)[i].slot = kind | i;
     }
     Memory_range_zero(Pool_class60_records, Pool_class60_records + 0x217C);
     Pool_class60_in_use[0] = 0;
     D_80098808 = 0;
-    for (i = 0; i < 0x20; i++) {
-        ((PoolSlot10C *)Pool_class60_records)[i].slot = 0x60 | i;
+    kind += 0x20;
+    for (i = 0; i < 0x20; ++i) {
+        ((PoolSlot10C *)Pool_class60_records)[i].slot = kind | i;
     }
     Memory_range_zero(Pool_class80_records, Pool_class80_records + 0x11FC);
@@ -38,18 +43,21 @@
     D_800988C8[0] = 0;
     D_800988CC = 0;
-    for (i = 0; i < 0x40; i++) {
-        ((PoolSlot48 *)Pool_class80_records)[i].slot = 0x80 | i;
+    kind += 0x20;
+    for (i = 0; i < 0x40; ++i) {
+        ((PoolSlot48 *)Pool_class80_records)[i].slot = kind | i;
     }
     Memory_range_zero(Pool_classC0_records, Pool_classC0_records + 0x23C);
     Pool_classC0_in_use[0] = 0;
     Pool_classC0_pending = 0;
-    for (i = 0; i < 0x10; i++) {
-        ((PoolSlot24 *)Pool_classC0_records)[i].slot = 0xC0 | i;
+    kind += 0x40;
+    for (i = 0; i < 0x10; ++i) {
+        ((PoolSlot24 *)Pool_classC0_records)[i].slot = kind | i;
     }
     Memory_range_zero(Pool_classE0_records, Pool_classE0_records + 0x9FC);
     Pool_classE0_in_use[0] = 0;
     Pool_classE0_pending = 0;
-    for (i = 0; i < 0x20; i++) {
-        ((PoolSlot50 *)Pool_classE0_records)[i].slot = 0xE0 | i;
+    kind += 0x20;
+    for (i = 0; i < 0x20; ++i) {
+        ((PoolSlot50 *)Pool_classE0_records)[i].slot = kind | i;
     }
     Memory_range_zero(D_800BBA90, D_800BBA90 + 0x264);
```

### offset-advance

At 0x17b4 the target initializes the pool class before clearing player memory. At 0x19f4-0x1a10 class, slot index and byte displacement are separate. Advance the class through all seven pool types and test a separate byte induction variable with the declared record stride.

Linked comparison: 84/3330, 648/680. Normal ELF: 3/170 words, 648/680 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ offset-advance/src/main/game_8002D004.c
@@ -1,4 +1,6 @@
 void Pool_reset_actor_pools(s32 with_players) {
     u32 i;
+    u32 kind = 0;
+    u32 off;
     if (with_players != 0) {
         PL_WORK *players = (PL_WORK *)D_800B51B0;
@@ -6,5 +8,5 @@
         for (i = 0; i < 0x2; i++) {
             /* Byte +1 is the player slot index, within PL_WORK.pad01. */
-            players[i].pad01[0] = i;
+            players[i].pad01[0] = kind | i;
         }
     }
@@ -12,24 +14,28 @@
     Pool_child_effect_in_use[0] = 0;
     D_80098A60 = 0;
-    for (i = 0; i < 0x10; i++) {
-        ((PoolSlot10C *)Pool_child_effect_records)[i].slot = 0x10 | i;
+    kind += 0x10;
+    for (i = 0, off = 0; i < 0x10; ++i, off += sizeof(PoolSlot10C)) {
+        ((PoolSlot10C *)(Pool_child_effect_records + off))->slot = kind | i;
     }
     Memory_range_zero(D_8009F108, D_8009F108 + 0x3BFC);
     Pool_class20_in_use[0] = 0;
     D_8009880C = 0;
-    for (i = 0; i < 0x10; i++) {
-        ((PoolSlot3C0 *)D_8009F108)[i].slot = 0x20 | i;
+    kind += 0x10;
+    for (i = 0, off = 0; i < 0x10; ++i, off += sizeof(PoolSlot3C0)) {
+        ((PoolSlot3C0 *)(D_8009F108 + off))->slot = kind | i;
     }
     Memory_range_zero(Pool_class40_records, Pool_class40_records + 0x168C);
     Pool_class40_in_use[0] = 0;
     D_80098B64 = 0;
-    for (i = 0; i < 0x4; i++) {
-        ((PoolSlot5A4 *)Pool_class40_records)[i].slot = 0x40 | i;
+    kind += 0x20;
+    for (i = 0, off = 0; i < 0x4; ++i, off += sizeof(PoolSlot5A4)) {
+        ((PoolSlot5A4 *)(Pool_class40_records + off))->slot = kind | i;
     }
     Memory_range_zero(Pool_class60_records, Pool_class60_records + 0x217C);
     Pool_class60_in_use[0] = 0;
     D_80098808 = 0;
-    for (i = 0; i < 0x20; i++) {
-        ((PoolSlot10C *)Pool_class60_records)[i].slot = 0x60 | i;
+    kind += 0x20;
+    for (i = 0, off = 0; i < 0x20; ++i, off += sizeof(PoolSlot10C)) {
+        ((PoolSlot10C *)(Pool_class60_records + off))->slot = kind | i;
     }
     Memory_range_zero(Pool_class80_records, Pool_class80_records + 0x11FC);
@@ -38,18 +44,21 @@
     D_800988C8[0] = 0;
     D_800988CC = 0;
-    for (i = 0; i < 0x40; i++) {
-        ((PoolSlot48 *)Pool_class80_records)[i].slot = 0x80 | i;
+    kind += 0x20;
+    for (i = 0, off = 0; i < 0x40; ++i, off += sizeof(PoolSlot48)) {
+        ((PoolSlot48 *)(Pool_class80_records + off))->slot = kind | i;
     }
     Memory_range_zero(Pool_classC0_records, Pool_classC0_records + 0x23C);
     Pool_classC0_in_use[0] = 0;
     Pool_classC0_pending = 0;
-    for (i = 0; i < 0x10; i++) {
-        ((PoolSlot24 *)Pool_classC0_records)[i].slot = 0xC0 | i;
+    kind += 0x40;
+    for (i = 0, off = 0; i < 0x10; ++i, off += sizeof(PoolSlot24)) {
+        ((PoolSlot24 *)(Pool_classC0_records + off))->slot = kind | i;
     }
     Memory_range_zero(Pool_classE0_records, Pool_classE0_records + 0x9FC);
     Pool_classE0_in_use[0] = 0;
     Pool_classE0_pending = 0;
-    for (i = 0; i < 0x20; i++) {
-        ((PoolSlot50 *)Pool_classE0_records)[i].slot = 0xE0 | i;
+    kind += 0x20;
+    for (i = 0, off = 0; i < 0x20; ++i, off += sizeof(PoolSlot50)) {
+        ((PoolSlot50 *)(Pool_classE0_records + off))->slot = kind | i;
     }
     Memory_range_zero(D_800BBA90, D_800BBA90 + 0x264);
```

### offset-assign

At 0x17b4 the target initializes the pool class before clearing player memory. At 0x19f4-0x1a10 class, slot index and byte displacement are separate. Advance the class through all seven pool types and test a separate byte induction variable with the declared record stride.

Linked comparison: 84/3330, 648/680. Normal ELF: 3/170 words, 648/680 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ offset-assign/src/main/game_8002D004.c
@@ -1,4 +1,6 @@
 void Pool_reset_actor_pools(s32 with_players) {
     u32 i;
+    u32 kind = 0;
+    u32 off;
     if (with_players != 0) {
         PL_WORK *players = (PL_WORK *)D_800B51B0;
@@ -6,5 +8,5 @@
         for (i = 0; i < 0x2; i++) {
             /* Byte +1 is the player slot index, within PL_WORK.pad01. */
-            players[i].pad01[0] = i;
+            players[i].pad01[0] = kind | i;
         }
     }
@@ -12,24 +14,28 @@
     Pool_child_effect_in_use[0] = 0;
     D_80098A60 = 0;
-    for (i = 0; i < 0x10; i++) {
-        ((PoolSlot10C *)Pool_child_effect_records)[i].slot = 0x10 | i;
+    kind = 0x10;
+    for (i = 0, off = 0; i < 0x10; ++i, off += sizeof(PoolSlot10C)) {
+        ((PoolSlot10C *)(Pool_child_effect_records + off))->slot = kind | i;
     }
     Memory_range_zero(D_8009F108, D_8009F108 + 0x3BFC);
     Pool_class20_in_use[0] = 0;
     D_8009880C = 0;
-    for (i = 0; i < 0x10; i++) {
-        ((PoolSlot3C0 *)D_8009F108)[i].slot = 0x20 | i;
+    kind = 0x20;
+    for (i = 0, off = 0; i < 0x10; ++i, off += sizeof(PoolSlot3C0)) {
+        ((PoolSlot3C0 *)(D_8009F108 + off))->slot = kind | i;
     }
     Memory_range_zero(Pool_class40_records, Pool_class40_records + 0x168C);
     Pool_class40_in_use[0] = 0;
     D_80098B64 = 0;
-    for (i = 0; i < 0x4; i++) {
-        ((PoolSlot5A4 *)Pool_class40_records)[i].slot = 0x40 | i;
+    kind = 0x40;
+    for (i = 0, off = 0; i < 0x4; ++i, off += sizeof(PoolSlot5A4)) {
+        ((PoolSlot5A4 *)(Pool_class40_records + off))->slot = kind | i;
     }
     Memory_range_zero(Pool_class60_records, Pool_class60_records + 0x217C);
     Pool_class60_in_use[0] = 0;
     D_80098808 = 0;
-    for (i = 0; i < 0x20; i++) {
-        ((PoolSlot10C *)Pool_class60_records)[i].slot = 0x60 | i;
+    kind = 0x60;
+    for (i = 0, off = 0; i < 0x20; ++i, off += sizeof(PoolSlot10C)) {
+        ((PoolSlot10C *)(Pool_class60_records + off))->slot = kind | i;
     }
     Memory_range_zero(Pool_class80_records, Pool_class80_records + 0x11FC);
@@ -38,18 +44,21 @@
     D_800988C8[0] = 0;
     D_800988CC = 0;
-    for (i = 0; i < 0x40; i++) {
-        ((PoolSlot48 *)Pool_class80_records)[i].slot = 0x80 | i;
+    kind = 0x80;
+    for (i = 0, off = 0; i < 0x40; ++i, off += sizeof(PoolSlot48)) {
+        ((PoolSlot48 *)(Pool_class80_records + off))->slot = kind | i;
     }
     Memory_range_zero(Pool_classC0_records, Pool_classC0_records + 0x23C);
     Pool_classC0_in_use[0] = 0;
     Pool_classC0_pending = 0;
-    for (i = 0; i < 0x10; i++) {
-        ((PoolSlot24 *)Pool_classC0_records)[i].slot = 0xC0 | i;
+    kind = 0xC0;
+    for (i = 0, off = 0; i < 0x10; ++i, off += sizeof(PoolSlot24)) {
+        ((PoolSlot24 *)(Pool_classC0_records + off))->slot = kind | i;
     }
     Memory_range_zero(Pool_classE0_records, Pool_classE0_records + 0x9FC);
     Pool_classE0_in_use[0] = 0;
     Pool_classE0_pending = 0;
-    for (i = 0; i < 0x20; i++) {
-        ((PoolSlot50 *)Pool_classE0_records)[i].slot = 0xE0 | i;
+    kind = 0xE0;
+    for (i = 0, off = 0; i < 0x20; ++i, off += sizeof(PoolSlot50)) {
+        ((PoolSlot50 *)(Pool_classE0_records + off))->slot = kind | i;
     }
     Memory_range_zero(D_800BBA90, D_800BBA90 + 0x264);
```

## Fx_grid_draw

### packet

At 2bc–2d8 the record is spilled during packet setup; use start as the first packet and advance the live primitive pointer immediately. Accumulate the three flag calls into one running sum.

Linked comparison: 140/4379, 1060/1040. Normal ELF: 1/265 words, 1060/1040 B, differs.

```diff
--- BASE/src/main/game_80064060.c
+++ packet/src/main/game_80064060.c
@@ -6,11 +6,10 @@
     u32 n = 0; /* the count or byte a mode tests (kept from the entry before for a mode 9..12 that has none) */

-    prim = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
-    prim[1] = 0xE100000C;
-    PSX_TAG_WORD(prim) = 2 << PSX_TAG_LEN_SHIFT;
-    prim[2] = 0;
-    catPrim(prim, prim + 10);
-    start = prim;
-    prim += 10;
+    start = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    prim = start + 10;
+    start[1] = 0xE100000C;
+    PSX_TAG_WORD(start) = 2 << PSX_TAG_LEN_SHIFT;
+    start[2] = 0;
+    catPrim(start, prim);
     do {
         s32 cell = ent->cellmode & 0xFF;
```

### packet-sum

At 2bc–2d8 the record is spilled during packet setup; use start as the first packet and advance the live primitive pointer immediately. Accumulate the three flag calls into one running sum.

Linked comparison: 183/5705, 1064/1040. Normal ELF: 7/266 words, 1064/1040 B, differs.

```diff
--- BASE/src/main/game_80064060.c
+++ packet-sum/src/main/game_80064060.c
@@ -6,11 +6,10 @@
     u32 n = 0; /* the count or byte a mode tests (kept from the entry before for a mode 9..12 that has none) */

-    prim = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
-    prim[1] = 0xE100000C;
-    PSX_TAG_WORD(prim) = 2 << PSX_TAG_LEN_SHIFT;
-    prim[2] = 0;
-    catPrim(prim, prim + 10);
-    start = prim;
-    prim += 10;
+    start = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    prim = start + 10;
+    start[1] = 0xE100000C;
+    PSX_TAG_WORD(start) = 2 << PSX_TAG_LEN_SHIFT;
+    start[2] = 0;
+    catPrim(start, prim);
     do {
         s32 cell = ent->cellmode & 0xFF;
@@ -24,5 +23,7 @@
         prim[4] = ent->size;
         first = Sce_flag_test(flag);
-        sum = first + Sce_flag_test(flag + 1) + Sce_flag_test(flag + 2);
+        sum = first;
+        sum += Sce_flag_test(flag + 1);
+        sum += Sce_flag_test(flag + 2);
         switch (mode) {
         case 0:
```

### sum

At 2bc–2d8 the record is spilled during packet setup; use start as the first packet and advance the live primitive pointer immediately. Accumulate the three flag calls into one running sum.

Linked comparison: 180/4883, 1064/1040. Normal ELF: 7/266 words, 1064/1040 B, differs.

```diff
--- BASE/src/main/game_80064060.c
+++ sum/src/main/game_80064060.c
@@ -24,5 +24,7 @@
         prim[4] = ent->size;
         first = Sce_flag_test(flag);
-        sum = first + Sce_flag_test(flag + 1) + Sce_flag_test(flag + 2);
+        sum = first;
+        sum += Sce_flag_test(flag + 1);
+        sum += Sce_flag_test(flag + 2);
         switch (mode) {
         case 0:
```

## Effect_draw_queued_squares

Both candidates also expose the fog-table declaration for the single-wrapper compile. A declaration-only control gave 122 / 6907, 824/740 B. Its aggregate constant landed in discarded .sdata.

### explicit-pad

The BASE aggregate clear adds a .sdata constant not mapped by the normal linker script. All xyz fields are assigned before RTPT. Initialize the three spare VZ halfwords explicitly so the GTE operands are fully defined without an aggregate literal.

Linked comparison: 97/4407, 732/740. Normal ELF: 1/185 words, 732/740 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ explicit-pad/src/main/game_8002D004.c
@@ -7,5 +7,9 @@
         u32 radius, sxy0, sxy1, fog;
         u32 *slot;
-        SVECTOR corners[3] = {0};
+        extern u8 Fog_depth_factors[];
+        SVECTOR corners[3];
+        corners[0].pad = 0;
+        corners[1].pad = 0;
+        corners[2].pad = 0;
         gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(8)));
         gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(8)));
```

### pad-at-use

The BASE aggregate clear adds a .sdata constant not mapped by the normal linker script. All xyz fields are assigned before RTPT. Initialize the three spare VZ halfwords explicitly so the GTE operands are fully defined without an aggregate literal.

Linked comparison: 96/4393, 732/740. Normal ELF: 26/185 words, 732/740 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ pad-at-use/src/main/game_8002D004.c
@@ -7,5 +7,7 @@
         u32 radius, sxy0, sxy1, fog;
         u32 *slot;
-        SVECTOR corners[3] = {0};
+        extern u8 Fog_depth_factors[];
+        SVECTOR corners[3];
+
         gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(8)));
         gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(8)));
@@ -27,10 +29,13 @@
         corners[0].vy = (u32)center[1] - radius;
         corners[0].vz = depth;
+        corners[0].pad = 0;
         corners[1].vx = (u32)center[0] + radius;
         corners[1].vy = (u32)center[1] + radius;
         corners[1].vz = depth;
+        corners[1].pad = 0;
         corners[2].vx = center[0];
         corners[2].vy = center[1];
         corners[2].vz = depth;
+        corners[2].pad = 0;
         gte_lwc2(0, corners, 0);
         gte_lwc2(1, corners, 4);
```

## func_8002EE90

### bank

At 20d4, 20f8 and 2364 the reference reuses a saved index through separate passes. Walk the two occupancy words with a bank cursor and share the index across the explicit pool walks.

Linked comparison: 129/3880, 1320/1304. Normal ELF: 85/330 words, 1320/1304 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ bank/src/main/game_8002D004.c
@@ -42,8 +42,9 @@
     if (pool_mask & 0x20) {
         u8 *rec = Pool_class80_records;
-        s32 g, i;
+        s32 *bank;
+        s32 i;

-        for (g = 0; g < 2; g++) {
-            u32 b = Pool_class80_in_use[g]; /* one occupancy word per bank of 32 records */
+        for (bank = Pool_class80_in_use; bank != Pool_class80_in_use + 2; ++bank) {
+            u32 b = *bank; /* one occupancy word per bank of 32 records */

             for (i = 0; i < 0x20; i++, rec += 0x48) {
@@ -60,8 +61,9 @@
     if (pool_mask & 0x40) {
         u8 *rec = Pool_class80_records;
-        s32 g, i;
+        s32 *bank;
+        s32 i;

-        for (g = 0; g < 2; g++) {
-            u32 b = Pool_class80_in_use[g];
+        for (bank = Pool_class80_in_use; bank != Pool_class80_in_use + 2; ++bank) {
+            u32 b = *bank;

             for (i = 0; i < 0x20; i++, rec += 0x48) {
```

### shared

At 20d4, 20f8 and 2364 the reference reuses a saved index through separate passes. Walk the two occupancy words with a bank cursor and share the index across the explicit pool walks.

Linked comparison: 113/1158, 1304/1304. Normal ELF: 210/326 words, 1304/1304 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ shared/src/main/game_8002D004.c
@@ -1,3 +1,4 @@
 void func_8002EE90(s32 pool_mask, s32 flags) {
+    s32 i;
     if (pool_mask & 1) {
         POOL_STEP(D_800B51B0, 2, 0x5F4, Pool_player_in_use[0], {
@@ -27,5 +28,5 @@
         u8 *rec = Pool_class60_records;
         u32 b = Pool_class60_in_use[0];
-        s32 i;
+

         for (i = 0; i < 0x20; i++, rec += 0x10C) {
@@ -42,5 +43,5 @@
     if (pool_mask & 0x20) {
         u8 *rec = Pool_class80_records;
-        s32 g, i;
+        s32 g;

         for (g = 0; g < 2; g++) {
@@ -60,5 +61,5 @@
     if (pool_mask & 0x40) {
         u8 *rec = Pool_class80_records;
-        s32 g, i;
+        s32 g;

         for (g = 0; g < 2; g++) {
@@ -87,5 +88,5 @@
     if (pool_mask & 0x200) {
         u8 *rec = D_800BBA90;
-        s32 i;
+

         for (i = 0; i < 0xB; i++, rec += 0x38) {
```

### shared-bank

At 20d4, 20f8 and 2364 the reference reuses a saved index through separate passes. Walk the two occupancy words with a bank cursor and share the index across the explicit pool walks.

Linked comparison: 128/3885, 1320/1304. Normal ELF: 79/330 words, 1320/1304 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ shared-bank/src/main/game_8002D004.c
@@ -1,3 +1,4 @@
 void func_8002EE90(s32 pool_mask, s32 flags) {
+    s32 i;
     if (pool_mask & 1) {
         POOL_STEP(D_800B51B0, 2, 0x5F4, Pool_player_in_use[0], {
@@ -27,5 +28,5 @@
         u8 *rec = Pool_class60_records;
         u32 b = Pool_class60_in_use[0];
-        s32 i;
+

         for (i = 0; i < 0x20; i++, rec += 0x10C) {
@@ -42,8 +43,9 @@
     if (pool_mask & 0x20) {
         u8 *rec = Pool_class80_records;
-        s32 g, i;
+        s32 *bank;

-        for (g = 0; g < 2; g++) {
-            u32 b = Pool_class80_in_use[g]; /* one occupancy word per bank of 32 records */
+
+        for (bank = Pool_class80_in_use; bank != Pool_class80_in_use + 2; ++bank) {
+            u32 b = *bank; /* one occupancy word per bank of 32 records */

             for (i = 0; i < 0x20; i++, rec += 0x48) {
@@ -60,8 +62,9 @@
     if (pool_mask & 0x40) {
         u8 *rec = Pool_class80_records;
-        s32 g, i;
+        s32 *bank;

-        for (g = 0; g < 2; g++) {
-            u32 b = Pool_class80_in_use[g];
+
+        for (bank = Pool_class80_in_use; bank != Pool_class80_in_use + 2; ++bank) {
+            u32 b = *bank;

             for (i = 0; i < 0x20; i++, rec += 0x48) {
@@ -87,5 +90,5 @@
     if (pool_mask & 0x200) {
         u8 *rec = D_800BBA90;
-        s32 i;
+

         for (i = 0; i < 0xB; i++, rec += 0x38) {
```

## Load_screen_spin_step

### buffer-corner

At 0x1048 one word installs the computed colour and command. Use the registered four-byte word setter, then move the corner-row increment to the loop edge or take the buffer index before the phase read at 0xf24.

Linked comparison: 129/4485, 800/796. Normal ELF: 5/200 words, 800/796 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ buffer-corner/src/main/game_80017618.c
@@ -2,4 +2,5 @@
     POLY_FT4 *quad;
     s32 step;
+    u32 buffer;
     s32 pic;
     u32 col;
@@ -9,7 +10,8 @@

     corner = (u8 (*)[4])&D_8008214C[18]; /* PS1-layout: the corner table right after the 18 points */
+    buffer = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
     step = Fade_ctl_counter;
     D_80098810 = 0;
-    quad = D_80098E70[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))];
+    quad = D_80098E70[buffer];
     pic = Fade_ctl_substep;
     if ((step & 3) == 0) {
@@ -24,20 +26,17 @@
         Load_screen_transform_points(0xA0, 0x78, step * 32, step * 200 + 0x100);
     }
-    for (i = 0; i < 10; i++, quad++) {
+    for (i = 0; i < 10; i++, quad++, corner++) {
         setlen(quad, 9);
-        quad->r0 = col;
-        quad->g0 = col >> 8;
-        quad->b0 = col >> 16;
-        quad->code = col >> 24;
+        PS1_SET_BYTE_QUAD_WORD(quad->r0, quad->g0, quad->b0, quad->code, col);
         quad->tpage = (quad->tpage & 0x7F) | page;
         quad->clut = GetClut(0, 0x1F0);
-        quad->x0 = D_80099190[corner[i][0]].x;
-        quad->y0 = D_80099190[corner[i][0]].y;
-        quad->x1 = D_80099190[corner[i][1]].x;
-        quad->y1 = D_80099190[corner[i][1]].y;
-        quad->x2 = D_80099190[corner[i][2]].x;
-        quad->y2 = D_80099190[corner[i][2]].y;
-        quad->x3 = D_80099190[corner[i][3]].x;
-        quad->y3 = D_80099190[corner[i][3]].y;
+        quad->x0 = D_80099190[(*corner)[0]].x;
+        quad->y0 = D_80099190[(*corner)[0]].y;
+        quad->x1 = D_80099190[(*corner)[1]].x;
+        quad->y1 = D_80099190[(*corner)[1]].y;
+        quad->x2 = D_80099190[(*corner)[2]].x;
+        quad->y2 = D_80099190[(*corner)[2]].y;
+        quad->x3 = D_80099190[(*corner)[3]].x;
+        quad->y3 = D_80099190[(*corner)[3]].y;
         addPrim(&PS1_P(ShadeDB, D_80098934[0])->ot2, quad);
     }
```

### buffer-first

At 0x1048 one word installs the computed colour and command. Use the registered four-byte word setter, then move the corner-row increment to the loop edge or take the buffer index before the phase read at 0xf24.

Linked comparison: 145/6228, 788/796. Normal ELF: 2/199 words, 788/796 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ buffer-first/src/main/game_80017618.c
@@ -2,4 +2,5 @@
     POLY_FT4 *quad;
     s32 step;
+    u32 buffer;
     s32 pic;
     u32 col;
@@ -9,7 +10,8 @@

     corner = (u8 (*)[4])&D_8008214C[18]; /* PS1-layout: the corner table right after the 18 points */
+    buffer = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
     step = Fade_ctl_counter;
     D_80098810 = 0;
-    quad = D_80098E70[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))];
+    quad = D_80098E70[buffer];
     pic = Fade_ctl_substep;
     if ((step & 3) == 0) {
@@ -26,8 +28,5 @@
     for (i = 0; i < 10; i++, quad++) {
         setlen(quad, 9);
-        quad->r0 = col;
-        quad->g0 = col >> 8;
-        quad->b0 = col >> 16;
-        quad->code = col >> 24;
+        PS1_SET_BYTE_QUAD_WORD(quad->r0, quad->g0, quad->b0, quad->code, col);
         quad->tpage = (quad->tpage & 0x7F) | page;
         quad->clut = GetClut(0, 0x1F0);
```

### colour-word

At 0x1048 one word installs the computed colour and command. Use the registered four-byte word setter, then move the corner-row increment to the loop edge or take the buffer index before the phase read at 0xf24.

Linked comparison: 145/6228, 788/796. Normal ELF: 2/199 words, 788/796 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ colour-word/src/main/game_80017618.c
@@ -26,8 +26,5 @@
     for (i = 0; i < 10; i++, quad++) {
         setlen(quad, 9);
-        quad->r0 = col;
-        quad->g0 = col >> 8;
-        quad->b0 = col >> 16;
-        quad->code = col >> 24;
+        PS1_SET_BYTE_QUAD_WORD(quad->r0, quad->g0, quad->b0, quad->code, col);
         quad->tpage = (quad->tpage & 0x7F) | page;
         quad->clut = GetClut(0, 0x1F0);
```

### corner-cursor

At 0x1048 one word installs the computed colour and command. Use the registered four-byte word setter, then move the corner-row increment to the loop edge or take the buffer index before the phase read at 0xf24.

Linked comparison: 129/4485, 800/796. Normal ELF: 5/200 words, 800/796 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ corner-cursor/src/main/game_80017618.c
@@ -24,20 +24,17 @@
         Load_screen_transform_points(0xA0, 0x78, step * 32, step * 200 + 0x100);
     }
-    for (i = 0; i < 10; i++, quad++) {
+    for (i = 0; i < 10; i++, quad++, corner++) {
         setlen(quad, 9);
-        quad->r0 = col;
-        quad->g0 = col >> 8;
-        quad->b0 = col >> 16;
-        quad->code = col >> 24;
+        PS1_SET_BYTE_QUAD_WORD(quad->r0, quad->g0, quad->b0, quad->code, col);
         quad->tpage = (quad->tpage & 0x7F) | page;
         quad->clut = GetClut(0, 0x1F0);
-        quad->x0 = D_80099190[corner[i][0]].x;
-        quad->y0 = D_80099190[corner[i][0]].y;
-        quad->x1 = D_80099190[corner[i][1]].x;
-        quad->y1 = D_80099190[corner[i][1]].y;
-        quad->x2 = D_80099190[corner[i][2]].x;
-        quad->y2 = D_80099190[corner[i][2]].y;
-        quad->x3 = D_80099190[corner[i][3]].x;
-        quad->y3 = D_80099190[corner[i][3]].y;
+        quad->x0 = D_80099190[(*corner)[0]].x;
+        quad->y0 = D_80099190[(*corner)[0]].y;
+        quad->x1 = D_80099190[(*corner)[1]].x;
+        quad->y1 = D_80099190[(*corner)[1]].y;
+        quad->x2 = D_80099190[(*corner)[2]].x;
+        quad->y2 = D_80099190[(*corner)[2]].y;
+        quad->x3 = D_80099190[(*corner)[3]].x;
+        quad->y3 = D_80099190[(*corner)[3]].y;
         addPrim(&PS1_P(ShadeDB, D_80098934[0])->ot2, quad);
     }
```

## Load_screen_close_ring

### counted-cursor

At 0x1670 to 0x1694 the packet address stays live through five stores and the cursor advances in the branch delay slot. Use the typed packet writes from the same-file band initializer and place the address advance on the loop edge.

Linked comparison: 137/2735, 1624/1624. Normal ELF: 175/406 words, 1624/1624 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ counted-cursor/src/main/game_80017618.c
@@ -16,13 +16,12 @@
         }
         for (k = 0; k < 2; k++) {
-            for (i = 0; i < 32; i++) {
-                q = &D_800991D8[k][i];
+            for (i = 0, q = D_800991D8[k]; i < 32; ++i, ++q) {

                 /* no link, 8 words; command 0x3A, inner colours 0, outer white */
-                ((u32 *)q)[0] = 0x08000000;
-                ((u32 *)q)[1] = 0x3A000000;
-                ((u32 *)q)[3] = 0;
-                ((u32 *)q)[5] = RING_WHITE;
-                ((u32 *)q)[7] = RING_WHITE;
+                setTagLen(&q->tag, 8u);
+                PS1_SET_BYTE_QUAD(q->r0, q->g0, q->b0, q->code, 0, 0, 0, 0x3A);
+                PS1_SET_BYTE_QUAD(q->r1, q->g1, q->b1, q->pad0, 0, 0, 0, 0);
+                PS1_SET_BYTE_QUAD(q->r2, q->g2, q->b2, q->pad1, 0xFF, 0xFF, 0xFF, 0);
+                PS1_SET_BYTE_QUAD(q->r3, q->g3, q->b3, q->pad2, 0xFF, 0xFF, 0xFF, 0);
             }
             SetDrawMode(&D_80098160[k], 1, 1, 0x140, NULL);
```

### packet-cursor

At 0x1670 to 0x1694 the packet address stays live through five stores and the cursor advances in the branch delay slot. Use the typed packet writes from the same-file band initializer and place the address advance on the loop edge.

Linked comparison: 199/3893, 1648/1624. Normal ELF: 6/412 words, 1648/1624 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ packet-cursor/src/main/game_80017618.c
@@ -16,13 +16,12 @@
         }
         for (k = 0; k < 2; k++) {
-            for (i = 0; i < 32; i++) {
-                q = &D_800991D8[k][i];
+            for (q = D_800991D8[k]; q != D_800991D8[k] + 32; ++q) {

                 /* no link, 8 words; command 0x3A, inner colours 0, outer white */
-                ((u32 *)q)[0] = 0x08000000;
-                ((u32 *)q)[1] = 0x3A000000;
-                ((u32 *)q)[3] = 0;
-                ((u32 *)q)[5] = RING_WHITE;
-                ((u32 *)q)[7] = RING_WHITE;
+                setTagLen(&q->tag, 8u);
+                PS1_SET_BYTE_QUAD(q->r0, q->g0, q->b0, q->code, 0, 0, 0, 0x3A);
+                PS1_SET_BYTE_QUAD(q->r1, q->g1, q->b1, q->pad0, 0, 0, 0, 0);
+                PS1_SET_BYTE_QUAD(q->r2, q->g2, q->b2, q->pad1, 0xFF, 0xFF, 0xFF, 0);
+                PS1_SET_BYTE_QUAD(q->r3, q->g3, q->b3, q->pad2, 0xFF, 0xFF, 0xFF, 0);
             }
             SetDrawMode(&D_80098160[k], 1, 1, 0x140, NULL);
```

### typed-stores

At 0x1670 to 0x1694 the packet address stays live through five stores and the cursor advances in the branch delay slot. Use the typed packet writes from the same-file band initializer and place the address advance on the loop edge.

Linked comparison: 135/2270, 1620/1624. Normal ELF: 150/406 words, 1620/1624 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ typed-stores/src/main/game_80017618.c
@@ -20,9 +20,9 @@

                 /* no link, 8 words; command 0x3A, inner colours 0, outer white */
-                ((u32 *)q)[0] = 0x08000000;
-                ((u32 *)q)[1] = 0x3A000000;
-                ((u32 *)q)[3] = 0;
-                ((u32 *)q)[5] = RING_WHITE;
-                ((u32 *)q)[7] = RING_WHITE;
+                setTagLen(&q->tag, 8u);
+                PS1_SET_BYTE_QUAD(q->r0, q->g0, q->b0, q->code, 0, 0, 0, 0x3A);
+                PS1_SET_BYTE_QUAD(q->r1, q->g1, q->b1, q->pad0, 0, 0, 0, 0);
+                PS1_SET_BYTE_QUAD(q->r2, q->g2, q->b2, q->pad1, 0xFF, 0xFF, 0xFF, 0);
+                PS1_SET_BYTE_QUAD(q->r3, q->g3, q->b3, q->pad2, 0xFF, 0xFF, 0xFF, 0);
             }
             SetDrawMode(&D_80098160[k], 1, 1, 0x140, NULL);
```

## Nearobj_pick_screen_centre

### late

At 9b0–9d4 a player index and a pointer survive projection. Address player fields through the existing parallel flag walker and initialize the pointer after the projector call.

Linked comparison: 160/7106, 1416/1444. Normal ELF: 35/361 words, 1416/1444 B, differs.

```diff
--- BASE/src/main/game_8003450C.c
+++ late/src/main/game_8003450C.c
@@ -1,5 +1,5 @@
 void Nearobj_pick_screen_centre(void) {
     u32 i = 0;
-    PL_WORK *fl = (PL_WORK *)D_800B51B0; /* the record whose flag byte f174 is read: the loop's second walker, as in the asm */
+    PL_WORK *fl; /* the record whose flag byte f174 is read: the loop's second walker, as in the asm */
     u32 n;
     s32 mode = 0;
@@ -15,4 +15,5 @@
         mode = D_800B56E8[0];
     }
+    fl = (PL_WORK *)D_800B51B0;
     do {
         if (((PL_WORK *)D_800B51B0)[i].f00 & 1) { /* PS1-layout: Player_work's record i (i is 0) */
```

### late-walker

At 9b0–9d4 a player index and a pointer survive projection. Address player fields through the existing parallel flag walker and initialize the pointer after the projector call.

Linked comparison: 162/7020, 1384/1444. Normal ELF: 19/361 words, 1384/1444 B, differs.

```diff
--- BASE/src/main/game_8003450C.c
+++ late-walker/src/main/game_8003450C.c
@@ -1,5 +1,5 @@
 void Nearobj_pick_screen_centre(void) {
-    u32 i = 0;
-    PL_WORK *fl = (PL_WORK *)D_800B51B0; /* the record whose flag byte f174 is read: the loop's second walker, as in the asm */
+
+    PL_WORK *fl; /* the record whose flag byte f174 is read: the loop's second walker, as in the asm */
     u32 n;
     s32 mode = 0;
@@ -15,6 +15,7 @@
         mode = D_800B56E8[0];
     }
+    fl = (PL_WORK *)D_800B51B0;
     do {
-        if (((PL_WORK *)D_800B51B0)[i].f00 & 1) { /* PS1-layout: Player_work's record i (i is 0) */
+        if ((*fl).f00 & 1) { /* PS1-layout: Player_work's record i (i is 0) */
             bestA = 0x7FFFFFFF;
             bestB = 0x7FFFFFFF;
@@ -28,5 +29,5 @@
                 cls = D_80097D02;
             }
-            gte_ldv0(&((PL_WORK *)D_800B51B0)[i].pos); /* PS1-layout: Player_work's record i (i is 0) */
+            gte_ldv0(&(*fl).pos); /* PS1-layout: Player_work's record i (i is 0) */
             gte_ld_wait();
             gte_rtps();
@@ -73,18 +74,18 @@
             if (idxA >= 0) {
                 if (fl->f174 & 0x20) {
-                    Player_start_hit_effect(&cur, 1, (u8 *)&((PL_WORK *)D_800B51B0)[i], idxA, 0); /* PS1-layout: Player_work's record i (i is 0) */
+                    Player_start_hit_effect(&cur, 1, (u8 *)&(*fl), idxA, 0); /* PS1-layout: Player_work's record i (i is 0) */
                 }
             } else if (fl->f174 & 0x20) {
-                Player_start_hit_effect(&cur, 0, (u8 *)&((PL_WORK *)D_800B51B0)[i], -1, 0); /* PS1-layout: Player_work's record i (i is 0) */
+                Player_start_hit_effect(&cur, 0, (u8 *)&(*fl), -1, 0); /* PS1-layout: Player_work's record i (i is 0) */
             }
             if (idxB >= 0) {
                 if (fl->f174 & 0x10) {
-                    Player_start_hit_effect(&cur, 1, (u8 *)&((PL_WORK *)D_800B51B0)[i], idxB, 1); /* PS1-layout: Player_work's record i (i is 0) */
+                    Player_start_hit_effect(&cur, 1, (u8 *)&(*fl), idxB, 1); /* PS1-layout: Player_work's record i (i is 0) */
                 }
             } else if (fl->f174 & 0x10) {
-                Player_start_hit_effect(&cur, 0, (u8 *)&((PL_WORK *)D_800B51B0)[i], -1, 1); /* PS1-layout: Player_work's record i (i is 0) */
+                Player_start_hit_effect(&cur, 0, (u8 *)&(*fl), -1, 1); /* PS1-layout: Player_work's record i (i is 0) */
             }
         }
-        i++;
+
         fl++;
     } while (fl == (PL_WORK *)D_800B51B0);
```

### walker

At 9b0–9d4 a player index and a pointer survive projection. Address player fields through the existing parallel flag walker and initialize the pointer after the projector call.

Linked comparison: 170/7360, 1380/1444. Normal ELF: 7/361 words, 1380/1444 B, differs.

```diff
--- BASE/src/main/game_8003450C.c
+++ walker/src/main/game_8003450C.c
@@ -1,4 +1,4 @@
 void Nearobj_pick_screen_centre(void) {
-    u32 i = 0;
+
     PL_WORK *fl = (PL_WORK *)D_800B51B0; /* the record whose flag byte f174 is read: the loop's second walker, as in the asm */
     u32 n;
@@ -16,5 +16,5 @@
     }
     do {
-        if (((PL_WORK *)D_800B51B0)[i].f00 & 1) { /* PS1-layout: Player_work's record i (i is 0) */
+        if ((*fl).f00 & 1) { /* PS1-layout: Player_work's record i (i is 0) */
             bestA = 0x7FFFFFFF;
             bestB = 0x7FFFFFFF;
@@ -28,5 +28,5 @@
                 cls = D_80097D02;
             }
-            gte_ldv0(&((PL_WORK *)D_800B51B0)[i].pos); /* PS1-layout: Player_work's record i (i is 0) */
+            gte_ldv0(&(*fl).pos); /* PS1-layout: Player_work's record i (i is 0) */
             gte_ld_wait();
             gte_rtps();
@@ -73,18 +73,18 @@
             if (idxA >= 0) {
                 if (fl->f174 & 0x20) {
-                    Player_start_hit_effect(&cur, 1, (u8 *)&((PL_WORK *)D_800B51B0)[i], idxA, 0); /* PS1-layout: Player_work's record i (i is 0) */
+                    Player_start_hit_effect(&cur, 1, (u8 *)&(*fl), idxA, 0); /* PS1-layout: Player_work's record i (i is 0) */
                 }
             } else if (fl->f174 & 0x20) {
-                Player_start_hit_effect(&cur, 0, (u8 *)&((PL_WORK *)D_800B51B0)[i], -1, 0); /* PS1-layout: Player_work's record i (i is 0) */
+                Player_start_hit_effect(&cur, 0, (u8 *)&(*fl), -1, 0); /* PS1-layout: Player_work's record i (i is 0) */
             }
             if (idxB >= 0) {
                 if (fl->f174 & 0x10) {
-                    Player_start_hit_effect(&cur, 1, (u8 *)&((PL_WORK *)D_800B51B0)[i], idxB, 1); /* PS1-layout: Player_work's record i (i is 0) */
+                    Player_start_hit_effect(&cur, 1, (u8 *)&(*fl), idxB, 1); /* PS1-layout: Player_work's record i (i is 0) */
                 }
             } else if (fl->f174 & 0x10) {
-                Player_start_hit_effect(&cur, 0, (u8 *)&((PL_WORK *)D_800B51B0)[i], -1, 1); /* PS1-layout: Player_work's record i (i is 0) */
+                Player_start_hit_effect(&cur, 0, (u8 *)&(*fl), -1, 1); /* PS1-layout: Player_work's record i (i is 0) */
             }
         }
-        i++;
+
         fl++;
     } while (fl == (PL_WORK *)D_800B51B0);
```

## Debug_draw_crash_screen

### both

At 7dc–7ec the target sets a pointer limit 16 words past the source. Use explicit source and destination cursors for each stack snapshot or copy the entire arrays.

Linked comparison: 201/10850, 1152/1228. Normal ELF: 4/307 words, 1152/1228 B, differs.

```diff
--- BASE/src/main/game.c
+++ both/src/main/game.c
@@ -9,10 +9,18 @@
     u8 *cur_buf;

-    for (i = 0; i < 16; i++) {
-        names[i] = Debug_exception_name_table[i];
+    {
+        const u32 *read = Debug_exception_name_table;
+        u32 *write = names;
+        do {
+            *write++ = *read++;
+        } while (read != Debug_exception_name_table + 16);
     }
     tcb = PS1_P(u32, *PS1_P(u32, *(u32 *)MEMMAP_PTR(PS1_KSEG0_BASE + PS1_KVAR_PCB)));
-    for (i = 0; i < 48; i++) {
-        regs[i] = tcb[i];
+    {
+        const u32 *read = tcb;
+        u32 *write = regs;
+        do {
+            *write++ = *read++;
+        } while (read != tcb + 48);
     }
     cause = tcb[0x98 / 4];
```

### both-copy

At 7dc–7ec the target sets a pointer limit 16 words past the source. Use explicit source and destination cursors for each stack snapshot or copy the entire arrays.

Linked comparison: 159/8640, 1200/1228. Normal ELF: 22/307 words, 1200/1228 B, differs.

```diff
--- BASE/src/main/game.c
+++ both-copy/src/main/game.c
@@ -9,11 +9,7 @@
     u8 *cur_buf;

-    for (i = 0; i < 16; i++) {
-        names[i] = Debug_exception_name_table[i];
-    }
+    memcpy(names, Debug_exception_name_table, sizeof(names));
     tcb = PS1_P(u32, *PS1_P(u32, *(u32 *)MEMMAP_PTR(PS1_KSEG0_BASE + PS1_KVAR_PCB)));
-    for (i = 0; i < 48; i++) {
-        regs[i] = tcb[i];
-    }
+    memcpy(regs, tcb, sizeof(regs));
     cause = tcb[0x98 / 4];
     epc = tcb[0x88 / 4];
```

### names

At 7dc–7ec the target sets a pointer limit 16 words past the source. Use explicit source and destination cursors for each stack snapshot or copy the entire arrays.

Linked comparison: 197/11520, 1156/1228. Normal ELF: 14/307 words, 1156/1228 B, differs.

```diff
--- BASE/src/main/game.c
+++ names/src/main/game.c
@@ -9,6 +9,10 @@
     u8 *cur_buf;

-    for (i = 0; i < 16; i++) {
-        names[i] = Debug_exception_name_table[i];
+    {
+        const u32 *read = Debug_exception_name_table;
+        u32 *write = names;
+        do {
+            *write++ = *read++;
+        } while (read != Debug_exception_name_table + 16);
     }
     tcb = PS1_P(u32, *PS1_P(u32, *(u32 *)MEMMAP_PTR(PS1_KSEG0_BASE + PS1_KVAR_PCB)));
```

### regs

At 7dc–7ec the target sets a pointer limit 16 words past the source. Use explicit source and destination cursors for each stack snapshot or copy the entire arrays.

Linked comparison: 199/11222, 1160/1228. Normal ELF: 2/307 words, 1160/1228 B, differs.

```diff
--- BASE/src/main/game.c
+++ regs/src/main/game.c
@@ -13,6 +13,10 @@
     }
     tcb = PS1_P(u32, *PS1_P(u32, *(u32 *)MEMMAP_PTR(PS1_KSEG0_BASE + PS1_KVAR_PCB)));
-    for (i = 0; i < 48; i++) {
-        regs[i] = tcb[i];
+    {
+        const u32 *read = tcb;
+        u32 *write = regs;
+        do {
+            *write++ = *read++;
+        } while (read != tcb + 48);
     }
     cause = tcb[0x98 / 4];
```

## Model_block_draw

### table

At 1590 the target already holds the ordering table base when it links a packet. Snapshot the base before the face loops, or count down the remaining vertex triples. The snapshot requires a nonoverlap proof before promotion.

Linked comparison: 213/14477, 988/984. Normal ELF: 10/247 words, 988/984 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ table/src/main/game_8002D004.c
@@ -15,4 +15,5 @@
     u32 next0, next1, next2, next3, next4, next5;

+    u32 *ot_base;
     nvert = blk->nvert;
     if (nvert != 0) {
@@ -50,4 +51,5 @@
         sxy = SPAD(0x100);
         sz = SPAD(0x300);
+        ot_base = PS1_P(u32, work->ordering_table);
         face = PS1_P(ModelFace, blk->tri);
         for (i = blk->ntri; i != 0; i--, face++) {
@@ -68,5 +70,5 @@
                 gte_avsz3();
                 gte_swc2(7, &depth, 0);
-                ot = PS1_P(u32, work->ordering_table) + (depth >> 1);
+                ot = ot_base + (depth >> 1);
                 addPrimLen(ot, prim, 7);
                 prim[1] = work->colour | 0x24000000;
@@ -96,5 +98,5 @@
                 gte_avsz4();
                 gte_swc2(7, &depth, 0);
-                ot = PS1_P(u32, work->ordering_table) + (depth >> 1);
+                ot = ot_base + (depth >> 1);
                 addPrimLen(ot, prim, 9);
                 prim[1] = work->colour | 0x2C000000;
```

### table-triple

At 1590 the target already holds the ordering table base when it links a packet. Snapshot the base before the face loops, or count down the remaining vertex triples. The snapshot requires a nonoverlap proof before promotion.

Linked comparison: 211/14470, 972/984. Normal ELF: 19/246 words, 972/984 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ table-triple/src/main/game_8002D004.c
@@ -15,4 +15,5 @@
     u32 next0, next1, next2, next3, next4, next5;

+    u32 *ot_base;
     nvert = blk->nvert;
     if (nvert != 0) {
@@ -24,5 +25,5 @@
         gte_lwc2(4, vtx_in, 16);
         gte_lwc2(5, vtx_in, 20);
-        for (i = 0; i < nvert; i += 3) {
+        for (i = nvert; i > 0; i -= 3) {
             gte_rtpt();
             vtx_in += 6;
@@ -50,4 +51,5 @@
         sxy = SPAD(0x100);
         sz = SPAD(0x300);
+        ot_base = PS1_P(u32, work->ordering_table);
         face = PS1_P(ModelFace, blk->tri);
         for (i = blk->ntri; i != 0; i--, face++) {
@@ -68,5 +70,5 @@
                 gte_avsz3();
                 gte_swc2(7, &depth, 0);
-                ot = PS1_P(u32, work->ordering_table) + (depth >> 1);
+                ot = ot_base + (depth >> 1);
                 addPrimLen(ot, prim, 7);
                 prim[1] = work->colour | 0x24000000;
@@ -96,5 +98,5 @@
                 gte_avsz4();
                 gte_swc2(7, &depth, 0);
-                ot = PS1_P(u32, work->ordering_table) + (depth >> 1);
+                ot = ot_base + (depth >> 1);
                 addPrimLen(ot, prim, 9);
                 prim[1] = work->colour | 0x2C000000;
```

### triple

At 1590 the target already holds the ordering table base when it links a packet. Snapshot the base before the face loops, or count down the remaining vertex triples. The snapshot requires a nonoverlap proof before promotion.

Linked comparison: 212/14165, 976/984. Normal ELF: 14/246 words, 976/984 B, differs.

```diff
--- BASE/src/main/game_8002D004.c
+++ triple/src/main/game_8002D004.c
@@ -24,5 +24,5 @@
         gte_lwc2(4, vtx_in, 16);
         gte_lwc2(5, vtx_in, 20);
-        for (i = 0; i < nvert; i += 3) {
+        for (i = nvert; i > 0; i -= 3) {
             gte_rtpt();
             vtx_in += 6;
```

## Cd_state_read_chunks

### both-indices

At 0x46b4-46bc cc1 derives a saved parameter cursor from the bank base in the outer loop. Sink the cursor to each dispatch arm which uses it, or address the parameter and flag words by their original indices in the same declared array.

Linked comparison: 350/3520, 3208/3236. Normal ELF: 24/809 words, 3208/3236 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ both-indices/src/main/game_80017618.c
@@ -44,6 +44,6 @@
         while (Cd_ring_flags[D_800987A8] == 1) {
             w = Cd_chunk_work;
-            q = w + 2;
-            r = w + 7;
+
+
             switch (D_800989C8) {
             case 0:
@@ -60,19 +60,19 @@
                 switch (type) {
                 case 0:
-                    q[0] = rec[3];
-                    q[-1] -= 1;
+                    w[2] = rec[3];
+                    w[1] -= 1;
                     break;
                 case 1:
                     v = rec[3];
-                    q[0] = v;
-                    q[1] = rec[4];
-                    q[2] = rec[5];
-                    q[3] = rec[6];
-                    q[4] = rec[7];
-                    q[5] = rec[8];
-                    q[6] = rec[9];
-                    q[7] = rec[10];
-                    q[11] = 0;
-                    q[10] = 0;
+                    w[2] = v;
+                    w[3] = rec[4];
+                    w[4] = rec[5];
+                    w[5] = rec[6];
+                    w[6] = rec[7];
+                    w[7] = rec[8];
+                    w[8] = rec[9];
+                    w[9] = rec[10];
+                    w[13] = 0;
+                    w[12] = 0;
                     rect = &D_8009BE48;
                     if (v != -1) {
@@ -103,10 +103,10 @@
                     break;
                 case 3:
-                    q[0] = rec[3];
-                    q[1] = rec[4];
-                    q[2] = rec[5];
-                    q[3] = rec[6];
-                    q[11] = 0;
-                    q[10] = 0;
+                    w[2] = rec[3];
+                    w[3] = rec[4];
+                    w[4] = rec[5];
+                    w[5] = rec[6];
+                    w[13] = 0;
+                    w[12] = 0;
                     D_8009BE48.w = 0x20;
                     D_8009BE48.h = 0x20;
@@ -144,17 +144,17 @@
                     goto next;
                 case 5:
-                    q[0] = rec[3];
-                    q[1] = rec[4];
-                    q[2] = rec[5];
-                    q[3] = rec[6];
-                    q[4] = rec[3] * 0x1820 + VAB_AREA;
-                    *(u8 *)&q[5] = 1;
+                    w[2] = rec[3];
+                    w[3] = rec[4];
+                    w[4] = rec[5];
+                    w[5] = rec[6];
+                    w[6] = rec[3] * 0x1820 + VAB_AREA;
+                    *(u8 *)&w[7] = 1;
                     if (rec[3] == 4) {
                         if (D_800C1CC8[4].id == rec[4]) {
-                            *(u8 *)&q[5] = 0;
+                            *(u8 *)&w[7] = 0;
                         }
                         if (D_80098958 & 0x800) {
                             Sound_stop_used_slots();
-                            *(u8 *)&q[5] = 1;
+                            *(u8 *)&w[7] = 1;
                         }
                     }
@@ -233,12 +233,12 @@
             case 4: /* the same for a record of type 3: origin w[2], w[3], w[4] x w[5] blocks */
                 rect = &D_8009BE48;
-                rect->x = q[0] + ((u32)q[10] << 5);
-                D_8009BE48.y = q[1] + ((u32)q[11] << 5);
+                rect->x = w[2] + ((u32)w[12] << 5);
+                D_8009BE48.y = w[3] + ((u32)w[13] << 5);
                 LoadImage(rect, Cd_sector_ring.sectors[D_800987A8].data);
-                q[10] += 1;
-                if (q[10] == q[2]) {
-                    q[10] = 0;
-                    q[11] += 1;
-                    if (q[11] == q[3]) {
+                w[12] += 1;
+                if (w[12] == w[4]) {
+                    w[12] = 0;
+                    w[13] += 1;
+                    if (w[13] == w[5]) {
                         D_800989C8 = 0;
                     }
@@ -246,20 +246,20 @@
                 break;
             case 6: /* a sound bank: header copy, then the body through the SPU */
-                if (*(u8 *)r == 0) {
-                    r[-6] -= 1;
-                    if (r[-6] == 0) {
+                if (*(u8 *)&w[7] == 0) {
+                    w[1] -= 1;
+                    if (w[1] == 0) {
                         D_800989C8 = 0;
                     }
-                } else if (r[-2] >= 0x800) {
-                    func_800176DC(Cd_sector_ring.sectors[D_800987A8].data, PS1_P(u8, r[-1]), 0x40);
+                } else if (w[5] >= 0x800) {
+                    func_800176DC(Cd_sector_ring.sectors[D_800987A8].data, PS1_P(u8, w[6]), 0x40);
                     PC_HOOK(cpu_sector_copy);
-                    r[-1] += 0x800;
-                    r[-2] -= 0x800;
-                } else if (r[-2] != 0) {
-                    Memory_copy_words((s32 *)(Cd_sector_ring.sectors[D_800987A8].data), PS1_P(s32, r[-1]), r[-2] / 4);
-                    r[-2] = 0;
-                    D_800C1CC8[r[-5]].v = SsVabOpenHeadSticky(PS1_P(u8, r[-5] * 0x1820 + VAB_AREA), r[-5], r[-3]);
+                    w[6] += 0x800;
+                    w[5] -= 0x800;
+                } else if (w[5] != 0) {
+                    Memory_copy_words((s32 *)(Cd_sector_ring.sectors[D_800987A8].data), PS1_P(s32, w[6]), w[5] / 4);
+                    w[5] = 0;
+                    D_800C1CC8[w[2]].v = SsVabOpenHeadSticky(PS1_P(u8, w[2] * 0x1820 + VAB_AREA), w[2], w[4]);
                 } else {
-                    if (SsVabTransBodyPartly(Cd_sector_ring.sectors[D_800987A8].data, 0x800, D_800C1CC8[r[-5]].v) == D_800C1CC8[r[-5]].v) {
+                    if (SsVabTransBodyPartly(Cd_sector_ring.sectors[D_800987A8].data, 0x800, D_800C1CC8[w[2]].v) == D_800C1CC8[w[2]].v) {
                         D_800989C8 = 0;
                     }
```

### indexed-bank

At 0x46b4-46bc cc1 derives a saved parameter cursor from the bank base in the outer loop. Sink the cursor to each dispatch arm which uses it, or address the parameter and flag words by their original indices in the same declared array.

Linked comparison: 330/3344, 3220/3236. Normal ELF: 14/809 words, 3220/3236 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ indexed-bank/src/main/game_80017618.c
@@ -45,5 +45,5 @@
             w = Cd_chunk_work;
             q = w + 2;
-            r = w + 7;
+
             switch (D_800989C8) {
             case 0:
@@ -246,20 +246,20 @@
                 break;
             case 6: /* a sound bank: header copy, then the body through the SPU */
-                if (*(u8 *)r == 0) {
-                    r[-6] -= 1;
-                    if (r[-6] == 0) {
+                if (*(u8 *)&w[7] == 0) {
+                    w[1] -= 1;
+                    if (w[1] == 0) {
                         D_800989C8 = 0;
                     }
-                } else if (r[-2] >= 0x800) {
-                    func_800176DC(Cd_sector_ring.sectors[D_800987A8].data, PS1_P(u8, r[-1]), 0x40);
+                } else if (w[5] >= 0x800) {
+                    func_800176DC(Cd_sector_ring.sectors[D_800987A8].data, PS1_P(u8, w[6]), 0x40);
                     PC_HOOK(cpu_sector_copy);
-                    r[-1] += 0x800;
-                    r[-2] -= 0x800;
-                } else if (r[-2] != 0) {
-                    Memory_copy_words((s32 *)(Cd_sector_ring.sectors[D_800987A8].data), PS1_P(s32, r[-1]), r[-2] / 4);
-                    r[-2] = 0;
-                    D_800C1CC8[r[-5]].v = SsVabOpenHeadSticky(PS1_P(u8, r[-5] * 0x1820 + VAB_AREA), r[-5], r[-3]);
+                    w[6] += 0x800;
+                    w[5] -= 0x800;
+                } else if (w[5] != 0) {
+                    Memory_copy_words((s32 *)(Cd_sector_ring.sectors[D_800987A8].data), PS1_P(s32, w[6]), w[5] / 4);
+                    w[5] = 0;
+                    D_800C1CC8[w[2]].v = SsVabOpenHeadSticky(PS1_P(u8, w[2] * 0x1820 + VAB_AREA), w[2], w[4]);
                 } else {
-                    if (SsVabTransBodyPartly(Cd_sector_ring.sectors[D_800987A8].data, 0x800, D_800C1CC8[r[-5]].v) == D_800C1CC8[r[-5]].v) {
+                    if (SsVabTransBodyPartly(Cd_sector_ring.sectors[D_800987A8].data, 0x800, D_800C1CC8[w[2]].v) == D_800C1CC8[w[2]].v) {
                         D_800989C8 = 0;
                     }
```

### indexed-params

At 0x46b4-46bc cc1 derives a saved parameter cursor from the bank base in the outer loop. Sink the cursor to each dispatch arm which uses it, or address the parameter and flag words by their original indices in the same declared array.

Linked comparison: 330/3264, 3220/3236. Normal ELF: 14/809 words, 3220/3236 B, differs.

```diff
--- BASE/src/main/game_80017618.c
+++ indexed-params/src/main/game_80017618.c
@@ -44,5 +44,5 @@
         while (Cd_ring_flags[D_800987A8] == 1) {
             w = Cd_chunk_work;
-            q = w + 2;
+
             r = w + 7;
             switch (D_800989C8) {
@@ -60,19 +60,19 @@
                 switch (type) {
                 case 0:
-                    q[0] = rec[3];
-                    q[-1] -= 1;
+                    w[2] = rec[3];
+                    w[1] -= 1;
                     break;
                 case 1:
                     v = rec[3];
-                    q[0] = v;
-                    q[1] = rec[4];
-                    q[2] = rec[5];
-                    q[3] = rec[6];
-                    q[4] = rec[7];
-                    q[5] = rec[8];
-                    q[6] = rec[9];
-                    q[7] = rec[10];
-                    q[11] = 0;
-                    q[10] = 0;
+                    w[2] = v;
+                    w[3] = rec[4];
+                    w[4] = rec[5];
+                    w[5] = rec[6];
+                    w[6] = rec[7];
+                    w[7] = rec[8];
+                    w[8] = rec[9];
+                    w[9] = rec[10];
+                    w[13] = 0;
+                    w[12] = 0;
                     rect = &D_8009BE48;
                     if (v != -1) {
@@ -103,10 +103,10 @@
                     break;
                 case 3:
-                    q[0] = rec[3];
-                    q[1] = rec[4];
-                    q[2] = rec[5];
-                    q[3] = rec[6];
-                    q[11] = 0;
-                    q[10] = 0;
+                    w[2] = rec[3];
+                    w[3] = rec[4];
+                    w[4] = rec[5];
+                    w[5] = rec[6];
+                    w[13] = 0;
+                    w[12] = 0;
                     D_8009BE48.w = 0x20;
                     D_8009BE48.h = 0x20;
@@ -144,17 +144,17 @@
                     goto next;
                 case 5:
-                    q[0] = rec[3];
-                    q[1] = rec[4];
-                    q[2] = rec[5];
-                    q[3] = rec[6];
-                    q[4] = rec[3] * 0x1820 + VAB_AREA;
-                    *(u8 *)&q[5] = 1;
+                    w[2] = rec[3];
+                    w[3] = rec[4];
+                    w[4] = rec[5];
+                    w[5] = rec[6];
+                    w[6] = rec[3] * 0x1820 + VAB_AREA;
+                    *(u8 *)&w[7] = 1;
                     if (rec[3] == 4) {
                         if (D_800C1CC8[4].id == rec[4]) {
-                            *(u8 *)&q[5] = 0;
+                            *(u8 *)&w[7] = 0;
                         }
                         if (D_80098958 & 0x800) {
                             Sound_stop_used_slots();
-                            *(u8 *)&q[5] = 1;
+                            *(u8 *)&w[7] = 1;
                         }
                     }
@@ -233,12 +233,12 @@
             case 4: /* the same for a record of type 3: origin w[2], w[3], w[4] x w[5] blocks */
                 rect = &D_8009BE48;
-                rect->x = q[0] + ((u32)q[10] << 5);
-                D_8009BE48.y = q[1] + ((u32)q[11] << 5);
+                rect->x = w[2] + ((u32)w[12] << 5);
+                D_8009BE48.y = w[3] + ((u32)w[13] << 5);
                 LoadImage(rect, Cd_sector_ring.sectors[D_800987A8].data);
-                q[10] += 1;
-                if (q[10] == q[2]) {
-                    q[10] = 0;
-                    q[11] += 1;
-                    if (q[11] == q[3]) {
+                w[12] += 1;
+                if (w[12] == w[4]) {
+                    w[12] = 0;
+                    w[13] += 1;
+                    if (w[13] == w[5]) {
                         D_800989C8 = 0;
                     }
```

## Nearobj_pair_collide

### defer

At 1ac–1c8 cc1 materializes an unaligned aggregate copy before broad-phase rejection. Read keep as four declared halfwords, defer those reads until after rejection, or load each start from its NearRec fields.

Linked comparison: 372/23202, 2372/2060. Normal ELF: 7/593 words, 2372/2060 B, differs.

```diff
--- BASE/src/main/game_8003450C.c
+++ defer/src/main/game_8003450C.c
@@ -5,5 +5,5 @@
     u8 *obj;

-    memcpy(&first_end, keep, sizeof(first_end));
+
     second_end.x = second_end.y = second_end.z = second_end.w = 0;
     first_start = *(NearPt *)&Nearobj_table[*pi];
@@ -29,4 +29,8 @@
     }
     first_step = 9;
+    first_end.x = keep[0];
+    first_end.y = keep[1];
+    first_end.z = keep[2];
+    first_end.w = keep[3];
     if (first_merge != 0) {
         first_end.x = Nearobj_table[*pi + 1].x;
```

### lanes

At 1ac–1c8 cc1 materializes an unaligned aggregate copy before broad-phase rejection. Read keep as four declared halfwords, defer those reads until after rejection, or load each start from its NearRec fields.

Linked comparison: 368/23119, 2368/2060. Normal ELF: 13/592 words, 2368/2060 B, differs.

```diff
--- BASE/src/main/game_8003450C.c
+++ lanes/src/main/game_8003450C.c
@@ -5,5 +5,8 @@
     u8 *obj;

-    memcpy(&first_end, keep, sizeof(first_end));
+    first_end.x = keep[0];
+    first_end.y = keep[1];
+    first_end.z = keep[2];
+    first_end.w = keep[3];
     second_end.x = second_end.y = second_end.z = second_end.w = 0;
     first_start = *(NearPt *)&Nearobj_table[*pi];
```

### typed

At 1ac–1c8 cc1 materializes an unaligned aggregate copy before broad-phase rejection. Read keep as four declared halfwords, defer those reads until after rejection, or load each start from its NearRec fields.

Linked comparison: 439/32079, 2532/2060. Normal ELF: 16/633 words, 2532/2060 B, differs.

```diff
--- BASE/src/main/game_8003450C.c
+++ typed/src/main/game_8003450C.c
@@ -7,6 +7,12 @@
     memcpy(&first_end, keep, sizeof(first_end));
     second_end.x = second_end.y = second_end.z = second_end.w = 0;
-    first_start = *(NearPt *)&Nearobj_table[*pi];
-    second_start = *(NearPt *)&Nearobj_table[*pj];
+    first_start.x = Nearobj_table[*pi].x;
+    first_start.y = Nearobj_table[*pi].y;
+    first_start.z = Nearobj_table[*pi].z;
+    first_start.w = Nearobj_table[*pi].flags;
+    second_start.x = Nearobj_table[*pj].x;
+    second_start.y = Nearobj_table[*pj].y;
+    second_start.z = Nearobj_table[*pj].z;
+    second_start.w = Nearobj_table[*pj].flags;
     first_flags = (u16)first_start.w;
     second_flags = (u16)second_start.w;
```

### typed-defer

At 1ac–1c8 cc1 materializes an unaligned aggregate copy before broad-phase rejection. Read keep as four declared halfwords, defer those reads until after rejection, or load each start from its NearRec fields.

Linked comparison: 440/32296, 2532/2060. Normal ELF: 19/633 words, 2532/2060 B, differs.

```diff
--- BASE/src/main/game_8003450C.c
+++ typed-defer/src/main/game_8003450C.c
@@ -5,8 +5,14 @@
     u8 *obj;

-    memcpy(&first_end, keep, sizeof(first_end));
+
     second_end.x = second_end.y = second_end.z = second_end.w = 0;
-    first_start = *(NearPt *)&Nearobj_table[*pi];
-    second_start = *(NearPt *)&Nearobj_table[*pj];
+    first_start.x = Nearobj_table[*pi].x;
+    first_start.y = Nearobj_table[*pi].y;
+    first_start.z = Nearobj_table[*pi].z;
+    first_start.w = Nearobj_table[*pi].flags;
+    second_start.x = Nearobj_table[*pj].x;
+    second_start.y = Nearobj_table[*pj].y;
+    second_start.z = Nearobj_table[*pj].z;
+    second_start.w = Nearobj_table[*pj].flags;
     first_flags = (u16)first_start.w;
     second_flags = (u16)second_start.w;
@@ -29,4 +35,8 @@
     }
     first_step = 9;
+    first_end.x = keep[0];
+    first_end.y = keep[1];
+    first_end.z = keep[2];
+    first_end.w = keep[3];
     if (first_merge != 0) {
         first_end.x = Nearobj_table[*pi + 1].x;
```

## Actor_anim_decode_frames

### bytes

At 948–950 the first slot number stays live in a different register; resolve each selected frame before decoding the next slot. The decoder takes 12-bit slices; use adjacent bytes at their actual bit phase instead of pairs of word loads.

Linked comparison: 523/53091, 2268/1996. Normal ELF: 13/567 words, 2268/1996 B, differs.

```diff
--- BASE/src/main/actor_anim.c
+++ bytes/src/main/actor_anim.c
@@ -11,80 +11,80 @@
     Memory_copy_words(f2, MEMMAP_PTR(SCRATCHPAD(0x1D0)), 0xC);
     out1 = MEMMAP_PTR(SCRATCHPAD(0x120));
-    out1[0].x = Pose_field((u32 *)f1, 0);
-    out1[0].y = Pose_field((u32 *)f1, 1);
-    out1[0].z = Pose_field((u32 *)f1, 2);
-    out1[1].x = Pose_field((u32 *)f1, 3);
-    out1[1].y = Pose_field((u32 *)f1, 4);
-    out1[1].z = Pose_field((u32 *)f1, 5);
-    out1[2].x = Pose_field((u32 *)f1, 6);
-    out1[2].y = Pose_field((u32 *)f1, 7);
-    out1[2].z = Pose_field((u32 *)f1, 8);
-    out1[3].x = Pose_field((u32 *)f1, 9);
-    out1[3].y = Pose_field((u32 *)f1, 10);
-    out1[3].z = Pose_field((u32 *)f1, 11);
-    out1[4].x = Pose_field((u32 *)f1, 12);
+    out1[0].x = (((((u8 *)f1)[1] << 8) | ((u8 *)f1)[0]) >> 0) & 0xFFF;
+    out1[0].y = (((((u8 *)f1)[2] << 8) | ((u8 *)f1)[1]) >> 4) & 0xFFF;
+    out1[0].z = (((((u8 *)f1)[4] << 8) | ((u8 *)f1)[3]) >> 0) & 0xFFF;
+    out1[1].x = (((((u8 *)f1)[5] << 8) | ((u8 *)f1)[4]) >> 4) & 0xFFF;
+    out1[1].y = (((((u8 *)f1)[7] << 8) | ((u8 *)f1)[6]) >> 0) & 0xFFF;
+    out1[1].z = (((((u8 *)f1)[8] << 8) | ((u8 *)f1)[7]) >> 4) & 0xFFF;
+    out1[2].x = (((((u8 *)f1)[10] << 8) | ((u8 *)f1)[9]) >> 0) & 0xFFF;
+    out1[2].y = (((((u8 *)f1)[11] << 8) | ((u8 *)f1)[10]) >> 4) & 0xFFF;
+    out1[2].z = (((((u8 *)f1)[13] << 8) | ((u8 *)f1)[12]) >> 0) & 0xFFF;
+    out1[3].x = (((((u8 *)f1)[14] << 8) | ((u8 *)f1)[13]) >> 4) & 0xFFF;
+    out1[3].y = (((((u8 *)f1)[16] << 8) | ((u8 *)f1)[15]) >> 0) & 0xFFF;
+    out1[3].z = (((((u8 *)f1)[17] << 8) | ((u8 *)f1)[16]) >> 4) & 0xFFF;
+    out1[4].x = (((((u8 *)f1)[19] << 8) | ((u8 *)f1)[18]) >> 0) & 0xFFF;
     out1[4].y = 0;
     out1[4].z = 0;
     out1[5].x = 0;
-    out1[5].y = Pose_field((u32 *)f1, 13);
-    out1[5].z = Pose_field((u32 *)f1, 14);
-    out1[6].x = Pose_field((u32 *)f1, 15);
-    out1[6].y = Pose_field((u32 *)f1, 16);
-    out1[6].z = Pose_field((u32 *)f1, 17);
-    out1[7].x = Pose_field((u32 *)f1, 18);
+    out1[5].y = (((((u8 *)f1)[20] << 8) | ((u8 *)f1)[19]) >> 4) & 0xFFF;
+    out1[5].z = (((((u8 *)f1)[22] << 8) | ((u8 *)f1)[21]) >> 0) & 0xFFF;
+    out1[6].x = (((((u8 *)f1)[23] << 8) | ((u8 *)f1)[22]) >> 4) & 0xFFF;
+    out1[6].y = (((((u8 *)f1)[25] << 8) | ((u8 *)f1)[24]) >> 0) & 0xFFF;
+    out1[6].z = (((((u8 *)f1)[26] << 8) | ((u8 *)f1)[25]) >> 4) & 0xFFF;
+    out1[7].x = (((((u8 *)f1)[28] << 8) | ((u8 *)f1)[27]) >> 0) & 0xFFF;
     out1[7].y = 0;
     out1[7].z = 0;
     out1[8].x = 0;
-    out1[8].y = Pose_field((u32 *)f1, 19);
-    out1[8].z = Pose_field((u32 *)f1, 20);
-    out1[9].x = Pose_field((u32 *)f1, 21);
-    out1[9].y = Pose_field((u32 *)f1, 22);
-    out1[9].z = Pose_field((u32 *)f1, 23);
-    out1[10].x = Pose_field((u32 *)f1, 24);
-    out1[10].y = Pose_field((u32 *)f1, 25);
-    out1[10].z = Pose_field((u32 *)f1, 26);
-    out1[11].x = Pose_field((u32 *)f1, 27);
+    out1[8].y = (((((u8 *)f1)[29] << 8) | ((u8 *)f1)[28]) >> 4) & 0xFFF;
+    out1[8].z = (((((u8 *)f1)[31] << 8) | ((u8 *)f1)[30]) >> 0) & 0xFFF;
+    out1[9].x = (((((u8 *)f1)[32] << 8) | ((u8 *)f1)[31]) >> 4) & 0xFFF;
+    out1[9].y = (((((u8 *)f1)[34] << 8) | ((u8 *)f1)[33]) >> 0) & 0xFFF;
+    out1[9].z = (((((u8 *)f1)[35] << 8) | ((u8 *)f1)[34]) >> 4) & 0xFFF;
+    out1[10].x = (((((u8 *)f1)[37] << 8) | ((u8 *)f1)[36]) >> 0) & 0xFFF;
+    out1[10].y = (((((u8 *)f1)[38] << 8) | ((u8 *)f1)[37]) >> 4) & 0xFFF;
+    out1[10].z = (((((u8 *)f1)[40] << 8) | ((u8 *)f1)[39]) >> 0) & 0xFFF;
+    out1[11].x = (((((u8 *)f1)[41] << 8) | ((u8 *)f1)[40]) >> 4) & 0xFFF;
     out1[11].y = 0;
     out1[11].z = 0;
-    out1[12].x = Pose_field((u32 *)f1, 28);
-    out1[12].y = Pose_field((u32 *)f1, 29);
-    out1[12].z = Pose_field((u32 *)f1, 30);
-    out1[13].x = Pose_field((u32 *)f1, 31);
-    out1[13].y = Pose_field((u32 *)f1, 32);
-    out1[13].z = Pose_field((u32 *)f1, 33);
-    out1[14].x = Pose_field((u32 *)f1, 34);
+    out1[12].x = (((((u8 *)f1)[43] << 8) | ((u8 *)f1)[42]) >> 0) & 0xFFF;
+    out1[12].y = (((((u8 *)f1)[44] << 8) | ((u8 *)f1)[43]) >> 4) & 0xFFF;
+    out1[12].z = (((((u8 *)f1)[46] << 8) | ((u8 *)f1)[45]) >> 0) & 0xFFF;
+    out1[13].x = (((((u8 *)f1)[47] << 8) | ((u8 *)f1)[46]) >> 4) & 0xFFF;
+    out1[13].y = (((((u8 *)f1)[49] << 8) | ((u8 *)f1)[48]) >> 0) & 0xFFF;
+    out1[13].z = (((((u8 *)f1)[50] << 8) | ((u8 *)f1)[49]) >> 4) & 0xFFF;
+    out1[14].x = (((((u8 *)f1)[52] << 8) | ((u8 *)f1)[51]) >> 0) & 0xFFF;
     out1[14].y = 0;
     out1[14].z = 0;
-    out1[15].x = Pose_field((u32 *)f1, 35);
-    out1[15].y = Pose_field((u32 *)f1, 36);
+    out1[15].x = (((((u8 *)f1)[53] << 8) | ((u8 *)f1)[52]) >> 4) & 0xFFF;
+    out1[15].y = (((((u8 *)f1)[55] << 8) | ((u8 *)f1)[54]) >> 0) & 0xFFF;
     out1[15].z = ((u8 *)f1)[0x38] << 4; /* PS1-layout: packed stream byte 0x38. */
     out2 = MEMMAP_PTR(SCRATCHPAD(0x1A0));
-    out2[0].x = Pose_field((u32 *)f2, 0);
-    out2[0].y = Pose_field((u32 *)f2, 1);
-    out2[0].z = Pose_field((u32 *)f2, 2);
-    out2[1].x = Pose_field((u32 *)f2, 3);
-    out2[1].y = Pose_field((u32 *)f2, 4);
-    out2[1].z = Pose_field((u32 *)f2, 5);
-    out2[2].x = Pose_field((u32 *)f2, 6);
-    out2[2].y = Pose_field((u32 *)f2, 7);
-    out2[2].z = Pose_field((u32 *)f2, 8);
-    out2[3].x = Pose_field((u32 *)f2, 9);
-    out2[3].y = Pose_field((u32 *)f2, 10);
-    out2[3].z = Pose_field((u32 *)f2, 11);
-    out2[4].x = Pose_field((u32 *)f2, 12);
+    out2[0].x = (((((u8 *)f2)[1] << 8) | ((u8 *)f2)[0]) >> 0) & 0xFFF;
+    out2[0].y = (((((u8 *)f2)[2] << 8) | ((u8 *)f2)[1]) >> 4) & 0xFFF;
+    out2[0].z = (((((u8 *)f2)[4] << 8) | ((u8 *)f2)[3]) >> 0) & 0xFFF;
+    out2[1].x = (((((u8 *)f2)[5] << 8) | ((u8 *)f2)[4]) >> 4) & 0xFFF;
+    out2[1].y = (((((u8 *)f2)[7] << 8) | ((u8 *)f2)[6]) >> 0) & 0xFFF;
+    out2[1].z = (((((u8 *)f2)[8] << 8) | ((u8 *)f2)[7]) >> 4) & 0xFFF;
+    out2[2].x = (((((u8 *)f2)[10] << 8) | ((u8 *)f2)[9]) >> 0) & 0xFFF;
+    out2[2].y = (((((u8 *)f2)[11] << 8) | ((u8 *)f2)[10]) >> 4) & 0xFFF;
+    out2[2].z = (((((u8 *)f2)[13] << 8) | ((u8 *)f2)[12]) >> 0) & 0xFFF;
+    out2[3].x = (((((u8 *)f2)[14] << 8) | ((u8 *)f2)[13]) >> 4) & 0xFFF;
+    out2[3].y = (((((u8 *)f2)[16] << 8) | ((u8 *)f2)[15]) >> 0) & 0xFFF;
+    out2[3].z = (((((u8 *)f2)[17] << 8) | ((u8 *)f2)[16]) >> 4) & 0xFFF;
+    out2[4].x = (((((u8 *)f2)[19] << 8) | ((u8 *)f2)[18]) >> 0) & 0xFFF;
     out2[4].y = 0;
     out2[4].z = 0;
     out2[5].x = 0;
-    out2[5].y = Pose_field((u32 *)f2, 13);
-    out2[5].z = Pose_field((u32 *)f2, 14);
-    out2[6].x = Pose_field((u32 *)f2, 15);
-    out2[6].y = Pose_field((u32 *)f2, 16);
-    out2[6].z = Pose_field((u32 *)f2, 17);
-    out2[7].x = Pose_field((u32 *)f2, 18);
+    out2[5].y = (((((u8 *)f2)[20] << 8) | ((u8 *)f2)[19]) >> 4) & 0xFFF;
+    out2[5].z = (((((u8 *)f2)[22] << 8) | ((u8 *)f2)[21]) >> 0) & 0xFFF;
+    out2[6].x = (((((u8 *)f2)[23] << 8) | ((u8 *)f2)[22]) >> 4) & 0xFFF;
+    out2[6].y = (((((u8 *)f2)[25] << 8) | ((u8 *)f2)[24]) >> 0) & 0xFFF;
+    out2[6].z = (((((u8 *)f2)[26] << 8) | ((u8 *)f2)[25]) >> 4) & 0xFFF;
+    out2[7].x = (((((u8 *)f2)[28] << 8) | ((u8 *)f2)[27]) >> 0) & 0xFFF;
     out2[7].y = 0;
     out2[7].z = 0;
     out2[8].x = 0;
-    out2[8].y = Pose_field((u32 *)f2, 19);
-    out2[8].z = Pose_field((u32 *)f2, 20);
+    out2[8].y = (((((u8 *)f2)[29] << 8) | ((u8 *)f2)[28]) >> 4) & 0xFFF;
+    out2[8].z = (((((u8 *)f2)[31] << 8) | ((u8 *)f2)[30]) >> 0) & 0xFFF;
     out1[0].x = (s16)(out1[0].x << 4) >> 4;
     out1[0].y = (s16)(out1[0].y << 4) >> 4;
```

### frames

At 948–950 the first slot number stays live in a different register; resolve each selected frame before decoding the next slot. The decoder takes 12-bit slices; use adjacent bytes at their actual bit phase instead of pairs of word loads.

Linked comparison: 473/45966, 1996/1996. Normal ELF: 11/499 words, 1996/1996 B, differs.

```diff
--- BASE/src/main/actor_anim.c
+++ frames/src/main/actor_anim.c
@@ -2,6 +2,6 @@
     u8 *r = rec;
     u32 slot1 = Pose_slot(r, 0xAC);
+    s32 *f1 = Pose_frame(r, slot1, 0x98);
     u32 slot2 = Pose_slot(r, 0x104);
-    s32 *f1 = Pose_frame(r, slot1, 0x98);
     s32 *f2 = Pose_frame(r, slot2, 0xFC);
     PoseVector8 *out1;
```

### frames-bytes

At 948–950 the first slot number stays live in a different register; resolve each selected frame before decoding the next slot. The decoder takes 12-bit slices; use adjacent bytes at their actual bit phase instead of pairs of word loads.

Linked comparison: 524/53086, 2264/1996. Normal ELF: 21/566 words, 2264/1996 B, differs.

```diff
--- BASE/src/main/actor_anim.c
+++ frames-bytes/src/main/actor_anim.c
@@ -2,6 +2,6 @@
     u8 *r = rec;
     u32 slot1 = Pose_slot(r, 0xAC);
+    s32 *f1 = Pose_frame(r, slot1, 0x98);
     u32 slot2 = Pose_slot(r, 0x104);
-    s32 *f1 = Pose_frame(r, slot1, 0x98);
     s32 *f2 = Pose_frame(r, slot2, 0xFC);
     PoseVector8 *out1;
@@ -11,80 +11,80 @@
     Memory_copy_words(f2, MEMMAP_PTR(SCRATCHPAD(0x1D0)), 0xC);
     out1 = MEMMAP_PTR(SCRATCHPAD(0x120));
-    out1[0].x = Pose_field((u32 *)f1, 0);
-    out1[0].y = Pose_field((u32 *)f1, 1);
-    out1[0].z = Pose_field((u32 *)f1, 2);
-    out1[1].x = Pose_field((u32 *)f1, 3);
-    out1[1].y = Pose_field((u32 *)f1, 4);
-    out1[1].z = Pose_field((u32 *)f1, 5);
-    out1[2].x = Pose_field((u32 *)f1, 6);
-    out1[2].y = Pose_field((u32 *)f1, 7);
-    out1[2].z = Pose_field((u32 *)f1, 8);
-    out1[3].x = Pose_field((u32 *)f1, 9);
-    out1[3].y = Pose_field((u32 *)f1, 10);
-    out1[3].z = Pose_field((u32 *)f1, 11);
-    out1[4].x = Pose_field((u32 *)f1, 12);
+    out1[0].x = (((((u8 *)f1)[1] << 8) | ((u8 *)f1)[0]) >> 0) & 0xFFF;
+    out1[0].y = (((((u8 *)f1)[2] << 8) | ((u8 *)f1)[1]) >> 4) & 0xFFF;
+    out1[0].z = (((((u8 *)f1)[4] << 8) | ((u8 *)f1)[3]) >> 0) & 0xFFF;
+    out1[1].x = (((((u8 *)f1)[5] << 8) | ((u8 *)f1)[4]) >> 4) & 0xFFF;
+    out1[1].y = (((((u8 *)f1)[7] << 8) | ((u8 *)f1)[6]) >> 0) & 0xFFF;
+    out1[1].z = (((((u8 *)f1)[8] << 8) | ((u8 *)f1)[7]) >> 4) & 0xFFF;
+    out1[2].x = (((((u8 *)f1)[10] << 8) | ((u8 *)f1)[9]) >> 0) & 0xFFF;
+    out1[2].y = (((((u8 *)f1)[11] << 8) | ((u8 *)f1)[10]) >> 4) & 0xFFF;
+    out1[2].z = (((((u8 *)f1)[13] << 8) | ((u8 *)f1)[12]) >> 0) & 0xFFF;
+    out1[3].x = (((((u8 *)f1)[14] << 8) | ((u8 *)f1)[13]) >> 4) & 0xFFF;
+    out1[3].y = (((((u8 *)f1)[16] << 8) | ((u8 *)f1)[15]) >> 0) & 0xFFF;
+    out1[3].z = (((((u8 *)f1)[17] << 8) | ((u8 *)f1)[16]) >> 4) & 0xFFF;
+    out1[4].x = (((((u8 *)f1)[19] << 8) | ((u8 *)f1)[18]) >> 0) & 0xFFF;
     out1[4].y = 0;
     out1[4].z = 0;
     out1[5].x = 0;
-    out1[5].y = Pose_field((u32 *)f1, 13);
-    out1[5].z = Pose_field((u32 *)f1, 14);
-    out1[6].x = Pose_field((u32 *)f1, 15);
-    out1[6].y = Pose_field((u32 *)f1, 16);
-    out1[6].z = Pose_field((u32 *)f1, 17);
-    out1[7].x = Pose_field((u32 *)f1, 18);
+    out1[5].y = (((((u8 *)f1)[20] << 8) | ((u8 *)f1)[19]) >> 4) & 0xFFF;
+    out1[5].z = (((((u8 *)f1)[22] << 8) | ((u8 *)f1)[21]) >> 0) & 0xFFF;
+    out1[6].x = (((((u8 *)f1)[23] << 8) | ((u8 *)f1)[22]) >> 4) & 0xFFF;
+    out1[6].y = (((((u8 *)f1)[25] << 8) | ((u8 *)f1)[24]) >> 0) & 0xFFF;
+    out1[6].z = (((((u8 *)f1)[26] << 8) | ((u8 *)f1)[25]) >> 4) & 0xFFF;
+    out1[7].x = (((((u8 *)f1)[28] << 8) | ((u8 *)f1)[27]) >> 0) & 0xFFF;
     out1[7].y = 0;
     out1[7].z = 0;
     out1[8].x = 0;
-    out1[8].y = Pose_field((u32 *)f1, 19);
-    out1[8].z = Pose_field((u32 *)f1, 20);
-    out1[9].x = Pose_field((u32 *)f1, 21);
-    out1[9].y = Pose_field((u32 *)f1, 22);
-    out1[9].z = Pose_field((u32 *)f1, 23);
-    out1[10].x = Pose_field((u32 *)f1, 24);
-    out1[10].y = Pose_field((u32 *)f1, 25);
-    out1[10].z = Pose_field((u32 *)f1, 26);
-    out1[11].x = Pose_field((u32 *)f1, 27);
+    out1[8].y = (((((u8 *)f1)[29] << 8) | ((u8 *)f1)[28]) >> 4) & 0xFFF;
+    out1[8].z = (((((u8 *)f1)[31] << 8) | ((u8 *)f1)[30]) >> 0) & 0xFFF;
+    out1[9].x = (((((u8 *)f1)[32] << 8) | ((u8 *)f1)[31]) >> 4) & 0xFFF;
+    out1[9].y = (((((u8 *)f1)[34] << 8) | ((u8 *)f1)[33]) >> 0) & 0xFFF;
+    out1[9].z = (((((u8 *)f1)[35] << 8) | ((u8 *)f1)[34]) >> 4) & 0xFFF;
+    out1[10].x = (((((u8 *)f1)[37] << 8) | ((u8 *)f1)[36]) >> 0) & 0xFFF;
+    out1[10].y = (((((u8 *)f1)[38] << 8) | ((u8 *)f1)[37]) >> 4) & 0xFFF;
+    out1[10].z = (((((u8 *)f1)[40] << 8) | ((u8 *)f1)[39]) >> 0) & 0xFFF;
+    out1[11].x = (((((u8 *)f1)[41] << 8) | ((u8 *)f1)[40]) >> 4) & 0xFFF;
     out1[11].y = 0;
     out1[11].z = 0;
-    out1[12].x = Pose_field((u32 *)f1, 28);
-    out1[12].y = Pose_field((u32 *)f1, 29);
-    out1[12].z = Pose_field((u32 *)f1, 30);
-    out1[13].x = Pose_field((u32 *)f1, 31);
-    out1[13].y = Pose_field((u32 *)f1, 32);
-    out1[13].z = Pose_field((u32 *)f1, 33);
-    out1[14].x = Pose_field((u32 *)f1, 34);
+    out1[12].x = (((((u8 *)f1)[43] << 8) | ((u8 *)f1)[42]) >> 0) & 0xFFF;
+    out1[12].y = (((((u8 *)f1)[44] << 8) | ((u8 *)f1)[43]) >> 4) & 0xFFF;
+    out1[12].z = (((((u8 *)f1)[46] << 8) | ((u8 *)f1)[45]) >> 0) & 0xFFF;
+    out1[13].x = (((((u8 *)f1)[47] << 8) | ((u8 *)f1)[46]) >> 4) & 0xFFF;
+    out1[13].y = (((((u8 *)f1)[49] << 8) | ((u8 *)f1)[48]) >> 0) & 0xFFF;
+    out1[13].z = (((((u8 *)f1)[50] << 8) | ((u8 *)f1)[49]) >> 4) & 0xFFF;
+    out1[14].x = (((((u8 *)f1)[52] << 8) | ((u8 *)f1)[51]) >> 0) & 0xFFF;
     out1[14].y = 0;
     out1[14].z = 0;
-    out1[15].x = Pose_field((u32 *)f1, 35);
-    out1[15].y = Pose_field((u32 *)f1, 36);
+    out1[15].x = (((((u8 *)f1)[53] << 8) | ((u8 *)f1)[52]) >> 4) & 0xFFF;
+    out1[15].y = (((((u8 *)f1)[55] << 8) | ((u8 *)f1)[54]) >> 0) & 0xFFF;
     out1[15].z = ((u8 *)f1)[0x38] << 4; /* PS1-layout: packed stream byte 0x38. */
     out2 = MEMMAP_PTR(SCRATCHPAD(0x1A0));
-    out2[0].x = Pose_field((u32 *)f2, 0);
-    out2[0].y = Pose_field((u32 *)f2, 1);
-    out2[0].z = Pose_field((u32 *)f2, 2);
-    out2[1].x = Pose_field((u32 *)f2, 3);
-    out2[1].y = Pose_field((u32 *)f2, 4);
-    out2[1].z = Pose_field((u32 *)f2, 5);
-    out2[2].x = Pose_field((u32 *)f2, 6);
-    out2[2].y = Pose_field((u32 *)f2, 7);
-    out2[2].z = Pose_field((u32 *)f2, 8);
-    out2[3].x = Pose_field((u32 *)f2, 9);
-    out2[3].y = Pose_field((u32 *)f2, 10);
-    out2[3].z = Pose_field((u32 *)f2, 11);
-    out2[4].x = Pose_field((u32 *)f2, 12);
+    out2[0].x = (((((u8 *)f2)[1] << 8) | ((u8 *)f2)[0]) >> 0) & 0xFFF;
+    out2[0].y = (((((u8 *)f2)[2] << 8) | ((u8 *)f2)[1]) >> 4) & 0xFFF;
+    out2[0].z = (((((u8 *)f2)[4] << 8) | ((u8 *)f2)[3]) >> 0) & 0xFFF;
+    out2[1].x = (((((u8 *)f2)[5] << 8) | ((u8 *)f2)[4]) >> 4) & 0xFFF;
+    out2[1].y = (((((u8 *)f2)[7] << 8) | ((u8 *)f2)[6]) >> 0) & 0xFFF;
+    out2[1].z = (((((u8 *)f2)[8] << 8) | ((u8 *)f2)[7]) >> 4) & 0xFFF;
+    out2[2].x = (((((u8 *)f2)[10] << 8) | ((u8 *)f2)[9]) >> 0) & 0xFFF;
+    out2[2].y = (((((u8 *)f2)[11] << 8) | ((u8 *)f2)[10]) >> 4) & 0xFFF;
+    out2[2].z = (((((u8 *)f2)[13] << 8) | ((u8 *)f2)[12]) >> 0) & 0xFFF;
+    out2[3].x = (((((u8 *)f2)[14] << 8) | ((u8 *)f2)[13]) >> 4) & 0xFFF;
+    out2[3].y = (((((u8 *)f2)[16] << 8) | ((u8 *)f2)[15]) >> 0) & 0xFFF;
+    out2[3].z = (((((u8 *)f2)[17] << 8) | ((u8 *)f2)[16]) >> 4) & 0xFFF;
+    out2[4].x = (((((u8 *)f2)[19] << 8) | ((u8 *)f2)[18]) >> 0) & 0xFFF;
     out2[4].y = 0;
     out2[4].z = 0;
     out2[5].x = 0;
-    out2[5].y = Pose_field((u32 *)f2, 13);
-    out2[5].z = Pose_field((u32 *)f2, 14);
-    out2[6].x = Pose_field((u32 *)f2, 15);
-    out2[6].y = Pose_field((u32 *)f2, 16);
-    out2[6].z = Pose_field((u32 *)f2, 17);
-    out2[7].x = Pose_field((u32 *)f2, 18);
+    out2[5].y = (((((u8 *)f2)[20] << 8) | ((u8 *)f2)[19]) >> 4) & 0xFFF;
+    out2[5].z = (((((u8 *)f2)[22] << 8) | ((u8 *)f2)[21]) >> 0) & 0xFFF;
+    out2[6].x = (((((u8 *)f2)[23] << 8) | ((u8 *)f2)[22]) >> 4) & 0xFFF;
+    out2[6].y = (((((u8 *)f2)[25] << 8) | ((u8 *)f2)[24]) >> 0) & 0xFFF;
+    out2[6].z = (((((u8 *)f2)[26] << 8) | ((u8 *)f2)[25]) >> 4) & 0xFFF;
+    out2[7].x = (((((u8 *)f2)[28] << 8) | ((u8 *)f2)[27]) >> 0) & 0xFFF;
     out2[7].y = 0;
     out2[7].z = 0;
     out2[8].x = 0;
-    out2[8].y = Pose_field((u32 *)f2, 19);
-    out2[8].z = Pose_field((u32 *)f2, 20);
+    out2[8].y = (((((u8 *)f2)[29] << 8) | ((u8 *)f2)[28]) >> 4) & 0xFFF;
+    out2[8].z = (((((u8 *)f2)[31] << 8) | ((u8 *)f2)[30]) >> 0) & 0xFFF;
     out1[0].x = (s16)(out1[0].x << 4) >> 4;
     out1[0].y = (s16)(out1[0].y << 4) >> 4;
```
