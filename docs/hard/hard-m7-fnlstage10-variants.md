# Stage FUNCTIONAL pass 10 — measured C variants

BASE `961a0a95cf550ffadcf68ac4e189149ac7d15e32`. Figures give differing lines / score / compiled bytes in the full NON_MATCHING link. Where present, the ordinary figure isolates the named function with the other functions in their retail build configuration. Each patch applies to the indicated revision.

## Shared prerequisites

### P072-961a0a95-late-reset

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -315,2 +315 @@
-        D_800BC7D4 = 0;
-        e = PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x24)); /* PS1-layout: the plain rec->f24 lets the scheduler hoist this load above the two stores (14 lines differ, 196 B not 200 B) */
+        e = PS1_P(StgRec, rec->f24);
@@ -319,0 +319 @@
+        D_800BC7D4 = 0;
```

### P042-961a0a95-common-load

```diff
--- src/ovl/st05/trial_opening.c
+++ src/ovl/st05/trial_opening.c
@@ -1063,2 +1063 @@
-    /* device: mid-record extern view (D8), refused */
-    u32 count = D_800C1BA0[index].count;
+    u32 count = PS1_P(Rec16, (index * 3) * sizeof(Rec16) + PS1_A(D_800C1B94))->zero;
@@ -1065,0 +1065,4 @@
+    u32 row_offset = (u32)index * sizeof(St05Row);
+    u32 price;
+    u32 price_addr = row_offset + PS1_A(&D_801379E4[0].f18[0]) + count * sizeof(u32);
+    price = *PS1_P(u32, price_addr);
@@ -1067,4 +1070,2 @@
-        distance = ((u32)D_801379E4[index].limit[3] - (*(u32 *)((u8 *)rec + 0x48) /* PS1-layout */ & ~3)) / 15;
-        Moji_set_price(D_801379E4[index].f18[3] + distance * distance);
-    } else {
-        Moji_set_price(D_801379E4[index].f18[count]);
+        distance = (*PS1_P(u32, row_offset + PS1_A(&D_801379E4[0].limit[3])) - (PS1_GET_HALF_PAIR_WORD(rec->f48, rec->f4A) & ~3u)) / 15;
+        price += distance * distance;
@@ -1071,0 +1073 @@
+    Moji_set_price(price);
```

### P048-961a0a95-peer-child

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1283 +1283 @@
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
```

### P026-961a0a95-direct-count

```diff
--- src/ovl/st05/vertical_scene_actors.c
+++ src/ovl/st05/vertical_scene_actors.c
@@ -389,0 +390,2 @@
+typedef struct { u8 pad[4]; u16 frames; u8 gap[4]; s16 bearing; } TurnTimer;
+PS1_LAYOUT(TurnTimer,12);
@@ -391 +393 @@
-    u8 *countdown = (u8 *)rec + 0x368; /* PS1-layout: the countdown-record; its halfword at +4 is the step's countdown, at +0xA the wander angle */
+    TurnTimer *countdown = PS1_P(TurnTimer, PS1_A(rec) + 0x368); /* PS1-layout: the countdown-record; its halfword at +4 is the step's countdown, at +0xA the wander angle */
@@ -402 +404 @@
-        *(s16 *)(countdown + 4) /* PS1-layout */ = 0x28;
+        countdown->frames = 0x28;
@@ -405,2 +407 @@
-        rec->f56 = (rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, rec->f56, rec->f64)) & 0xFFF;
-        frames_left = *(u16 *)(countdown + 4) /* PS1-layout */ - 1;
+        rec->f56 = (rec->f56 + func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, rec->f64)) & 0xFFF;
@@ -411 +412 @@
-        *(s16 *)(countdown + 4) /* PS1-layout */ = 0x14;
+        countdown->frames = 0x14;
@@ -414,5 +415,2 @@
-        angle = rec->f56 + *(s16 *)(countdown + 0xA) /* PS1-layout */;
-        *(u16 *)(countdown + 0xA) /* PS1-layout */ = (*(u16 *)(countdown + 0xA) /* PS1-layout */ + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, angle & 0xFFF, rec->f64)) & 0xFFF;
-        countdown++; /* the no-op pair is what the permuter found to give the original's schedule (the load of the countdown after the store) */
-        countdown--;
-        frames_left = *(u16 *)(countdown + 4) /* PS1-layout */ - 1;
+        angle = rec->f56 + countdown->bearing;
+        countdown->bearing = (countdown->bearing + func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), angle & 0xFFF, rec->f64)) & 0xFFF;
@@ -420,2 +418 @@
-        *(u16 *)(countdown + 4) /* PS1-layout */ = frames_left;
-        if (((u32)frames_left << 16) == 0) {
+        if (--countdown->frames == 0) {
@@ -425,2 +421,0 @@
-    case 4:
-        break; /* empty, for matching only: without the case the switch compiles to another dispatch (measured: 312 bytes against 304) */
```

### P043-961a0a95-volatile-count

```diff
--- src/ovl/st05/timed_trial.c
+++ src/ovl/st05/timed_trial.c
@@ -1076 +1076 @@
-            count = D_800C1BA0[(s8)rec->f0F].count;
+            count = *PS1_P(volatile u32, PS1_A(&D_800C1B94[0].zero) + ((s8)rec->f0F * 3) * sizeof(Rec16));
@@ -1079 +1079 @@
-                D_800C1BA0[(s8)rec->f0F].count = count + 1;
+                *PS1_P(u32, PS1_A(&D_800C1B94[0].zero) + ((s8)rec->f0F * 3) * sizeof(Rec16)) = count + 1;
```

### P001-961a0a95-scratch-half-first

```diff
--- src/ovl/st00/text.c
+++ src/ovl/st00/text.c
@@ -168,0 +169,5 @@
+typedef struct { u8 x, y, xmax, ymax; u16 w, h; u32 descriptor, first, mode; } EntryViewport;
+PS1_LAYOUT(EntryViewport, 20);
+typedef struct { u8 x,y,w,h; u32 descriptor; } EntryRect;
+PS1_LAYOUT(EntryRect, 8);
+extern EntryRect D_80164004[];
@@ -169,0 +175,2 @@
+    EntryViewport *view = (EntryViewport *)MEMMAP_PTR(SCRATCHPAD(0x40));
+    EntryRect *rect;
@@ -175 +182 @@
-    Backdrop_load_layers(PS1_P(void, D_8011A6F0[D_800C1B61[0]]));
+    Backdrop_load_layers(PS1_P(void, *PS1_P(u32, PS1_A(D_8011A6F0) + (u32)(s32)D_800C1B61[0] * 4)));
@@ -178,13 +185,14 @@
-    w = STAGE_RECT_W(val);
-    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
-    h = STAGE_RECT_H(val);
-    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
-    x = STAGE_RECT_X(val);
-    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
-    y = STAGE_RECT_Y(val);
-    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
-    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
-    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
-    val = STAGE_RECT_WORD(val);
-    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
-    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = val;
+    rect = PS1_P(EntryRect, PS1_A(D_80164004) + (u32)val);
+    w = rect->w;
+    h = rect->h;
+    view->w = w;
+    view->h = h;
+    x = rect->x;
+    view->x = x;
+    y = rect->y;
+    view->xmax = w + x;
+    view->y = y;
+    view->ymax = h + y;
+    val = rect->descriptor;
+    view->first = STAGE_CLEAR_FIRST;
+    view->descriptor = val;
@@ -215 +223 @@
-    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_8011AC40[D_800C1B61[0]];
+    view->mode = D_8011AC40[D_800C1B61[0]];
```

### P058-961a0a95-reuse-head

```diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -815,12 +815,30 @@
-void Stg_init_actor_with_children(StgRec *actor) {
-    s32 hit_points;
-    u8 *group;
-    u8 *kind_row;
-    s16 slot; /* a halfword (width recovered from the asm's sign-extensions, so a MATCHING form, not a device): the original sign-extends the counter after every step (a shift-left / shift-right-arithmetic by 16 pair at the loop tails and before the index scaling), which only a 16-bit variable produces; with an s32 49 lines differ, 968 -> 912 B, and the pairs are gone (formlint) */
-    u8 *child;
-    u8 *extra_rec; /* the fifth record read once for the 8-byte copy pair: the original loads the slot word one time there and reuses it (without this local the function is 8 B longer, the slot word reloaded for each access) */
-    u8 *extra;
-
-    group = (u8 *)actor + 0x328; /* PS1-layout: the group, its pool slot addresses at +0x50..+0x5C and the effect object at +0x4C */
-    if (!(actor->f0F & 0x40)) {
-        slot = 0;
+typedef struct { u8 f0C, f0D, f0E, f0F; } ChildParams;
+typedef struct { u8 head[12]; ChildParams params; } ChildHead;
+typedef struct St09ChildSpawnRow {
+u8 kind, f01, f02, f03, f04, f05, f06, turn;
+ChildParams params; StgPos pos;
+} St09ChildSpawnRow;
+PS1_LAYOUT(St09ChildSpawnRow, 0x14);
+typedef struct StgChildrenGroup {
+u16 flags; u8 pad02[2]; u32 f04, f08; u8 pad0C[8]; u32 f14, f18;
+u8 pad1C[0xC]; u32 f28; u8 pad2C[8]; u32 f34, f38, f3C, f40, f44, f48;
+u32 slots[5];
+} StgChildrenGroup;
+PS1_LAYOUT(StgChildrenGroup, 0x60);
+typedef struct StgChildrenRec { STG_REC_HEAD_PREFIX u8 f0F; STG_REC_010 STG_REC_0C4_GENERIC STG_REC_0CC STG_REC_180_GENERIC STG_REC_2C8 STG_REC_308_EFFECT StgChildrenGroup children; } StgChildrenRec;
+PS1_LAYOUT(StgChildrenRec, 0x388);
+STATIC_ASSERT(STG_OFF(StgChildrenRec, children.slots) == 0x374, children_slot_start);
+
+void Stg_init_actor_with_children(StgRec *rec) {
+    s32 k;
+    StgChildrenGroup *g;
+    St09ChildSpawnRow *row;
+    s16 i;
+    u8 *o;
+    StgMove *m;
+    u8 *n;
+    ChildHead *head;
+
+    g = &((StgChildrenRec *)rec)->children; /* PS1-layout: the group, its pool slot addresses at +0x50..+0x5C and the effect object at +0x4C */
+    if (!(rec->f0F & 0x40)) {
+        i = 0;
@@ -828,7 +846,7 @@
-            child = func_80031618();
-            *(u32 *)(group + 0x50 + slot * 4) = PS1_A(child); /* PS1-layout */
-            if (child != NULL) {
-                *child = 9;
-                PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))[2] = 0xF; /* PS1-layout */
-                PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))[3] = 1; /* PS1-layout */
-                PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))[0xC] = ((u8 *)actor)[3] >> 4; /* PS1-layout */
+            o = func_80031618();
+            (&g->slots[1])[i] = PS1_A(o); /* PS1-layout */
+            if (o != NULL) {
+                *o = 9;
+                PS1_P(u8, (&g->slots[1])[i])[2] = 0xF; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[3] = 1; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[0xC] = rec->f03 >> 4; /* PS1-layout */
@@ -836,4 +854,4 @@
-                func_80031824((u8 *)actor);
-                while (slot == 0) {
-                    slot = slot - 1;
-                    func_80031988(PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))); /* PS1-layout */
+                func_80031824((u8 *)rec);
+                while (i == 0) {
+                    i = i - 1;
+                    func_80031988(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
@@ -843,25 +861,25 @@
-            slot = slot + 1;
-        } while (slot < 4);
-        actor->f0D = PS1_P(u8, *(u32 *)(group + 0x58))[1]; /* PS1-layout */
-        actor->f0E = PS1_P(u8, *(u32 *)(group + 0x5C))[1]; /* PS1-layout */
-        extra = Pool_take_class20_actor();
-        *(u32 *)(group + 0x4C) = PS1_A(extra); /* PS1-layout */
-        if (extra != NULL) {
-            kind_row = D_8011C9A0 + actor->f0C * 0x14;
-            *extra = kind_row[0];
-            PS1_P(u8, *(u32 *)(group + 0x4C))[2] = kind_row[2]; /* PS1-layout */
-            PS1_P(u8, *(u32 *)(group + 0x4C))[3] = kind_row[3]; /* PS1-layout */
-            PS1_P(u8, *(u32 *)(group + 0x4C))[4] = kind_row[4]; /* PS1-layout */
-            PS1_P(u8, *(u32 *)(group + 0x4C))[5] = kind_row[5]; /* PS1-layout */
-            /* device: table-word copy over f0C..f0F, refused 2026-11-10 */
-            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C)) + 0xC) = *(u32 *)(kind_row + 8); /* PS1-layout */
-            extra_rec = PS1_P(u8, *(u32 *)(group + 0x4C)); /* PS1-layout */
-            *(P8 *)(extra_rec + 0x2C) = *(P8 *)(kind_row + 0xC); /* PS1-layout */
-            *(P8 *)(extra_rec + 0x14) = *(P8 *)(extra_rec + 0x2C); /* PS1-layout */
-            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x1C) = *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x34) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x14) << 16;
-            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x20) = *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x38) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x16) << 16;
-            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x24) = *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x3C) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x18) << 16;
-            *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x54) = *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x5C) = 0;
-            *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x56) = *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x5E) = kind_row[7] << 4;
-            *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x58) = *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x60) = 0;
-            PS1_P(u8, *(u32 *)(group + 0x4C))[0xD] = ((u8 *)actor)[1]; /* PS1-layout */
+            i = i + 1;
+        } while (i < 4);
+        rec->f0D = PS1_P(u8, g->slots[3])[1]; /* PS1-layout */
+        rec->f0E = PS1_P(u8, g->slots[4])[1]; /* PS1-layout */
+        n = Pool_take_class20_actor();
+        g->slots[0] = PS1_A(n); /* PS1-layout */
+        if (n != NULL) {
+            row = PS1_P(St09ChildSpawnRow, PS1_A(D_8011C9A0) + (u32)(s32)rec->f0C * sizeof(*row));
+            *n = row->kind;
+            PS1_P(u8, g->slots[0])[2] = row->f02; /* PS1-layout */
+            PS1_P(u8, g->slots[0])[3] = row->f03; /* PS1-layout */
+            PS1_P(u8, g->slots[0])[4] = row->f04; /* PS1-layout */
+            PS1_P(u8, g->slots[0])[5] = row->f05; /* PS1-layout */
+            head = PS1_P(ChildHead, g->slots[0]);
+            head->params = row->params;
+            m = (StgMove *)head; /* PS1-layout */
+            m->pos2 = row->pos; /* PS1-layout */
+            m->pos = m->pos2; /* PS1-layout */
+            PS1_P(StgMove, g->slots[0])->fix.x = PS1_P(StgMove, g->slots[0])->fix2.x = (u32)(s32)PS1_P(StgMove, g->slots[0])->pos.x << 16;
+            PS1_P(StgMove, g->slots[0])->fix.y = PS1_P(StgMove, g->slots[0])->fix2.y = (u32)(s32)PS1_P(StgMove, g->slots[0])->pos.y << 16;
+            PS1_P(StgMove, g->slots[0])->fix.z = PS1_P(StgMove, g->slots[0])->fix2.z = (u32)(s32)PS1_P(StgMove, g->slots[0])->pos.z << 16;
+            PS1_P(StgMove, g->slots[0])->rot.x = PS1_P(StgMove, g->slots[0])->rot2.x = 0;
+            PS1_P(StgMove, g->slots[0])->rot.y = PS1_P(StgMove, g->slots[0])->rot2.y = row->turn << 4;
+            PS1_P(StgMove, g->slots[0])->rot.z = PS1_P(StgMove, g->slots[0])->rot2.z = 0;
+            PS1_P(u8, g->slots[0])[0xD] = rec->f01; /* PS1-layout */
@@ -869,2 +887,2 @@
-            func_80031824((u8 *)actor);
-            slot = 0;
+            func_80031824((u8 *)rec);
+            i = 0;
@@ -872,3 +890,3 @@
-                func_80031988(PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))); /* PS1-layout */
-                slot = slot + 1;
-            } while (slot < 4);
+                func_80031988(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
+                i = i + 1;
+            } while (i < 4);
@@ -878,29 +896,29 @@
-    actor->f54 = 0;
-    actor->f58 = 0;
-    *(u32 *)((u8 *)actor + 0x44) = 0; /* PS1-layout */
-    *(u32 *)((u8 *)actor + 0x48) = 0; /* PS1-layout */
-    *(u32 *)((u8 *)actor + 0x64) = 0; /* PS1-layout */
-    actor->f00 |= 2;
-    func_8002F9C4((u8 *)actor, NULL);
-    actor->f158 = 0x02000200;
-    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
-    *(u32 *)(group + 0x34) = 0; /* PS1-layout */
-    *(u32 *)(group + 0x38) = 0; /* PS1-layout */
-    *(u32 *)(group + 0x3C) = 0; /* PS1-layout */
-    *(u32 *)(group + 0x40) = 0; /* PS1-layout */
-    *(u32 *)(group + 0x44) = 0; /* PS1-layout */
-    *(u32 *)(group + 0x48) = 0; /* PS1-layout */
-    *(u16 *)group = 6;
-    *(u32 *)(group + 4) = 0; /* PS1-layout */
-    *(u32 *)(group + 8) = 0; /* PS1-layout */
-    *(u32 *)(group + 0x14) = 0; /* PS1-layout */
-    *(u32 *)(group + 0x18) = 0; /* PS1-layout */
-    *(u32 *)(group + 0x28) = 0; /* PS1-layout */
-    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f78 = PS1_A(D_8011DF24);
-    actor->fB2 = actor->fB0 = actor->f6E = hit_points;
-    actor->pos.y = func_80048E6C((u8 *)actor);
-    actor->f20 = (u32)(s32)actor->pos.y << 16;
-    actor->f08 = 1;
-    if (actor->f0F & 0x40) {
-        actor->f09 = 2;
+    rec->f54 = 0;
+    rec->f58 = 0;
+    STG_SET_HALF_PAIR(rec->f44, rec->f46, 0, 0); /* PS1-layout */
+    STG_SET_HALF_PAIR(rec->f48, rec->f4A, 0, 0); /* PS1-layout */
+    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0); /* PS1-layout */
+    rec->f00 |= 2;
+    func_8002F9C4((u8 *)rec, NULL);
+    rec->f158 = 0x02000200;
+    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0); /* f15E is set below. */
+    g->f34 = 0; /* PS1-layout */
+    g->f38 = 0; /* PS1-layout */
+    g->f3C = 0; /* PS1-layout */
+    g->f40 = 0; /* PS1-layout */
+    g->f44 = 0; /* PS1-layout */
+    g->f48 = 0; /* PS1-layout */
+    g->flags = 6;
+    g->f04 = 0; /* PS1-layout */
+    g->f08 = 0; /* PS1-layout */
+    g->f14 = 0; /* PS1-layout */
+    g->f18 = 0; /* PS1-layout */
+    g->f28 = 0; /* PS1-layout */
+    k = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8] << 4;
+    rec->f78 = PS1_A(D_8011DF24);
+    rec->fB2 = rec->fB0 = rec->f6E = k;
+    rec->pos.y = func_80048E6C((u8 *)rec);
+    rec->f20 = (u32)(s32)rec->pos.y << 16;
+    rec->f08 = 1;
+    if (rec->f0F & 0x40) {
+        rec->f09 = 2;
@@ -908,4 +926,4 @@
-        actor->f09 = 0;
-    }
-    *(u16 *)((u8 *)actor + 0xA) = 0; /* PS1-layout: the state byte and the one after it */ /* PS1-layout: a halfword over state and f0B */
-    actor->f15E = 0x4210;
+        rec->f09 = 0;
+    }
+    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* PS1-layout: the state byte and the one after it */ /* PS1-layout: a halfword over state and f0B */
+    rec->f15E = 0x4210;
```

### P047-961a0a95-pair-copy

```diff
--- src/ovl/st06/path_movers_and_talkers.c
+++ src/ovl/st06/path_movers_and_talkers.c
@@ -45,3 +45,2 @@
-    /* device: write-only local (D6), refused */
-    StgPos from; /* copied from the path like `to`, never read */
-    StgPos to;
+    struct Stops { StgPos end[2]; } path;
+    StgPos *to;
@@ -55,7 +54,2 @@
-    if (r->f36A == 0) {
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0]; /* PS1-layout: a pointer word over f364 and f366 */
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1]; /* PS1-layout */
-    } else {
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1]; /* PS1-layout */
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0]; /* PS1-layout */
-    }
+    path = *PS1_P(struct Stops, g->f3C);
+    to = &path.end[r->f36A == 0];
@@ -64 +58 @@
-        r->f56 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)&to);
+        r->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(r->pos), PS1_STGPOS_VECTOR_ARG((*to)));
@@ -91 +85 @@
-            stop = PS1_P(StgPos, g->f3C)[g->f43 + 2]; /* PS1-layout: the stops start at +0x10 of the table */
+            stop = *PS1_P(StgPos, g->f3C + (g->f43 + 2) * sizeof(StgPos)); /* PS1-layout: the stops start at +0x10 of the table */
@@ -100 +94 @@
-                r->pos.x = to.x;
+                r->pos.x = to->x;
@@ -148,2 +142,2 @@
-            if (r->pos.x >= to.x) {
-                r->pos.x = to.x;
+            if (r->pos.x >= to->x) {
+                r->pos.x = to->x;
@@ -153,2 +147,2 @@
-        } else if (to.x >= r->pos.x) {
-            r->pos.x = to.x;
+        } else if (to->x >= r->pos.x) {
+            r->pos.x = to->x;
@@ -162 +156 @@
-        top = to.y;
+        top = to->y;
@@ -175 +169 @@
-        r->f56 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)&to);
+        r->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(r->pos), PS1_STGPOS_VECTOR_ARG((*to)));
```

### P059-961a0a95-impact-horizontal

```diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -2041,2 +2041 @@
-    u32 *hit_word = (u32 *)((u8 *)rec + 0x35C); /* PS1-layout: the word +0x35C, low 24 bits the damage, 0x38000000 the hit modes */
-    s32 damage = *hit_word & 0xFFFFFF;
+    s32 damage = PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0xFFFFFF;
@@ -2044,0 +2044 @@
+    SVECTOR impact;
@@ -2047 +2047 @@
-        if (*hit_word & 0x38000000) {
+        if (PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x38000000) {
@@ -2051 +2051 @@
-                damage = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9];
+                damage = PS1_P(u8, *PS1_P(u32, D_80098844 + sizeof(u32) * rec->f02))[9];
@@ -2055 +2055 @@
-                if ((*hit_word & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
+                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, *PS1_P(u32, D_80098844 + sizeof(u32) * rec->f02))[9]) {
@@ -2059,2 +2059,6 @@
-                    if (rec->f36A & 1) {
-                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364)); /* PS1-layout: the target vector, f364 is its first halfword */
+                    impact.vx = rec->f364;
+                    impact.vy = 0;
+                    impact.vz = rec->f368;
+                    impact.pad = 0;
+                    if (PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
+                        bearing = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(rec->pos), &impact); /* PS1-layout: the target vector, f364 is its first halfword */
@@ -2067 +2071 @@
-                        bearing = Bearing_between_svec(to_origin, (SVECTOR *)((u8 *)rec + 0x364)); /* PS1-layout: the target vector, f364 is its first halfword */
+                        bearing = Bearing_between_svec(to_origin, &impact); /* PS1-layout: the target vector, f364 is its first halfword */
@@ -2071 +2075 @@
-                    *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: state and f0B */
+                    PS1_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* PS1-layout: state and f0B */
@@ -2077 +2081 @@
-                if ((*hit_word & 0x20000000) == 0) {
+                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0) {
@@ -2079 +2083 @@
-                    if ((s16)rec->f352 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
+                    if ((s16)rec->f352 >= PS1_P(u8, *PS1_P(u32, D_80098844 + sizeof(u32) * rec->f02))[9]) {
```

### P065-961a0a95-delta-direct

```diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1707 +1707,2 @@
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
@@ -1717 +1718 @@
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
+        actorpos = &rec->pos;
@@ -1719 +1720 @@
-        plpos = (SVECTOR *)&pl->pos;
+        plpos = &pl->pos;
@@ -1723 +1724 @@
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
@@ -1729 +1730 @@
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
```

### P064-961a0a95-whole-object-copy

```diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -23 +23 @@
-s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
+s32 func_80031F84(SVECTOR *pos, SVECTOR *sub, s16 angle, s32 flag);
@@ -3107,3 +3107,4 @@
-    u8 *ext;
-    u32 flags;
-    u32 step;
+    StgSubTail *tail;
+    u32 hit_word;
+    u32 damage;
+    SVECTOR bearing;
@@ -3111,3 +3112,2 @@
-    s32 lim; /* int, not u8: the compare below is signed (slt) */
-    /* kept s8: widening replaces the return-path byte sign extension and shrinks the function by 4 bytes */
-    s8 ret;
+    s32 limit; /* int, not u8: the compare below is signed (slt) */
+    s8 ret; /* the callers test the signed byte */
@@ -3116,8 +3116,7 @@
-    ext = (u8 *)rec + 0x348 /* PS1-layout */; /* kept in a register from the start, the tail reads +0x354 through it */
-    flags = *(u32 *)((u8 *)rec + 0x368) /* PS1-layout */;
-    step = flags & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
-    lim = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]; /* PS1-layout: limit byte at descriptor +9 */
-    if (step != 0 && (flags & 0x38000000)) {
-        u32 left;
-        /* store order kept for the match: the halfword copy fB2 = f6E has to be loaded separately from the one the subtraction reads */
-        rec->f354.w = (u16)rec->f354.w + step;
+    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
+    hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
+    damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
+    limit = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]; /* PS1-layout: limit byte at descriptor +9 */
+    if (damage != 0 && (hit_word & 0x38000000)) {
+        u32 life_left;
+        rec->f354.w = (u16)rec->f354.w + damage;
@@ -3125,3 +3124,3 @@
-        left = (u16)rec->f6E - step;
-        rec->f6E = left;
-        if ((s16)left < 0) {
+        life_left = (u16)rec->f6E - damage;
+        rec->f6E = life_left;
+        if ((s16)life_left < 0) {
@@ -3130,2 +3129,3 @@
-        hit = func_80031F84(&rec->pos, (u8 *)rec + 0x370 /* PS1-layout */, rec->f56, 0);
-        *(u32 *)&rec->f354 = hit;
+        __builtin_memcpy(&bearing, (const u8 *)rec + STG_OFF(StgRec, f370), sizeof(bearing));
+        hit = func_80031F84(PS1_STGPOS_VECTOR_ARG(rec->pos), &bearing, rec->f56, 0);
+        STG_SET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y, hit);
@@ -3133,2 +3133 @@
-        /* assignment inside the short-circuit condition kept: a plain ret = 1 before the if changes the scheduling */
-        if (lim < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
+        if (limit < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
@@ -3138 +3137 @@
-            if (*(u32 *)&rec->f354 & 0xFFFF0000) {
+            if (PS1_GET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y) & 0xFFFF0000) {
@@ -3146 +3145 @@
-        hit = *(u32 *)(ext + 0xC) /* PS1-layout */;
+        hit = tail->fC;
@@ -3148,4 +3147,3 @@
-            *(u32 *)(ext + 0xC) = hit + 0x800; /* PS1-layout */
-        }
-        /* word-wide high-half clear kept: a halfword store sh replaces the lhu/nop/sw and shrinks the function by 8 bytes */
-        *(u32 *)(ext + 0xC) = *(u16 *)(ext + 0xC); /* PS1-layout */
+            tail->fC = hit + 0x800;
+        }
+        tail->fC = (u16)tail->fC; /* the word keeps its low half: the high half is cleared */
```

### P049-45555e45-edge-before-step

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -2507,0 +2508,2 @@
+typedef struct { u8 x, z, flags, reserved[5]; } RouteWaypoint;
+PS1_LAYOUT(RouteWaypoint, 8);
@@ -2516 +2518 @@
-    s32 at_corner;
+    int at_corner;
@@ -2534,2 +2536,2 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ -2544,2 +2546,3 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            cell_z = cell_z - 65;
+            step = ((sub->dir >> 1) & 1);
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
```

### P069-961a0a95-copied-point

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1640,0 +1641,3 @@
+static __inline__ void Stg_copy_position(StgPos *dst, const SVECTOR *src) {
+    __builtin_memcpy(dst, src, sizeof(*dst));
+}
@@ -1649 +1652 @@
-        fx->f38 = *(StgPos *)&rec->f180[2]; /* PS1-layout */
+        Stg_copy_position(&fx->f38, &rec->f180[2]); /* PS1-layout */
@@ -1657,3 +1660,3 @@
-        *(u32 *)((u8 *)rec + 0x8) = 0; /* PS1-layout */
-        *(u32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */
-        rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
+        PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0); /* PS1-layout */
+        PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0); /* PS1-layout */
+        do { Stg_copy_position(&rec->pos, &rec->f180[2]); } while (0); /* PS1-layout */
```

### P073-a167accf-translated-tables

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2151 +2151,2 @@
-        for (i = 8; i >= 0; --i) actor->parts[i].w = 0x4210;
+        u32 brightness = 0x4210;
+        for (i = 8; i >= 0; --i) actor->parts[i].w = brightness;
@@ -2158,2 +2159,2 @@
-        Bearing_in_opposed_windows_svec((SVECTOR *)&actor->pos, actor->rot.y, 0x20,
-                      (SVECTOR *)&player->pos, player->rot.y, 0x800))
+        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos), actor->rot.y, 0x20,
+                      PS1_STGPOS_VECTOR_ARG(player->pos), player->rot.y, 0x800))
@@ -2164 +2165 @@
-    y = (s8)((u16)D_800BBCF8[phase] >> 8) - 1;
+    y = (s8)((u16)*PS1_P(s16, PS1_A(D_800BBCF8) + (u32)(phase) * sizeof(s16)) >> 8) - 1;
@@ -2168 +2169 @@
-    PS1_FN(StgFn, D_8011AB08[actor->f09])((StgRec *)actor);
+    PS1_FN(StgFn, *PS1_P(u32, PS1_A(D_8011AB08) + (u32)(actor->f09) * sizeof(u32)))((StgRec *)actor);
@@ -2175 +2176 @@
-            PS1_FN(StgFn, handlers[tail->components[i].index])((StgRec *)actor);
+            PS1_FN(StgFn, *PS1_P(u32, PS1_A(handlers) + (u32)(tail->components[i].index) * sizeof(u32)))((StgRec *)actor);
@@ -2178,2 +2179,2 @@
-    if (tail->flags & 2) PS1_FN(StgFn, D_8011AB40[tail->handlerBC])((StgRec *)actor); /* PS1-layout */
-    if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
+    if (tail->flags & 2) PS1_FN(StgFn, *PS1_P(u32, PS1_A(D_8011AB40) + (u32)(tail->handlerBC) * sizeof(u32)))((StgRec *)actor); /* PS1-layout */
+    if (tail->flags & 0x400) PS1_FN(StgFn, *PS1_P(u32, PS1_A(D_8011AB38) + (u32)(tail->handlerB4) * sizeof(u32)))((StgRec *)actor); /* PS1-layout */
@@ -2183 +2184 @@
-        *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
+        PS1_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0); /* PS1-layout */
```

### P010-961a0a95-key-after-x

```diff
--- src/ovl/st00/text_80111718.c
+++ src/ovl/st00/text_80111718.c
@@ -1059,0 +1060,2 @@
+    u32 key;
+    u8 state;
@@ -1062,3 +1064,4 @@
-    obj->f38.x = D_8011C940[obj->f03 * 3];
-    obj->f38.y = D_8011C942[obj->f03 * 3];
-    obj->f38.z = D_8011C944[obj->f03 * 3];
+    obj->f38.x = *PS1_P(s16, PS1_A(D_8011C940) + 6u * obj->f03 + 0);
+    key = obj->f03;
+    obj->f38.y = *PS1_P(s16, PS1_A(D_8011C940) + 6u * key + 2);
+    obj->f38.z = *PS1_P(s16, PS1_A(D_8011C940) + 6u * key + 4);
```

### P055-961a0a95-edge-before-step

```diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1576,0 +1577,2 @@
+typedef struct { u8 x, z, flags, reserved[5]; } RouteWaypoint;
+PS1_LAYOUT(RouteWaypoint, 8);
@@ -1585 +1587 @@
-    s32 at_corner;
+    int at_corner;
@@ -1603,2 +1605,2 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ -1613,2 +1615,3 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            cell_z = cell_z - 65;
+            step = ((sub->dir >> 1) & 1);
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
```

### P080-961a0a95-z-only

```diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1026,0 +1027,2 @@
+    s32 current;
+    s32 edge;
@@ -1029,3 +1031,3 @@
-    case 0: row = (StgTriggerRow *)D_8011C190 + rec->f0C; break;
-    case 1: row = (StgTriggerRow *)D_8011C1E4 + rec->f0C; break;
-    default: row = (StgTriggerRow *)D_8011C1F0 + rec->f0C; break;
+    case 0: row = PS1_P(StgTriggerRow, PS1_A(D_8011C190) + (u32)rec->f0C * sizeof(StgTriggerRow)); break;
+    case 1: row = PS1_P(StgTriggerRow, PS1_A(D_8011C1E4) + (u32)rec->f0C * sizeof(StgTriggerRow)); break;
+    default: row = PS1_P(StgTriggerRow, PS1_A(D_8011C1F0) + (u32)rec->f0C * sizeof(StgTriggerRow)); break;
@@ -1046 +1048,3 @@
-    hit = row->z > D_800B51C8[0];
+    current = *(const volatile s16 *)&D_800B51C8[0];
+    edge = ((const volatile StgTriggerRow *)row)->z;
+    hit = current < edge;
```

### P052-961a0a95-scratch-half-first

```diff
--- src/ovl/st07/attract_demo.c
+++ src/ovl/st07/attract_demo.c
@@ -62,0 +63,5 @@
+typedef struct { u8 x, y, xmax, ymax; u16 w, h; u32 descriptor, first, mode; } EntryViewport;
+PS1_LAYOUT(EntryViewport, 20);
+typedef struct { u8 x,y,w,h; u32 descriptor; } EntryRect;
+PS1_LAYOUT(EntryRect, 8);
+extern EntryRect D_80164004[];
@@ -63,0 +69,2 @@
+    EntryViewport *view = (EntryViewport *)MEMMAP_PTR(SCRATCHPAD(0x40));
+    EntryRect *rect;
@@ -69 +76 @@
-    Backdrop_load_layers(PS1_P_LOW(void, D_80105658[D_800C1B61[0]]));
+    Backdrop_load_layers(PS1_P_LOW(void, *PS1_P(u32, PS1_A(D_80105658) + (u32)(s32)D_800C1B61[0] * 4)));
@@ -71,14 +78,15 @@
-    w = STAGE_RECT_W(off);
-    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
-    h = STAGE_RECT_H(off);
-    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
-    x = STAGE_RECT_X(off);
-    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
-    y = STAGE_RECT_Y(off);
-    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
-    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
-    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
-    off = STAGE_RECT_WORD(off);
-    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
-    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
-    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_80105760[D_800C1B61[0]];
+    rect = PS1_P(EntryRect, PS1_A(D_80164004) + (u32)off);
+    w = rect->w;
+    h = rect->h;
+    view->w = w;
+    view->h = h;
+    x = rect->x;
+    view->x = x;
+    y = rect->y;
+    view->xmax = w + x;
+    view->y = y;
+    view->ymax = h + y;
+    off = rect->descriptor;
+    view->first = STAGE_CLEAR_FIRST;
+    view->descriptor = off;
+    view->mode = D_80105760[D_800C1B61[0]];
```

### P038-961a0a95-edge-before-step

```diff
--- src/ovl/st05/stage_objects.c
+++ src/ovl/st05/stage_objects.c
@@ -4300,0 +4301,2 @@
+typedef struct { u8 x, z, flags, reserved[5]; } RouteWaypoint;
+PS1_LAYOUT(RouteWaypoint, 8);
@@ -4309 +4311 @@
-    s32 at_corner;
+    int at_corner;
@@ -4327,2 +4329,2 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ -4337,2 +4339,3 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            cell_z = cell_z - 65;
+            step = ((sub->dir >> 1) & 1);
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
```

### P007-961a0a95-delta-direct

```diff
--- src/ovl/st00/text_8010A9C8.c
+++ src/ovl/st00/text_8010A9C8.c
@@ -3138 +3138,2 @@
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
@@ -3149,2 +3150,2 @@
-        plpos = (SVECTOR *)&pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: the position */
+        plpos = &pl->pos;
+        actorpos = &rec->pos;
@@ -3154 +3155 @@
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
@@ -3160 +3161 @@
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
```

### P070-961a0a95-reversed-samples

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1682 +1682 @@
-    u8 *sub = (u8 *)r + 0x308; /* PS1-layout */
+    s32 *cached = PS1_P(s32, PS1_A(r) + 0x348); /* PS1-layout */
@@ -1688,4 +1688,7 @@
-    if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
-        if ((s16)r->f368 != (s16)r->f328) {
-            first = r->f368 & 0xfff;
-            second = r->f328 & 0xfff;
+    s16 current, target;
+    if (*cached == r->f80) { /* PS1-layout */
+        current = r->f328;
+        target = r->f368;
+        if (target != current) {
+            first = target & 0xfff;
+            second = current & 0xfff;
@@ -1727 +1730 @@
-    *(s32 *)(sub + 0x40) = r->f80; /* PS1-layout */
+    *cached = r->f80; /* PS1-layout */
```

