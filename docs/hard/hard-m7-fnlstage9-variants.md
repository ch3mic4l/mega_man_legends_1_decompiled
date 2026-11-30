# Stage FUNCTIONAL pass 9: measured C variants

Every patch is relative to the task BASE source of that function. Figures are private normal-unit linked comparisons (lines / score; built / expected bytes), using the unit compiler and a private linker script with only the target C enabled. Each variant was compiled independently, not permuted. `tools/gprobe.py:compile_c`, `tools/diff.py:diff_function` and the normal linker command from `ninja -t commands` were used by `.team/m7-fnlstage9-probe.py`; all generated objects, assembly and ELF files stay in task scratch.

## P185 split-success-arms

Unlike prior boolean selectors, keep separate successful head and key arms that each initialize the odd traversal index.

Normal linked: 30/1765, 1280/1248 B.

```diff
--- src/ovl/st1d/text_801108AC.c
+++ src/ovl/st1d/text_801108AC.c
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
--- src/ovl/st1d/text_801108AC.c
+++ src/ovl/st1d/text_801108AC.c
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
--- src/ovl/st1d/text_801108AC.c
+++ src/ovl/st1d/text_801108AC.c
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
--- src/ovl/st1d/text_801108AC.c
+++ src/ovl/st1d/text_801108AC.c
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
--- src/ovl/st1d/text_8010A570.c
+++ src/ovl/st1d/text_8010A570.c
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
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", St1d_step_countdown_point_fx);
```

## P180 unsigned-column-copy

Test u8 versus admitted s8 register-only selector: target computes two ten-byte column strides.

Normal linked: 0/0, 340/340 B.

```diff
--- src/ovl/st1d/text_8010A570.c
+++ src/ovl/st1d/text_8010A570.c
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
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", St1d_step_countdown_point_fx);
```

## P180 signed-copy-before-slot

Set the narrow column selector before the byte slot load; compare whether its second stride receives target v0.

Normal linked: 0/0, 340/340 B.

```diff
--- src/ovl/st1d/text_8010A570.c
+++ src/ovl/st1d/text_8010A570.c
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
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", St1d_step_countdown_point_fx);
```

## P180 signed-copy-translated-point

Combine admitted narrow column selector with a segment-preserving point address for the full byte slot domain.

Normal linked: 11/170, 344/340 B.

```diff
--- src/ovl/st1d/text_8010A570.c
+++ src/ovl/st1d/text_8010A570.c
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
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", St1d_step_countdown_point_fx);
```

## P180 unsigned-copy-half-address

Translate each signed point halfword at use instead of materializing the vector address early, preserving all 256 slot values.

Normal linked: 1/10, 340/340 B.

```diff
--- src/ovl/st1d/text_8010A570.c
+++ src/ovl/st1d/text_8010A570.c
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
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", St1d_step_countdown_point_fx);
```

## P180 unsigned-copy-half-index

Translate the variable displacement first and use the fixed halfword index in each access, matching the target load displacement.

Normal linked: 1/10, 340/340 B.

```diff
--- src/ovl/st1d/text_8010A570.c
+++ src/ovl/st1d/text_8010A570.c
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
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", St1d_step_countdown_point_fx);
```

## P180 unsigned-copy-vector-index

Keep the constant vector displacement in each member access, rather than the pointer assignment which added a separate addiu.

Normal linked: 1/10, 340/340 B.

```diff
--- src/ovl/st1d/text_8010A570.c
+++ src/ovl/st1d/text_8010A570.c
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
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", St1d_step_countdown_point_fx);
```

## P180 owned-point-origin

Translate from the declared point-array address rather than record address, preserving arbitrary byte slot displacements in console RAM.

Normal linked: 1/10, 340/340 B.

```diff
--- src/ovl/st1d/text_8010A570.c
+++ src/ovl/st1d/text_8010A570.c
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
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", St1d_step_countdown_point_fx);
```

## P180 byte-point-origin

Read point coordinates with the registered byte-halfword macro from the translated point origin, avoiding a native subarray bound assumption.

Normal linked: 1/10, 340/340 B.

```diff
--- src/ovl/st1d/text_8010A570.c
+++ src/ovl/st1d/text_8010A570.c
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
 INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", St1d_step_countdown_point_fx);
```

## P177 signed-position-row

Apply newly admitted P-Q1 register-only 0..7 copy to split the two table strides, unlike the earlier wide row copies.

Normal linked: 35/325, 524/520 B.

```diff
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
--- src/ovl/st1d/text_801108AC.c
+++ src/ovl/st1d/text_801108AC.c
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
--- src/ovl/st1d/text_801108AC.c
+++ src/ovl/st1d/text_801108AC.c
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
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
         if (D_80098A72 == 0) {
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
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
         if (D_80098A72 == 0) {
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
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
         if (D_80098A72 == 0) {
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
--- src/ovl/st1d/text.c
+++ src/ovl/st1d/text.c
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
         if (D_80098A72 == 0) {
-            rec->state = rec->state + 1;
+            state = rec->state;
             rec->f00 = rec->f00 & 0xFD;
+            rec->state = state + 1;
         }
         break;
     case 3:
```

## P180 committed form

Commit dbf7584c94; normal `tools/diff.py St1d_step_countdown_point_fx --unit st1d/text_8010A570`: MATCH, 340 B; make check: all 251 files byte-identical. Type moved to file scope and layout asserted; marker names ps1-split and narrow-latch.

```diff
diff --git a/src/ovl/st1d/text_8010A570.c b/src/ovl/st1d/text_8010A570.c
index 4c4e1c21b2..b2a18269f3 100644
--- a/src/ovl/st1d/text_8010A570.c
+++ b/src/ovl/st1d/text_8010A570.c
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
-INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", St1d_step_countdown_point_fx);
-#endif
 
 /* PS1-layout: the 8 bytes at +0x14 go to +0x2C and the 8 at +0x54 to +0x5C (unaligned), the words at +0x1C..+0x28 to +0x34..+0x40,
  * the halfword at +0x15E is 0x4210, the one at +0x3B2 a random value, the handler at Subcity_gunner_handlers[byte +8] runs on the record, and
```
