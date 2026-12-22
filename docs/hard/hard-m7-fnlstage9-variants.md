# Stage FUNCTIONAL pass 9: measured C variants

Every patch is relative to the task BASE source of that function. Figures are private normal-unit linked comparisons (lines / score; built / expected bytes), using the unit compiler and a private linker script with only the target C enabled. Hand variants were compiled independently. The final farm-best-reimport entry was collected from the one authorized targeted search, then independently compiled and linked. `tools/gprobe.py:compile_c`, `tools/diff.py:diff_function` and the normal linker command from `ninja -t commands` were used by `.team/m7-fnlstage9-probe.py`; all generated objects, assembly and ELF files stay in task scratch.

## P185 split-success-arms

Unlike prior boolean selectors, keep separate successful head and key arms that each initialize the odd traversal index.

Normal linked: 30/1765, 1280/1248 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -742,8 +742,14 @@
                             }
                         }
                     }
-                    if (done1 == 0 && (list[1].head == Subcity_spawn_node_key || list[1].key == Subcity_spawn_node_key)) {
-                        i = 1;
+                    if (done1 == 0) {
+                        if (list[1].head == Subcity_spawn_node_key) {
+                            i = 1;
+                        } else if (list[1].key == Subcity_spawn_node_key) {
+                            i = 1;
+                        } else {
+                            continue;
+                        }
                         match = list[1].head == Subcity_spawn_node_key;
                         off = cell * 12;
                         for (; i < 4; i += 2) {
```

## P185 explicit-join

Expose a goto join after the fallback guard, rather than prior continue guard or conditional expression.

Normal linked: 5/175, 1252/1248 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -742,7 +742,10 @@
                             }
                         }
                     }
-                    if (done1 == 0 && (list[1].head == Subcity_spawn_node_key || list[1].key == Subcity_spawn_node_key)) {
+                    if (done1 == 0) {
+                        if (list[1].head == Subcity_spawn_node_key) goto odd_head;
+                        if (list[1].key != Subcity_spawn_node_key) continue;
+                    odd_head:
                         i = 1;
                         match = list[1].head == Subcity_spawn_node_key;
                         off = cell * 12;
```

## P185 odd-countdown

Use a two-row countdown rather than the prior ascending pair counter; retain i for f03 and row address.

Normal linked: 63/1508, 1260/1248 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -682,6 +682,7 @@
     s32 x0, x1, y0, y1;
     s32 x, y;
     s32 i;
+    s32 remaining;
     s32 cell;
     s32 off;
     u8 match;
@@ -746,7 +747,7 @@
                         i = 1;
                         match = list[1].head == Subcity_spawn_node_key;
                         off = cell * 12;
-                        for (; i < 4; i += 2) {
+                        for (remaining = 2; remaining != 0; remaining--, i += 2) {
                             row = &list[i];
                             if (match) {
                                 Subcity_spawn_node_key = row->head;
```

## P185 odd-do-while

The known two odd rows permit an unconditional first iteration; prior odd-loop-postcheck retained a for loop with a guard break.

Normal linked: 5/175, 1252/1248 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -746,7 +746,7 @@
                         i = 1;
                         match = list[1].head == Subcity_spawn_node_key;
                         off = cell * 12;
-                        for (; i < 4; i += 2) {
+                        do {
                             row = &list[i];
                             if (match) {
                                 Subcity_spawn_node_key = row->head;
@@ -777,7 +777,8 @@
                                 o->f2C = (*PS1_P(u32, STAGE_IDX + 8 + (off)));
                                 o->f30 = func_8003AC24(row->head);
                             }
-                        }
+                            i += 2;
+                        } while (i < 4);
                     }
                 }
             }
```

## P180 signed-column-copy

P-Q1 now admits the s8 register-only copy of a 0..7 selector; use the named byte copy and independent table columns.

Normal linked: 0/0, 340/340 B.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -588,30 +588,39 @@
  * selects f08 = 2; the actor identity is unknown. */
 #ifdef NON_MATCHING
 void St1d_step_countdown_point_fx(StgRec *rec) {
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    typedef struct {
+        u8 pad00[0x38];
+        StgPos offset;
+        u8 pad40[6];
+        u8 selector;
+        u8 pad47;
+        s8 countdown;
+    } PointWork;
+    PointWork *work = (PointWork *)((u8 *)rec + 0x308);
+    s8 position_row;
     u8 *fx;
     u32 slot, point_index;

-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &Subcity_timed_effect_point_offsets[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+      if ((work->countdown & 3) == 0) {
+        slot = Subcity_timed_effect_point_offsets[work->selector & 7].idx;
+        position_row = work->selector & 7;
+        PS1_COPY_BYTES8(work->offset, Subcity_timed_effect_point_offsets[position_row].pos); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
         if (fx != NULL) {
             fx[0] = 5; /* PS1-layout */
             fx[2] = 0x80; /* PS1-layout */
             fx[3] = 0x40; /* PS1-layout */
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector & 3; /* PS1-layout */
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
+    }
+      }
+    else { rec->f08 = 2; }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/gunner_and_patrol", St1d_step_countdown_point_fx);
```

## P180 unsigned-column-copy

Test u8 versus admitted s8 register-only selector: target computes two ten-byte column strides.

Normal linked: 0/0, 340/340 B.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -588,30 +588,39 @@
  * selects f08 = 2; the actor identity is unknown. */
 #ifdef NON_MATCHING
 void St1d_step_countdown_point_fx(StgRec *rec) {
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    typedef struct {
+        u8 pad00[0x38];
+        StgPos offset;
+        u8 pad40[6];
+        u8 selector;
+        u8 pad47;
+        s8 countdown;
+    } PointWork;
+    PointWork *work = (PointWork *)((u8 *)rec + 0x308);
+    u8 position_row;
     u8 *fx;
     u32 slot, point_index;

-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &Subcity_timed_effect_point_offsets[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+      if ((work->countdown & 3) == 0) {
+        slot = Subcity_timed_effect_point_offsets[work->selector & 7].idx;
+        position_row = work->selector & 7;
+        PS1_COPY_BYTES8(work->offset, Subcity_timed_effect_point_offsets[position_row].pos); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
         if (fx != NULL) {
             fx[0] = 5; /* PS1-layout */
             fx[2] = 0x80; /* PS1-layout */
             fx[3] = 0x40; /* PS1-layout */
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector & 3; /* PS1-layout */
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
+    }
+      }
+    else { rec->f08 = 2; }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/gunner_and_patrol", St1d_step_countdown_point_fx);
```

## P180 signed-copy-before-slot

Set the narrow column selector before the byte slot load; compare whether its second stride receives target v0.

Normal linked: 0/0, 340/340 B.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -588,30 +588,39 @@
  * selects f08 = 2; the actor identity is unknown. */
 #ifdef NON_MATCHING
 void St1d_step_countdown_point_fx(StgRec *rec) {
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    typedef struct {
+        u8 pad00[0x38];
+        StgPos offset;
+        u8 pad40[6];
+        u8 selector;
+        u8 pad47;
+        s8 countdown;
+    } PointWork;
+    PointWork *work = (PointWork *)((u8 *)rec + 0x308);
+    s8 position_row;
     u8 *fx;
     u32 slot, point_index;

-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &Subcity_timed_effect_point_offsets[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+      if ((work->countdown & 3) == 0) {
+        position_row = work->selector & 7;
+        slot = Subcity_timed_effect_point_offsets[work->selector & 7].idx;
+        PS1_COPY_BYTES8(work->offset, Subcity_timed_effect_point_offsets[position_row].pos); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
         if (fx != NULL) {
             fx[0] = 5; /* PS1-layout */
             fx[2] = 0x80; /* PS1-layout */
             fx[3] = 0x40; /* PS1-layout */
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector & 3; /* PS1-layout */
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
+    }
+      }
+    else { rec->f08 = 2; }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/gunner_and_patrol", St1d_step_countdown_point_fx);
```

## P180 signed-copy-translated-point

Combine admitted narrow column selector with a segment-preserving point address for the full byte slot domain.

Normal linked: 11/170, 344/340 B.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -588,30 +588,40 @@
  * selects f08 = 2; the actor identity is unknown. */
 #ifdef NON_MATCHING
 void St1d_step_countdown_point_fx(StgRec *rec) {
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    typedef struct {
+        u8 pad00[0x38];
+        StgPos offset;
+        u8 pad40[6];
+        u8 selector;
+        u8 pad47;
+        s8 countdown;
+    } PointWork;
+    PointWork *work = (PointWork *)((u8 *)rec + 0x308);
+    s8 position_row;
     u8 *fx;
-    u32 slot, point_index;
-
-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &Subcity_timed_effect_point_offsets[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    u32 slot;
+    SVECTOR *point;
+
+    if (work->countdown != 0) {
+      if ((work->countdown & 3) == 0) {
+        slot = Subcity_timed_effect_point_offsets[work->selector & 7].idx;
+        position_row = work->selector & 7;
+        PS1_COPY_BYTES8(work->offset, Subcity_timed_effect_point_offsets[position_row].pos); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
         if (fx != NULL) {
             fx[0] = 5; /* PS1-layout */
             fx[2] = 0x80; /* PS1-layout */
             fx[3] = 0x40; /* PS1-layout */
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
-            point_index = slot;
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            fx[0xD] = work->selector & 3; /* PS1-layout */
+            point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + slot * 8u);
+            ((StgFx *)fx)->f38.x = point->vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = point->vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = point->vz + (u16)work->offset.z; /* PS1-layout */
+        }
+    }
+      }
+    else { rec->f08 = 2; }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/gunner_and_patrol", St1d_step_countdown_point_fx);
```

## P180 unsigned-copy-half-address

Translate each signed point halfword at use instead of materializing the vector address early, preserving all 256 slot values.

Normal linked: 1/10, 340/340 B.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -588,30 +588,39 @@
  * selects f08 = 2; the actor identity is unknown. */
 #ifdef NON_MATCHING
 void St1d_step_countdown_point_fx(StgRec *rec) {
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    typedef struct {
+        u8 pad00[0x38];
+        StgPos offset;
+        u8 pad40[6];
+        u8 selector;
+        u8 pad47;
+        s8 countdown;
+    } PointWork;
+    PointWork *work = (PointWork *)((u8 *)rec + 0x308);
+    u8 position_row;
     u8 *fx;
     u32 slot, point_index;

-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &Subcity_timed_effect_point_offsets[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+      if ((work->countdown & 3) == 0) {
+        slot = Subcity_timed_effect_point_offsets[work->selector & 7].idx;
+        position_row = work->selector & 7;
+        PS1_COPY_BYTES8(work->offset, Subcity_timed_effect_point_offsets[position_row].pos); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
         if (fx != NULL) {
             fx[0] = 5; /* PS1-layout */
             fx[2] = 0x80; /* PS1-layout */
             fx[3] = 0x40; /* PS1-layout */
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector & 3; /* PS1-layout */
             point_index = slot;
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = *PS1_P(s16, PS1_A(rec) + (u32)point_index * 8u + 0x180u) + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = *PS1_P(s16, PS1_A(rec) + (u32)point_index * 8u + 0x182u) + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = *PS1_P(s16, PS1_A(rec) + (u32)point_index * 8u + 0x184u) + (u16)work->offset.z; /* PS1-layout */
+        }
+    }
+      }
+    else { rec->f08 = 2; }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/gunner_and_patrol", St1d_step_countdown_point_fx);
```

## P180 unsigned-copy-half-index

Translate the variable displacement first and use the fixed halfword index in each access, matching the target load displacement.

Normal linked: 1/10, 340/340 B.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -588,30 +588,39 @@
  * selects f08 = 2; the actor identity is unknown. */
 #ifdef NON_MATCHING
 void St1d_step_countdown_point_fx(StgRec *rec) {
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    typedef struct {
+        u8 pad00[0x38];
+        StgPos offset;
+        u8 pad40[6];
+        u8 selector;
+        u8 pad47;
+        s8 countdown;
+    } PointWork;
+    PointWork *work = (PointWork *)((u8 *)rec + 0x308);
+    u8 position_row;
     u8 *fx;
     u32 slot, point_index;

-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &Subcity_timed_effect_point_offsets[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+      if ((work->countdown & 3) == 0) {
+        slot = Subcity_timed_effect_point_offsets[work->selector & 7].idx;
+        position_row = work->selector & 7;
+        PS1_COPY_BYTES8(work->offset, Subcity_timed_effect_point_offsets[position_row].pos); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
         if (fx != NULL) {
             fx[0] = 5; /* PS1-layout */
             fx[2] = 0x80; /* PS1-layout */
             fx[3] = 0x40; /* PS1-layout */
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector & 3; /* PS1-layout */
             point_index = slot;
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = PS1_P(s16, PS1_A(rec) + (u32)point_index * 8u)[192] + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = PS1_P(s16, PS1_A(rec) + (u32)point_index * 8u)[193] + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = PS1_P(s16, PS1_A(rec) + (u32)point_index * 8u)[194] + (u16)work->offset.z; /* PS1-layout */
+        }
+    }
+      }
+    else { rec->f08 = 2; }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/gunner_and_patrol", St1d_step_countdown_point_fx);
```

## P180 unsigned-copy-vector-index

Keep the constant vector displacement in each member access, rather than the pointer assignment which added a separate addiu.

Normal linked: 1/10, 340/340 B.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -588,30 +588,39 @@
  * selects f08 = 2; the actor identity is unknown. */
 #ifdef NON_MATCHING
 void St1d_step_countdown_point_fx(StgRec *rec) {
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    typedef struct {
+        u8 pad00[0x38];
+        StgPos offset;
+        u8 pad40[6];
+        u8 selector;
+        u8 pad47;
+        s8 countdown;
+    } PointWork;
+    PointWork *work = (PointWork *)((u8 *)rec + 0x308);
+    u8 position_row;
     u8 *fx;
     u32 slot, point_index;

-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &Subcity_timed_effect_point_offsets[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+      if ((work->countdown & 3) == 0) {
+        slot = Subcity_timed_effect_point_offsets[work->selector & 7].idx;
+        position_row = work->selector & 7;
+        PS1_COPY_BYTES8(work->offset, Subcity_timed_effect_point_offsets[position_row].pos); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
         if (fx != NULL) {
             fx[0] = 5; /* PS1-layout */
             fx[2] = 0x80; /* PS1-layout */
             fx[3] = 0x40; /* PS1-layout */
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector & 3; /* PS1-layout */
             point_index = slot;
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = PS1_P(SVECTOR, PS1_A(rec) + (u32)point_index * 8u)[48].vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = PS1_P(SVECTOR, PS1_A(rec) + (u32)point_index * 8u)[48].vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = PS1_P(SVECTOR, PS1_A(rec) + (u32)point_index * 8u)[48].vz + (u16)work->offset.z; /* PS1-layout */
+        }
+    }
+      }
+    else { rec->f08 = 2; }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/gunner_and_patrol", St1d_step_countdown_point_fx);
```

## P180 owned-point-origin

Translate from the declared point-array address rather than record address, preserving arbitrary byte slot displacements in console RAM.

Normal linked: 1/10, 340/340 B.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -588,30 +588,39 @@
  * selects f08 = 2; the actor identity is unknown. */
 #ifdef NON_MATCHING
 void St1d_step_countdown_point_fx(StgRec *rec) {
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    typedef struct {
+        u8 pad00[0x38];
+        StgPos offset;
+        u8 pad40[6];
+        u8 selector;
+        u8 pad47;
+        s8 countdown;
+    } PointWork;
+    PointWork *work = (PointWork *)((u8 *)rec + 0x308);
+    u8 position_row;
     u8 *fx;
     u32 slot, point_index;

-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &Subcity_timed_effect_point_offsets[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+      if ((work->countdown & 3) == 0) {
+        slot = Subcity_timed_effect_point_offsets[work->selector & 7].idx;
+        position_row = work->selector & 7;
+        PS1_COPY_BYTES8(work->offset, Subcity_timed_effect_point_offsets[position_row].pos); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
         if (fx != NULL) {
             fx[0] = 5; /* PS1-layout */
             fx[2] = 0x80; /* PS1-layout */
             fx[3] = 0x40; /* PS1-layout */
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector & 3; /* PS1-layout */
             point_index = slot;
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = PS1_P(SVECTOR, PS1_A(&rec->f180[0]) + point_index * sizeof(SVECTOR))->vx + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = PS1_P(SVECTOR, PS1_A(&rec->f180[0]) + point_index * sizeof(SVECTOR))->vy + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = PS1_P(SVECTOR, PS1_A(&rec->f180[0]) + point_index * sizeof(SVECTOR))->vz + (u16)work->offset.z; /* PS1-layout */
+        }
+    }
+      }
+    else { rec->f08 = 2; }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/gunner_and_patrol", St1d_step_countdown_point_fx);
```

## P180 byte-point-origin

Read point coordinates with the registered byte-halfword macro from the translated point origin, avoiding a native subarray bound assumption.

Normal linked: 1/10, 340/340 B.

```diff
--- src/ovl/st1d/gunner_and_patrol.c
+++ src/ovl/st1d/gunner_and_patrol.c
@@ -588,30 +588,39 @@
  * selects f08 = 2; the actor identity is unknown. */
 #ifdef NON_MATCHING
 void St1d_step_countdown_point_fx(StgRec *rec) {
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    typedef struct {
+        u8 pad00[0x38];
+        StgPos offset;
+        u8 pad40[6];
+        u8 selector;
+        u8 pad47;
+        s8 countdown;
+    } PointWork;
+    PointWork *work = (PointWork *)((u8 *)rec + 0x308);
+    u8 position_row;
     u8 *fx;
     u32 slot, point_index;

-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
-        rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &Subcity_timed_effect_point_offsets[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+    if (work->countdown != 0) {
+      if ((work->countdown & 3) == 0) {
+        slot = Subcity_timed_effect_point_offsets[work->selector & 7].idx;
+        position_row = work->selector & 7;
+        PS1_COPY_BYTES8(work->offset, Subcity_timed_effect_point_offsets[position_row].pos); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
         fx = func_80031618();
         if (fx != NULL) {
             fx[0] = 5; /* PS1-layout */
             fx[2] = 0x80; /* PS1-layout */
             fx[3] = 0x40; /* PS1-layout */
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
+            fx[0xD] = work->selector & 3; /* PS1-layout */
             point_index = slot;
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+            ((StgFx *)fx)->f38.x = PS1_GET_BYTES_S16(PS1_P(u8, PS1_A(rec->f180)) + point_index * sizeof(SVECTOR) + 0) + (u16)work->offset.x; /* PS1-layout */
+            ((StgFx *)fx)->f38.y = PS1_GET_BYTES_S16(PS1_P(u8, PS1_A(rec->f180)) + point_index * sizeof(SVECTOR) + 2) + (u16)work->offset.y; /* PS1-layout */
+            ((StgFx *)fx)->f38.z = PS1_GET_BYTES_S16(PS1_P(u8, PS1_A(rec->f180)) + point_index * sizeof(SVECTOR) + 4) + (u16)work->offset.z; /* PS1-layout */
+        }
+    }
+      }
+    else { rec->f08 = 2; }
+    work->countdown = work->countdown /* PS1-layout */ - 1; /* PS1-layout */
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/gunner_and_patrol", St1d_step_countdown_point_fx);
```

## P177 signed-position-row

Apply newly admitted P-Q1 register-only 0..7 copy to split the two table strides, unlike the earlier wide row copies.

Normal linked: 35/325, 524/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1371,6 +1371,7 @@
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
     u32 row_index;
+    s8 position_row;
     s32 point_index;
     StgFx *fx;
     SVECTOR *point;
@@ -1381,7 +1382,8 @@
             if ((sub->f4C & 3) == 0) {
                 row_index = sub->f52 & 7;
                 point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                position_row = row_index;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
```

## P177 unsigned-position-row

Use the unsigned twin of the bounded position-row copy with the registered eight-byte copy.

Normal linked: 35/325, 524/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1371,6 +1371,7 @@
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
     u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
     SVECTOR *point;
@@ -1381,7 +1382,8 @@
             if ((sub->f4C & 3) == 0) {
                 row_index = sub->f52 & 7;
                 point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                position_row = row_index;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
```

## P177 unsigned-row-owned-point

Combine independent narrow row selection with the owned point-array origin instead of an absolute record displacement.

Normal linked: 35/325, 524/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1371,6 +1371,7 @@
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
     u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
     SVECTOR *point;
@@ -1381,14 +1382,15 @@
             if ((sub->f4C & 3) == 0) {
                 row_index = sub->f52 & 7;
                 point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                position_row = row_index;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
+                    point = PS1_P(SVECTOR, PS1_A(&rec->f180[0]) + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
                     fx->f38.x = point->vx + sub->f38.x;
                     fx->f38.y = point->vy + sub->f38.y;
                     fx->f38.z = point->vz + sub->f38.z;
```

## P176 shared-snapshot-storage

The eight-byte copy snapshot dies before the later six-byte anchor snapshots; share honest union storage across these disjoint lifetimes.

Normal linked: 117/7152, 1436/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -254,9 +254,8 @@
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
+    union { u8 bytes[8]; s16 anchor[3]; } snapshot;
     s8 effect_flags;
-    u8 copy[8];

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
@@ -317,10 +316,10 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        memcpy(snapshot.bytes, (u8 *)rec + 0x54, 8); /* PS1-layout */
+        memcpy(linked + 0x54, snapshot.bytes, 8); /* PS1-layout */
+        memcpy(snapshot.bytes, (u8 *)rec + 0x14, 8); /* PS1-layout */
+        memcpy(linked + 0x14, snapshot.bytes, 8); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -330,30 +329,30 @@
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
         memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
         func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        memcpy(snapshot.anchor, rec->pad1E0, 6);
+        fx->pos[0] = snapshot.anchor[0];
+        fx->pos[1] = snapshot.anchor[1] + 0x78;
+        fx->pos[2] = snapshot.anchor[2];
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
         memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
         func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        memcpy(snapshot.anchor, rec->pad1E0, 6);
+        fx->pos[0] = snapshot.anchor[0];
+        fx->pos[1] = snapshot.anchor[1] + 0x78;
+        fx->pos[2] = snapshot.anchor[2];
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
         memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
         func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        memcpy(snapshot.anchor, rec->pad1E0, 6);
+        fx->pos[0] = snapshot.anchor[0];
+        fx->pos[1] = snapshot.anchor[1] + 0x78;
+        fx->pos[2] = snapshot.anchor[2];
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
```

## P176 scoped-snapshots

Use lexical lifetimes for the pose snapshot and each anchor snapshot; prior separate values kept them function-scoped.

Normal linked: 117/7440, 1436/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -254,9 +254,7 @@
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
     s8 effect_flags;
-    u8 copy[8];

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
@@ -317,10 +315,12 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
+        { u8 copy[8];
         memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
         memcpy(linked + 0x54, copy, 8); /* PS1-layout */
         memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        memcpy(linked + 0x14, copy, 8);
+        } /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -330,30 +330,36 @@
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
         memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
         func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
+        { s16 anchor[3];
         memcpy(anchor, rec->pad1E0, 6);
         fx->pos[0] = anchor[0];
         fx->pos[1] = anchor[1] + 0x78;
         fx->pos[2] = anchor[2];
+        }
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
         memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
         func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
+        { s16 anchor[3];
         memcpy(anchor, rec->pad1E0, 6);
         fx->pos[0] = anchor[0];
         fx->pos[1] = anchor[1] + 0x78;
         fx->pos[2] = anchor[2];
+        }
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
         memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
         func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
+        { s16 anchor[3];
         memcpy(anchor, rec->pad1E0, 6);
         fx->pos[0] = anchor[0];
         fx->pos[1] = anchor[1] + 0x78;
         fx->pos[2] = anchor[2];
+        }
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
```

## P183 native-entry-cursor

Advance the typed twelve-byte watch cursor independently from the segment-preserving address rather than retranslating it each time.

Normal linked: 118/4120, 1228/1216 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -184,8 +184,8 @@
                     slot += 2;
                 } while (code[0] != 0xFF);
             }
-            entry_addr += 0xC;
-            ent = PS1_P(StgWatch, entry_addr);
+            ent++;
+            entry_addr += sizeof(*ent);
         } while (ent->end != -1);
     }
     {
```

## P183 sample-box-before-player

Load the four watch rectangle lanes before the two player coordinates to expose the original tail cursor induction.

Normal linked: 115/4111, 1212/1216 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -91,10 +91,14 @@
     if (ent->end != -1) {
         do {
             if (ent->key != (s8)((u8 *)watch_fields)[8]) { /* PS1-layout */
-                u32 dx = (D_800B51C4[0] >> 9) - ent->x;
-                u32 dz = (D_800B51C8[0] >> 9) - ent->z;
-
-                if (dx < ent->w && dz < ent->h) {
+                s32 left = ent->x;
+                s32 top = ent->z;
+                u32 width = ent->w;
+                u32 height = ent->h;
+                u32 dx = (D_800B51C4[0] >> 9) - left;
+                u32 dz = (D_800B51C8[0] >> 9) - top;
+
+                if (dx < width && dz < height) {
                     if ((s8)((u8 *)watch_fields)[8] != -1 && (slot = Subcity_watch_spawn_pairs, Subcity_watch_first_spawn_id != 0xFF)) { /* PS1-layout */
                         code = slot + 1;
                         do {
```

## P177 unsigned-row-field-point

Use the declared point member at each coordinate read to retain target fixed load offsets, combined with the newly admitted selector copy.

Normal linked: 14/105, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1371,9 +1371,9 @@
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
     u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;

     switch (rec->state) {
     case 0:
@@ -1381,17 +1381,17 @@
             if ((sub->f4C & 3) == 0) {
                 row_index = sub->f52 & 7;
                 point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                position_row = row_index;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
```

## P177 unsigned-row-before-slot

Schedule the narrow selector copy ahead of the slot load while keeping the point member access.

Normal linked: 14/105, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1371,27 +1371,27 @@
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
     u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
                 row_index = sub->f52 & 7;
+                position_row = row_index;
                 point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
```

## P177 independent-selector-columns

Replicate the successful P180 column expression rather than retaining the original shared wide selector local; use the real point member.

Normal linked: 6/40, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,26 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
```

## P177 narrow-slot-wide-position

Move the bounded narrow copy to the slot column rather than the position column to exchange the two multiply destinations.

Normal linked: 30/470, 508/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,10 +1370,10 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 row_index;
+    u32 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;

     switch (rec->state) {
     case 0:
@@ -1381,17 +1381,17 @@
             if ((sub->f4C & 3) == 0) {
                 row_index = sub->f52 & 7;
                 point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                position_row = row_index;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
```

## P177 columns-independent-store-order

All table accesses now match. Reorder the independent flag and state stores in case two under M7 to place the state store in the final jump delay.

Normal linked: 4/80, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,26 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1404,8 @@
         break;
     case 2:
         if (Fade_timer == 0) {
+            rec->f00 = rec->f00 & 0xFD;
             rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
         }
         break;
     case 3:
```

## P177 columns-carry-state

The six-line residue separates the independent state load from its final store. Use the admitted carry-temp class to hold the increment across the flag store.

Normal linked: 4/80, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    s32 next_state;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,9 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
+            next_state = rec->state + 1;
             rec->f00 = rec->f00 & 0xFD;
+            rec->state = next_state;
         }
         break;
     case 3:
```

## P177 columns-saved-byte-state

Carry the actual state byte value, rather than its increment, across the flag store; the byte copy fits its source domain under P-Q1.

Normal linked: 4/80, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    u8 state;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,9 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
+            state = rec->state;
             rec->f00 = rec->f00 & 0xFD;
+            rec->state = state + 1;
         }
         break;
     case 3:
```

## P177 columns-saved-word-state

Compare the wide saved-state value to the byte copy, incrementing only in the final store.

Normal linked: 4/80, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    s32 state;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,9 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
+            state = rec->state;
             rec->f00 = rec->f00 & 0xFD;
+            rec->state = state + 1;
         }
         break;
     case 3:
```

## P177 columns-two-wide-copies

The remaining target loads state before flags and saves state last. Give both scalar loads explicit lifetimes across the flag store, using admitted carry-temp; keep arithmetic wide.

Compile/link error (no linked figure): [Errno 30] Read-only file system: '/home/chris/.cache/mml-tmp/fnlstage9/St1d_step_burst_then_fade_columns-two-wide-copies.c'

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    s32 state, flags;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,11 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
+            state = rec->state;
+            flags = rec->f00;
+            state = state + 1;
+            rec->f00 = flags & 0xFD;
+            rec->state = state;
         }
         break;
     case 3:
```

## P177 columns-two-unsigned-copies

Compare unsigned full-width values to the signed explicit scalar lifetimes; no change to byte stores.

Compile/link error (no linked figure): [Errno 30] Read-only file system: '/home/chris/.cache/mml-tmp/fnlstage9/St1d_step_burst_then_fade_columns-two-unsigned-copies.c'

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    u32 state, flags;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,11 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
+            state = rec->state;
+            flags = rec->f00;
+            state++;
+            rec->f00 = flags & 0xFD;
+            rec->state = state;
         }
         break;
     case 3:
```

## P177 columns-two-byte-copies

Use P-Q1 source-domain copies for both independently loaded bytes to test whether narrowing places state in v1.

Compile/link error (no linked figure): [Errno 30] Read-only file system: '/home/chris/.cache/mml-tmp/fnlstage9/St1d_step_burst_then_fade_columns-two-byte-copies.c'

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    u8 state, flags;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,11 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
+            state = rec->state;
+            flags = rec->f00;
+            state++;
+            rec->f00 = flags & 0xFD;
+            rec->state = state;
         }
         break;
     case 3:
```

## P177 columns-flag-first-copy

Materialize the masked flag before the state increment using a carry-temp instead of the previously tested state temp.

Compile/link error (no linked figure): [Errno 30] Read-only file system: '/home/chris/.cache/mml-tmp/fnlstage9/St1d_step_burst_then_fade_columns-flag-first-copy.c'

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    s32 flags;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,9 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
+            flags = rec->f00 & 0xFD;
+            rec->f00 = flags;
+            rec->state++;
         }
         break;
     case 3:
```

## P177 columns-two-wide-copies

The remaining target loads state before flags and saves state last. Give both scalar loads explicit lifetimes across the flag store, using admitted carry-temp; keep arithmetic wide.

Normal linked: 0/0, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    s32 state, flags;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,11 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
+            state = rec->state;
+            flags = rec->f00;
+            state = state + 1;
+            rec->f00 = flags & 0xFD;
+            rec->state = state;
         }
         break;
     case 3:
```

## P177 columns-two-unsigned-copies

Compare unsigned full-width values to the signed explicit scalar lifetimes; no change to byte stores.

Normal linked: 0/0, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    u32 state, flags;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,11 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
+            state = rec->state;
+            flags = rec->f00;
+            state++;
+            rec->f00 = flags & 0xFD;
+            rec->state = state;
         }
         break;
     case 3:
```

## P177 columns-two-byte-copies

Use P-Q1 source-domain copies for both independently loaded bytes to test whether narrowing places state in v1.

Normal linked: 0/0, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    u8 state, flags;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,11 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
+            state = rec->state;
+            flags = rec->f00;
+            state++;
+            rec->f00 = flags & 0xFD;
+            rec->state = state;
         }
         break;
     case 3:
```

## P177 columns-flag-first-copy

Materialize the masked flag before the state increment using a carry-temp instead of the previously tested state temp.

Normal linked: 0/0, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    s32 flags;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+                    fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+                    fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,9 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
+            flags = rec->f00 & 0xFD;
+            rec->f00 = flags;
+            rec->state++;
         }
         break;
     case 3:
```

## P177 matched-state-safe-vector

The two-scalar lifetime fixes the final block. Preserve the original full 0..255 point-index domain with a translated vector address and a fixed coordinate displacement.

Normal linked: 1/10, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    s32 state, flags;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = PS1_P(SVECTOR, PS1_A(rec) + (u32)point_index * 8u)[48].vx + sub->f38.x;
+                    fx->f38.y = PS1_P(SVECTOR, PS1_A(rec) + (u32)point_index * 8u)[48].vy + sub->f38.y;
+                    fx->f38.z = PS1_P(SVECTOR, PS1_A(rec) + (u32)point_index * 8u)[48].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,11 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
+            state = rec->state;
+            flags = rec->f00;
+            state = state + 1;
+            rec->f00 = flags & 0xFD;
+            rec->state = state;
         }
         break;
     case 3:
```

## P177 matched-state-safe-half

Preserve the complete byte index using translated halfword access with the fixed load displacement, rather than native f180 indexing.

Normal linked: 1/10, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    s32 state, flags;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = PS1_P(s16, PS1_A(rec) + (u32)point_index * 8u)[192] + sub->f38.x;
+                    fx->f38.y = PS1_P(s16, PS1_A(rec) + (u32)point_index * 8u)[193] + sub->f38.y;
+                    fx->f38.z = PS1_P(s16, PS1_A(rec) + (u32)point_index * 8u)[194] + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,11 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
+            state = rec->state;
+            flags = rec->f00;
+            state = state + 1;
+            rec->f00 = flags & 0xFD;
+            rec->state = state;
         }
         break;
     case 3:
```

## P177 matched-state-safe-bytes

Use the registered signed halfword read macro from a translated byte address, preserving both alignment behavior and the full point-index range.

Normal linked: 1/10, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,27 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
     StgFx *fx;
-    SVECTOR *point;
+    s32 state, flags;

     switch (rec->state) {
     case 0:
         if (sub->f4C != 0) {
             if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
+                point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+                position_row = sub->f52 & 7;
+                PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
                     fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
+                    fx->f38.x = PS1_GET_BYTES_S16(PS1_P(u8, PS1_A(rec) + (u32)point_index * 8u) + 384) + sub->f38.x;
+                    fx->f38.y = PS1_GET_BYTES_S16(PS1_P(u8, PS1_A(rec) + (u32)point_index * 8u) + 386) + sub->f38.y;
+                    fx->f38.z = PS1_GET_BYTES_S16(PS1_P(u8, PS1_A(rec) + (u32)point_index * 8u) + 388) + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1405,11 @@
         break;
     case 2:
         if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
+            state = rec->state;
+            flags = rec->f00;
+            state = state + 1;
+            rec->f00 = flags & 0xFD;
+            rec->state = state;
         }
         break;
     case 3:
```

## P177 farm-best-reimport

Reimport the single collected farm best (permuter score 60), restoring only the registered copy macro spelling; measure normal linked bytes, never infer them from permuter score.

Normal linked: 2/20, 520/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1368,58 +1368,70 @@
  * offset. Then func_8005D6E8, a screen-fade request Fade_start_task(0xE), a wait for the fade timer Fade_timer and mask 0x02 of f00
  * cleared, fade request 6, a second wait and f08 = 2. Entry 2 of Subcity_damage_phase_handlers. */
 #ifdef NON_MATCHING
-void St1d_step_burst_then_fade(StgRec *rec) {
-    St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
-    s32 point_index;
-    StgFx *fx;
-    SVECTOR *point;
-
-    switch (rec->state) {
+void St1d_step_burst_then_fade(StgRec *rec)
+{
+  St1dFxGrp *sub = (St1dFxGrp *) (((u8 *) rec) + 0x3E0);
+  u8 position_row;
+  s32 point_index;
+  StgFx *fx;
+  switch (rec->state)
+  {
     case 0:
-        if (sub->f4C != 0) {
-            if ((sub->f4C & 3) == 0) {
-                row_index = sub->f52 & 7;
-                point_index = Subcity_linked_actor_effect_point_offsets[row_index].idx;
-                sub->f38 = Subcity_linked_actor_effect_point_offsets[row_index].pos;
-                fx = (StgFx *)func_80031618();
-                if (fx != NULL) {
-                    fx->kind = 5;
-                    fx->f2 = 0x80;
-                    fx->f3 = 0x40;
-                    fx->f0D = sub->f52 & 3;
-                    point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * 8u); /* PS1-layout: point_index is a full unsigned byte (lbu). */
-                    fx->f38.x = point->vx + sub->f38.x;
-                    fx->f38.y = point->vy + sub->f38.y;
-                    fx->f38.z = point->vz + sub->f38.z;
-                }
-            }
-        } else {
-            rec->state = rec->state + 1;
-        }
-        sub->f4C = (u16)sub->f4C - 1;
-        break;
+      if (sub->f4C != 0)
+    {
+      if ((sub->f4C & 3) == 0)
+      {
+        point_index = Subcity_linked_actor_effect_point_offsets[sub->f52 & 7].idx;
+        position_row = sub->f52 & 7;
+        PS1_COPY_BYTES8(sub->f38, Subcity_linked_actor_effect_point_offsets[position_row].pos);
+        fx = (StgFx *) func_80031618();
+        if (fx != ((void *) 0))
+        {
+          fx->kind = 5;
+          fx->f2 = 0x80;
+          fx->f3 = 0x40;
+          fx->f0D = sub->f52 & 3;
+          fx->f38.x = rec->f180[point_index].vx + sub->f38.x;
+          fx->f38.y = rec->f180[point_index].vy + sub->f38.y;
+          fx->f38.z = rec->f180[point_index].vz + sub->f38.z;
+        }
+      }
+    }
+    else
+    {
+      rec->state = rec->state + 1;
+    }
+      sub->f4C = ((u16) sub->f4C) - 1;
+      break;
+
     case 1:
-        func_8005D6E8(rec);
-        Fade_start_task(0xE);
-        rec->state = rec->state + 1;
-        break;
+      func_8005D6E8(rec);
+      Fade_start_task(0xE);
+      rec->state = rec->state + 1;
+      break;
+
     case 2:
-        if (Fade_timer == 0) {
-            rec->state = rec->state + 1;
-            rec->f00 = rec->f00 & 0xFD;
-        }
-        break;
+      if (Fade_timer == 0)
+    {
+      rec->state = (position_row = rec->state) + 1;
+      rec->f00 = rec->f00 & 0xFD;
+    }
+      break;
+
     case 3:
-        Fade_start_task(6);
-        rec->state = rec->state + 1;
-        break;
+      Fade_start_task(6);
+      rec->state = rec->state + 1;
+      break;
+
     case 4:
-        if (Fade_timer == 0) {
-            rec->f08 = 2;
-        }
-        break;
-    }
+      if (Fade_timer == 0)
+    {
+      rec->f08 = 2;
+    }
+      break;
+
+  }
+
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/stage_entry_and_path_actor", St1d_step_burst_then_fade);
```

## P176 signed-flag-without-address

Address-taking memcpy of a one-byte flag forces a stack local. The registered signed-byte read expresses the target lb directly at each effect call.

Normal linked: 64/2796, 1388/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -255,7 +255,6 @@
     s32 sound_id;
     u8 *linked;
     s16 anchor[3];
-    s8 effect_flags;
     u8 copy[8];

     if (!(rec->f0C & 2)) {
@@ -328,8 +327,7 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
         memcpy(anchor, rec->pad1E0, 6);
         fx->pos[0] = anchor[0];
         fx->pos[1] = anchor[1] + 0x78;
@@ -338,8 +336,7 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
         memcpy(anchor, rec->pad1E0, 6);
         fx->pos[0] = anchor[0];
         fx->pos[1] = anchor[1] + 0x78;
@@ -348,8 +345,7 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
         memcpy(anchor, rec->pad1E0, 6);
         fx->pos[0] = anchor[0];
         fx->pos[1] = anchor[1] + 0x78;
@@ -358,8 +354,7 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 signed-flag-scalar-anchors

After removing the flag address, remove six-byte stack anchor snapshots by reading the three disjoint declared byte-area halfwords through the registered macro.

Normal linked: 29/1400, 1340/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -254,8 +254,6 @@
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
     u8 copy[8];

     if (!(rec->f0C & 2)) {
@@ -328,38 +326,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 registered-two-area-snapshots

Keep overlap-safe eight-byte snapshots but use two real fixed-size byte areas in one honest view and the registered copy macro; both fields are copied in both views.

Normal linked: 51/2818, 1376/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -254,9 +254,10 @@
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x14]; Ps1Bytes8_ at14; u8 pad1C[0x38]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *source = (CopyAreas *)rec;
+    CopyAreas *destination;
+    Ps1Bytes8_ copy;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
@@ -317,10 +318,11 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8_VIEW(copy, source->at54); /* PS1-layout */
+        PS1_COPY_BYTES8_VIEW(destination->at54, copy); /* PS1-layout */
+        PS1_COPY_BYTES8_VIEW(copy, source->at14); /* PS1-layout */
+        PS1_COPY_BYTES8_VIEW(destination->at14, copy); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +330,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 aggregate-two-area-copy

A direct aggregate byte-buffer assignment reads the complete value before writing it, preserving overlap without a stack snapshot; both byte areas participate in each typed view.

Normal linked: 39/1236, 1312/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -254,9 +254,9 @@
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x14]; Ps1Bytes8_ at14; u8 pad1C[0x38]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *source = (CopyAreas *)rec;
+    CopyAreas *destination;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
@@ -317,10 +317,9 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8(destination->at54, source->at54); /* PS1-layout */
+        PS1_COPY_BYTES8(destination->at14, source->at14); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +327,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 aggregate-copy-signed-low-test

The target tests a signed low halfword then keeps the full damage word. Test a value conversion rather than an aliasing read; no new split macro or field declaration.

Normal linked: 24/778, 1308/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -254,13 +254,13 @@
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x14]; Ps1Bytes8_ at14; u8 pad1C[0x38]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *source = (CopyAreas *)rec;
+    CopyAreas *destination;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
-        if ((damage & 0xFFFF) != 0) {
+        if ((s16)damage != 0) {
             rec->fB2 = rec->f6E;
             health = (u32)rec->f6E - (u32)damage;
             rec->f6E = health;
@@ -317,10 +317,9 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8(destination->at54, source->at54); /* PS1-layout */
+        PS1_COPY_BYTES8(destination->at14, source->at14); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +327,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 late-two-area-view

The matching-width low-half test leaves an extra s1 owner copy held across calls. Bind the twice-used copy-area view only after the allocator, where both transfers occur.

Normal linked: 2/120, 1304/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -254,13 +254,13 @@
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x14]; Ps1Bytes8_ at14; u8 pad1C[0x38]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *source;
+    CopyAreas *destination;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
-        if ((damage & 0xFFFF) != 0) {
+        if ((s16)damage != 0) {
             rec->fB2 = rec->f6E;
             health = (u32)rec->f6E - (u32)damage;
             rec->f6E = health;
@@ -317,10 +317,10 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        source = (CopyAreas *)rec;
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8(destination->at54, source->at54); /* PS1-layout */
+        PS1_COPY_BYTES8(destination->at14, source->at14); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +328,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 inline-two-area-view

Use the two real byte-area fields directly at both copies, eliminating the cross-call typed pointer lifetime that forced s1.

Normal linked: 2/120, 1304/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -254,13 +254,12 @@
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x14]; Ps1Bytes8_ at14; u8 pad1C[0x38]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *destination;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
-        if ((damage & 0xFFFF) != 0) {
+        if ((s16)damage != 0) {
             rec->fB2 = rec->f6E;
             health = (u32)rec->f6E - (u32)damage;
             rec->f6E = health;
@@ -317,10 +316,9 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8(destination->at54, ((CopyAreas *)rec)->at54); /* PS1-layout */
+        PS1_COPY_BYTES8(destination->at14, ((CopyAreas *)rec)->at14); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +326,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 narrow-unsigned-accumulator

The final two lines place the accumulator truncation too early; model the real halfword accumulator as u16 to expose its wrapping width at assignment.

Normal linked: 2/120, 1304/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -250,17 +250,17 @@
     St1dFx3E0 *fx = &rec->st1dFx;
     s32 damage;
     u16 health;
-    s32 accumulated;
+    u16 accumulated;
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x14]; Ps1Bytes8_ at14; u8 pad1C[0x38]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *source;
+    CopyAreas *destination;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
-        if ((damage & 0xFFFF) != 0) {
+        if ((s16)damage != 0) {
             rec->fB2 = rec->f6E;
             health = (u32)rec->f6E - (u32)damage;
             rec->f6E = health;
@@ -317,10 +317,10 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        source = (CopyAreas *)rec;
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8(destination->at54, source->at54); /* PS1-layout */
+        PS1_COPY_BYTES8(destination->at14, source->at14); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +328,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 narrow-signed-accumulator

Compare the signed halfword accumulator twin while the comparison retains its explicit u16 interpretation.

Normal linked: 2/120, 1304/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -250,17 +250,17 @@
     St1dFx3E0 *fx = &rec->st1dFx;
     s32 damage;
     u16 health;
-    s32 accumulated;
+    s16 accumulated;
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x14]; Ps1Bytes8_ at14; u8 pad1C[0x38]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *source;
+    CopyAreas *destination;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
-        if ((damage & 0xFFFF) != 0) {
+        if ((s16)damage != 0) {
             rec->fB2 = rec->f6E;
             health = (u32)rec->f6E - (u32)damage;
             rec->f6E = health;
@@ -317,10 +317,10 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        source = (CopyAreas *)rec;
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8(destination->at54, source->at54); /* PS1-layout */
+        PS1_COPY_BYTES8(destination->at14, source->at14); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +328,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 bounded-byte-threshold

Materialize the threshold byte load in a bounded register-only copy; target truncates the saved accumulation after this load, not in its pointer-load delay slot.

Normal linked: 2/120, 1304/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -251,16 +251,17 @@
     s32 damage;
     u16 health;
     s32 accumulated;
+    u8 threshold;
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x14]; Ps1Bytes8_ at14; u8 pad1C[0x38]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *source;
+    CopyAreas *destination;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
-        if ((damage & 0xFFFF) != 0) {
+        if ((s16)damage != 0) {
             rec->fB2 = rec->f6E;
             health = (u32)rec->f6E - (u32)damage;
             rec->f6E = health;
@@ -272,7 +273,8 @@
                 accumulated = (u32)fx->f434 + (u32)damage;
                 fx->f434 = accumulated;
                 sound_id = 0xA0;
-                if ((u16)accumulated >= (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9]) {
+                threshold = PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9];
+                if ((u16)accumulated >= (u32)threshold) {
                     sound_id = 0xA2;
                     sound_pos = &rec->pos;
                     fx->f434 = 0;
@@ -317,10 +319,10 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        source = (CopyAreas *)rec;
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8(destination->at54, source->at54); /* PS1-layout */
+        PS1_COPY_BYTES8(destination->at14, source->at14); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +330,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 wide-threshold-value

Use the same byte threshold as a wide value to distinguish narrow-copy scheduling from merely explicit load lifetime.

Normal linked: 2/120, 1304/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -251,16 +251,17 @@
     s32 damage;
     u16 health;
     s32 accumulated;
+    u32 threshold;
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x14]; Ps1Bytes8_ at14; u8 pad1C[0x38]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *source;
+    CopyAreas *destination;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
-        if ((damage & 0xFFFF) != 0) {
+        if ((s16)damage != 0) {
             rec->fB2 = rec->f6E;
             health = (u32)rec->f6E - (u32)damage;
             rec->f6E = health;
@@ -272,7 +273,8 @@
                 accumulated = (u32)fx->f434 + (u32)damage;
                 fx->f434 = accumulated;
                 sound_id = 0xA0;
-                if ((u16)accumulated >= (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9]) {
+                threshold = PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9];
+                if ((u16)accumulated >= (u32)threshold) {
                     sound_id = 0xA2;
                     sound_pos = &rec->pos;
                     fx->f434 = 0;
@@ -317,10 +319,10 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        source = (CopyAreas *)rec;
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8(destination->at54, source->at54); /* PS1-layout */
+        PS1_COPY_BYTES8(destination->at14, source->at14); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +330,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 threshold-left-comparison

Reverse the mathematically equivalent unsigned comparison operands so the byte-load subtree is emitted before the truncation subtree.

Normal linked: 2/120, 1304/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -254,13 +254,13 @@
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x14]; Ps1Bytes8_ at14; u8 pad1C[0x38]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *source;
+    CopyAreas *destination;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
-        if ((damage & 0xFFFF) != 0) {
+        if ((s16)damage != 0) {
             rec->fB2 = rec->f6E;
             health = (u32)rec->f6E - (u32)damage;
             rec->f6E = health;
@@ -272,7 +272,7 @@
                 accumulated = (u32)fx->f434 + (u32)damage;
                 fx->f434 = accumulated;
                 sound_id = 0xA0;
-                if ((u16)accumulated >= (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9]) {
+                if ((u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9] <= (u16)accumulated) {
                     sound_id = 0xA2;
                     sound_pos = &rec->pos;
                     fx->f434 = 0;
@@ -317,10 +317,10 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        source = (CopyAreas *)rec;
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8(destination->at54, source->at54); /* PS1-layout */
+        PS1_COPY_BYTES8(destination->at14, source->at14); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +328,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 explicit-accumulator-mask

Express the semantically required low-half accumulation comparison with a mask instead of a narrowing conversion to test the scheduler dependency.

Normal linked: 2/120, 1304/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -254,13 +254,13 @@
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x14]; Ps1Bytes8_ at14; u8 pad1C[0x38]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *source;
+    CopyAreas *destination;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
-        if ((damage & 0xFFFF) != 0) {
+        if ((s16)damage != 0) {
             rec->fB2 = rec->f6E;
             health = (u32)rec->f6E - (u32)damage;
             rec->f6E = health;
@@ -272,7 +272,7 @@
                 accumulated = (u32)fx->f434 + (u32)damage;
                 fx->f434 = accumulated;
                 sound_id = 0xA0;
-                if ((u16)accumulated >= (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9]) {
+                if ((accumulated & 0xFFFFu) >= (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9]) {
                     sound_id = 0xA2;
                     sound_pos = &rec->pos;
                     fx->f434 = 0;
@@ -317,10 +317,10 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        source = (CopyAreas *)rec;
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8(destination->at54, source->at54); /* PS1-layout */
+        PS1_COPY_BYTES8(destination->at14, source->at14); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +328,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P176 reload-stored-accumulator

Compare the actual just-stored halfword count; this is an honest reload of the counted state, rather than the original wide local conversion.

Normal linked: 2/120, 1304/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -254,13 +254,13 @@
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x14]; Ps1Bytes8_ at14; u8 pad1C[0x38]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *source;
+    CopyAreas *destination;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
-        if ((damage & 0xFFFF) != 0) {
+        if ((s16)damage != 0) {
             rec->fB2 = rec->f6E;
             health = (u32)rec->f6E - (u32)damage;
             rec->f6E = health;
@@ -272,7 +272,7 @@
                 accumulated = (u32)fx->f434 + (u32)damage;
                 fx->f434 = accumulated;
                 sound_id = 0xA0;
-                if ((u16)accumulated >= (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9]) {
+                if (fx->f434 >= (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9]) {
                     sound_id = 0xA2;
                     sound_pos = &rec->pos;
                     fx->f434 = 0;
@@ -317,10 +317,10 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        source = (CopyAreas *)rec;
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8(destination->at54, source->at54); /* PS1-layout */
+        PS1_COPY_BYTES8(destination->at14, source->at14); /* PS1-layout */
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +328,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, PS1_GET_S8_SCALAR(rec->f73) | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```

## P185 odd-head-index-init

Earlier odd-second-test initializes i only in the fallback, and odd-first-row makes the key access indexed. Initialize i in the head expression but retain constant row-one accesses in both tests.

Normal linked: 6/515, 1252/1248 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -742,8 +742,7 @@
                             }
                         }
                     }
-                    if (done1 == 0 && (list[1].head == Subcity_spawn_node_key || list[1].key == Subcity_spawn_node_key)) {
-                        i = 1;
+                    if (done1 == 0 && ((i = 1, list[1].head) == Subcity_spawn_node_key || list[1].key == Subcity_spawn_node_key)) {
                         match = list[1].head == Subcity_spawn_node_key;
                         off = cell * 12;
                         for (; i < 4; i += 2) {
```

## P185 odd-eligibility-index-init

Keep the initialization before the entire short-circuit eligibility expression, after the done guard; use no indexed row access and no split success arms.

Normal linked: 6/515, 1252/1248 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -742,8 +742,7 @@
                             }
                         }
                     }
-                    if (done1 == 0 && (list[1].head == Subcity_spawn_node_key || list[1].key == Subcity_spawn_node_key)) {
-                        i = 1;
+                    if (done1 == 0 && (i = 1, list[1].head == Subcity_spawn_node_key || list[1].key == Subcity_spawn_node_key)) {
                         match = list[1].head == Subcity_spawn_node_key;
                         off = cell * 12;
                         for (; i < 4; i += 2) {
```

## P185 odd-each-test-index-init

Initialize the traversal index before either alternative key test; both assignments express the same start row and permit the head-branch delay slot.

Normal linked: 6/515, 1252/1248 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -742,8 +742,7 @@
                             }
                         }
                     }
-                    if (done1 == 0 && (list[1].head == Subcity_spawn_node_key || list[1].key == Subcity_spawn_node_key)) {
-                        i = 1;
+                    if (done1 == 0 && ((i = 1, list[1].head == Subcity_spawn_node_key) || (i = 1, list[1].key == Subcity_spawn_node_key))) {
                         match = list[1].head == Subcity_spawn_node_key;
                         off = cell * 12;
                         for (; i < 4; i += 2) {
```

## P183 named-target-field-cursor

The target carries the real targets field address at entry+8 across both notification paths; name that field pointer each iteration, rather than the prior whole-entry cursor induction.

Normal linked: 111/4216, 1216/1216 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -90,6 +90,7 @@

     if (ent->end != -1) {
         do {
+            u32 *target_field = &ent->targets;
             if (ent->key != (s8)((u8 *)watch_fields)[8]) { /* PS1-layout */
                 u32 dx = (D_800B51C4[0] >> 9) - ent->x;
                 u32 dz = (D_800B51C8[0] >> 9) - ent->z;
@@ -133,7 +134,7 @@
                                 if (STG_EDGE(D_800989CC, D_8011A6D4, code[0]) != 0) {
                                 notify:
                                     code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                    func_8001DA8C(*(u32 *)(PS1_P(u8, *target_field) + (s8)slot[0] * 24 + 0x14));
                                     break;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -177,7 +178,7 @@
                         goto next;
                     }
                     if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(*(u32 *)(PS1_P(u8, *target_field) + (s8)slot[0] * 24 + 0x14));
                     }
                     code += 2;
                 next:
```

## P183 typed-owner-and-target-field

Keep the record itself as the watch-owner base using three real fields at +14/+18/+1C while separately naming the targets field pointer; original prologue retains owner not owner+14.

Normal linked: 112/4366, 1216/1216 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -83,19 +83,21 @@
  * At the end the four pad words are copied to their copies. */
 void Stg_watch_update(StgRec *rec) {
     /* PS1-layout: the words at 0x14 and 0x18 and the byte 0x1C of the record */
-    u32 *watch_fields = (u32 *)((u8 *)rec + 0x14);
-    u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
+    typedef struct { u8 pad00[0x14]; u32 list; u32 active; s8 key; } WatchOwner;
+    WatchOwner *owner = (WatchOwner *)rec;
+    u32 entry_addr = owner->list; /* the entry's address as stored (KSEG0 or KSEG1): owner->active gets the same form */
     StgWatch *ent = PS1_P(StgWatch, entry_addr);
     u8 *code, *slot;

     if (ent->end != -1) {
         do {
-            if (ent->key != (s8)((u8 *)watch_fields)[8]) { /* PS1-layout */
+            u32 *target_field = &ent->targets;
+            if (ent->key != owner->key) { /* PS1-layout */
                 u32 dx = (D_800B51C4[0] >> 9) - ent->x;
                 u32 dz = (D_800B51C8[0] >> 9) - ent->z;

                 if (dx < ent->w && dz < ent->h) {
-                    if ((s8)((u8 *)watch_fields)[8] != -1 && (slot = Subcity_watch_spawn_pairs, Subcity_watch_first_spawn_id != 0xFF)) { /* PS1-layout */
+                    if (owner->key != -1 && (slot = Subcity_watch_spawn_pairs, Subcity_watch_first_spawn_id != 0xFF)) { /* PS1-layout */
                         code = slot + 1;
                         do {
                             ObjHdr *object;
@@ -133,7 +135,7 @@
                                 if (STG_EDGE(D_800989CC, D_8011A6D4, code[0]) != 0) {
                                 notify:
                                     code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                    func_8001DA8C(*(u32 *)(PS1_P(u8, *target_field) + (s8)slot[0] * 24 + 0x14));
                                     break;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -147,7 +149,7 @@
                             slot += 2;
                         } while (code[0] != 0xFF);
                     }
-                    watch_fields[1] = entry_addr;
+                    owner->active = entry_addr;
                     rec->f08 = 2;
                 }
             } else if (slot = Subcity_watch_spawn_pairs, Subcity_watch_first_spawn_id != 0xFF) {
@@ -177,7 +179,7 @@
                         goto next;
                     }
                     if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(*(u32 *)(PS1_P(u8, *target_field) + (s8)slot[0] * 24 + 0x14));
                     }
                     code += 2;
                 next:
```

## P180 committed form

Commit dbf7584c94; normal `tools/diff.py St1d_step_countdown_point_fx --unit st1d/gunner_and_patrol`: MATCH, 340 B; make check: all 251 files byte-identical. Type moved to file scope and layout asserted; marker names ps1-split and narrow-latch.

```diff
diff --git a/src/ovl/st1d/gunner_and_patrol.c b/src/ovl/st1d/gunner_and_patrol.c
index 4c4e1c21b2..b2a18269f3 100644
--- a/src/ovl/st1d/gunner_and_patrol.c
+++ b/src/ovl/st1d/gunner_and_patrol.c
@@ -586,36 +586,48 @@ extern StgOfsEnt Subcity_timed_effect_point_offsets[8];
 /* While the countdown at +0x350 runs, periodically spawns an effect
  * at a table-selected actor point plus its stored offset. Zero countdown
  * selects f08 = 2; the actor identity is unknown. */
-#ifdef NON_MATCHING
+typedef struct {
+    u8 pad00[0x38];
+    StgPos offset;
+    u8 pad40[6];
+    u8 selector;
+    u8 pad47;
+    s8 countdown;
+} St1dPointWork;
+PS1_LAYOUT(St1dPointWork, 0x4A);
+STATIC_ASSERT(STG_OFF(St1dPointWork, selector) == 0x46, st1d_point_selector);
+STATIC_ASSERT(STG_OFF(St1dPointWork, countdown) == 0x48, st1d_point_countdown);
+
+/* FAKEMATCH(ps1-split, narrow-latch, edited body): registered unaligned eight-byte copy and a bounded register-only selector copy (P-Q1, 2026-11-29). Fixture st1d_St1d_step_countdown_point_fx retained. */
 void St1d_step_countdown_point_fx(StgRec *rec) {
-    u8 *record_bytes = (u8 *)rec;
-    StgOfsEnt *entry;
+    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + 0x308); /* PS1-layout: owned work area, offset vector and two control bytes. */
+    /* P-Q1 (2026-11-29): register-only copy fits 0..7; widening merges the two table strides. */
+    u8 position_row;
     u8 *fx;
     u32 slot, point_index;

-    if ((s8)record_bytes[0x350] /* PS1-layout */ == 0) {
+    if (work->countdown != 0) {
+        if ((work->countdown & 3) == 0) {
+            slot = Subcity_timed_effect_point_offsets[work->selector & 7].idx;
+            position_row = work->selector & 7;
+            PS1_COPY_BYTES8(work->offset, Subcity_timed_effect_point_offsets[position_row].pos); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
+            fx = func_80031618();
+            if (fx != NULL) {
+                fx[0] = 5; /* PS1-layout */
+                fx[2] = 0x80; /* PS1-layout */
+                fx[3] = 0x40; /* PS1-layout */
+                fx[0xD] = work->selector & 3; /* PS1-layout */
+                point_index = slot;
+                ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + (u16)work->offset.x; /* PS1-layout */
+                ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + (u16)work->offset.y; /* PS1-layout */
+                ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + (u16)work->offset.z; /* PS1-layout */
+            }
+        }
+    } else {
         rec->f08 = 2;
-    } else if (((s8)record_bytes[0x350] /* PS1-layout */ & 3) == 0) {
-        entry = &Subcity_timed_effect_point_offsets[record_bytes[0x34E] /* PS1-layout */ & 7];
-        slot = entry->idx;
-        *(Bytes8U *)(record_bytes + 0x340) = *(Bytes8U *)&entry->pos; /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
-        fx = func_80031618();
-        if (fx != NULL) {
-            fx[0] = 5; /* PS1-layout */
-            fx[2] = 0x80; /* PS1-layout */
-            fx[3] = 0x40; /* PS1-layout */
-            fx[0xD] = record_bytes[0x34E] /* PS1-layout */ & 3; /* PS1-layout */
-            point_index = slot;
-            ((StgFx *)fx)->f38.x = rec->f180[point_index].vx + *(u16 *)&record_bytes[0x340]; /* PS1-layout */
-            ((StgFx *)fx)->f38.y = rec->f180[point_index].vy + *(u16 *)&record_bytes[0x342]; /* PS1-layout */
-            ((StgFx *)fx)->f38.z = rec->f180[point_index].vz + *(u16 *)&record_bytes[0x344]; /* PS1-layout */
-        }
-    }
-    record_bytes[0x350] = record_bytes[0x350] /* PS1-layout */ - 1; /* PS1-layout */
+    }
+    work->countdown = work->countdown - 1;
 }
-#else
-INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/gunner_and_patrol", St1d_step_countdown_point_fx);
-#endif

 /* PS1-layout: the 8 bytes at +0x14 go to +0x2C and the 8 at +0x54 to +0x5C (unaligned), the words at +0x1C..+0x28 to +0x34..+0x40,
  * the halfword at +0x15E is 0x4210, the one at +0x3B2 a random value, the handler at Subcity_gunner_handlers[byte +8] runs on the record, and
```