### P084-961a0a95-reversed-samples

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1476 +1476 @@
-    u8 *sub = (u8 *)r + 0x308; /* PS1-layout */
+    s32 *cached = PS1_P(s32, PS1_A(r) + 0x348); /* PS1-layout */
@@ -1482,4 +1482,7 @@
-    if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
-        if ((s16)r->f368 != (s16)r->f328) {
-            first = r->f368 & 0xfff;
-            second = r->f328 & 0xfff;
+    s16 current, target;
+    if (*cached == r->f80) { /* PS1-layout */
+        current = r->f328;
+        target = r->f368;
+        if (target != current) {
+            first = target & 0xfff;
+            second = current & 0xfff;
@@ -1521 +1524 @@
-    *(s32 *)(sub + 0x40) = r->f80; /* PS1-layout */
+    *cached = r->f80; /* PS1-layout */
```

### P075-a167accf-shot-owner

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2749 +2749 @@
-                aim = func_80031BEC(PS1_P(SVECTOR, PS1_A(rec->f180) + (8 - blk->index) * 8) /* PS1-layout */, (SVECTOR *)&pl->pos, (rec->f56 + entry->angle + 0x800) & 0xFFF, 0x800);
+                aim = func_80031BEC(PS1_P(SVECTOR, PS1_A(rec->f180) + (8 - blk->index) * 8) /* PS1-layout */, PS1_STGPOS_VECTOR_ARG(pl->pos), (rec->f56 + entry->angle + 0x800) & 0xFFF, 0x800);
@@ -2762,2 +2762,2 @@
-                        Position_add_rotated_offset((s16 *)&shot->pos, (s32 *)&shot->fix, ((StgRec *)shot)->f64, D_8011ABCC * 16, D_8011ABCE * 16, D_8011ABD0 * 16);
-                        ((StgRec *)shot)->f9C = Math_horizontal_distance((s16 *)&pl->pos, (s16 *)&rec->pos) / 24;
+                        Position_add_rotated_offset(((StgMotionArr *)shot)->pos.values, ((StgMotionArr *)shot)->fix.values, ((StgRec *)shot)->f64, D_8011ABCC * 16, D_8011ABCE * 16, D_8011ABD0 * 16);
+                        ((StgRec *)shot)->f9C = Math_horizontal_distance(((StgMotionArr *)pl)->pos.values, ((StgMotionArr *)rec)->pos.values) / 24;
```

### P056-961a0a95-late-sine-plain

```diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1637 +1637,2 @@
-    s8 sign = 1;
+    const StgRec *coords = rec;
+    s8 sign = 1; /* NEEDED: s32 sign differs by 19 lines (360/396 B). */
@@ -1639,0 +1641 @@
+    u32 direction;
@@ -1642 +1644 @@
-    if (PS1_P(u8, rec->fCC)[rec->fDA * 8 + 2] & 0x10) {
+    if (*PS1_P(u8, sub->tbl + sub->idx * 8 + 2) & 0x10) {
@@ -1645,2 +1647,2 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
+    cosv = (u32)rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12);
@@ -1649,2 +1651,4 @@
-    if (rec->fD8 == 0) {
-        rec->f24 -= sinv;
+    sinv *= 8192;
+    direction = rec->fD8;
+    if (direction == 0) {
+        rec->f24 = coords->f24 - sinv; /* NEEDED: caching Z changes 36 lines (392/396 B). */
@@ -1652 +1656 @@
-    } else if (rec->fD8 == 1) {
+    } else if (direction == 1) {
@@ -1654,3 +1658,3 @@
-        rec->f24 -= sign * cosv;
-    } else if (rec->fD8 == 2) {
-        rec->f24 += sinv;
+        rec->f24 = coords->f24 - sign * cosv;
+    } else if (direction == 2) {
+        rec->f24 = coords->f24 + sinv;
@@ -1660 +1664 @@
-        rec->f24 += sign * cosv;
+        rec->f24 = coords->f24 + sign * cosv;
```

### P062-961a0a95-life-at-last-use

```diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1843,4 +1843,12 @@
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    typedef struct {
+        StgChase348 motion;
+        s16 ground_y, previous_y;
+    } ChaseGround;
+    ChaseGround *tail = PS1_P(ChaseGround, PS1_A(actor) + 0x348);
+    StgScale *scale = PS1_P(StgScale, PS1_A(actor) + 0x158);
+    s32 life;
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
@@ -1857 +1865 @@
-    Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
+    Chase_init(tail->motion.chase, 4, -0x60);
@@ -1858,0 +1867 @@
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -1860 +1869 @@
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
+    actor->fB0 = life << 4;
@@ -1863,4 +1872,4 @@
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
+    tail->motion.hit = 0;
+    STG_SET_HALF_PAIR_WORD(tail->ground_y, tail->previous_y, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
@@ -1870 +1879 @@
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
```

### P009-961a0a95-typed-queue

```diff
--- src/ovl/st00/text_80111718.c
+++ src/ovl/st00/text_80111718.c
@@ -892 +892,2 @@
-    s16 v[0x1C];
+    struct { u8 prefix[0x44]; s32 tile; } *state;
+    StgPos v;
@@ -895,0 +897 @@
+    state = (void *)rec;
@@ -898 +900 @@
-        if (((s32 *)rec)[17] == tile && Sce_flag_test(rec->f0D + 0x7E0) == 0) {
+        if (state->tile == tile && Sce_flag_test(rec->f0D + 0x7E0) == 0) {
@@ -910 +912 @@
-        D_800BE6D8[n] = a;
+        *PS1_P(u32, PS1_A(D_800BE6D8) + (u32)n * sizeof(u32)) = a;
@@ -912 +914 @@
-        D_800988FC = n + 1;
+        D_800988FC = (u32)n + 1;
@@ -918,5 +920,5 @@
-        v[0] = 0x4F80;
-        v[1] = -0x216;
-        v[2] = 0x2BF0;
-        v[3] = 0;
-        p->w8 = *(u32 *)&v[0];
+        v.x = 0x4F80;
+        v.y = -0x216;
+        v.z = 0x2BF0;
+        v.w = 0;
+        p->w8 = PS1_GET_HALF_PAIR_WORD(v.x, v.y);
@@ -929 +931 @@
-        p->w10 = *(u32 *)&v[2];
+        p->w10 = PS1_GET_HALF_PAIR_WORD(v.z, v.w);
```

### P067-961a0a95-typed-queue

```diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -665 +665,2 @@
-    s16 v[0x1C];
+    struct { u8 prefix[0x44]; s32 tile; } *state;
+    StgPos v;
@@ -668,0 +670 @@
+    state = (void *)rec;
@@ -671 +673 @@
-        if (((s32 *)rec)[17] == tile && Sce_flag_test(rec->f0D + 0x7E0) == 0) {
+        if (state->tile == tile && Sce_flag_test(rec->f0D + 0x7E0) == 0) {
@@ -683 +685 @@
-        D_800BE6D8[n] = a;
+        *PS1_P(u32, PS1_A(D_800BE6D8) + (u32)n * sizeof(u32)) = a;
@@ -685 +687 @@
-        D_800988FC = n + 1;
+        D_800988FC = (u32)n + 1;
@@ -691,5 +693,5 @@
-        v[0] = 0x4F80;
-        v[1] = -0x216;
-        v[2] = 0x2BF0;
-        v[3] = 0;
-        p->w8 = *(u32 *)&v[0];
+        v.x = 0x4F80;
+        v.y = -0x216;
+        v.z = 0x2BF0;
+        v.w = 0;
+        p->w8 = PS1_GET_HALF_PAIR_WORD(v.x, v.y);
@@ -702 +704 @@
-        p->w10 = *(u32 *)&v[2];
+        p->w10 = PS1_GET_HALF_PAIR_WORD(v.z, v.w);
```

## St0b_step_cued_jitter P072

### child-first

Access the child through a scene record owning the frame and enable byte; place the independent global reset around the child initialization. Full 13/350/188.

Prerequisites: `P072-961a0a95-late-reset`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -314 +313,0 @@
-        rec->f06 = 0;
@@ -318,0 +318 @@
+        rec->f06 = 0;
```

### cue

Access the child through a scene record owning the frame and enable byte; place the independent global reset around the child initialization. Full 13/210/196.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -307,0 +308,10 @@
+typedef struct {
+    u8 prefix[6];
+    u8 enabled;
+    u8 pad07[9];
+    s32 frame;
+    u8 pad14[16];
+    u32 child;
+} St0bJitterCue;
+PS1_LAYOUT(St0bJitterCue, 0x28);
+
@@ -309 +319 @@
-    StgRec *rec = (StgRec *)h;
+    St0bJitterCue *rec = (St0bJitterCue *)h;
@@ -312 +322 @@
-    switch (rec->f10) {
+    switch (rec->frame) {
@@ -314 +324 @@
-        rec->f06 = 0;
+        rec->enabled = 0;
@@ -316 +326 @@
-        e = PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x24)); /* PS1-layout: the plain rec->f24 lets the scheduler hoist this load above the two stores (14 lines differ, 196 B not 200 B) */
+        e = PS1_P(StgRec, rec->child);
@@ -322 +332 @@
-        rec->f06++;
+        rec->enabled++;
@@ -325 +335 @@
-        rec->f06 = 0;
+        rec->enabled = 0;
@@ -329 +339 @@
-    if (rec->f06) {
+    if (rec->enabled) {
```

### cue-child-first

Access the child through a scene record owning the frame and enable byte; place the independent global reset around the child initialization. Full 13/350/188.

Prerequisites: `P072-961a0a95-late-reset`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -307,0 +308,10 @@
+typedef struct {
+    u8 prefix[6];
+    u8 enabled;
+    u8 pad07[9];
+    s32 frame;
+    u8 pad14[16];
+    u32 child;
+} St0bJitterCue;
+PS1_LAYOUT(St0bJitterCue, 0x28);
+
@@ -309 +319 @@
-    StgRec *rec = (StgRec *)h;
+    St0bJitterCue *rec = (St0bJitterCue *)h;
@@ -312 +322 @@
-    switch (rec->f10) {
+    switch (rec->frame) {
@@ -314,2 +324 @@
-        rec->f06 = 0;
-        e = PS1_P(StgRec, rec->f24);
+        e = PS1_P(StgRec, rec->child);
@@ -318,0 +328 @@
+        rec->enabled = 0;
@@ -322 +332 @@
-        rec->f06++;
+        rec->enabled++;
@@ -325 +335 @@
-        rec->f06 = 0;
+        rec->enabled = 0;
@@ -329 +339 @@
-    if (rec->f06) {
+    if (rec->enabled) {
```

### cue-common-tail

Access the child through a scene record owning the frame and enable byte; place the independent global reset around the child initialization. Full 14/410/188.

Prerequisites: `P072-961a0a95-late-reset`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -307,0 +308,10 @@
+typedef struct {
+    u8 prefix[6];
+    u8 enabled;
+    u8 pad07[9];
+    s32 frame;
+    u8 pad14[16];
+    u32 child;
+} St0bJitterCue;
+PS1_LAYOUT(St0bJitterCue, 0x28);
+
@@ -309 +319 @@
-    StgRec *rec = (StgRec *)h;
+    St0bJitterCue *rec = (St0bJitterCue *)h;
@@ -312 +322 @@
-    switch (rec->f10) {
+    switch (rec->frame) {
@@ -314,2 +324,2 @@
-        rec->f06 = 0;
-        e = PS1_P(StgRec, rec->f24);
+        rec->enabled = 0;
+        e = PS1_P(StgRec, rec->child);
@@ -318,0 +329,7 @@
+        goto reset_jitter;
+    case 0xB4:
+        rec->enabled++;
+        break;
+    case 0xFA:
+        rec->enabled = 0;
+    reset_jitter:
@@ -321,9 +338,2 @@
-    case 0xB4:
-        rec->f06++;
-        break;
-    case 0xFA:
-        rec->f06 = 0;
-        D_800BC7D4 = 0;
-        break;
-    }
-    if (rec->f06) {
+    }
+    if (rec->enabled) {
```

### cue-late-reset

Access the child through a scene record owning the frame and enable byte; place the independent global reset around the child initialization. Full 14/410/188.

Prerequisites: `P072-961a0a95-late-reset`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -307,0 +308,10 @@
+typedef struct {
+    u8 prefix[6];
+    u8 enabled;
+    u8 pad07[9];
+    s32 frame;
+    u8 pad14[16];
+    u32 child;
+} St0bJitterCue;
+PS1_LAYOUT(St0bJitterCue, 0x28);
+
@@ -309 +319 @@
-    StgRec *rec = (StgRec *)h;
+    St0bJitterCue *rec = (St0bJitterCue *)h;
@@ -312 +322 @@
-    switch (rec->f10) {
+    switch (rec->frame) {
@@ -314,2 +324,2 @@
-        rec->f06 = 0;
-        e = PS1_P(StgRec, rec->f24);
+        rec->enabled = 0;
+        e = PS1_P(StgRec, rec->child);
@@ -322 +332 @@
-        rec->f06++;
+        rec->enabled++;
@@ -325 +335 @@
-        rec->f06 = 0;
+        rec->enabled = 0;
@@ -329 +339 @@
-    if (rec->f06) {
+    if (rec->enabled) {
```

### cue-reverse

Access the child through a scene record owning the frame and enable byte; place the independent global reset around the child initialization. Full 15/330/196.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -307,0 +308,10 @@
+typedef struct {
+    u8 prefix[6];
+    u8 enabled;
+    u8 pad07[9];
+    s32 frame;
+    u8 pad14[16];
+    u32 child;
+} St0bJitterCue;
+PS1_LAYOUT(St0bJitterCue, 0x28);
+
@@ -309 +319 @@
-    StgRec *rec = (StgRec *)h;
+    St0bJitterCue *rec = (St0bJitterCue *)h;
@@ -312 +322 @@
-    switch (rec->f10) {
+    switch (rec->frame) {
@@ -314 +323,0 @@
-        rec->f06 = 0;
@@ -316 +325,2 @@
-        e = PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x24)); /* PS1-layout: the plain rec->f24 lets the scheduler hoist this load above the two stores (14 lines differ, 196 B not 200 B) */
+        rec->enabled = 0;
+        e = PS1_P(StgRec, rec->child);
@@ -322 +332 @@
-        rec->f06++;
+        rec->enabled++;
@@ -325 +334,0 @@
-        rec->f06 = 0;
@@ -327,3 +336,4 @@
-        break;
-    }
-    if (rec->f06) {
+        rec->enabled = 0;
+        break;
+    }
+    if (rec->enabled) {
```

### global-output

Read the actual declared child address after resetting the jitter output; probe admitted volatile or single-statement reload classes without a word alias. Full 10/650/196.

Prerequisites: `P072-961a0a95-late-reset`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -310,0 +311 @@
+    volatile s32 *jitter = &D_800BC7D4;
@@ -314,0 +316 @@
+        *jitter = 0;
@@ -319 +320,0 @@
-        D_800BC7D4 = 0;
@@ -326 +327 @@
-        D_800BC7D4 = 0;
+        *jitter = 0;
@@ -330 +331 @@
-        D_800BC7D4 = (u32)(s32)D_8011A2C8[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 3] << 16;
+        *jitter = (u32)(s32)D_8011A2C8[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 3] << 16;
```

### late-reset

Access the child through a scene record owning the frame and enable byte; place the independent global reset around the child initialization. Full 14/410/188.

Prerequisites: `P072-961a0a95-late-reset`

### owner-access

Read the actual declared child address after resetting the jitter output; probe admitted volatile or single-statement reload classes without a word alias. Full 0/0/200.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -307,0 +308,10 @@
+typedef struct {
+    u8 prefix[6];
+    u8 enabled;
+    u8 pad07[9];
+    s32 frame;
+    u8 pad14[16];
+    u32 child;
+} St0bJitterCue;
+PS1_LAYOUT(St0bJitterCue, 0x28);
+
@@ -309 +319 @@
-    StgRec *rec = (StgRec *)h;
+    St0bJitterCue *rec = (St0bJitterCue *)h;
@@ -312 +322 @@
-    switch (rec->f10) {
+    switch (rec->frame) {
@@ -314 +324 @@
-        rec->f06 = 0;
+        do { rec->enabled = 0; } while (0);
@@ -316 +326 @@
-        e = PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x24)); /* PS1-layout: the plain rec->f24 lets the scheduler hoist this load above the two stores (14 lines differ, 196 B not 200 B) */
+        e = PS1_P(StgRec, rec->child);
@@ -322 +332 @@
-        rec->f06++;
+        rec->enabled++;
@@ -325 +335 @@
-        rec->f06 = 0;
+        rec->enabled = 0;
@@ -329 +339 @@
-    if (rec->f06) {
+    if (rec->enabled) {
```

### owner-field

Read the actual declared child address after resetting the jitter output; probe admitted volatile or single-statement reload classes without a word alias. Full 8/195/200.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -307,0 +308,10 @@
+typedef struct {
+    u8 prefix[6];
+    u8 enabled;
+    u8 pad07[9];
+    s32 frame;
+    u8 pad14[16];
+    volatile u32 child;
+} St0bJitterCue;
+PS1_LAYOUT(St0bJitterCue, 0x28);
+
@@ -309 +319 @@
-    StgRec *rec = (StgRec *)h;
+    St0bJitterCue *rec = (St0bJitterCue *)h;
@@ -312 +322 @@
-    switch (rec->f10) {
+    switch (rec->frame) {
@@ -314 +324 @@
-        rec->f06 = 0;
+        rec->enabled = 0;
@@ -316 +326 @@
-        e = PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x24)); /* PS1-layout: the plain rec->f24 lets the scheduler hoist this load above the two stores (14 lines differ, 196 B not 200 B) */
+        e = PS1_P(StgRec, rec->child);
@@ -322 +332 @@
-        rec->f06++;
+        rec->enabled++;
@@ -325 +335 @@
-        rec->f06 = 0;
+        rec->enabled = 0;
@@ -329 +339 @@
-    if (rec->f06) {
+    if (rec->enabled) {
```

### owner-global

Read the actual declared child address after resetting the jitter output; probe admitted volatile or single-statement reload classes without a word alias. Full 10/650/196.

Prerequisites: `P072-961a0a95-late-reset`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -307,0 +308,10 @@
+typedef struct {
+    u8 prefix[6];
+    u8 enabled;
+    u8 pad07[9];
+    s32 frame;
+    u8 pad14[16];
+    u32 child;
+} St0bJitterCue;
+PS1_LAYOUT(St0bJitterCue, 0x28);
+
@@ -309 +319 @@
-    StgRec *rec = (StgRec *)h;
+    St0bJitterCue *rec = (St0bJitterCue *)h;
@@ -311,2 +321,3 @@
-
-    switch (rec->f10) {
+    volatile s32 *jitter = &D_800BC7D4;
+
+    switch (rec->frame) {
@@ -314,2 +325,3 @@
-        rec->f06 = 0;
-        e = PS1_P(StgRec, rec->f24);
+        rec->enabled = 0;
+        *jitter = 0;
+        e = PS1_P(StgRec, rec->child);
@@ -319 +330,0 @@
-        D_800BC7D4 = 0;
@@ -322 +333 @@
-        rec->f06++;
+        rec->enabled++;
@@ -325,6 +336,6 @@
-        rec->f06 = 0;
-        D_800BC7D4 = 0;
-        break;
-    }
-    if (rec->f06) {
-        D_800BC7D4 = (u32)(s32)D_8011A2C8[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 3] << 16;
+        rec->enabled = 0;
+        *jitter = 0;
+        break;
+    }
+    if (rec->enabled) {
+        *jitter = (u32)(s32)D_8011A2C8[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 3] << 16;
```

### owner-reload

Read the actual declared child address after resetting the jitter output; probe admitted volatile or single-statement reload classes without a word alias. Full 0/0/200.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -307,0 +308,10 @@
+typedef struct {
+    u8 prefix[6];
+    u8 enabled;
+    u8 pad07[9];
+    s32 frame;
+    u8 pad14[16];
+    u32 child;
+} St0bJitterCue;
+PS1_LAYOUT(St0bJitterCue, 0x28);
+
@@ -309 +319 @@
-    StgRec *rec = (StgRec *)h;
+    St0bJitterCue *rec = (St0bJitterCue *)h;
@@ -312 +322 @@
-    switch (rec->f10) {
+    switch (rec->frame) {
@@ -314,3 +324,3 @@
-        rec->f06 = 0;
-        D_800BC7D4 = 0;
-        e = PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x24)); /* PS1-layout: the plain rec->f24 lets the scheduler hoist this load above the two stores (14 lines differ, 196 B not 200 B) */
+        rec->enabled = 0;
+        do { D_800BC7D4 = 0; } while (0);
+        e = PS1_P(StgRec, rec->child);
@@ -322 +332 @@
-        rec->f06++;
+        rec->enabled++;
@@ -325 +335 @@
-        rec->f06 = 0;
+        rec->enabled = 0;
@@ -329 +339 @@
-    if (rec->f06) {
+    if (rec->enabled) {
```

### owner-slot

Read the actual declared child address after resetting the jitter output; probe admitted volatile or single-statement reload classes without a word alias. Full 2/120/200.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -307,0 +308,10 @@
+typedef struct {
+    u8 prefix[6];
+    u8 enabled;
+    u8 pad07[9];
+    s32 frame;
+    u8 pad14[16];
+    u32 child;
+} St0bJitterCue;
+PS1_LAYOUT(St0bJitterCue, 0x28);
+
@@ -309 +319 @@
-    StgRec *rec = (StgRec *)h;
+    St0bJitterCue *rec = (St0bJitterCue *)h;
@@ -311,2 +321,3 @@
-
-    switch (rec->f10) {
+    volatile u32 *child_slot;
+
+    switch (rec->frame) {
@@ -314 +325 @@
-        rec->f06 = 0;
+        rec->enabled = 0;
@@ -316 +327,2 @@
-        e = PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x24)); /* PS1-layout: the plain rec->f24 lets the scheduler hoist this load above the two stores (14 lines differ, 196 B not 200 B) */
+        child_slot = &rec->child;
+        e = PS1_P(StgRec, *child_slot);
@@ -322 +334 @@
-        rec->f06++;
+        rec->enabled++;
@@ -325 +337 @@
-        rec->f06 = 0;
+        rec->enabled = 0;
@@ -329 +341 @@
-    if (rec->f06) {
+    if (rec->enabled) {
```

### typed-access

Use the complete stage record and its word field, separating reset and lookup with F1. Full 0/0/200. Ordinary 0/0/200.

Prerequisites: `P072-961a0a95-late-reset`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -314 +314,2 @@
-        rec->f06 = 0;
+        do { rec->f06 = 0; } while (0);
+        D_800BC7D4 = 0;
@@ -319 +319,0 @@
-        D_800BC7D4 = 0;
```

### typed-reload

Use the complete stage record and its word field, separating reset and lookup with F1. Full 0/0/200. Ordinary 0/0/200.

Prerequisites: `P072-961a0a95-late-reset`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -314,0 +315 @@
+        do { D_800BC7D4 = 0; } while (0);
@@ -319 +319,0 @@
-        D_800BC7D4 = 0;
```

### typed-slot

Read the actual declared child address after resetting the jitter output; probe admitted volatile or single-statement reload classes without a word alias. Full 2/120/200.

Prerequisites: `P072-961a0a95-late-reset`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -310,0 +311 @@
+    volatile u32 *child_slot;
@@ -315 +316,3 @@
-        e = PS1_P(StgRec, rec->f24);
+        D_800BC7D4 = 0;
+        child_slot = &rec->f24;
+        e = PS1_P(StgRec, *child_slot);
@@ -319 +321,0 @@
-        D_800BC7D4 = 0;
```

## St05_set_message_value_by_count P042

### branch-price-load

Hoist or sink the selected price at the shared Moji call; form the complete signed-row and unsigned-count addresses in PS1 address space. Full 36/1245/196.

Prerequisites: `P042-961a0a95-common-load`

```diff
--- src/ovl/st05/trial_opening.c
+++ src/ovl/st05/trial_opening.c
@@ -1067,2 +1066,0 @@
-    u32 price_addr = row_offset + PS1_A(&D_801379E4[0].f18[0]) + count * sizeof(u32);
-    price = *PS1_P(u32, price_addr);
@@ -1071 +1069,4 @@
-        price += distance * distance;
+        price = *PS1_P(u32, row_offset + PS1_A(&D_801379E4[0].f18[3])) + distance * distance;
+    } else {
+        u32 price_row = row_offset + PS1_A(&D_801379E4[0].f18[0]);
+        do { price = *PS1_P(u32, price_row + count * sizeof(u32)); } while (0);
```

### common-late

Hoist or sink the selected price at the shared Moji call; form the complete signed-row and unsigned-count addresses in PS1 address space. Full 38/2385/176.

Prerequisites: `P042-961a0a95-common-load`

```diff
--- src/ovl/st05/trial_opening.c
+++ src/ovl/st05/trial_opening.c
@@ -1068 +1068 @@
-    price = *PS1_P(u32, price_addr);
+    price = 0;
@@ -1073 +1073 @@
-    Moji_set_price(price);
+    Moji_set_price(*PS1_P(u32, price_addr) + price);
```

### common-load

Hoist or sink the selected price at the shared Moji call; form the complete signed-row and unsigned-count addresses in PS1 address space. Full 41/2700/176.

Prerequisites: `P042-961a0a95-common-load`

### single-call

Hoist or sink the selected price at the shared Moji call; form the complete signed-row and unsigned-count addresses in PS1 address space. Full 36/1245/196.

Prerequisites: `P042-961a0a95-common-load`

```diff
--- src/ovl/st05/trial_opening.c
+++ src/ovl/st05/trial_opening.c
@@ -1067,2 +1066,0 @@
-    u32 price_addr = row_offset + PS1_A(&D_801379E4[0].f18[0]) + count * sizeof(u32);
-    price = *PS1_P(u32, price_addr);
@@ -1071 +1069,4 @@
-        price += distance * distance;
+        price = *PS1_P(u32, row_offset + PS1_A(&D_801379E4[0].f18[3])) + distance * distance;
+    } else {
+        u32 price_row = row_offset + PS1_A(&D_801379E4[0].f18[0]);
+        price = *PS1_P(u32, price_row + count * sizeof(u32));
```

## Stg_linked_slot_create P048

### construct-then-register

Publish the active mask after the child link, matching the observed store at 0x2944. Full 5/75/276.

Prerequisites: `P048-961a0a95-peer-child`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1281,2 +1280,0 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
@@ -1283,0 +1282,2 @@
+        *PS1_P(u32, PS1_A(D_8012BAAC) + index * sizeof(u32)) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, index);
@@ -1292 +1292 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### flat-mask

Use the sole caller’s bounded slot as an actual array index and isolate the width of each pre-allocation copy. Full 0/0/276.

Prerequisites: `P048-961a0a95-peer-child`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1274,2 +1274,3 @@
-    s16 index; /* s32: 38 differing lines, 256 / 276 B. */
-    u8 kind; /* u32 or s32: 4 differing lines, 276 / 276 B. */
+    s16 index;
+    u8 kind;
+    u16 mask;
@@ -1281,2 +1282,2 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
+        *PS1_P(u32, PS1_A(D_8012BAAC) + index * sizeof(u32)) = PS1_A(slot);
+        mask = D_8012BAA0;
@@ -1283,0 +1285 @@
+        D_8012BAA0 = mask | PS1_SLLV(1u, index);
@@ -1292 +1294 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### flat-mask-array

Use the sole caller’s bounded slot as an actual array index and isolate the width of each pre-allocation copy. Full 13/385/276.

Prerequisites: `P048-961a0a95-peer-child`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1274,2 +1274,3 @@
-    s16 index; /* s32: 38 differing lines, 256 / 276 B. */
-    u8 kind; /* u32 or s32: 4 differing lines, 276 / 276 B. */
+    s16 index;
+    u8 kind;
+    u16 mask;
@@ -1282 +1283 @@
-        D_8012BAA0 |= 1u << index;
+        mask = D_8012BAA0;
@@ -1283,0 +1285 @@
+        D_8012BAA0 = mask | PS1_SLLV(1u, index);
@@ -1292 +1294 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### link-then-publish

Publish the active mask after the child link, matching the observed store at 0x2944. Full 3/65/276.

Prerequisites: `P048-961a0a95-peer-child`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1281,2 +1281 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
+        *PS1_P(u32, PS1_A(D_8012BAAC) + index * sizeof(u32)) = PS1_A(slot);
@@ -1283,0 +1283 @@
+        D_8012BAA0 |= PS1_SLLV(1u, index);
@@ -1292 +1292 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### mask-after-entry

Publish the active mask after the child link, matching the observed store at 0x2944. Full 0/0/276. Ordinary 0/0/276.

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1281,3 +1281,6 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner); /* PS1-layout */
+        *PS1_P(u32, PS1_A(D_8012BAAC) + index * sizeof(u32)) = PS1_A(slot);
+        {
+            u16 mask = D_8012BAA0;
+            STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
+            D_8012BAA0 = mask | PS1_SLLV(1u, index);
+        }
@@ -1292 +1295 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### peer-both

Preserve the pre-allocation conversions justified by the only C caller while replacing the peer view with the defined word-pair operation. Full 3/65/276.

Prerequisites: `P048-961a0a95-peer-child`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1292 +1292 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### peer-both-masked

Preserve the pre-allocation conversions justified by the only C caller while replacing the peer view with the defined word-pair operation. Full 3/65/276.

Prerequisites: `P048-961a0a95-peer-child`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1282 +1282 @@
-        D_8012BAA0 |= 1u << index;
+        D_8012BAA0 |= PS1_SLLV(1u, index);
@@ -1292 +1292 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### peer-both-masked-translated

Preserve the pre-allocation conversions justified by the only C caller while replacing the peer view with the defined word-pair operation. Full 3/65/276.

Prerequisites: `P048-961a0a95-peer-child`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1281,2 +1281,2 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
+        *PS1_P(u32, PS1_A(D_8012BAAC) + index * sizeof(u32)) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, index);
@@ -1292 +1292 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### peer-child

Preserve the pre-allocation conversions justified by the only C caller while replacing the peer view with the defined word-pair operation. Full 3/65/276.

Prerequisites: `P048-961a0a95-peer-child`

### publish-with-mask-snapshot

Publish the active mask after the child link, matching the observed store at 0x2944. Full 14/765/276.

Prerequisites: `P048-961a0a95-peer-child`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1281,2 +1281,2 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
+        u16 mask = D_8012BAA0;
+        *PS1_P(u32, PS1_A(D_8012BAAC) + index * sizeof(u32)) = PS1_A(slot);
@@ -1283,0 +1284 @@
+        D_8012BAA0 = mask | PS1_SLLV(1u, index);
@@ -1292 +1293 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### wide-both

Use the sole caller’s bounded slot as an actual array index and isolate the width of each pre-allocation copy. Full 43/1007/260.

Prerequisites: `P048-961a0a95-peer-child`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1274,5 +1274,4 @@
-    s16 index; /* s32: 38 differing lines, 256 / 276 B. */
-    u8 kind; /* u32 or s32: 4 differing lines, 276 / 276 B. */
-
-    index = slot_index;
-    kind = slot_kind;
+    s32 index;
+    u16 mask;
+
+    index = (s16)slot_index;
@@ -1282 +1281 @@
-        D_8012BAA0 |= 1u << index;
+        mask = D_8012BAA0;
@@ -1283,0 +1283 @@
+        D_8012BAA0 = mask | PS1_SLLV(1u, index);
@@ -1287 +1287 @@
-        slot->f03 = kind;
+        slot->f03 = slot_kind;
@@ -1292 +1292 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
@@ -1387 +1387 @@
-    s16 index; /* halfword loop index: widening it to s32 changes 51 lines and shrinks the function from 536 to 508 bytes; asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
+    s32 index; /* halfword loop index: widening it to s32 changes 51 lines and shrinks the function from 536 to 508 bytes; asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
```

### wide-kind

Use the sole caller’s bounded slot as an actual array index and isolate the width of each pre-allocation copy. Full 17/423/276.

Prerequisites: `P048-961a0a95-peer-child`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1274,2 +1274,2 @@
-    s16 index; /* s32: 38 differing lines, 256 / 276 B. */
-    u8 kind; /* u32 or s32: 4 differing lines, 276 / 276 B. */
+    s16 index;
+    u16 mask;
@@ -1278 +1277,0 @@
-    kind = slot_kind;
@@ -1282 +1281 @@
-        D_8012BAA0 |= 1u << index;
+        mask = D_8012BAA0;
@@ -1283,0 +1283 @@
+        D_8012BAA0 = mask | PS1_SLLV(1u, index);
@@ -1287 +1287 @@
-        slot->f03 = kind;
+        slot->f03 = slot_kind;
@@ -1292 +1292 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### wide-signed-index

Use the sole caller’s bounded slot as an actual array index and isolate the width of each pre-allocation copy. Full 41/992/260.

Prerequisites: `P048-961a0a95-peer-child`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -1274,4 +1274,5 @@
-    s16 index; /* s32: 38 differing lines, 256 / 276 B. */
-    u8 kind; /* u32 or s32: 4 differing lines, 276 / 276 B. */
-
-    index = slot_index;
+    s32 index;
+    u8 kind;
+    u16 mask;
+
+    index = (s16)slot_index;
@@ -1282 +1283 @@
-        D_8012BAA0 |= 1u << index;
+        mask = D_8012BAA0;
@@ -1283,0 +1285 @@
+        D_8012BAA0 = mask | PS1_SLLV(1u, index);
@@ -1292 +1294 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
@@ -1387 +1389 @@
-    s16 index; /* halfword loop index: widening it to s32 changes 51 lines and shrinks the function from 536 to 508 bytes; asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
+    s32 index; /* halfword loop index: widening it to s32 changes 51 lines and shrinks the function from 536 to 508 bytes; asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
```

## Stg_run_turn_countdown P026

### case-owned-count

Use one declared countdown record with its signed wander angle and unsigned timer, coordinate value arguments, and only the four executable states. Full 52/4275/312.

Prerequisites: `P026-961a0a95-direct-count`

```diff
--- src/ovl/st05/vertical_scene_actors.c
+++ src/ovl/st05/vertical_scene_actors.c
@@ -418 +418,3 @@
-        if (--countdown->frames == 0) {
+        frames_left = countdown->frames - 1;
+        countdown->frames = frames_left;
+        if (((u32)frames_left << 16) == 0) {
```

### direct-count

Use one declared countdown record with its signed wander angle and unsigned timer, coordinate value arguments, and only the four executable states. Full 53/4475/312.

Prerequisites: `P026-961a0a95-direct-count`

### single-exit

Use one declared countdown record with its signed wander angle and unsigned timer, coordinate value arguments, and only the four executable states. Full 54/4530/308.

Prerequisites: `P026-961a0a95-direct-count`

```diff
--- src/ovl/st05/vertical_scene_actors.c
+++ src/ovl/st05/vertical_scene_actors.c
@@ -407,0 +408 @@
+        frames_left = countdown->frames - 1;
@@ -413 +414 @@
-        break;
+        return;
@@ -416,0 +418 @@
+        frames_left = countdown->frames - 1;
@@ -418 +420,2 @@
-        if (--countdown->frames == 0) {
+        countdown->frames = frames_left;
+        if (((u32)frames_left << 16) == 0) {
```

### typed-timer

Use one declared countdown record with its signed wander angle and unsigned timer, coordinate value arguments, and only the four executable states. Full 54/4530/308.

Prerequisites: `P026-961a0a95-direct-count`

```diff
--- src/ovl/st05/vertical_scene_actors.c
+++ src/ovl/st05/vertical_scene_actors.c
@@ -407,0 +408 @@
+        frames_left = countdown->frames - 1;
@@ -416,0 +418 @@
+        frames_left = countdown->frames - 1;
@@ -418 +420,2 @@
-        if (--countdown->frames == 0) {
+        countdown->frames = frames_left;
+        if (((u32)frames_left << 16) == 0) {
```

## St05_step_message_35 P043

### index-reload

Translate the actual Rec16 count word. Separate its load or guarded update to recover the second address calculation at the store. Full 33/1547/460.

```diff
--- src/ovl/st05/timed_trial.c
+++ src/ovl/st05/timed_trial.c
@@ -1076 +1076 @@
-            count = D_800C1BA0[(s8)rec->f0F].count;
+            count = *PS1_P(u32, PS1_A(&D_800C1B94[0].zero) + ((s8)rec->f0F * 3) * sizeof(Rec16));
@@ -1079 +1079 @@
-                D_800C1BA0[(s8)rec->f0F].count = count + 1;
+                *PS1_P(u32, PS1_A(&D_800C1B94[0].zero) + (*(volatile s8 *)&rec->f0F * 3) * sizeof(Rec16)) = count + 1;
```

### saturate-skip

Translate the actual Rec16 count word. Separate its load or guarded update to recover the second address calculation at the store. Full 29/1055/420.

Prerequisites: `P043-961a0a95-volatile-count`

```diff
--- src/ovl/st05/timed_trial.c
+++ src/ovl/st05/timed_trial.c
@@ -1076,2 +1076,4 @@
-            count = *PS1_P(volatile u32, PS1_A(&D_800C1B94[0].zero) + ((s8)rec->f0F * 3) * sizeof(Rec16));
-            if (count < 3) {
+            count = *PS1_P(u32, PS1_A(&D_800C1B94[0].zero) + ((s8)rec->f0F * 3) * sizeof(Rec16));
+            if (count >= 3) {
+                goto advanced;
+            } else {
@@ -1080,0 +1083 @@
+        advanced:
```

### separate-read

Translate the actual Rec16 count word. Separate its load or guarded update to recover the second address calculation at the store. Full 29/1055/420.

Prerequisites: `P043-961a0a95-volatile-count`

```diff
--- src/ovl/st05/timed_trial.c
+++ src/ovl/st05/timed_trial.c
@@ -1076 +1076 @@
-            count = *PS1_P(volatile u32, PS1_A(&D_800C1B94[0].zero) + ((s8)rec->f0F * 3) * sizeof(Rec16));
+            do { count = *PS1_P(u32, PS1_A(&D_800C1B94[0].zero) + ((s8)rec->f0F * 3) * sizeof(Rec16)); } while (0);
```

### separate-write

Translate the actual Rec16 count word. Separate its load or guarded update to recover the second address calculation at the store. Full 29/1055/420.

```diff
--- src/ovl/st05/timed_trial.c
+++ src/ovl/st05/timed_trial.c
@@ -1076 +1076 @@
-            count = D_800C1BA0[(s8)rec->f0F].count;
+            count = *PS1_P(u32, PS1_A(&D_800C1B94[0].zero) + ((s8)rec->f0F * 3) * sizeof(Rec16));
@@ -1079 +1079 @@
-                D_800C1BA0[(s8)rec->f0F].count = count + 1;
+                do { *PS1_P(u32, PS1_A(&D_800C1B94[0].zero) + ((s8)rec->f0F * 3) * sizeof(Rec16)) = count + 1; } while (0);
```

### volatile-count

Translate the actual Rec16 count word. Separate its load or guarded update to recover the second address calculation at the store. Full 29/1055/420.

Prerequisites: `P043-961a0a95-volatile-count`

## Stg_entry_setup P001

### owner-at-word

Model the contiguous scratchpad viewport as one typed destination. Compare row-member and per-column source addressing alongside the translated signed backdrop access. Full 54/1764/540.

Prerequisites: `P001-961a0a95-scratch-half-first`

```diff
--- src/ovl/st00/text.c
+++ src/ovl/st00/text.c
@@ -186,2 +186 @@
-    w = rect->w;
-    h = rect->h;
+    w = *PS1_P(u8, PS1_A(&D_80164004[0].w) + (u32)val);
@@ -188,0 +188 @@
+    h = *PS1_P(u8, PS1_A(&D_80164004[0].h) + (u32)val);
@@ -190 +190 @@
-    x = rect->x;
+    x = *PS1_P(u8, PS1_A(&D_80164004[0].x) + (u32)val);
@@ -192 +192 @@
-    y = rect->y;
+    y = *PS1_P(u8, PS1_A(&D_80164004[0].y) + (u32)val);
```

### rect-columns

Model the contiguous scratchpad viewport as one typed destination. Compare row-member and per-column source addressing alongside the translated signed backdrop access. Full 54/1764/540.

Prerequisites: `P001-961a0a95-scratch-half-first`

```diff
--- src/ovl/st00/text.c
+++ src/ovl/st00/text.c
@@ -186,2 +186 @@
-    w = rect->w;
-    h = rect->h;
+    w = *PS1_P(u8, PS1_A(&D_80164004[0].w) + (u32)val);
@@ -188,0 +188 @@
+    h = *PS1_P(u8, PS1_A(&D_80164004[0].h) + (u32)val);
@@ -190 +190 @@
-    x = rect->x;
+    x = *PS1_P(u8, PS1_A(&D_80164004[0].x) + (u32)val);
@@ -192 +192 @@
-    y = rect->y;
+    y = *PS1_P(u8, PS1_A(&D_80164004[0].y) + (u32)val);
@@ -196 +196 @@
-    val = rect->descriptor;
+    val = *PS1_P(u32, PS1_A(&D_80164004[0].descriptor) + (u32)val);
```

### scratch-half-first

Model the contiguous scratchpad viewport as one typed destination. Compare row-member and per-column source addressing alongside the translated signed backdrop access. Full 68/3199/508.

Prerequisites: `P001-961a0a95-scratch-half-first`

### scratch-record

Model the contiguous scratchpad viewport as one typed destination. Compare row-member and per-column source addressing alongside the translated signed backdrop access. Full 65/2744/512.

Prerequisites: `P001-961a0a95-scratch-half-first`

```diff
--- src/ovl/st00/text.c
+++ src/ovl/st00/text.c
@@ -186,0 +187 @@
+    view->w = w;
@@ -188 +188,0 @@
-    view->w = w;
```

## Stg_init_actor_with_children P058

### copy-bytes

Use a declared four-byte group on the child and row, with one destination lookup. Compare member assignment, aggregate copy and reuse at the next position assignment. Full 13/645/976.

Prerequisites: `P058-961a0a95-reuse-head`

```diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -875,2 +875,2 @@
-            head->params = row->params;
-            m = (StgMove *)head; /* PS1-layout */
+            __builtin_memcpy(&head->params, &row->params, sizeof(head->params));
+            m = PS1_P(StgMove, g->slots[0]); /* PS1-layout */
```

### group-copy

Use a declared four-byte group on the child and row, with one destination lookup. Compare member assignment, aggregate copy and reuse at the next position assignment. Full 13/645/976.

Prerequisites: `P058-961a0a95-reuse-head`

```diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -876 +876 @@
-            m = (StgMove *)head; /* PS1-layout */
+            m = PS1_P(StgMove, g->slots[0]); /* PS1-layout */
```

### reuse-head

Use a declared four-byte group on the child and row, with one destination lookup. Compare member assignment, aggregate copy and reuse at the next position assignment. Full 11/735/972.

Prerequisites: `P058-961a0a95-reuse-head`

### scalar-local

Use a declared four-byte group on the child and row, with one destination lookup. Compare member assignment, aggregate copy and reuse at the next position assignment. Full 19/1340/1004.

Prerequisites: `P058-961a0a95-reuse-head`

```diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -875,2 +875,5 @@
-            head->params = row->params;
-            m = (StgMove *)head; /* PS1-layout */
+            head->params.f0C = row->params.f0C;
+            head->params.f0D = row->params.f0D;
+            head->params.f0E = row->params.f0E;
+            head->params.f0F = row->params.f0F;
+            m = PS1_P(StgMove, g->slots[0]); /* PS1-layout */
```

## Stg_path_mover_step P047

### direction-order

Capture both actual endpoints in a single two-stop object and choose the destination by direction. Every copied position is used by one direction. Full 43/1129/1252.

Prerequisites: `P047-961a0a95-pair-copy`

```diff
--- src/ovl/st06/path_movers_and_talkers.c
+++ src/ovl/st06/path_movers_and_talkers.c
@@ -45 +45 @@
-    struct Stops { StgPos end[2]; } path;
+    StgPos end[2];
@@ -54,2 +54,8 @@
-    path = *PS1_P(struct Stops, g->f3C);
-    to = &path.end[r->f36A == 0];
+    if (!r->f36A) {
+        end[0] = *PS1_P(StgPos, g->f3C);
+        end[1] = *PS1_P(StgPos, g->f3C + sizeof(StgPos));
+    } else {
+        end[1] = *PS1_P(StgPos, g->f3C + sizeof(StgPos));
+        end[0] = *PS1_P(StgPos, g->f3C);
+    }
+    to = &end[r->f36A == 0];
```

### native-order

Capture both actual endpoints in a single two-stop object and choose the destination by direction. Every copied position is used by one direction. Full 56/3435/1148.

Prerequisites: `P047-961a0a95-pair-copy`

```diff
--- src/ovl/st06/path_movers_and_talkers.c
+++ src/ovl/st06/path_movers_and_talkers.c
@@ -45 +45 @@
-    struct Stops { StgPos end[2]; } path;
+    StgPos end[2];
@@ -54,2 +54,3 @@
-    path = *PS1_P(struct Stops, g->f3C);
-    to = &path.end[r->f36A == 0];
+    end[0] = *PS1_P(StgPos, g->f3C);
+    end[1] = *PS1_P(StgPos, g->f3C + sizeof(StgPos));
+    to = &end[r->f36A == 0];
```

### pair-copy

Capture both actual endpoints in a single two-stop object and choose the destination by direction. Every copied position is used by one direction. Full 69/3594/1144.

Prerequisites: `P047-961a0a95-pair-copy`

### snapshot-direction

Capture both actual endpoints in a single two-stop object and choose the destination by direction. Every copied position is used by one direction. Full 79/3807/1144.

Prerequisites: `P047-961a0a95-pair-copy`

```diff
--- src/ovl/st06/path_movers_and_talkers.c
+++ src/ovl/st06/path_movers_and_talkers.c
@@ -45 +45 @@
-    struct Stops { StgPos end[2]; } path;
+    StgPos end[2];
@@ -47,0 +48 @@
+    int arrival;
@@ -54,2 +55,4 @@
-    path = *PS1_P(struct Stops, g->f3C);
-    to = &path.end[r->f36A == 0];
+    arrival = r->f36A == 0;
+    end[0] = *PS1_P(StgPos, g->f3C);
+    end[1] = *PS1_P(StgPos, g->f3C + sizeof(StgPos));
+    to = &end[arrival];
```

## Stg_slot_hit_reaction P059

### impact-after-sound

Materialize the hit location in an independent local after the sound, using scalar fields and a defined padding halfword. Bearing reads only vx and vz. Full 29/1040/612.

Prerequisites: `P059-961a0a95-impact-horizontal`

```diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -2060 +2060 @@
-                    impact.vy = 0;
+                    impact.vy = rec->f366;
```

### impact-branch-horizontal

Materialize the hit location in an independent local after the sound, using scalar fields and a defined padding halfword. Bearing reads only vx and vz. Full 35/1785/624.

Prerequisites: `P059-961a0a95-impact-horizontal`

```diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -2058,0 +2059 @@
+                    if (PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
@@ -2063 +2063,0 @@
-                    if (PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
@@ -2070,0 +2071,4 @@
+                    impact.vx = rec->f364;
+                    impact.vy = 0;
+                    impact.vz = rec->f368;
+                    impact.pad = 0;
```

### impact-horizontal

Materialize the hit location in an independent local after the sound, using scalar fields and a defined padding halfword. Bearing reads only vx and vz. Full 27/745/600.

Prerequisites: `P059-961a0a95-impact-horizontal`

## Stg_jump_toward_player_step P065

### delta-direct

Hold typed player and actor positions for both separated bearing calls; create each vector argument at use so the post-offset call sees the real updated player. Full 35/196/836.

Prerequisites: `P065-961a0a95-delta-direct`

### delta-members

Hold typed player and actor positions for both separated bearing calls; create each vector argument at use so the post-offset call sees the real updated player. Full 33/198/836.

Prerequisites: `P065-961a0a95-delta-direct`

```diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1731,2 +1731,2 @@
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
-        rec->f48 = (pl->pos.z - rec->pos.z) / 32;
+        rec->f44 = (plpos->x - actorpos->x) / 32;
+        rec->f48 = (plpos->z - actorpos->z) / 32;
```

### held-before-actor

Hold typed player and actor positions for both separated bearing calls; create each vector argument at use so the post-offset call sees the real updated player. Full 33/198/836.

Prerequisites: `P065-961a0a95-delta-direct`

```diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1715,0 +1716 @@
+        actorpos = &rec->pos;
@@ -1718 +1718,0 @@
-        actorpos = &rec->pos;
@@ -1731,2 +1731,2 @@
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
-        rec->f48 = (pl->pos.z - rec->pos.z) / 32;
+        rec->f44 = (plpos->x - actorpos->x) / 32;
+        rec->f48 = (plpos->z - actorpos->z) / 32;
```

### restored-position

Hold typed player and actor positions for both separated bearing calls; create each vector argument at use so the post-offset call sees the real updated player. Full 36/246/836.

Prerequisites: `P065-961a0a95-delta-direct`

```diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1731,3 +1731,3 @@
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
-        rec->f48 = (pl->pos.z - rec->pos.z) / 32;
-        pl->pos = D_8011E9A0;
+        rec->f44 = (plpos->x - actorpos->x) / 32;
+        rec->f48 = (plpos->z - actorpos->z) / 32;
+        *plpos = D_8011E9A0;
```

## Stg_enemy_hit_step P064

### two-declared-copies

Pass an independent complete SVECTOR to the actual callee prototype, retaining pad. Compare whole-owner byte copy with registered pairs and by-member assembly. Full 26/741/408.

Prerequisites: `P064-961a0a95-whole-object-copy`

```diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -3129 +3129,3 @@
-        __builtin_memcpy(&bearing, (const u8 *)rec + STG_OFF(StgRec, f370), sizeof(bearing));
+        __builtin_memcpy(&bearing, &rec->f370, sizeof(rec->f370));
+        bearing.vz = rec->f374;
+        bearing.pad = rec->f376;
```

### two-pair-stores

Pass an independent complete SVECTOR to the actual callee prototype, retaining pad. Compare whole-owner byte copy with registered pairs and by-member assembly. Full 23/536/400.

Prerequisites: `P064-961a0a95-whole-object-copy`

```diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -3129 +3129,2 @@
-        __builtin_memcpy(&bearing, (const u8 *)rec + STG_OFF(StgRec, f370), sizeof(bearing));
+        STG_SET_HALF_PAIR_WORD(bearing.vx, bearing.vy, rec->f370);
+        STG_SET_HALF_PAIR_WORD(bearing.vz, bearing.pad, PS1_GET_HALF_PAIR_WORD(rec->f374, rec->f376));
```

### whole-object-copy

Pass an independent complete SVECTOR to the actual callee prototype, retaining pad. Compare whole-owner byte copy with registered pairs and by-member assembly. Full 24/541/400.

Prerequisites: `P064-961a0a95-whole-object-copy`

## St06_step_damage_and_death_fx P051

### after-direction

Compile BASE: `12cc2255694228435875dc4298331be7c51691fb`

Capture the signed Z sample across the X direction test, or delay its halfword sum to the point store; test sign propagation before the four-bit mask. Full 6/625/760. Ordinary 6/625/760.

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -3633,0 +3634 @@
+    s32 sample_z;
@@ -3673 +3674,2 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                do { sample_z = rnd >> 6; } while (0);
+                off[2] += sample_z & 15;
```

### before-direction

Compile BASE: `12cc2255694228435875dc4298331be7c51691fb`

Capture the signed Z sample across the X direction test, or delay its halfword sum to the point store; test sign propagation before the four-bit mask. Full 14/910/760. Ordinary 14/910/760.

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -3633,0 +3634 @@
+    s32 sample_z;
@@ -3667,0 +3669 @@
+                do { sample_z = rnd >> 6; } while (0);
@@ -3673 +3675 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] += sample_z & 15;
```

### captured-coordinate

Compile BASE: `12cc2255694228435875dc4298331be7c51691fb`

Capture the signed Z sample across the X direction test, or delay its halfword sum to the point store; test sign propagation before the four-bit mask. Full 19/1254/740. Ordinary 19/1254/740.

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -3633,0 +3634 @@
+    s32 sample_z;
@@ -3673 +3674 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                sample_z = rnd >> 6;
@@ -3675 +3676 @@
-                fx->f38.z = rec->pos.z + off[2];
+                fx->f38.z = rec->pos.z + (s16)(off[2] + (sample_z & 15));
```

### signed-quotient

Compile BASE: `12cc2255694228435875dc4298331be7c51691fb`

Capture the signed Z sample across the X direction test, or delay its halfword sum to the point store; test sign propagation before the four-bit mask. Full 10/820/784. Ordinary 10/820/784.

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -3633,0 +3634 @@
+    s32 sample_z;
@@ -3673 +3674,3 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                sample_z = rnd;
+                if (sample_z < 0) sample_z -= 63;
+                off[2] += (sample_z / 64) & 15;
```

### two-arms

Compile BASE: `12cc2255694228435875dc4298331be7c51691fb`

Capture the signed Z sample across the X direction test, or delay its halfword sum to the point store; test sign propagation before the four-bit mask. Full 16/1055/768. Ordinary 16/1055/768.

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -3633,0 +3634 @@
+    s32 sample_z;
@@ -3668,0 +3670 @@
+                    sample_z = rnd >> 6;
@@ -3670,0 +3673 @@
+                    sample_z = rnd >> 6;
@@ -3673 +3676 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] += sample_z & 15;
```

## Stg_route_check_entry P049

### dir-before-blend

Compile BASE: `45555e45eaa89e2337dec9180ac222d7c181b027`

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 39/1135/444.

Prerequisites: `P049-45555e45-edge-before-step`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -2540 +2540,2 @@
-        if (sub->dir < 2) {
+        direction = sub->dir;
+        if (direction < 2) {
@@ -2545 +2546,2 @@
-        if (sub->dir & 1) {
+        if (direction & 1) {
+            step = ((direction >> 1) & 1);
@@ -2547 +2548,0 @@
-            step = ((sub->dir >> 1) & 1);
@@ -2550 +2551 @@
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += (((turn_bit + ((direction >> 1) & 1)) & 1) * 2) - 1;
@@ -2555 +2556 @@
-            sub->turn = (sub->dir + 3) & 3;
+            sub->turn = (direction + 3) & 3;
@@ -2557 +2558 @@
-            sub->turn = (sub->dir + 1) & 3;
+            sub->turn = (direction + 1) & 3;
```

### direction-after-edges

Compile BASE: `45555e45eaa89e2337dec9180ac222d7c181b027`

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 31/765/456.

Prerequisites: `P049-45555e45-edge-before-step`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -2545 +2545,3 @@
-        if (sub->dir & 1) {
+        direction = sub->dir;
+        if (direction & 1) {
+            step = ((direction >> 1) & 1);
@@ -2547 +2548,0 @@
-            step = ((sub->dir >> 1) & 1);
@@ -2550 +2551 @@
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += (((turn_bit + ((direction >> 1) & 1)) & 1) * 2) - 1;
```

### edge-before-step

Compile BASE: `45555e45eaa89e2337dec9180ac222d7c181b027`

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 11/200/460. Ordinary 11/200/460.

Prerequisites: `P049-45555e45-edge-before-step`

### separate-edge

Compile BASE: `45555e45eaa89e2337dec9180ac222d7c181b027`

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 15/75/456. Ordinary 15/75/456.

Prerequisites: `P049-45555e45-edge-before-step`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -2546 +2545,0 @@
-            cell_z = cell_z - 65;
@@ -2547,0 +2547 @@
+            do { cell_z = cell_z - 65; } while (0);
```

### waypoint-flag

Compile BASE: `45555e45eaa89e2337dec9180ac222d7c181b027`

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 21/1815/456.

Prerequisites: `P049-45555e45-edge-before-step`

```diff
--- src/ovl/st06/flyers_and_routes.c
+++ src/ovl/st06/flyers_and_routes.c
@@ -2514 +2514 @@
-    u8 turn_bit;
+    u32 turn_bit;
@@ -2537 +2537 @@
-        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags >> 4) & 1;
@@ -2545,0 +2546 @@
+            step = ((sub->dir >> 1) & 1);
@@ -2547 +2547,0 @@
-            step = ((sub->dir >> 1) & 1);
```

## Stg_launch_from_third_point P069

### copied-point

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 11/570/260.

Prerequisites: `P069-961a0a95-copied-point`

### copy-and-x

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 13/705/264.

Prerequisites: `P069-961a0a95-copied-point`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1663 +1663 @@
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
+        do { rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10; } while (0);
```

### fixed-x

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 13/705/264.

Prerequisites: `P069-961a0a95-copied-point`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1662,2 +1662,2 @@
-        do { Stg_copy_position(&rec->pos, &rec->f180[2]); } while (0); /* PS1-layout */
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
+        Stg_copy_position(&rec->pos, &rec->f180[2]); /* PS1-layout */
+        do { rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10; } while (0);
```

### fixed-y

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 14/1070/268.

Prerequisites: `P069-961a0a95-copied-point`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1662 +1662 @@
-        do { Stg_copy_position(&rec->pos, &rec->f180[2]); } while (0); /* PS1-layout */
+        Stg_copy_position(&rec->pos, &rec->f180[2]); /* PS1-layout */
@@ -1664 +1664 @@
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
+        do { rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10; } while (0);
```

### fixed-z

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 16/770/264.

Prerequisites: `P069-961a0a95-copied-point`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1662 +1662 @@
-        do { Stg_copy_position(&rec->pos, &rec->f180[2]); } while (0); /* PS1-layout */
+        Stg_copy_position(&rec->pos, &rec->f180[2]); /* PS1-layout */
@@ -1665 +1665 @@
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
+        do { rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10; } while (0);
```

### held-points

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 16/615/272.

Prerequisites: `P069-961a0a95-copied-point`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1644,0 +1645 @@
+    SVECTOR *points = rec->f180;
@@ -1652 +1653 @@
-        Stg_copy_position(&fx->f38, &rec->f180[2]); /* PS1-layout */
+        Stg_copy_position(&fx->f38, &points[2]); /* PS1-layout */
@@ -1662,4 +1663,4 @@
-        do { Stg_copy_position(&rec->pos, &rec->f180[2]); } while (0); /* PS1-layout */
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
+        Stg_copy_position(&rec->pos, &points[2]); /* PS1-layout */
+        rec->f1C = (u32)(s32)points[2].vx << 0x10;
+        rec->f20 = (u32)(s32)points[2].vy << 0x10;
+        rec->f24 = (u32)(s32)points[2].vz << 0x10;
```

### launch-call

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 9/300/260.

Prerequisites: `P069-961a0a95-copied-point`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1662 +1662 @@
-        do { Stg_copy_position(&rec->pos, &rec->f180[2]); } while (0); /* PS1-layout */
+        Stg_copy_position(&rec->pos, &rec->f180[2]); /* PS1-layout */
@@ -1666 +1666 @@
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        do { func_8002FEA4((u8 *)rec, -0x300, -0x400, 0); } while (0);
```

### reload-third

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 11/845/260.

Prerequisites: `P069-961a0a95-copied-point`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1655,0 +1656 @@
+        const volatile SVECTOR *point = &rec->f180[2];
@@ -1662,4 +1663,4 @@
-        do { Stg_copy_position(&rec->pos, &rec->f180[2]); } while (0); /* PS1-layout */
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
+        Stg_copy_position(&rec->pos, &rec->f180[2]); /* PS1-layout */
+        rec->f1C = (u32)(s32)point->vx << 0x10;
+        rec->f20 = (u32)(s32)point->vy << 0x10;
+        rec->f24 = (u32)(s32)point->vz << 0x10;
```

## Stg_update_multi_part_actor P073

### conditional-store

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use the actual companion coordinate arrays at the mutating offset call. Test sharing the active-mode bit with the dispatch gate or separating the mode load from the branch. Full 4/20/2076.

Prerequisites: `P073-a167accf-translated-tables`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2118,2 +2118,2 @@
-    StgPos pos;
-    StgPos32 fix;
+    StgPosArr pos;
+    StgPos32Arr fix;
@@ -2147,2 +2147,2 @@
-    actor->pos2 = actor->pos;
-    actor->fix2 = actor->fix;
+    actor->pos2 = actor->pos.point;
+    actor->fix2 = actor->fix.point;
@@ -2159 +2159 @@
-        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos), actor->rot.y, 0x20,
+        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos.point), actor->rot.y, 0x20,
@@ -2166,2 +2166,2 @@
-    actor->pos.y = y;
-    actor->fix.y = (u32)(s32)y << 16;
+    actor->pos.point.y = y;
+    actor->fix.point.y = (u32)(s32)y << 16;
@@ -2183 +2183 @@
-        else actor->f09 = 0;
+        else { do { actor->f09 = 0; } while (0); }
@@ -2205,2 +2205,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
@@ -2209,2 +2209,2 @@
-            Position_add_rotated_offset((s16 *)((u8 *)companion + 0x14), /* PS1-layout */
-                         (s32 *)((u8 *)companion + 0x1C) /* PS1-layout */, actor->rot.y,
+            Position_add_rotated_offset(companion->pos.values, /* PS1-layout */
+                         companion->fix.values /* PS1-layout */, actor->rot.y,
@@ -2212,2 +2212,2 @@
-            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos;
-            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.y - 0x40;
+            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos.point;
+            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.point.y - 0x40;
@@ -2217,2 +2217,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
```

### farm-held-flag

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Port the one farm source change onto the hand-written motion-array trial: capture the flag byte once in the existing integer index. Full 4/20/2076. Ordinary 2/10/2076.

Prerequisites: `P073-a167accf-translated-tables`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2118,2 +2118,2 @@
-    StgPos pos;
-    StgPos32 fix;
+    StgPosArr pos;
+    StgPos32Arr fix;
@@ -2147,2 +2147,2 @@
-    actor->pos2 = actor->pos;
-    actor->fix2 = actor->fix;
+    actor->pos2 = actor->pos.point;
+    actor->fix2 = actor->fix.point;
@@ -2159 +2159 @@
-        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos), actor->rot.y, 0x20,
+        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos.point), actor->rot.y, 0x20,
@@ -2166,2 +2166,2 @@
-    actor->pos.y = y;
-    actor->fix.y = (u32)(s32)y << 16;
+    actor->pos.point.y = y;
+    actor->fix.point.y = (u32)(s32)y << 16;
@@ -2182 +2182,2 @@
-        if (actor->f09 == 0) actor->f09 = 2;
+        i = actor->f09;
+        if (i == 0) actor->f09 = 2;
@@ -2205,2 +2206,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
@@ -2209,2 +2210,2 @@
-            Position_add_rotated_offset((s16 *)((u8 *)companion + 0x14), /* PS1-layout */
-                         (s32 *)((u8 *)companion + 0x1C) /* PS1-layout */, actor->rot.y,
+            Position_add_rotated_offset(companion->pos.values, /* PS1-layout */
+                         companion->fix.values /* PS1-layout */, actor->rot.y,
@@ -2212,2 +2213,2 @@
-            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos;
-            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.y - 0x40;
+            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos.point;
+            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.point.y - 0x40;
@@ -2217,2 +2218,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
```

### held-mode

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Translate each complete handler/phase element address in PS1 space. Use a registered state pair and two call-site position values; vary the mode load/store lifetime. Full 4/20/2076.

Prerequisites: `P073-a167accf-translated-tables`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2182 +2182,2 @@
-        if (actor->f09 == 0) actor->f09 = 2;
+        u32 mode = actor->f09;
+        if (mode == 0) actor->f09 = mode + 2;
```

### loaded-state

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use the actual companion coordinate arrays at the mutating offset call. Test sharing the active-mode bit with the dispatch gate or separating the mode load from the branch. Full 4/20/2076. Ordinary 2/10/2076.

Prerequisites: `P073-a167accf-translated-tables`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2118,2 +2118,2 @@
-    StgPos pos;
-    StgPos32 fix;
+    StgPosArr pos;
+    StgPos32Arr fix;
@@ -2147,2 +2147,2 @@
-    actor->pos2 = actor->pos;
-    actor->fix2 = actor->fix;
+    actor->pos2 = actor->pos.point;
+    actor->fix2 = actor->fix.point;
@@ -2159 +2159 @@
-        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos), actor->rot.y, 0x20,
+        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos.point), actor->rot.y, 0x20,
@@ -2166,2 +2166,2 @@
-    actor->pos.y = y;
-    actor->fix.y = (u32)(s32)y << 16;
+    actor->pos.point.y = y;
+    actor->fix.point.y = (u32)(s32)y << 16;
@@ -2182 +2182,3 @@
-        if (actor->f09 == 0) actor->f09 = 2;
+        u32 mode;
+        do { mode = actor->f09; } while (0);
+        if (mode == 0) actor->f09 = 2;
@@ -2205,2 +2207,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
@@ -2209,2 +2211,2 @@
-            Position_add_rotated_offset((s16 *)((u8 *)companion + 0x14), /* PS1-layout */
-                         (s32 *)((u8 *)companion + 0x1C) /* PS1-layout */, actor->rot.y,
+            Position_add_rotated_offset(companion->pos.values, /* PS1-layout */
+                         companion->fix.values /* PS1-layout */, actor->rot.y,
@@ -2212,2 +2214,2 @@
-            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos;
-            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.y - 0x40;
+            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos.point;
+            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.point.y - 0x40;
@@ -2217,2 +2219,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
```

### loaded-state-byte

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use the actual companion coordinate arrays at the mutating offset call. Test sharing the active-mode bit with the dispatch gate or separating the mode load from the branch. Full 4/20/2076.

Prerequisites: `P073-a167accf-translated-tables`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2118,2 +2118,2 @@
-    StgPos pos;
-    StgPos32 fix;
+    StgPosArr pos;
+    StgPos32Arr fix;
@@ -2147,2 +2147,2 @@
-    actor->pos2 = actor->pos;
-    actor->fix2 = actor->fix;
+    actor->pos2 = actor->pos.point;
+    actor->fix2 = actor->fix.point;
@@ -2159 +2159 @@
-        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos), actor->rot.y, 0x20,
+        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos.point), actor->rot.y, 0x20,
@@ -2166,2 +2166,2 @@
-    actor->pos.y = y;
-    actor->fix.y = (u32)(s32)y << 16;
+    actor->pos.point.y = y;
+    actor->fix.point.y = (u32)(s32)y << 16;
@@ -2182 +2182,3 @@
-        if (actor->f09 == 0) actor->f09 = 2;
+        u8 mode;
+        do { mode = actor->f09; } while (0);
+        if (mode == 0) actor->f09 = 2;
@@ -2205,2 +2207,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
@@ -2209,2 +2211,2 @@
-            Position_add_rotated_offset((s16 *)((u8 *)companion + 0x14), /* PS1-layout */
-                         (s32 *)((u8 *)companion + 0x1C) /* PS1-layout */, actor->rot.y,
+            Position_add_rotated_offset(companion->pos.values, /* PS1-layout */
+                         companion->fix.values /* PS1-layout */, actor->rot.y,
@@ -2212,2 +2214,2 @@
-            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos;
-            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.y - 0x40;
+            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos.point;
+            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.point.y - 0x40;
@@ -2217,2 +2219,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
```

### motion-arrays

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use the actual companion coordinate arrays at the mutating offset call. Test sharing the active-mode bit with the dispatch gate or separating the mode load from the branch. Full 4/20/2076. Ordinary 2/10/2076.

Prerequisites: `P073-a167accf-translated-tables`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2118,2 +2118,2 @@
-    StgPos pos;
-    StgPos32 fix;
+    StgPosArr pos;
+    StgPos32Arr fix;
@@ -2147,2 +2147,2 @@
-    actor->pos2 = actor->pos;
-    actor->fix2 = actor->fix;
+    actor->pos2 = actor->pos.point;
+    actor->fix2 = actor->fix.point;
@@ -2159 +2159 @@
-        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos), actor->rot.y, 0x20,
+        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos.point), actor->rot.y, 0x20,
@@ -2166,2 +2166,2 @@
-    actor->pos.y = y;
-    actor->fix.y = (u32)(s32)y << 16;
+    actor->pos.point.y = y;
+    actor->fix.point.y = (u32)(s32)y << 16;
@@ -2205,2 +2205,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
@@ -2209,2 +2209,2 @@
-            Position_add_rotated_offset((s16 *)((u8 *)companion + 0x14), /* PS1-layout */
-                         (s32 *)((u8 *)companion + 0x1C) /* PS1-layout */, actor->rot.y,
+            Position_add_rotated_offset(companion->pos.values, /* PS1-layout */
+                         companion->fix.values /* PS1-layout */, actor->rot.y,
@@ -2212,2 +2212,2 @@
-            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos;
-            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.y - 0x40;
+            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos.point;
+            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.point.y - 0x40;
@@ -2217,2 +2217,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
```

### next-kind

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use the actual companion coordinate arrays at the mutating offset call. Test sharing the active-mode bit with the dispatch gate or separating the mode load from the branch. Full 17/815/2064.

Prerequisites: `P073-a167accf-translated-tables`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2118,2 +2118,2 @@
-    StgPos pos;
-    StgPos32 fix;
+    StgPosArr pos;
+    StgPos32Arr fix;
@@ -2147,2 +2147,2 @@
-    actor->pos2 = actor->pos;
-    actor->fix2 = actor->fix;
+    actor->pos2 = actor->pos.point;
+    actor->fix2 = actor->fix.point;
@@ -2159 +2159 @@
-        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos), actor->rot.y, 0x20,
+        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos.point), actor->rot.y, 0x20,
@@ -2166,2 +2166,2 @@
-    actor->pos.y = y;
-    actor->fix.y = (u32)(s32)y << 16;
+    actor->pos.point.y = y;
+    actor->fix.point.y = (u32)(s32)y << 16;
@@ -2182,2 +2182,3 @@
-        if (actor->f09 == 0) actor->f09 = 2;
-        else actor->f09 = 0;
+        u32 next = 2;
+        if (actor->f09) next = 0;
+        actor->f09 = next;
@@ -2205,2 +2206,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
@@ -2209,2 +2210,2 @@
-            Position_add_rotated_offset((s16 *)((u8 *)companion + 0x14), /* PS1-layout */
-                         (s32 *)((u8 *)companion + 0x1C) /* PS1-layout */, actor->rot.y,
+            Position_add_rotated_offset(companion->pos.values, /* PS1-layout */
+                         companion->fix.values /* PS1-layout */, actor->rot.y,
@@ -2212,2 +2213,2 @@
-            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos;
-            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.y - 0x40;
+            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos.point;
+            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.point.y - 0x40;
@@ -2217,2 +2218,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
```

### shared-flag

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use the actual companion coordinate arrays at the mutating offset call. Test sharing the active-mode bit with the dispatch gate or separating the mode load from the branch. Full 37/1618/2088. Ordinary 37/1618/2088.

Prerequisites: `P073-a167accf-translated-tables`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2118,2 +2118,2 @@
-    StgPos pos;
-    StgPos32 fix;
+    StgPosArr pos;
+    StgPos32Arr fix;
@@ -2142,0 +2143 @@
+    u32 active = 2;
@@ -2147,2 +2148,2 @@
-    actor->pos2 = actor->pos;
-    actor->fix2 = actor->fix;
+    actor->pos2 = actor->pos.point;
+    actor->fix2 = actor->fix.point;
@@ -2159 +2160 @@
-        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos), actor->rot.y, 0x20,
+        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos.point), actor->rot.y, 0x20,
@@ -2166,2 +2167,2 @@
-    actor->pos.y = y;
-    actor->fix.y = (u32)(s32)y << 16;
+    actor->pos.point.y = y;
+    actor->fix.point.y = (u32)(s32)y << 16;
@@ -2179 +2180 @@
-    if (tail->flags & 2) PS1_FN(StgFn, *PS1_P(u32, PS1_A(D_8011AB40) + (u32)(tail->handlerBC) * sizeof(u32)))((StgRec *)actor); /* PS1-layout */
+    if (tail->flags & active) PS1_FN(StgFn, *PS1_P(u32, PS1_A(D_8011AB40) + (u32)(tail->handlerBC) * sizeof(u32)))((StgRec *)actor); /* PS1-layout */
@@ -2182 +2183 @@
-        if (actor->f09 == 0) actor->f09 = 2;
+        if (actor->f09 == 0) actor->f09 = active;
@@ -2203 +2204 @@
-        if (tail->flags & 2) {
+        if (tail->flags & active) {
@@ -2205,2 +2206,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
@@ -2209,2 +2210,2 @@
-            Position_add_rotated_offset((s16 *)((u8 *)companion + 0x14), /* PS1-layout */
-                         (s32 *)((u8 *)companion + 0x1C) /* PS1-layout */, actor->rot.y,
+            Position_add_rotated_offset(companion->pos.values, /* PS1-layout */
+                         companion->fix.values /* PS1-layout */, actor->rot.y,
@@ -2212,2 +2213,2 @@
-            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos;
-            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.y - 0x40;
+            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos.point;
+            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.point.y - 0x40;
@@ -2217,2 +2218,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
```

### shared-flag-later

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use the actual companion coordinate arrays at the mutating offset call. Test sharing the active-mode bit with the dispatch gate or separating the mode load from the branch. Full 8/485/2076. Ordinary 6/475/2076.

Prerequisites: `P073-a167accf-translated-tables`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2118,2 +2118,2 @@
-    StgPos pos;
-    StgPos32 fix;
+    StgPosArr pos;
+    StgPos32Arr fix;
@@ -2142,0 +2143 @@
+    u32 active;
@@ -2147,2 +2148,2 @@
-    actor->pos2 = actor->pos;
-    actor->fix2 = actor->fix;
+    actor->pos2 = actor->pos.point;
+    actor->fix2 = actor->fix.point;
@@ -2159 +2160 @@
-        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos), actor->rot.y, 0x20,
+        Bearing_in_opposed_windows_svec(PS1_STGPOS_VECTOR_ARG(actor->pos.point), actor->rot.y, 0x20,
@@ -2166,2 +2167,2 @@
-    actor->pos.y = y;
-    actor->fix.y = (u32)(s32)y << 16;
+    actor->pos.point.y = y;
+    actor->fix.point.y = (u32)(s32)y << 16;
@@ -2179 +2180,2 @@
-    if (tail->flags & 2) PS1_FN(StgFn, *PS1_P(u32, PS1_A(D_8011AB40) + (u32)(tail->handlerBC) * sizeof(u32)))((StgRec *)actor); /* PS1-layout */
+    active = 2;
+    if (tail->flags & active) PS1_FN(StgFn, *PS1_P(u32, PS1_A(D_8011AB40) + (u32)(tail->handlerBC) * sizeof(u32)))((StgRec *)actor); /* PS1-layout */
@@ -2182 +2184 @@
-        if (actor->f09 == 0) actor->f09 = 2;
+        if (actor->f09 == 0) actor->f09 = active;
@@ -2203 +2205 @@
-        if (tail->flags & 2) {
+        if (tail->flags & active) {
@@ -2205,2 +2207,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
@@ -2209,2 +2211,2 @@
-            Position_add_rotated_offset((s16 *)((u8 *)companion + 0x14), /* PS1-layout */
-                         (s32 *)((u8 *)companion + 0x1C) /* PS1-layout */, actor->rot.y,
+            Position_add_rotated_offset(companion->pos.values, /* PS1-layout */
+                         companion->fix.values /* PS1-layout */, actor->rot.y,
@@ -2212,2 +2214,2 @@
-            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos;
-            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.y - 0x40;
+            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos.point;
+            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.point.y - 0x40;
@@ -2217,2 +2219,2 @@
-            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
-            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
+            PS1_P(StgMultipartActor, tail->companion)->pos.point = actor->pos.point;
+            PS1_P(StgMultipartActor, tail->companion)->fix.point = actor->fix.point;
```

### store-boundary

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Translate each complete handler/phase element address in PS1 space. Use a registered state pair and two call-site position values; vary the mode load/store lifetime. Full 4/20/2076.

Prerequisites: `P073-a167accf-translated-tables`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2182 +2182 @@
-        if (actor->f09 == 0) actor->f09 = 2;
+        if (actor->f09 == 0) { do { actor->f09 = 2; } while (0); }
```

### translated-tables

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Translate each complete handler/phase element address in PS1 space. Use a registered state pair and two call-site position values; vary the mode load/store lifetime. Full 4/20/2076.

Prerequisites: `P073-a167accf-translated-tables`

### volatile-mode

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Translate each complete handler/phase element address in PS1 space. Use a registered state pair and two call-site position values; vary the mode load/store lifetime. Full 4/20/2076.

Prerequisites: `P073-a167accf-translated-tables`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2182 +2182,2 @@
-        if (actor->f09 == 0) actor->f09 = 2;
+        const volatile StgMultipartActor *current = actor;
+        if (current->f09 == 0) actor->f09 = 2;
```

## Stg_scaling_object_init P010

### field-address-key

Read the state during the final component load, or reuse the object key after the X store where it can be read again. All component addresses use one PS1 table owner. Full 12/154/224.

Prerequisites: `P010-961a0a95-key-after-x`

```diff
--- src/ovl/st00/text_80111718.c
+++ src/ovl/st00/text_80111718.c
@@ -1066,2 +1066,2 @@
-    obj->f38.y = *PS1_P(s16, PS1_A(D_8011C940) + 6u * key + 2);
-    obj->f38.z = *PS1_P(s16, PS1_A(D_8011C940) + 6u * key + 4);
+    obj->f38.y = *PS1_P(s16, PS1_A(D_8011C940) + 2 + 6u * key);
+    obj->f38.z = *PS1_P(s16, PS1_A(D_8011C940) + 4 + 6u * obj->f03);
```

### key-after-x

Read the state during the final component load, or reuse the object key after the X store where it can be read again. All component addresses use one PS1 table owner. Full 18/919/208.

Prerequisites: `P010-961a0a95-key-after-x`

### snapshot-state

Read the state during the final component load, or reuse the object key after the X store where it can be read again. All component addresses use one PS1 table owner. Full 12/154/224.

Prerequisites: `P010-961a0a95-key-after-x`

```diff
--- src/ovl/st00/text_80111718.c
+++ src/ovl/st00/text_80111718.c
@@ -1066,2 +1066,3 @@
-    obj->f38.y = *PS1_P(s16, PS1_A(D_8011C940) + 6u * key + 2);
-    obj->f38.z = *PS1_P(s16, PS1_A(D_8011C940) + 6u * key + 4);
+    obj->f38.y = *PS1_P(s16, PS1_A(D_8011C940) + 6u * obj->f03 + 2);
+    obj->f38.z = *PS1_P(s16, PS1_A(D_8011C940) + 6u * obj->f03 + 4);
+    state = obj->f08;
@@ -1078 +1079 @@
-    obj->f08 += 1;
+    obj->f08 = state + 1;
```

### stage-after-z

Read the state during the final component load, or reuse the object key after the X store where it can be read again. All component addresses use one PS1 table owner. Full 12/154/224.

Prerequisites: `P010-961a0a95-key-after-x`

```diff
--- src/ovl/st00/text_80111718.c
+++ src/ovl/st00/text_80111718.c
@@ -1066,2 +1066,3 @@
-    obj->f38.y = *PS1_P(s16, PS1_A(D_8011C940) + 6u * key + 2);
-    obj->f38.z = *PS1_P(s16, PS1_A(D_8011C940) + 6u * key + 4);
+    obj->f38.y = *PS1_P(s16, PS1_A(D_8011C940) + 6u * obj->f03 + 2);
+    state = obj->f08;
+    obj->f38.z = *PS1_P(s16, PS1_A(D_8011C940) + 6u * obj->f03 + 4);
@@ -1078 +1079 @@
-    obj->f08 += 1;
+    obj->f08 = state + 1;
```

## Stg_route_check_entry P055

### dir-before-blend

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 39/1135/444.

Prerequisites: `P055-961a0a95-edge-before-step`

```diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1609 +1609,2 @@
-        if (sub->dir < 2) {
+        direction = sub->dir;
+        if (direction < 2) {
@@ -1614 +1615,2 @@
-        if (sub->dir & 1) {
+        if (direction & 1) {
+            step = ((direction >> 1) & 1);
@@ -1616 +1617,0 @@
-            step = ((sub->dir >> 1) & 1);
@@ -1619 +1620 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((turn_bit + ((direction >> 1) & 1)) & 1) * 2) - 1;
@@ -1624 +1625 @@
-            sub->turn = (sub->dir + 3) & 3;
+            sub->turn = (direction + 3) & 3;
@@ -1626 +1627 @@
-            sub->turn = (sub->dir + 1) & 3;
+            sub->turn = (direction + 1) & 3;
```

### direction-after-edges

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 32/770/456.

Prerequisites: `P055-961a0a95-edge-before-step`

```diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1614 +1614,3 @@
-        if (sub->dir & 1) {
+        direction = sub->dir;
+        if (direction & 1) {
+            step = ((direction >> 1) & 1);
@@ -1616 +1617,0 @@
-            step = ((sub->dir >> 1) & 1);
@@ -1619 +1620 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((turn_bit + ((direction >> 1) & 1)) & 1) * 2) - 1;
```

### edge-before-step

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 11/200/460. Ordinary 11/200/460.

Prerequisites: `P055-961a0a95-edge-before-step`

### separate-edge

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 16/80/456. Ordinary 15/75/456.

Prerequisites: `P055-961a0a95-edge-before-step`

```diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1615 +1614,0 @@
-            cell_z = cell_z - 65;
@@ -1616,0 +1616 @@
+            do { cell_z = cell_z - 65; } while (0);
```

### waypoint-flag

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 22/1820/456.

Prerequisites: `P055-961a0a95-edge-before-step`

```diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1583 +1583 @@
-    u8 turn_bit;
+    u32 turn_bit;
@@ -1606 +1606 @@
-        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags >> 4) & 1;
@@ -1614,0 +1615 @@
+            step = ((sub->dir >> 1) & 1);
@@ -1616 +1616,0 @@
-            step = ((sub->dir >> 1) & 1);
```

## Stg_launch_from_third_point P083

### copied-point

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 12/575/260.

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1453 +1453 @@
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
+        do { Stg_copy_position(&rec->pos, &rec->f180[2]); } while (0);
```

### copy-and-x

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 14/710/264.

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1453,2 +1453,2 @@
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
+        do { Stg_copy_position(&rec->pos, &rec->f180[2]); } while (0);
+        do { rec->f1C = (u32)(s32)rec->f180[2].vx << 16; } while (0);
```

### fixed-x

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 14/710/264.

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1454 +1454 @@
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
+        do { rec->f1C = (u32)(s32)rec->f180[2].vx << 16; } while (0);
```

### fixed-y

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 15/1075/268.

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1455 +1455 @@
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
+        do { rec->f20 = (u32)(s32)rec->f180[2].vy << 16; } while (0);
```

### fixed-z

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 17/775/264.

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1456 +1456 @@
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        do { rec->f24 = (u32)(s32)rec->f180[2].vz << 16; } while (0);
```

### held-points

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 17/620/272.

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1436,0 +1437 @@
+    SVECTOR *points = rec->f180;
@@ -1443 +1444 @@
-        Stg_copy_position(&fx->f38, &rec->f180[2]);
+        Stg_copy_position(&fx->f38, &points[2]);
@@ -1453,4 +1454,4 @@
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        Stg_copy_position(&rec->pos, &points[2]);
+        rec->f1C = (u32)(s32)points[2].vx << 16;
+        rec->f20 = (u32)(s32)points[2].vy << 16;
+        rec->f24 = (u32)(s32)points[2].vz << 16;
```

### launch-call

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 10/305/260.

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1457 +1457 @@
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        do { func_8002FEA4((u8 *)rec, -0x300, -0x400, 0); } while (0);
```

### reload-third

Keep typed position copies and registered state clears. Bound the copy, fixed coordinate or call separately, or retain the actual point across allocation to test tail address allocation. Full 12/850/260.

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1446,0 +1447 @@
+        const volatile SVECTOR *point = &rec->f180[2];
@@ -1454,3 +1455,3 @@
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        rec->f1C = (u32)(s32)point->vx << 16;
+        rec->f20 = (u32)(s32)point->vy << 16;
+        rec->f24 = (u32)(s32)point->vz << 16;
```

## Stg_lake_trigger_row_reached P080

### block-loads

Translate the whole selected six-byte row; separate both halfword loads as independently sequenced reads with the player value first. Full 23/2045/364.

Prerequisites: `P080-961a0a95-z-only`

```diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1043 +1043,7 @@
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        do { current = *(const volatile s16 *)playerX; } while (0);
+        edge = ((const volatile StgTriggerRow *)row)->x;
+        hit = current < edge;
+    }
@@ -1048 +1054 @@
-    current = *(const volatile s16 *)&D_800B51C8[0];
+    do { current = *(const volatile s16 *)&D_800B51C8[0]; } while (0);
```

### both-blocks

Remove redundant row qualifiers and check the X and Z statement blocks independently against a plain pair of loads. Full 0/0/316. Ordinary 0/0/316.

Prerequisites: `P080-961a0a95-z-only`

```diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1023 +1023 @@
-    StgTriggerRow *row;
+    const StgTriggerRow *row;
@@ -1043 +1043,7 @@
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        do { current = *playerX; } while (0);
+        edge = row->x;
+        hit = current < edge;
+    }
@@ -1048,2 +1054,2 @@
-    current = *(const volatile s16 *)&D_800B51C8[0];
-    edge = ((const volatile StgTriggerRow *)row)->z;
+    do { current = D_800B51C8[0]; } while (0);
+    edge = row->z;
```

### both-ordered

Translate the whole selected six-byte row; separate both halfword loads as independently sequenced reads with the player value first. Full 30/1955/348. Ordinary 30/1955/348.

Prerequisites: `P080-961a0a95-z-only`

```diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1043 +1043,7 @@
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        current = *(const volatile s16 *)playerX;
+        edge = ((const volatile StgTriggerRow *)row)->x;
+        hit = current < edge;
+    }
```

### owner-both

Translate the whole selected six-byte row; separate both halfword loads as independently sequenced reads with the player value first. Full 30/1955/348. Ordinary 30/1955/348.

Prerequisites: `P080-961a0a95-z-only`

```diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1036 +1036 @@
-    playerX = D_800B51C4;
+    playerX = &((PL_WORK *)D_800B51B0)->pos.x;
@@ -1040 +1040 @@
-        hit = D_800B51C8[0] > row->z;
+        hit = ((PL_WORK *)D_800B51B0)->pos.z > row->z;
@@ -1043 +1043,7 @@
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        current = *(const volatile s16 *)playerX;
+        edge = ((const volatile StgTriggerRow *)row)->x;
+        hit = current < edge;
+    }
@@ -1048 +1054 @@
-    current = *(const volatile s16 *)&D_800B51C8[0];
+    current = *(const volatile s16 *)&((PL_WORK *)D_800B51B0)->pos.z;
```

### plain-reads

Remove redundant row qualifiers and check the X and Z statement blocks independently against a plain pair of loads. Full 10/165/320. Ordinary 10/165/320.

Prerequisites: `P080-961a0a95-z-only`

```diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1023 +1023 @@
-    StgTriggerRow *row;
+    const StgTriggerRow *row;
@@ -1043 +1043,7 @@
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        current = *playerX;
+        edge = row->x;
+        hit = current < edge;
+    }
@@ -1048,2 +1054,2 @@
-    current = *(const volatile s16 *)&D_800B51C8[0];
-    edge = ((const volatile StgTriggerRow *)row)->z;
+    current = D_800B51C8[0];
+    edge = row->z;
```

### plain-reverse

Remove redundant row qualifiers and check the X and Z statement blocks independently against a plain pair of loads. Full 10/165/320.

Prerequisites: `P080-961a0a95-z-only`

```diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1023 +1023 @@
-    StgTriggerRow *row;
+    const StgTriggerRow *row;
@@ -1043 +1043,7 @@
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        current = *playerX;
+        edge = row->x;
+        hit = edge > current;
+    }
@@ -1048,3 +1054,3 @@
-    current = *(const volatile s16 *)&D_800B51C8[0];
-    edge = ((const volatile StgTriggerRow *)row)->z;
-    hit = current < edge;
+    current = D_800B51C8[0];
+    edge = row->z;
+    hit = edge > current;
```

### scoped-reads

Remove redundant row qualifiers and check the X and Z statement blocks independently against a plain pair of loads. Full 10/165/320. Ordinary 10/165/320.

Prerequisites: `P080-961a0a95-z-only`

```diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1023 +1023 @@
-    StgTriggerRow *row;
+    const StgTriggerRow *row;
@@ -1027,2 +1027 @@
-    s32 current;
-    s32 edge;
+
@@ -1043 +1042,7 @@
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        s32 current = *playerX;
+        s32 edge = row->x;
+        hit = current < edge;
+    }
@@ -1048,3 +1053,5 @@
-    current = *(const volatile s16 *)&D_800B51C8[0];
-    edge = ((const volatile StgTriggerRow *)row)->z;
-    hit = current < edge;
+    {
+        s32 current = D_800B51C8[0];
+        s32 edge = row->z;
+        hit = current < edge;
+    }
```

### typed-reads

Translate the whole selected six-byte row; separate both halfword loads as independently sequenced reads with the player value first. Full 0/0/316. Ordinary 0/0/316.

Prerequisites: `P080-961a0a95-z-only`

```diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1043 +1043,7 @@
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        do { current = *playerX; } while (0);
+        edge = ((const StgTriggerRow *)row)->x;
+        hit = current < edge;
+    }
@@ -1048,2 +1054,2 @@
-    current = *(const volatile s16 *)&D_800B51C8[0];
-    edge = ((const volatile StgTriggerRow *)row)->z;
+    do { current = D_800B51C8[0]; } while (0);
+    edge = ((const StgTriggerRow *)row)->z;
```

### x-block

Remove redundant row qualifiers and check the X and Z statement blocks independently against a plain pair of loads. Full 10/165/320. Ordinary 10/165/320.

Prerequisites: `P080-961a0a95-z-only`

```diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1023 +1023 @@
-    StgTriggerRow *row;
+    const StgTriggerRow *row;
@@ -1043 +1043,7 @@
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        do { current = *playerX; } while (0);
+        edge = row->x;
+        hit = current < edge;
+    }
@@ -1048,2 +1054,2 @@
-    current = *(const volatile s16 *)&D_800B51C8[0];
-    edge = ((const volatile StgTriggerRow *)row)->z;
+    current = D_800B51C8[0];
+    edge = row->z;
```

### x-only

Translate the whole selected six-byte row; separate both halfword loads as independently sequenced reads with the player value first. Full 27/1225/328.

Prerequisites: `P080-961a0a95-z-only`

```diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1043 +1043,7 @@
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        current = *(const volatile s16 *)playerX;
+        edge = ((const volatile StgTriggerRow *)row)->x;
+        hit = current < edge;
+    }
@@ -1048,3 +1054 @@
-    current = *(const volatile s16 *)&D_800B51C8[0];
-    edge = ((const volatile StgTriggerRow *)row)->z;
-    hit = current < edge;
+    hit = row->z > D_800B51C8[0];
```

### z-block

Remove redundant row qualifiers and check the X and Z statement blocks independently against a plain pair of loads. Full 10/165/320. Ordinary 10/165/320.

Prerequisites: `P080-961a0a95-z-only`

```diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1023 +1023 @@
-    StgTriggerRow *row;
+    const StgTriggerRow *row;
@@ -1043 +1043,7 @@
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        current = *playerX;
+        edge = row->x;
+        hit = current < edge;
+    }
@@ -1048,2 +1054,2 @@
-    current = *(const volatile s16 *)&D_800B51C8[0];
-    edge = ((const volatile StgTriggerRow *)row)->z;
+    do { current = D_800B51C8[0]; } while (0);
+    edge = row->z;
```

### z-only

Translate the whole selected six-byte row; separate both halfword loads as independently sequenced reads with the player value first. Full 14/1015/336.

Prerequisites: `P080-961a0a95-z-only`

## Stg_entry_setup P052

### owner-at-word

Model the contiguous scratchpad viewport as one typed destination. Compare row-member and per-column source addressing alongside the translated signed backdrop access. Full 39/1140/348.

Prerequisites: `P052-961a0a95-scratch-half-first`

```diff
--- src/ovl/st07/attract_demo.c
+++ src/ovl/st07/attract_demo.c
@@ -79,2 +79 @@
-    w = rect->w;
-    h = rect->h;
+    w = *PS1_P(u8, PS1_A(&D_80164004[0].w) + (u32)off);
@@ -81,0 +81 @@
+    h = *PS1_P(u8, PS1_A(&D_80164004[0].h) + (u32)off);
@@ -83 +83 @@
-    x = rect->x;
+    x = *PS1_P(u8, PS1_A(&D_80164004[0].x) + (u32)off);
@@ -85 +85 @@
-    y = rect->y;
+    y = *PS1_P(u8, PS1_A(&D_80164004[0].y) + (u32)off);
```

### rect-columns

Model the contiguous scratchpad viewport as one typed destination. Compare row-member and per-column source addressing alongside the translated signed backdrop access. Full 39/1140/348.

Prerequisites: `P052-961a0a95-scratch-half-first`

```diff
--- src/ovl/st07/attract_demo.c
+++ src/ovl/st07/attract_demo.c
@@ -79,2 +79 @@
-    w = rect->w;
-    h = rect->h;
+    w = *PS1_P(u8, PS1_A(&D_80164004[0].w) + (u32)off);
@@ -81,0 +81 @@
+    h = *PS1_P(u8, PS1_A(&D_80164004[0].h) + (u32)off);
@@ -83 +83 @@
-    x = rect->x;
+    x = *PS1_P(u8, PS1_A(&D_80164004[0].x) + (u32)off);
@@ -85 +85 @@
-    y = rect->y;
+    y = *PS1_P(u8, PS1_A(&D_80164004[0].y) + (u32)off);
@@ -89 +89 @@
-    off = rect->descriptor;
+    off = *PS1_P(u32, PS1_A(&D_80164004[0].descriptor) + (u32)off);
```

### scratch-half-first

Model the contiguous scratchpad viewport as one typed destination. Compare row-member and per-column source addressing alongside the translated signed backdrop access. Full 46/2365/320.

Prerequisites: `P052-961a0a95-scratch-half-first`

### scratch-record

Model the contiguous scratchpad viewport as one typed destination. Compare row-member and per-column source addressing alongside the translated signed backdrop access. Full 46/2380/320.

Prerequisites: `P052-961a0a95-scratch-half-first`

```diff
--- src/ovl/st07/attract_demo.c
+++ src/ovl/st07/attract_demo.c
@@ -79,0 +80 @@
+    view->w = w;
@@ -81 +81,0 @@
-    view->w = w;
```

## Stg_route_check_entry P038

### dir-before-blend

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 41/1145/444.

Prerequisites: `P038-961a0a95-edge-before-step`

```diff
--- src/ovl/st05/stage_objects.c
+++ src/ovl/st05/stage_objects.c
@@ -4333 +4333,2 @@
-        if (sub->dir < 2) {
+        direction = sub->dir;
+        if (direction < 2) {
@@ -4338 +4339,2 @@
-        if (sub->dir & 1) {
+        if (direction & 1) {
+            step = ((direction >> 1) & 1);
@@ -4340 +4341,0 @@
-            step = ((sub->dir >> 1) & 1);
@@ -4343 +4344 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((turn_bit + ((direction >> 1) & 1)) & 1) * 2) - 1;
@@ -4348 +4349 @@
-            sub->turn = (sub->dir + 3) & 3;
+            sub->turn = (direction + 3) & 3;
@@ -4350 +4351 @@
-            sub->turn = (sub->dir + 1) & 3;
+            sub->turn = (direction + 1) & 3;
```

### direction-after-edges

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 36/790/456.

Prerequisites: `P038-961a0a95-edge-before-step`

```diff
--- src/ovl/st05/stage_objects.c
+++ src/ovl/st05/stage_objects.c
@@ -4338 +4338,3 @@
-        if (sub->dir & 1) {
+        direction = sub->dir;
+        if (direction & 1) {
+            step = ((direction >> 1) & 1);
@@ -4340 +4341,0 @@
-            step = ((sub->dir >> 1) & 1);
@@ -4343 +4344 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((turn_bit + ((direction >> 1) & 1)) & 1) * 2) - 1;
```

### edge-before-step

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 12/205/460. Ordinary 11/200/460.

Prerequisites: `P038-961a0a95-edge-before-step`

### separate-edge

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 20/100/456. Ordinary 15/75/456.

Prerequisites: `P038-961a0a95-edge-before-step`

```diff
--- src/ovl/st05/stage_objects.c
+++ src/ovl/st05/stage_objects.c
@@ -4339 +4338,0 @@
-            cell_z = cell_z - 65;
@@ -4340,0 +4340 @@
+            do { cell_z = cell_z - 65; } while (0);
```

### waypoint-flag

Use the typed eight-byte waypoint and construct the adjusted Z edge from its cell. Test the direction lifetime across the edge stores and the point flag width. Full 25/1835/456.

Prerequisites: `P038-961a0a95-edge-before-step`

```diff
--- src/ovl/st05/stage_objects.c
+++ src/ovl/st05/stage_objects.c
@@ -4307 +4307 @@
-    u8 turn_bit;
+    u32 turn_bit;
@@ -4330 +4330 @@
-        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags >> 4) & 1;
@@ -4338,0 +4339 @@
+            step = ((sub->dir >> 1) & 1);
@@ -4340 +4340,0 @@
-            step = ((sub->dir >> 1) & 1);
```

## Stg_jump_toward_player_step P007

### delta-direct

Hold typed player and actor positions for both separated bearing calls; create each vector argument at use so the post-offset call sees the real updated player. Full 44/246/836.

Prerequisites: `P007-961a0a95-delta-direct`

### delta-members

Hold typed player and actor positions for both separated bearing calls; create each vector argument at use so the post-offset call sees the real updated player. Full 42/248/836.

Prerequisites: `P007-961a0a95-delta-direct`

```diff
--- src/ovl/st00/text_8010A9C8.c
+++ src/ovl/st00/text_8010A9C8.c
@@ -3162,2 +3162,2 @@
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
-        rec->f48 = (pl->pos.z - rec->pos.z) / 32;
+        rec->f44 = (plpos->x - actorpos->x) / 32;
+        rec->f48 = (plpos->z - actorpos->z) / 32;
```

### held-before-actor

Hold typed player and actor positions for both separated bearing calls; create each vector argument at use so the post-offset call sees the real updated player. Full 42/248/836.

Prerequisites: `P007-961a0a95-delta-direct`

```diff
--- src/ovl/st00/text_8010A9C8.c
+++ src/ovl/st00/text_8010A9C8.c
@@ -3146,0 +3147 @@
+        actorpos = &rec->pos;
@@ -3151 +3151,0 @@
-        actorpos = &rec->pos;
@@ -3162,2 +3162,2 @@
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
-        rec->f48 = (pl->pos.z - rec->pos.z) / 32;
+        rec->f44 = (plpos->x - actorpos->x) / 32;
+        rec->f48 = (plpos->z - actorpos->z) / 32;
```

### restored-position

Hold typed player and actor positions for both separated bearing calls; create each vector argument at use so the post-offset call sees the real updated player. Full 45/296/836.

Prerequisites: `P007-961a0a95-delta-direct`

```diff
--- src/ovl/st00/text_8010A9C8.c
+++ src/ovl/st00/text_8010A9C8.c
@@ -3162,3 +3162,3 @@
-        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
-        rec->f48 = (pl->pos.z - rec->pos.z) / 32;
-        pl->pos = D_801224C4;
+        rec->f44 = (plpos->x - actorpos->x) / 32;
+        rec->f48 = (plpos->z - actorpos->z) / 32;
+        *plpos = D_801224C4;
```

## Stg_track_player_pitch P070

### current-result

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 73/2211/452.

Prerequisites: `P070-961a0a95-reversed-samples`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1688,0 +1689 @@
+    current = r->f328;
@@ -1690 +1690,0 @@
-        current = r->f328;
@@ -1711 +1711 @@
-        first = r->f328 & 0xfff;
+        first = current & 0xfff;
@@ -1713,2 +1713,4 @@
-        second = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
-        r->f328 = second;
+        target = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
+        second = target;
+        r->f368 = target;
+        r->f328 = target;
```

### gate-first

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 19/160/456.

Prerequisites: `P070-961a0a95-reversed-samples`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1689,0 +1690 @@
+        target = r->f368;
@@ -1691 +1691,0 @@
-        target = r->f368;
@@ -1692,0 +1693 @@
+            do { second = current & 0xfff; } while (0);
@@ -1694 +1694,0 @@
-            second = current & 0xfff;
```

### reversed-samples

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 19/120/456.

Prerequisites: `P070-961a0a95-reversed-samples`

### saved-arguments

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 33/285/452.

Prerequisites: `P070-961a0a95-reversed-samples`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1689,0 +1690 @@
+        target = r->f368;
@@ -1691 +1691,0 @@
-        target = r->f368;
@@ -1713,2 +1713,4 @@
-        second = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
-        r->f328 = second;
+        target = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
+        second = target;
+        r->f368 = target;
+        r->f328 = target;
```

### shared-current

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 59/2046/456.

Prerequisites: `P070-961a0a95-reversed-samples`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1688,0 +1689 @@
+    current = r->f328;
@@ -1690 +1690,0 @@
-        current = r->f328;
@@ -1711 +1711 @@
-        first = r->f328 & 0xfff;
+        first = current & 0xfff;
```

### signed-gate

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 85/2489/464.

Prerequisites: `P070-961a0a95-reversed-samples`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1689,0 +1690 @@
+        target = r->f368;
@@ -1691 +1691,0 @@
-        target = r->f368;
@@ -1695 +1695 @@
-            if (first < 0x800) {
+            if (!(first & 0x800)) {
@@ -1703 +1703 @@
-                if (second < 0x800) {
+                if (!(second & 0x800)) {
@@ -1715 +1715 @@
-        if (first < 0x800) {
+        if (!(first & 0x800)) {
@@ -1723 +1723 @@
-            if (second < 0x800) {
+            if (!(second & 0x800)) {
```

### signed-samples

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 19/120/456.

Prerequisites: `P070-961a0a95-reversed-samples`

```diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1689,0 +1690 @@
+        target = r->f368;
@@ -1691 +1691,0 @@
-        target = r->f368;
```

## Stg_track_player_pitch P084

### current-result

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 73/2211/452.

Prerequisites: `P084-961a0a95-reversed-samples`

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1482,0 +1483 @@
+    current = r->f328;
@@ -1484 +1484,0 @@
-        current = r->f328;
@@ -1505 +1505 @@
-        first = r->f328 & 0xfff;
+        first = current & 0xfff;
@@ -1507,2 +1507,4 @@
-        second = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
-        r->f328 = second;
+        target = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
+        second = target;
+        r->f368 = target;
+        r->f328 = target;
```

### gate-first

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 19/160/456.

Prerequisites: `P084-961a0a95-reversed-samples`

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1483,0 +1484 @@
+        target = r->f368;
@@ -1485 +1485,0 @@
-        target = r->f368;
@@ -1486,0 +1487 @@
+            do { second = current & 0xfff; } while (0);
@@ -1488 +1488,0 @@
-            second = current & 0xfff;
```

### reversed-samples

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 19/120/456.

Prerequisites: `P084-961a0a95-reversed-samples`

### saved-arguments

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 33/285/452.

Prerequisites: `P084-961a0a95-reversed-samples`

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1483,0 +1484 @@
+        target = r->f368;
@@ -1485 +1485,0 @@
-        target = r->f368;
@@ -1507,2 +1507,4 @@
-        second = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
-        r->f328 = second;
+        target = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
+        second = target;
+        r->f368 = target;
+        r->f328 = target;
```

### shared-current

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 59/2046/456.

Prerequisites: `P084-961a0a95-reversed-samples`

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1482,0 +1483 @@
+    current = r->f328;
@@ -1484 +1484,0 @@
-        current = r->f328;
@@ -1505 +1505 @@
-        first = r->f328 & 0xfff;
+        first = current & 0xfff;
```

### signed-gate

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 85/2489/464.

Prerequisites: `P084-961a0a95-reversed-samples`

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1483,0 +1484 @@
+        target = r->f368;
@@ -1485 +1485,0 @@
-        target = r->f368;
@@ -1489 +1489 @@
-            if (first < 0x800) {
+            if (!(first & 0x800)) {
@@ -1497 +1497 @@
-                if (second < 0x800) {
+                if (!(second & 0x800)) {
@@ -1509 +1509 @@
-        if (first < 0x800) {
+        if (!(first & 0x800)) {
@@ -1517 +1517 @@
-            if (second < 0x800) {
+            if (!(second & 0x800)) {
```

### signed-samples

Read the signed full-angle samples for equality, use their masked values at both step calls and address the common cached word via its PS1 address. Vary the current sample lifetime across the pitch call. Full 19/120/456.

Prerequisites: `P084-961a0a95-reversed-samples`

```diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1483,0 +1484 @@
+        target = r->f368;
@@ -1485 +1485,0 @@
-        target = r->f368;
```

## St0b_step_turret_sweep_fire P075

### after-angle

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use declared coordinate arrays for the mutating projectile offset, give the bearing a complete vector and separately capture the signed angular step before range testing. Full 23/810/752.

Prerequisites: `P075-a167accf-shot-owner`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2734,0 +2735 @@
+    s16 heading;
@@ -2749 +2750,2 @@
-                aim = func_80031BEC(PS1_P(SVECTOR, PS1_A(rec->f180) + (8 - blk->index) * 8) /* PS1-layout */, PS1_STGPOS_VECTOR_ARG(pl->pos), (rec->f56 + entry->angle + 0x800) & 0xFFF, 0x800);
+                heading = rec->f56;
+                aim = func_80031BEC(PS1_P(SVECTOR, PS1_A(rec->f180) + (8 - blk->index) * 8) /* PS1-layout */, PS1_STGPOS_VECTOR_ARG(pl->pos), (heading + entry->angle + 0x800) & 0xFFF, 0x800);
```

### fixed-destination

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use declared coordinate arrays for the mutating projectile offset, give the bearing a complete vector and separately capture the signed angular step before range testing. Full 50/2096/752.

Prerequisites: `P075-a167accf-shot-owner`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2734,0 +2735 @@
+    s16 heading;
@@ -2747,2 +2748,3 @@
-            if (((entry->angle + entry->turn + 0x190) & 0xFFF) < 0x320) {
-                entry->angle = (entry->angle + entry->turn) & 0xFFF;
+            heading = entry->angle + entry->turn;
+            if (((heading + 0x190) & 0xFFF) < 0x320) {
+                entry->angle = heading & 0xFFF;
@@ -2756 +2758 @@
-                        shot->pos = *PS1_P(StgPos, PS1_A(rec->f180) + (8 - blk->index) * 8); /* PS1-layout: unbounded index */
+                        ((StgMotionArr *)shot)->pos.point = *PS1_P(StgPos, PS1_A(rec->f180) + (8 - blk->index) * 8); /* PS1-layout: unbounded index */
```

### shared-angular-step

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use declared coordinate arrays for the mutating projectile offset, give the bearing a complete vector and separately capture the signed angular step before range testing. Full 49/1511/744.

Prerequisites: `P075-a167accf-shot-owner`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2734,0 +2735 @@
+    s32 heading;
@@ -2747,2 +2748,3 @@
-            if (((entry->angle + entry->turn + 0x190) & 0xFFF) < 0x320) {
-                entry->angle = (entry->angle + entry->turn) & 0xFFF;
+            heading = entry->angle + entry->turn;
+            if (((heading + 0x190) & 0xFFF) < 0x320) {
+                entry->angle = heading & 0xFFF;
```

### shot-owner

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use declared coordinate arrays for the mutating projectile offset, give the bearing a complete vector and separately capture the signed angular step before range testing. Full 23/810/752.

Prerequisites: `P075-a167accf-shot-owner`

### signed-angle

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use declared coordinate arrays for the mutating projectile offset, give the bearing a complete vector and separately capture the signed angular step before range testing. Full 50/2096/752.

Prerequisites: `P075-a167accf-shot-owner`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2734,0 +2735 @@
+    s16 heading;
@@ -2747,2 +2748,3 @@
-            if (((entry->angle + entry->turn + 0x190) & 0xFFF) < 0x320) {
-                entry->angle = (entry->angle + entry->turn) & 0xFFF;
+            heading = entry->angle + entry->turn;
+            if (((heading + 0x190) & 0xFFF) < 0x320) {
+                entry->angle = heading & 0xFFF;
```

### signed-distance

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Use declared coordinate arrays for the mutating projectile offset, give the bearing a complete vector and separately capture the signed angular step before range testing. Full 105/4431/732.

Prerequisites: `P075-a167accf-shot-owner`

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2734,0 +2735 @@
+    s16 heading;
@@ -2747,2 +2748,3 @@
-            if (((entry->angle + entry->turn + 0x190) & 0xFFF) < 0x320) {
-                entry->angle = (entry->angle + entry->turn) & 0xFFF;
+            heading = entry->angle + entry->turn;
+            if (((heading + 0x190) & 0xFFF) < 0x320) {
+                entry->angle = heading & 0xFFF;
@@ -2764 +2766,4 @@
-                        ((StgRec *)shot)->fA0 = ((pl->pos.y - rec->pos.y) < 0 ? -(pl->pos.y - rec->pos.y) : (pl->pos.y - rec->pos.y)) / 20;
+                        {
+                            s32 dy = pl->pos.y - rec->pos.y;
+                            ((StgRec *)shot)->fA0 = (dy < 0 ? -dy : dy) / 20;
+                        }
```

## Stg_track_place_record P056

### late-sine-arg-signed-heading

Separate the unsigned sine scale from both center stores and reload Z through the admitted volatile record. Adapt the current st06 sibling to this unit. Full 0/0/396.

Prerequisites: `P056-961a0a95-late-sine-plain`

```diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1492 +1492 @@
-void Stg_track_place_record(StgRec *);
+void Stg_track_place_record(u8 *);
@@ -1505 +1505 @@
-    Stg_track_place_record(rec);
+    Stg_track_place_record((u8 *)rec);
@@ -1569 +1569 @@
-        Stg_track_place_record(rec);
+        Stg_track_place_record((u8 *)rec);
@@ -1636,2 +1636,3 @@
-void Stg_track_place_record(StgRec *rec) {
-    const StgRec *coords = rec;
+void Stg_track_place_record(u8 *record_bytes) {
+    StgRec *rec = (StgRec *)record_bytes;
+    const volatile StgRec *coords = rec;
@@ -1642 +1643 @@
-    StgSubCCCell *sub = (StgSubCCCell *)((u8 *)rec + 0xCC); /* PS1-layout: centre, direction and heading cell */
+    StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout: centre, direction and heading cell */
@@ -1667 +1668 @@
-    rec->f56 = (sub->dir << 10) + sign * (u16)sub->f12;
+    rec->f56 = (sub->dir << 10) + sign * sub->f12;
```

### late-sine-plain

Separate the unsigned sine scale from both center stores and reload Z through the admitted volatile record. Adapt the current st06 sibling to this unit. Full 34/975/388.

Prerequisites: `P056-961a0a95-late-sine-plain`

### late-sine-signed-heading

Separate the unsigned sine scale from both center stores and reload Z through the admitted volatile record. Adapt the current st06 sibling to this unit. Full 0/0/396.

Prerequisites: `P056-961a0a95-late-sine-plain`

```diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1637 +1637 @@
-    const StgRec *coords = rec;
+    const volatile StgRec *coords = rec;
@@ -1667 +1667 @@
-    rec->f56 = (sub->dir << 10) + sign * (u16)sub->f12;
+    rec->f56 = (sub->dir << 10) + sign * sub->f12;
```

### late-sine-volatile

Separate the unsigned sine scale from both center stores and reload Z through the admitted volatile record. Adapt the current st06 sibling to this unit. Full 0/0/396. Ordinary 0/0/396.

Prerequisites: `P056-961a0a95-late-sine-plain`

```diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1637 +1637 @@
-    const StgRec *coords = rec;
+    const volatile StgRec *coords = rec;
```

## Stg_actor_init P062

### descriptor-between-clears

Keep independent ground heights. Test a single-statement boundary at the pair store or descriptor read, or a hit-and-height record beginning at the hit word. Full 9/285/300.

Prerequisites: `P062-961a0a95-life-at-last-use`

```diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1870 +1870 @@
-    actor->f6E = actor->fB0;
+    actor->f6E = life << 4;
@@ -1874,0 +1875 @@
+    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
@@ -1876 +1876,0 @@
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
```

### ground-hit-group

Keep independent ground heights. Test a single-statement boundary at the pair store or descriptor read, or a hit-and-height record beginning at the hit word. Full 7/225/300.

Prerequisites: `P062-961a0a95-life-at-last-use`

```diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1848,0 +1849,2 @@
+    struct HitAndGround { u32 hit; s16 y, previous_y; };
+    struct HitAndGround *hit = PS1_P(struct HitAndGround, PS1_A(actor) + 0x358);
@@ -1870 +1872 @@
-    actor->f6E = actor->fB0;
+    actor->f6E = life << 4;
@@ -1872,2 +1874,2 @@
-    tail->motion.hit = 0;
-    STG_SET_HALF_PAIR_WORD(tail->ground_y, tail->previous_y, 0);
+    hit->hit = 0;
+    STG_SET_HALF_PAIR_WORD(hit->y, hit->previous_y, 0);
```

### group-and-kind

Keep independent ground heights. Test a single-statement boundary at the pair store or descriptor read, or a hit-and-height record beginning at the hit word. Full 25/1570/304.

Prerequisites: `P062-961a0a95-life-at-last-use`

```diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1848,0 +1849,2 @@
+    struct HitAndGround { u32 hit; s16 y, previous_y; };
+    struct HitAndGround *hit = PS1_P(struct HitAndGround, PS1_A(actor) + 0x358);
@@ -1870 +1872 @@
-    actor->f6E = actor->fB0;
+    actor->f6E = life << 4;
@@ -1872,2 +1874,2 @@
-    tail->motion.hit = 0;
-    STG_SET_HALF_PAIR_WORD(tail->ground_y, tail->previous_y, 0);
+    hit->hit = 0;
+    STG_SET_HALF_PAIR_WORD(hit->y, hit->previous_y, 0);
@@ -1876 +1878 @@
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    do { type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000; } while (0);
```

### life-at-last-use

Keep independent ground heights. Test a single-statement boundary at the pair store or descriptor read, or a hit-and-height record beginning at the hit word. Full 7/225/300.

Prerequisites: `P062-961a0a95-life-at-last-use`

### life-before-f74

Keep independent ground heights. Test a single-statement boundary at the pair store or descriptor read, or a hit-and-height record beginning at the hit word. Full 7/225/300.

Prerequisites: `P062-961a0a95-life-at-last-use`

```diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1867,0 +1868 @@
+    actor->fB0 = life << 4;
@@ -1869,2 +1870 @@
-    actor->fB0 = life << 4;
-    actor->f6E = actor->fB0;
+    actor->f6E = life << 4;
```

### memcpy-ground

Keep independent ground heights. Test a single-statement boundary at the pair store or descriptor read, or a hit-and-height record beginning at the hit word. Full 19/352/304.

Prerequisites: `P062-961a0a95-life-at-last-use`

```diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1848,0 +1849,2 @@
+    struct HitAndGround { u32 hit; s16 y, previous_y; };
+    struct HitAndGround *hit = PS1_P(struct HitAndGround, PS1_A(actor) + 0x358);
@@ -1870 +1872 @@
-    actor->f6E = actor->fB0;
+    actor->f6E = life << 4;
@@ -1872,2 +1874,2 @@
-    tail->motion.hit = 0;
-    STG_SET_HALF_PAIR_WORD(tail->ground_y, tail->previous_y, 0);
+    hit->hit = 0;
+    { u32 clear = 0; __builtin_memcpy((u8 *)hit + 4, &clear, sizeof(clear)); }
```

### ordered-descriptor

Keep independent ground heights. Test a single-statement boundary at the pair store or descriptor read, or a hit-and-height record beginning at the hit word. Full 25/1570/304.

Prerequisites: `P062-961a0a95-life-at-last-use`

```diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1870 +1870 @@
-    actor->f6E = actor->fB0;
+    actor->f6E = life << 4;
@@ -1876 +1876 @@
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    do { type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000; } while (0);
```

### ordered-pair

Keep independent ground heights. Test a single-statement boundary at the pair store or descriptor read, or a hit-and-height record beginning at the hit word. Full 14/930/300.

Prerequisites: `P062-961a0a95-life-at-last-use`

```diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1870 +1870 @@
-    actor->f6E = actor->fB0;
+    actor->f6E = life << 4;
@@ -1873 +1873 @@
-    STG_SET_HALF_PAIR_WORD(tail->ground_y, tail->previous_y, 0);
+    do { STG_SET_HALF_PAIR_WORD(tail->ground_y, tail->previous_y, 0); } while (0);
```

### raw-life-before-writes

Keep independent ground heights. Test a single-statement boundary at the pair store or descriptor read, or a hit-and-height record beginning at the hit word. Full 20/1505/296.

Prerequisites: `P062-961a0a95-life-at-last-use`

```diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1865,0 +1866 @@
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -1867 +1867,0 @@
-    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -1870 +1870 @@
-    actor->f6E = actor->fB0;
+    actor->f6E = life << 4;
```

## Stg_tile_trigger_wait P009

### aggregate

Use the actual four-halfword vertex, registered pair reads, a typed tile word and PS1 address arithmetic for the queue slot. Compare vertex lifetime and packet-pointer scheduling. Full 48/3470/420. Ordinary 48/3470/420.

Prerequisites: `P009-961a0a95-typed-queue`

```diff
--- src/ovl/st00/text_80111718.c
+++ src/ovl/st00/text_80111718.c
@@ -920,4 +920,4 @@
-        v.x = 0x4F80;
-        v.y = -0x216;
-        v.z = 0x2BF0;
-        v.w = 0;
+        {
+            StgPos vertex = { 0x4F80, -0x216, 0x2BF0, 0 };
+            v = vertex;
+        }
```

### color-first

Use the actual four-halfword vertex, registered pair reads, a typed tile word and PS1 address arithmetic for the queue slot. Compare vertex lifetime and packet-pointer scheduling. Full 42/1573/376. Ordinary 42/1573/376.

Prerequisites: `P009-961a0a95-typed-queue`

```diff
--- src/ovl/st00/text_80111718.c
+++ src/ovl/st00/text_80111718.c
@@ -919 +918,0 @@
-        p->w4 = x | 0x2E000000;
@@ -923,0 +923 @@
+        p->w4 = x | 0x2E000000;
```

### signed-list

Use the actual four-halfword vertex, registered pair reads, a typed tile word and PS1 address arithmetic for the queue slot. Compare vertex lifetime and packet-pointer scheduling. Full 32/1294/376. Ordinary 32/1294/376.

Prerequisites: `P009-961a0a95-typed-queue`

```diff
--- src/ovl/st00/text_80111718.c
+++ src/ovl/st00/text_80111718.c
@@ -909,0 +910 @@
+        u32 *queue_word = PS1_P(u32, PS1_A(D_800BE6D8) + (u32)n * sizeof(u32));
@@ -912 +913 @@
-        *PS1_P(u32, PS1_A(D_800BE6D8) + (u32)n * sizeof(u32)) = a;
+        *queue_word = a;
```

### typed-queue

Use the actual four-halfword vertex, registered pair reads, a typed tile word and PS1 address arithmetic for the queue slot. Compare vertex lifetime and packet-pointer scheduling. Full 32/1294/376. Ordinary 32/1294/376.

Prerequisites: `P009-961a0a95-typed-queue`

## Stg_tile_trigger_wait P067

### aggregate

Use the actual four-halfword vertex, registered pair reads, a typed tile word and PS1 address arithmetic for the queue slot. Compare vertex lifetime and packet-pointer scheduling. Full 43/3445/420. Ordinary 43/3445/420.

Prerequisites: `P067-961a0a95-typed-queue`

```diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -693,4 +693,4 @@
-        v.x = 0x4F80;
-        v.y = -0x216;
-        v.z = 0x2BF0;
-        v.w = 0;
+        {
+            StgPos vertex = { 0x4F80, -0x216, 0x2BF0, 0 };
+            v = vertex;
+        }
```

### color-first

Use the actual four-halfword vertex, registered pair reads, a typed tile word and PS1 address arithmetic for the queue slot. Compare vertex lifetime and packet-pointer scheduling. Full 42/1573/376. Ordinary 42/1573/376.

Prerequisites: `P067-961a0a95-typed-queue`

```diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -692 +691,0 @@
-        p->w4 = x | 0x2E000000;
@@ -696,0 +696 @@
+        p->w4 = x | 0x2E000000;
```

### signed-list

Use the actual four-halfword vertex, registered pair reads, a typed tile word and PS1 address arithmetic for the queue slot. Compare vertex lifetime and packet-pointer scheduling. Full 32/1294/376. Ordinary 32/1294/376.

Prerequisites: `P067-961a0a95-typed-queue`

```diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -682,0 +683 @@
+        u32 *queue_word = PS1_P(u32, PS1_A(D_800BE6D8) + (u32)n * sizeof(u32));
@@ -685 +686 @@
-        *PS1_P(u32, PS1_A(D_800BE6D8) + (u32)n * sizeof(u32)) = a;
+        *queue_word = a;
```

### typed-queue

Use the actual four-halfword vertex, registered pair reads, a typed tile word and PS1 address arithmetic for the queue slot. Compare vertex lifetime and packet-pointer scheduling. Full 32/1294/376. Ordinary 32/1294/376.

Prerequisites: `P067-961a0a95-typed-queue`

## Stg_waypoint_component_step P074

### cached-component

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Regroup the signed stage and point displacements, translate the next waypoint status in its own record, and translate component bytes before sentinel-based indexing. Full 53/1440/1232. Ordinary 53/1440/1232.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2571,0 +2572 @@
+    u32 origin;
@@ -2577,0 +2579 @@
+    u8 part;
@@ -2609 +2611,2 @@
-        target = PS1_P(StgPos, (u32)((s8)D_800C1B61[0] * 32) + (PS1_A(D_8011AB24) + (u32)((s16)tail->f384 * 8)));
+        origin = PS1_A(D_8011AB24) + (u32)((s8)D_800C1B61[0] * 32);
+        target = PS1_P(StgPos, origin + (u32)((s16)tail->f384 * 8));
@@ -2611 +2614 @@
-        turn = func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)target, actor->rot.y, 0x40);
+        turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(actor->pos), PS1_STGPOS_VECTOR_ARG(*target), actor->rot.y, 0x40);
@@ -2635 +2638 @@
-            if (*(s16 *)((u8 *)PS1_P(u8, tail->end.waypoint) + 0xE) < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
+            if (PS1_P(StgPos, tail->end.waypoint + sizeof(StgPos))->w < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
@@ -2674,2 +2677,2 @@
-                    while (D_8011ABA4[actor->f0B].parts[component_index] != 0xFF) {
-                        actor->parts[D_8011ABA4[actor->f0B].parts[component_index]].status = 0;
+                    while ((part = *PS1_P(u8, PS1_A(D_8011ABA4) + actor->f0B * sizeof(StgWalkerStage) + 2u + (u32)component_index)) != 0xFF) {
+                        PS1_P(StgWalkerPart, PS1_A(actor->parts) + part * sizeof(StgWalkerPart))->status = 0;
```

### component-byte

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Regroup the signed stage and point displacements, translate the next waypoint status in its own record, and translate component bytes before sentinel-based indexing. Full 32/660/1252. Ordinary 30/650/1252.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2571,0 +2572 @@
+    u32 origin;
@@ -2609 +2610,2 @@
-        target = PS1_P(StgPos, (u32)((s8)D_800C1B61[0] * 32) + (PS1_A(D_8011AB24) + (u32)((s16)tail->f384 * 8)));
+        origin = PS1_A(D_8011AB24) + (u32)((s8)D_800C1B61[0] * 32);
+        target = PS1_P(StgPos, origin + (u32)((s16)tail->f384 * 8));
@@ -2611 +2613 @@
-        turn = func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)target, actor->rot.y, 0x40);
+        turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(actor->pos), PS1_STGPOS_VECTOR_ARG(*target), actor->rot.y, 0x40);
@@ -2635 +2637 @@
-            if (*(s16 *)((u8 *)PS1_P(u8, tail->end.waypoint) + 0xE) < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
+            if (PS1_P(StgPos, tail->end.waypoint + sizeof(StgPos))->w < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
@@ -2674,2 +2676,2 @@
-                    while (D_8011ABA4[actor->f0B].parts[component_index] != 0xFF) {
-                        actor->parts[D_8011ABA4[actor->f0B].parts[component_index]].status = 0;
+                    while (*PS1_P(u8, PS1_A(D_8011ABA4) + actor->f0B * sizeof(StgWalkerStage) + 2u + (u32)component_index) != 0xFF) {
+                        PS1_P(StgWalkerPart, PS1_A(actor->parts) + (*PS1_P(u8, PS1_A(D_8011ABA4) + actor->f0B * sizeof(StgWalkerStage) + 2u + (u32)component_index)) * sizeof(StgWalkerPart))->status = 0;
```

### components

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Regroup the signed stage and point displacements, translate the next waypoint status in its own record, and translate component bytes before sentinel-based indexing. Full 28/640/1252. Ordinary 26/630/1252.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2571,0 +2572 @@
+    u32 origin;
@@ -2609 +2610,2 @@
-        target = PS1_P(StgPos, (u32)((s8)D_800C1B61[0] * 32) + (PS1_A(D_8011AB24) + (u32)((s16)tail->f384 * 8)));
+        origin = PS1_A(D_8011AB24) + (u32)((s8)D_800C1B61[0] * 32);
+        target = PS1_P(StgPos, origin + (u32)((s16)tail->f384 * 8));
@@ -2611 +2613 @@
-        turn = func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)target, actor->rot.y, 0x40);
+        turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(actor->pos), PS1_STGPOS_VECTOR_ARG(*target), actor->rot.y, 0x40);
@@ -2635 +2637 @@
-            if (*(s16 *)((u8 *)PS1_P(u8, tail->end.waypoint) + 0xE) < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
+            if (PS1_P(StgPos, tail->end.waypoint + sizeof(StgPos))->w < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
@@ -2675 +2677 @@
-                        actor->parts[D_8011ABA4[actor->f0B].parts[component_index]].status = 0;
+                        PS1_P(StgWalkerPart, PS1_A(actor->parts) + (D_8011ABA4[actor->f0B].parts[component_index]) * sizeof(StgWalkerPart))->status = 0;
```

### point-argument

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Regroup the signed stage and point displacements, translate the next waypoint status in its own record, and translate component bytes before sentinel-based indexing. Full 27/630/1252. Ordinary 25/620/1252.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2571,0 +2572 @@
+    u32 origin;
@@ -2609 +2610,2 @@
-        target = PS1_P(StgPos, (u32)((s8)D_800C1B61[0] * 32) + (PS1_A(D_8011AB24) + (u32)((s16)tail->f384 * 8)));
+        origin = PS1_A(D_8011AB24) + (u32)((s8)D_800C1B61[0] * 32);
+        target = PS1_P(StgPos, origin + (u32)((s16)tail->f384 * 8));
@@ -2611 +2613 @@
-        turn = func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)target, actor->rot.y, 0x40);
+        turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(actor->pos), PS1_STGPOS_VECTOR_ARG(*target), actor->rot.y, 0x40);
@@ -2635 +2637 @@
-            if (*(s16 *)((u8 *)PS1_P(u8, tail->end.waypoint) + 0xE) < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
+            if (PS1_P(StgPos, tail->end.waypoint + sizeof(StgPos))->w < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
@@ -2648 +2650 @@
-        turn = func_80031BEC((SVECTOR *)&actor->pos, PS1_P(SVECTOR, tail->end.waypoint), actor->rot.y, 0x40);
+        turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(actor->pos), PS1_STGPOS_VECTOR_ARG(*PS1_P(StgPos, tail->end.waypoint)), actor->rot.y, 0x40);
```

### point-origin

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Regroup the signed stage and point displacements, translate the next waypoint status in its own record, and translate component bytes before sentinel-based indexing. Full 29/1030/1252. Ordinary 27/1020/1252.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2571,0 +2572 @@
+    u32 origin;
@@ -2609 +2610,2 @@
-        target = PS1_P(StgPos, (u32)((s8)D_800C1B61[0] * 32) + (PS1_A(D_8011AB24) + (u32)((s16)tail->f384 * 8)));
+        origin = PS1_A(D_8011AB24) + (u32)((s16)tail->f384 * 8);
+        target = PS1_P(StgPos, origin + (u32)((s8)D_800C1B61[0] * 32));
```

### stage-origin

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Regroup the signed stage and point displacements, translate the next waypoint status in its own record, and translate component bytes before sentinel-based indexing. Full 27/630/1252. Ordinary 25/620/1252.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2571,0 +2572 @@
+    u32 origin;
@@ -2609 +2610,2 @@
-        target = PS1_P(StgPos, (u32)((s8)D_800C1B61[0] * 32) + (PS1_A(D_8011AB24) + (u32)((s16)tail->f384 * 8)));
+        origin = PS1_A(D_8011AB24) + (u32)((s8)D_800C1B61[0] * 32);
+        target = PS1_P(StgPos, origin + (u32)((s16)tail->f384 * 8));
```

### typed-lookahead

Compile BASE: `a167accfcf7ba3175d51eff393fb7f8238c88e47`

Regroup the signed stage and point displacements, translate the next waypoint status in its own record, and translate component bytes before sentinel-based indexing. Full 27/630/1252. Ordinary 25/620/1252.

```diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2571,0 +2572 @@
+    u32 origin;
@@ -2609 +2610,2 @@
-        target = PS1_P(StgPos, (u32)((s8)D_800C1B61[0] * 32) + (PS1_A(D_8011AB24) + (u32)((s16)tail->f384 * 8)));
+        origin = PS1_A(D_8011AB24) + (u32)((s8)D_800C1B61[0] * 32);
+        target = PS1_P(StgPos, origin + (u32)((s16)tail->f384 * 8));
@@ -2611 +2613 @@
-        turn = func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)target, actor->rot.y, 0x40);
+        turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(actor->pos), PS1_STGPOS_VECTOR_ARG(*target), actor->rot.y, 0x40);
@@ -2635 +2637 @@
-            if (*(s16 *)((u8 *)PS1_P(u8, tail->end.waypoint) + 0xE) < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
+            if (PS1_P(StgPos, tail->end.waypoint + sizeof(StgPos))->w < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
```
