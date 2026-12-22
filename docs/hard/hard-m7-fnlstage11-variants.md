# Stage FUNCTIONAL pass 11 source trials

BASE `961a0a95cf550ffadcf68ac4e189149ac7d15e32`. Each patch is independent. Each measured form selected the C arm, compiled it in its original unit, and resolved relocations against the normal overlay link. Figures give differing lines/score and built/expected bytes.

## St1a_actor_init_with_owner (st1a/actor_chaser)

### phase-in-dispatch-argument

Sequence the phase store inside the first argument, where a0 must carry its base.

Normal 1/5, 76/76 B.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2406,8 +2406,7 @@
     StgRec *rec = (StgRec *)record;

     St1a_init_record_eighth_scale(rec);
-    rec->f08++;
-    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
+    MainGate_step_kind_13_scene_indexed_mode((rec->f08++, rec), owner);
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/actor_chaser", St1a_actor_init_with_owner);
```

### phase-in-owner-argument

Sequence the owner argument after phase advancement to expose the record argument independently.

Normal 1/5, 76/76 B.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2406,8 +2406,7 @@
     StgRec *rec = (StgRec *)record;

     St1a_init_record_eighth_scale(rec);
-    rec->f08++;
-    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
+    MainGate_step_kind_13_scene_indexed_mode(rec, (rec->f08++, owner));
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/actor_chaser", St1a_actor_init_with_owner);
```

### phase-return-record

Return the record from the inline phase operation so its result supplies a0.

Normal 1/5, 76/76 B.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2402,12 +2402,15 @@
  * then passes the record and owner to MainGate_step_kind_13_scene_indexed_mode. Used as a two-argument
  * stage handler; the initializer may change f08 before the increment. */
 #ifdef NON_MATCHING
+static inline StgRec *advance_phase(StgRec *rec) {
+    rec->f08++;
+    return rec;
+}
 void St1a_actor_init_with_owner(void *record, void *owner) {
     StgRec *rec = (StgRec *)record;

     St1a_init_record_eighth_scale(rec);
-    rec->f08++;
-    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
+    MainGate_step_kind_13_scene_indexed_mode(advance_phase(rec), owner);
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/actor_chaser", St1a_actor_init_with_owner);
```

## St14_step_walk_and_turn (st14/boss_and_lake_group)

### heading-before-weight

Evaluate the end heading before the weight difference at both interpolation sites.

Normal 6/40, 1076/1076 B.

```diff
--- src/ovl/st14/boss_and_lake_group.c
+++ src/ovl/st14/boss_and_lake_group.c
@@ -238,7 +238,7 @@
         break;
     case 1:
         group->f8--;
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        rec->f56 = ((s16)group->f8 * group->f38 + group->f3A * (group->fA - (s16)group->f8)) / group->fA;
         if ((s16)group->f8 == 0) {
             rec->f56 = (u16)group->f3A & 0xFFF;
             rec->f44 = 0x200;
@@ -269,7 +269,7 @@
         break;
     case 5:
         group->f8--;
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        rec->f56 = ((s16)group->f8 * group->f38 + group->f3A * (group->fA - (s16)group->f8)) / group->fA;
         if ((s16)group->f8 == 0) {
             rec->f56 = (u16)group->f3A & 0xFFF;
             rec->f44 = 0x200;
```

### wide-heading-product

Separate the signed long product from its 32-bit consuming addition at the two interpolation sites.

Normal 4/20, 1076/1076 B.

```diff
--- src/ovl/st14/boss_and_lake_group.c
+++ src/ovl/st14/boss_and_lake_group.c
@@ -238,7 +238,7 @@
         break;
     case 1:
         group->f8--;
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        rec->f56 = ((s16)group->f8 * group->f38 + (s32)((long long)(group->fA - (s16)group->f8) * group->f3A)) / group->fA;
         if ((s16)group->f8 == 0) {
             rec->f56 = (u16)group->f3A & 0xFFF;
             rec->f44 = 0x200;
@@ -269,7 +269,7 @@
         break;
     case 5:
         group->f8--;
-        rec->f56 = ((s16)group->f8 * group->f38 + (group->fA - (s16)group->f8) * group->f3A) / group->fA;
+        rec->f56 = ((s16)group->f8 * group->f38 + (s32)((long long)(group->fA - (s16)group->f8) * group->f3A)) / group->fA;
         if ((s16)group->f8 == 0) {
             rec->f56 = (u16)group->f3A & 0xFFF;
             rec->f44 = 0x200;
```

## Shl_append_beam_segments (shl_0d/text)

### separate-loop-endpoints

Use loop-local byte projections and distinct tail byte projections, so the last multiply in the loop need not share a pseudo-register with the tail.

Normal 4/210, 768/776 B.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -232,15 +232,16 @@
     step.vz = rec->f48 * 256;
     beam = (Shl0dBeam *)((u8 *)rec + 0xBC); /* PS1-layout */
     for (segment = 0; segment < (beam->count >> 3); segment++) {
+        u8 full_start, full_end;
         segment_offset = segment * 8;
-        end_step = segment_offset | 6;
-        start_step = segment_offset | 1;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        full_end = segment_offset | 6;
+        full_start = segment_offset | 1;
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * full_end) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * full_end) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * full_end) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * full_start) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * full_start) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * full_start) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
```

### separate-start-product

Hold the start X stride product in a loop-local word shared only with its own coordinate store, separate from end X.

Normal 55/1863, 764/776 B.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -224,6 +224,7 @@
     u8 end_step;
     u8 start_step;
     s32 tail_steps;
+    u32 start_x_product;

     PS1_RESIDUE(end_pos.pad);
     PS1_RESIDUE(start_pos.pad);
@@ -235,10 +236,11 @@
         segment_offset = segment * 8;
         end_step = segment_offset | 6;
         start_step = segment_offset | 1;
+        start_x_product = (u32)step.vx * start_step;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + start_x_product) >> 16;
         start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
@@ -250,10 +252,11 @@
         s32 tail_offset = segment * 8;
         end_step = tail_offset | tail_steps;
         start_step = tail_offset;
+        start_x_product = (u32)step.vx * start_step;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + start_x_product) >> 16;
         start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
```

### signed-step-product

Model the direction component as signed and the endpoint as nonnegative in a full signed product. Keep the low word of each product when adding the fixed origin.

Normal 91/4845, 884/776 B.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -235,12 +235,12 @@
         segment_offset = segment * 8;
         end_step = segment_offset | 6;
         start_step = segment_offset | 1;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)((long long)step.vx * end_step)) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)((long long)step.vy * end_step)) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)((long long)step.vz * end_step)) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)((long long)step.vx * start_step)) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)((long long)step.vy * start_step)) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)((long long)step.vz * start_step)) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
@@ -250,12 +250,12 @@
         s32 tail_offset = segment * 8;
         end_step = tail_offset | tail_steps;
         start_step = tail_offset;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)((long long)step.vx * end_step)) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)((long long)step.vy * end_step)) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)((long long)step.vz * end_step)) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)((long long)step.vx * start_step)) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)((long long)step.vy * start_step)) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)((long long)step.vz * start_step)) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
```

### split-step-x-product

Use a signed full product for start X on both paths. The input step is a signed halfword scaled by 256 and the step count is an unsigned byte; keep the low word when adding the fixed origin.

Normal 57/1840, 800/776 B.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -238,7 +238,7 @@
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)((long long)step.vx * start_step)) >> 16;
         start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
@@ -253,7 +253,7 @@
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)((long long)step.vx * start_step)) >> 16;
         start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
```

### wide-start-byte-at-use

Keep the OR result as a full-width step and convert at the individual start multiplications to separate the OR output from the low byte.

Normal 29/750, 776/776 B.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -222,7 +222,7 @@
     u8 segment;
     s32 segment_offset;
     u8 end_step;
-    u8 start_step;
+    u32 start_step;
     s32 tail_steps;

     PS1_RESIDUE(end_pos.pad);
@@ -238,9 +238,9 @@
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * (u8)start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * (u8)start_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * (u8)start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
@@ -253,9 +253,9 @@
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * (u8)start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * (u8)start_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * (u8)start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
```

## Stg_spawn_pass_nodes (st1d/key_door)

### indexed-odd-eligibility

Use the same initialized loop index to select the eligibility row and its body.

Normal 8/870, 1248/1248 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -742,8 +742,8 @@
                             }
                         }
                     }
-                    if (done1 == 0 && (list[1].head == Subcity_spawn_node_key || list[1].key == Subcity_spawn_node_key)) {
-                        i = 1;
+                    i = 1;
+                    if (done1 == 0 && (list[i].head == Subcity_spawn_node_key || list[i].key == Subcity_spawn_node_key)) {
                         match = list[1].head == Subcity_spawn_node_key;
                         off = cell * 12;
                         for (; i < 4; i += 2) {
```

### odd-match-before-loop

Share the head-test result as both the eligibility condition and loop flag, assigning the index only on the unfinished path.

Normal 35/1473, 1256/1248 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -742,9 +742,11 @@
                             }
                         }
                     }
-                    if (done1 == 0 && (list[1].head == Subcity_spawn_node_key || list[1].key == Subcity_spawn_node_key)) {
-                        i = 1;
-                        match = list[1].head == Subcity_spawn_node_key;
+                    if (!done1) {
+                      i = 1;
+                      match = list[i].head == Subcity_spawn_node_key;
+                      if (match || list[i].key == Subcity_spawn_node_key) {
+
                         off = cell * 12;
                         for (; i < 4; i += 2) {
                             row = &list[i];
@@ -778,6 +780,7 @@
                                 o->f30 = func_8003AC24(row->head);
                             }
                         }
+                    }
                     }
                 }
             }
```

## Stg_launch_from_third_point (st11/npcs_and_shooters)

### coordinate-halfword-sequence

Bind the real third vector after the copy. Emit the three coordinate loads and fixed stores in the scheduling order X/Z/Y.

Normal 6/50, 260/260 B.

```diff
--- src/ovl/st11/npcs_and_shooters.c
+++ src/ovl/st11/npcs_and_shooters.c
@@ -1551,6 +1551,8 @@
 void Stg_launch_from_third_point(StgRec *rec) {
     StgFx *fx = (StgFx *)func_80031618();

+    SVECTOR *point;
+
     if (fx != NULL) {
         fx->kind = 5;
         fx->f2 = 0x80;
@@ -1566,9 +1568,10 @@
         *(u32 *)((u8 *)rec + 0x08) = 0; /* PS1-layout: clear the words at 0x08 and 0x0C */
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
         Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        point = &rec->f180[2];
+        rec->f1C = (u32)(s32)point->vx << 16;
+        rec->f24 = (u32)(s32)point->vz << 16;
+        rec->f20 = (u32)(s32)point->vy << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
```

### launch-record-first-byte

Pass the address of the actual leading flag byte to the byte-pointer velocity helper, so its argument need not be the record pointer pseudo.

Normal 6/30, 260/260 B.

```diff
--- src/ovl/st11/npcs_and_shooters.c
+++ src/ovl/st11/npcs_and_shooters.c
@@ -1569,7 +1569,7 @@
         rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
         rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
         rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        func_8002FEA4(&rec->f00, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
     }
```

### position-stores-first-byte

X/Z/Y coordinate stores from the distinct vector local, with the launch call receiving the leading byte member.

Normal 6/50, 260/260 B.

```diff
--- src/ovl/st11/npcs_and_shooters.c
+++ src/ovl/st11/npcs_and_shooters.c
@@ -1551,6 +1551,8 @@
 void Stg_launch_from_third_point(StgRec *rec) {
     StgFx *fx = (StgFx *)func_80031618();

+    SVECTOR *point;
+
     if (fx != NULL) {
         fx->kind = 5;
         fx->f2 = 0x80;
@@ -1566,10 +1568,11 @@
         *(u32 *)((u8 *)rec + 0x08) = 0; /* PS1-layout: clear the words at 0x08 and 0x0C */
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
         Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        point = &rec->f180[2];
+        rec->f1C = (u32)(s32)point->vx << 16;
+        rec->f24 = (u32)(s32)point->vz << 16;
+        rec->f20 = (u32)(s32)point->vy << 16;
+        func_8002FEA4(&rec->f00, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
     }
```

### shared-third-point

Retain the genuine source vector across both possible uses, including the optional allocator-success branch.

Normal 6/50, 260/260 B.

```diff
--- src/ovl/st11/npcs_and_shooters.c
+++ src/ovl/st11/npcs_and_shooters.c
@@ -1551,11 +1551,13 @@
 void Stg_launch_from_third_point(StgRec *rec) {
     StgFx *fx = (StgFx *)func_80031618();

+    SVECTOR *point = &rec->f180[2];
+
     if (fx != NULL) {
         fx->kind = 5;
         fx->f2 = 0x80;
         fx->f3 = 0x40;
-        Stg_copy_position(&fx->f38, &rec->f180[2]);
+        Stg_copy_position(&fx->f38, point);
         Stage_pickup_drop_first(rec, &rec->f180);
     }
     if (rec->f03 == 0) {
@@ -1565,10 +1567,10 @@
         rec->f04 = 1;
         *(u32 *)((u8 *)rec + 0x08) = 0; /* PS1-layout: clear the words at 0x08 and 0x0C */
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        Stg_copy_position(&rec->pos, point);
+        rec->f1C = (u32)(s32)point->vx << 16;
+        rec->f24 = (u32)(s32)point->vz << 16;
+        rec->f20 = (u32)(s32)point->vy << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
```

## Stg_launch_from_third_point (st10/npcs_and_shooters)

### coordinate-halfword-sequence

Bind the real third vector after the copy. Emit the three coordinate loads and fixed stores in the scheduling order X/Z/Y.

Normal 7/55, 260/260 B.

```diff
--- src/ovl/st10/npcs_and_shooters.c
+++ src/ovl/st10/npcs_and_shooters.c
@@ -1591,6 +1591,8 @@
 void Stg_launch_from_third_point(StgRec *rec) {
     StgFx *fx = (StgFx *)func_80031618();

+    SVECTOR *point;
+
     if (fx != NULL) {
         fx->kind = 5;
         fx->f2 = 0x80;
@@ -1606,9 +1608,10 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        point = &rec->f180[2];
+        rec->f1C = (u32)(s32)point->vx << 16;
+        rec->f24 = (u32)(s32)point->vz << 16;
+        rec->f20 = (u32)(s32)point->vy << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
```

### launch-record-first-byte

Pass the address of the actual leading flag byte to the byte-pointer velocity helper, so its argument need not be the record pointer pseudo.

Normal 7/35, 260/260 B.

```diff
--- src/ovl/st10/npcs_and_shooters.c
+++ src/ovl/st10/npcs_and_shooters.c
@@ -1609,7 +1609,7 @@
         rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
         rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
         rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        func_8002FEA4(&rec->f00, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
     }
```

### position-stores-first-byte

X/Z/Y coordinate stores from the distinct vector local, with the launch call receiving the leading byte member.

Normal 7/55, 260/260 B.

```diff
--- src/ovl/st10/npcs_and_shooters.c
+++ src/ovl/st10/npcs_and_shooters.c
@@ -1591,6 +1591,8 @@
 void Stg_launch_from_third_point(StgRec *rec) {
     StgFx *fx = (StgFx *)func_80031618();

+    SVECTOR *point;
+
     if (fx != NULL) {
         fx->kind = 5;
         fx->f2 = 0x80;
@@ -1606,10 +1608,11 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        point = &rec->f180[2];
+        rec->f1C = (u32)(s32)point->vx << 16;
+        rec->f24 = (u32)(s32)point->vz << 16;
+        rec->f20 = (u32)(s32)point->vy << 16;
+        func_8002FEA4(&rec->f00, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
     }
```

### shared-third-point

Retain the genuine source vector across both possible uses, including the optional allocator-success branch.

Normal 7/55, 260/260 B.

```diff
--- src/ovl/st10/npcs_and_shooters.c
+++ src/ovl/st10/npcs_and_shooters.c
@@ -1591,11 +1591,13 @@
 void Stg_launch_from_third_point(StgRec *rec) {
     StgFx *fx = (StgFx *)func_80031618();

+    SVECTOR *point = &rec->f180[2];
+
     if (fx != NULL) {
         fx->kind = 5;
         fx->f2 = 0x80;
         fx->f3 = 0x40;
-        Stg_copy_position(&fx->f38, &rec->f180[2]);
+        Stg_copy_position(&fx->f38, point);
         Stg_effect_bind_pos(rec, &rec->f180);
     }
     if (rec->f03 == 0) {
@@ -1605,10 +1607,10 @@
         rec->f04 = 1;
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        Stg_copy_position(&rec->pos, point);
+        rec->f1C = (u32)(s32)point->vx << 16;
+        rec->f24 = (u32)(s32)point->vz << 16;
+        rec->f20 = (u32)(s32)point->vy << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
```

## Stg_colour_fade_step (st1a/boss_and_shots)

### interleaved-channel-assignments-c89

Compute each argument by adding its old-colour contribution to an initialized destination weight before dividing it.

Normal 62/2129, 508/436 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3248,13 +3248,23 @@
     StgFade *fade = (StgFade *)rec; /* PS1-layout: the fade view of the record */
     s32 step = fade->step;
     s32 left;
+    struct { s32 x, y, z, w; } blend;

     if (fade->steps != 0) {
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        blend.x = fade->to.x * left;
+        blend.x += fade->from.x * step;
+        blend.x /= fade->steps;
+        blend.y = fade->to.y * left;
+        blend.y += fade->from.y * step;
+        blend.y /= fade->steps;
+        blend.z = fade->to.z * left;
+        blend.z += fade->from.z * step;
+        blend.z /= fade->steps;
+        blend.w = fade->to.w * left;
+        blend.w += fade->from.w * step;
+        blend.w /= fade->steps;
+        Fog_set_far_color_and_near(blend.x, blend.y, blend.z, blend.w);
         fade->step++;
         if (fade->steps < fade->step) {
             func_800318D8((u8 *)fade);
```

### separate-channel-aggregate-c89

Compute into the four named members of a result aggregate to change the interference between the argument values and product.

Normal 42/1169, 460/436 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3248,13 +3248,15 @@
     StgFade *fade = (StgFade *)rec; /* PS1-layout: the fade view of the record */
     s32 step = fade->step;
     s32 left;
+    struct { s32 x, y, z, w; } blend;

     if (fade->steps != 0) {
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        blend.x = (fade->to.x * left + fade->from.x * step) / fade->steps;
+        blend.y = (fade->to.y * left + fade->from.y * step) / fade->steps;
+        blend.z = (fade->to.z * left + fade->from.z * step) / fade->steps;
+        blend.w = (fade->to.w * left + fade->from.w * step) / fade->steps;
+        Fog_set_far_color_and_near(blend.x, blend.y, blend.z, blend.w);
         fade->step++;
         if (fade->steps < fade->step) {
             func_800318D8((u8 *)fade);
```

### weight-before-component

Exchange the second product operands, leaving its endpoint outside the weight expression.

Normal 12/80, 436/436 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3251,10 +3251,10 @@

     if (fade->steps != 0) {
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        Fog_set_far_color_and_near((fade->to.x * left + step * fade->from.x) / fade->steps,
+                       (fade->to.y * left + step * fade->from.y) / fade->steps,
+                       (fade->to.z * left + step * fade->from.z) / fade->steps,
+                       (fade->to.w * left + step * fade->from.w) / fade->steps);
         fade->step++;
         if (fade->steps < fade->step) {
             func_800318D8((u8 *)fade);
```

### widen-product-before-add

Express the second product as a signed full product and narrow it before the addition to expose its own LO result.

Normal 8/40, 436/436 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3251,10 +3251,10 @@

     if (fade->steps != 0) {
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        Fog_set_far_color_and_near((fade->to.x * left + (s32)((long long)fade->from.x * step)) / fade->steps,
+                       (fade->to.y * left + (s32)((long long)fade->from.y * step)) / fade->steps,
+                       (fade->to.z * left + (s32)((long long)fade->from.z * step)) / fade->steps,
+                       (fade->to.w * left + (s32)((long long)fade->from.w * step)) / fade->steps);
         fade->step++;
         if (fade->steps < fade->step) {
             func_800318D8((u8 *)fade);
```

## Stg_colour_fade_step_alt (st1a/boss_and_shots)

### interleaved-channel-assignments-c89

Compute each argument by adding its old-colour contribution to an initialized destination weight before dividing it.

Normal 62/2129, 508/436 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3273,13 +3273,23 @@
     StgFade *fade = (StgFade *)rec; /* PS1-layout: the fade view of the record */
     s32 step = fade->step;
     s32 left;
+    struct { s32 x, y, z, w; } blend;

     if (fade->steps != 0) {
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        blend.x = fade->to.x * left;
+        blend.x += fade->from.x * step;
+        blend.x /= fade->steps;
+        blend.y = fade->to.y * left;
+        blend.y += fade->from.y * step;
+        blend.y /= fade->steps;
+        blend.z = fade->to.z * left;
+        blend.z += fade->from.z * step;
+        blend.z /= fade->steps;
+        blend.w = fade->to.w * left;
+        blend.w += fade->from.w * step;
+        blend.w /= fade->steps;
+        Fog_set_far_color_and_near(blend.x, blend.y, blend.z, blend.w);
         fade->step++;
         if (fade->steps < fade->step) {
             func_800318D8((u8 *)fade);
```

### separate-channel-aggregate-c89

Compute into the four named members of a result aggregate to change the interference between the argument values and product.

Normal 42/1169, 460/436 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3273,13 +3273,15 @@
     StgFade *fade = (StgFade *)rec; /* PS1-layout: the fade view of the record */
     s32 step = fade->step;
     s32 left;
+    struct { s32 x, y, z, w; } blend;

     if (fade->steps != 0) {
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        blend.x = (fade->to.x * left + fade->from.x * step) / fade->steps;
+        blend.y = (fade->to.y * left + fade->from.y * step) / fade->steps;
+        blend.z = (fade->to.z * left + fade->from.z * step) / fade->steps;
+        blend.w = (fade->to.w * left + fade->from.w * step) / fade->steps;
+        Fog_set_far_color_and_near(blend.x, blend.y, blend.z, blend.w);
         fade->step++;
         if (fade->steps < fade->step) {
             func_800318D8((u8 *)fade);
```

### weight-before-component

Exchange the second product operands, leaving its endpoint outside the weight expression.

Normal 12/80, 436/436 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3276,10 +3276,10 @@

     if (fade->steps != 0) {
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        Fog_set_far_color_and_near((fade->to.x * left + step * fade->from.x) / fade->steps,
+                       (fade->to.y * left + step * fade->from.y) / fade->steps,
+                       (fade->to.z * left + step * fade->from.z) / fade->steps,
+                       (fade->to.w * left + step * fade->from.w) / fade->steps);
         fade->step++;
         if (fade->steps < fade->step) {
             func_800318D8((u8 *)fade);
```

### widen-product-before-add

Express the second product as a signed full product and narrow it before the addition to expose its own LO result.

Normal 8/40, 436/436 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3276,10 +3276,10 @@

     if (fade->steps != 0) {
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        Fog_set_far_color_and_near((fade->to.x * left + (s32)((long long)fade->from.x * step)) / fade->steps,
+                       (fade->to.y * left + (s32)((long long)fade->from.y * step)) / fade->steps,
+                       (fade->to.z * left + (s32)((long long)fade->from.z * step)) / fade->steps,
+                       (fade->to.w * left + (s32)((long long)fade->from.w * step)) / fade->steps);
         fade->step++;
         if (fade->steps < fade->step) {
             func_800318D8((u8 *)fade);
```

## Stg_track_player_pitch (st10/npcs_and_shooters)

### exclusive-angle-halves

Express the mutually exclusive angle halves as a single decision before the calls. This shortens both local lifetimes beyond the step call.

Normal 76/3114, 400/456 B.

```diff
--- src/ovl/st10/npcs_and_shooters.c
+++ src/ovl/st10/npcs_and_shooters.c
@@ -1644,8 +1644,7 @@
                 } else {
                     Stg_step_angle_toward(r, first, second);
                 }
-            }
-            if (first >= 0x800 && first < 0xfff) {
+            } else if (first < 0xfff) {
                 if (second < 0x800) {
                     Stg_step_angle_away(r, first, second);
                 } else {
@@ -1664,8 +1663,7 @@
             } else {
                 Stg_retarget_angle_toward(r, first, second);
             }
-        }
-        if (first >= 0x800 && first < 0xfff) {
+        } else if (first < 0xfff) {
             if (second < 0x800) {
                 Stg_retarget_angle_away(r, first, second);
             } else {
```

### half-turn-bit-and-sentinel

Test the half-turn bit separately from the 0xfff sentinel on all already-masked angles.

Normal 61/4695, 508/456 B.

```diff
--- src/ovl/st10/npcs_and_shooters.c
+++ src/ovl/st10/npcs_and_shooters.c
@@ -1639,13 +1639,13 @@
             first = r->f368 & 0xfff;
             second = r->f328 & 0xfff;
             if (first < 0x800) {
-                if (second >= 0x800 && second < 0xfff) {
+                if ((second & 0x800) && second != 0xfff) {
                     Stg_step_angle_away(r, first, second);
                 } else {
                     Stg_step_angle_toward(r, first, second);
                 }
             }
-            if (first >= 0x800 && first < 0xfff) {
+            if ((first & 0x800) && first != 0xfff) {
                 if (second < 0x800) {
                     Stg_step_angle_away(r, first, second);
                 } else {
@@ -1659,13 +1659,13 @@
         second = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
         r->f328 = second;
         if (first < 0x800) {
-            if (second >= 0x800 && second < 0xfff) {
+            if ((second & 0x800) && second != 0xfff) {
                 Stg_retarget_angle_away(r, first, second);
             } else {
                 Stg_retarget_angle_toward(r, first, second);
             }
         }
-        if (first >= 0x800 && first < 0xfff) {
+        if ((first & 0x800) && first != 0xfff) {
             if (second < 0x800) {
                 Stg_retarget_angle_away(r, first, second);
             } else {
```

### unsigned-half-window

Select the high angular interval by its unsigned distance from 0x800. The sentinel 0xfff remains excluded.

Normal 19/120, 456/456 B.

```diff
--- src/ovl/st10/npcs_and_shooters.c
+++ src/ovl/st10/npcs_and_shooters.c
@@ -1639,13 +1639,13 @@
             first = r->f368 & 0xfff;
             second = r->f328 & 0xfff;
             if (first < 0x800) {
-                if (second >= 0x800 && second < 0xfff) {
+                if ((u32)(second - 0x800) < 0x7ffu) {
                     Stg_step_angle_away(r, first, second);
                 } else {
                     Stg_step_angle_toward(r, first, second);
                 }
             }
-            if (first >= 0x800 && first < 0xfff) {
+            if ((u32)(first - 0x800) < 0x7ffu) {
                 if (second < 0x800) {
                     Stg_step_angle_away(r, first, second);
                 } else {
@@ -1659,13 +1659,13 @@
         second = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
         r->f328 = second;
         if (first < 0x800) {
-            if (second >= 0x800 && second < 0xfff) {
+            if ((u32)(second - 0x800) < 0x7ffu) {
                 Stg_retarget_angle_away(r, first, second);
             } else {
                 Stg_retarget_angle_toward(r, first, second);
             }
         }
-        if (first >= 0x800 && first < 0xfff) {
+        if ((u32)(first - 0x800) < 0x7ffu) {
             if (second < 0x800) {
                 Stg_retarget_angle_away(r, first, second);
             } else {
```

## Stg_player_in_box (st1a/terminal_messages)

### byte-cell-and-delta

The signed 16-bit position divided by 512 has range -64..63. Narrow that cell, then subtract the origin.

Normal 15/320, 104/104 B.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -274,10 +274,15 @@
  * (b[0] for x, b[1] for z), taken as 16 bits, is below the extent (b[2] for x, b[3] for z). The z test runs only when the x test passes; returns 1 for inside, else 0; arg0 is not used. */
 #ifdef NON_MATCHING
 s32 Stg_player_in_box(StgRec *rec, StgBlob4 *rect) {
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
-    }
-    return 0;
+    s8 cell;
+    s32 inside = 0;
+
+    cell = D_800B51C4[0] >> 9;
+    if ((u16)(cell - (s8)rect->b[0]) < rect->b[2]) {
+        cell = D_800B51C8[0] >> 9;
+        inside = (u16)(cell - (s8)rect->b[1]) < rect->b[3];
+    }
+    return inside;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/terminal_messages", Stg_player_in_box);
```

### halfword-cell-and-delta

Model the cell itself as a halfword, then narrow the subtraction at the comparison.

Normal 24/770, 104/104 B.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -274,10 +274,15 @@
  * (b[0] for x, b[1] for z), taken as 16 bits, is below the extent (b[2] for x, b[3] for z). The z test runs only when the x test passes; returns 1 for inside, else 0; arg0 is not used. */
 #ifdef NON_MATCHING
 s32 Stg_player_in_box(StgRec *rec, StgBlob4 *rect) {
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
-    }
-    return 0;
+    s16 cell;
+    s32 inside = 0;
+
+    cell = D_800B51C4[0] >> 9;
+    if ((u16)(cell - (s8)rect->b[0]) < rect->b[2]) {
+        cell = D_800B51C8[0] >> 9;
+        inside = (u16)(cell - (s8)rect->b[1]) < rect->b[3];
+    }
+    return inside;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/terminal_messages", Stg_player_in_box);
```

### separate-cell-and-delta

Hold each cell in a signed scalar and narrow its displacement only on return from the inline axis test.

Normal 16/320, 104/104 B.

```diff
--- src/ovl/st1a/terminal_messages.c
+++ src/ovl/st1a/terminal_messages.c
@@ -274,10 +274,15 @@
  * (b[0] for x, b[1] for z), taken as 16 bits, is below the extent (b[2] for x, b[3] for z). The z test runs only when the x test passes; returns 1 for inside, else 0; arg0 is not used. */
 #ifdef NON_MATCHING
 s32 Stg_player_in_box(StgRec *rec, StgBlob4 *rect) {
-    if ((u16)((D_800B51C4[0] >> 9) - (s8)rect->b[0]) < rect->b[2]) {
-        return (u16)((D_800B51C8[0] >> 9) - (s8)rect->b[1]) < rect->b[3];
-    }
-    return 0;
+    s32 cell;
+    s32 inside = 0;
+
+    cell = D_800B51C4[0] >> 9;
+    if ((u16)(cell - (s8)rect->b[0]) < rect->b[2]) {
+        cell = D_800B51C8[0] >> 9;
+        inside = (u16)(cell - (s8)rect->b[1]) < rect->b[3];
+    }
+    return inside;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/terminal_messages", Stg_player_in_box);
```

## St1a_step_spinning_fade (st1a/boss_and_shots)

### phase-store-between-decay-and-cap

Write the independent animation phase between the size store and cap, to reproduce the observed store/reload boundary.

Normal 31/1458, 292/300 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2688,10 +2688,10 @@
     if (--rec->state == 0) {
         func_800318D8((u8 *)rec);
     }
+    rec->f6E -= 0x200;
     rec->f09++;
-    rec->f6E -= 0x200;
+    if (rec->f6E > 0x1000) rec->f6E = 0x1000;
     if (rec->f6E < 0) rec->f6E = 0;
-    else if (rec->f6E > 0x1000) rec->f6E = 0x1000;
     draw->transform.words[0] = 0x200;
     draw->transform.words[1] = 0;
     draw->transform.words[2] = 0x200;
```

### rebuild-draw-after-cap

Bind the draw-record pointer after both cap tests, when the matrix is first assigned.

Normal 28/1808, 292/300 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2681,7 +2681,7 @@
  * Shrinks and clamps the signed size, updates depth for mode zero, and scales.
  * Packs the size reloaded after the matrix calls into the draw color. */
 void St1a_step_spinning_fade(StgRec *rec) {
-    St1aSpinDraw *draw = (St1aSpinDraw *)((u8 *)rec + 0x88); /* PS1-layout */
+    St1aSpinDraw *draw; /* PS1-layout */
     VECTOR scale;
     u32 shade;

@@ -2690,8 +2690,9 @@
     }
     rec->f09++;
     rec->f6E -= 0x200;
+    if (rec->f6E > 0x1000) rec->f6E = 0x1000;
     if (rec->f6E < 0) rec->f6E = 0;
-    else if (rec->f6E > 0x1000) rec->f6E = 0x1000;
+    draw = (St1aSpinDraw *)((u8 *)rec + 0x88);
     draw->transform.words[0] = 0x200;
     draw->transform.words[1] = 0;
     draw->transform.words[2] = 0x200;
```

### signed-decay-before-shade

Represent the signed shift as a signed local; convert to unsigned only when packing each color channel.

Normal 28/1808, 292/300 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2683,15 +2683,15 @@
 void St1a_step_spinning_fade(StgRec *rec) {
     St1aSpinDraw *draw = (St1aSpinDraw *)((u8 *)rec + 0x88); /* PS1-layout */
     VECTOR scale;
-    u32 shade;
+    s32 shade;

     if (--rec->state == 0) {
         func_800318D8((u8 *)rec);
     }
     rec->f09++;
     rec->f6E -= 0x200;
+    if (rec->f6E > 0x1000) rec->f6E = 0x1000;
     if (rec->f6E < 0) rec->f6E = 0;
-    else if (rec->f6E > 0x1000) rec->f6E = 0x1000;
     draw->transform.words[0] = 0x200;
     draw->transform.words[1] = 0;
     draw->transform.words[2] = 0x200;
@@ -2703,7 +2703,7 @@
     if (rec->f03 == 0) draw->depth -= 0x80;
     ScaleMatrix(&draw->transform.matrix, &scale);
     shade = (s32)rec->f6E >> 5;
-    draw->color = 0x02000000 | shade | (shade << 8) | (shade << 16);
+    draw->color = 0x02000000 | shade | ((u32)shade << 8) | ((u32)shade << 16);
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/boss_and_shots", St1a_step_spinning_fade);
```

## St17_init_random_drift_motion (st17/point_actors_shots)

### bounded-ten-bit

Measure the separate mode-two random sample with s16 storage and the explicit source r & 1023.

Normal 6/320, 664/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r & 1023;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3018,29 +3020,29 @@
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
         *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
```

### byte-for-first-modes

The common translation modes need only four random bits. Give them a byte local and preserve the full random sample for mode two.

Normal 41/1580, 672/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u8 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,15 +2998,16 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
         if (rec->f0C == 0) {
-            slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
-            rec->f44 = -0x50 - (s32)((r >> 2) & 3);
+            slot->fA = rec->pos.x - ((sample & 0xF) + 0x1900);
+            rec->f44 = -0x50 - (s32)((sample >> 2) & 3);
         } else {
-            slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
-            rec->f44 = ((r >> 2) & 3) + 0x50;
+            slot->fA = rec->pos.x + ((sample & 0xF) + 0x1900);
+            rec->f44 = ((sample >> 2) & 3) + 0x50;
         }
         rec->f46 = 0;
         rec->f48 = 0;
```

### case-local-low-nibble

Name the four-bit displacement inside each mode so the entire random sample stays available separately for later velocity and slot components.

Normal 33/675, 664/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -3000,11 +3000,13 @@
     switch (rec->f03) {
     case 0:
     case 1:
+    {
+        u32 displacement = r & 15;
         if (rec->f0C == 0) {
-            slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
+            slot->fA = rec->pos.x - (displacement + 0x1900);
             rec->f44 = -0x50 - (s32)((r >> 2) & 3);
         } else {
-            slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
+            slot->fA = rec->pos.x + (displacement + 0x1900);
             rec->f44 = ((r >> 2) & 3) + 0x50;
         }
         rec->f46 = 0;
@@ -3014,6 +3016,7 @@
         *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
         *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
         break;
+    }
     case 2:
         switch (rec->f0C) {
         case 0:
```

### halfword-for-first-modes

Use the narrowed sample for the common translation modes only. Keep mode two on the full result.

Normal 4/25, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,15 +2998,16 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
         if (rec->f0C == 0) {
-            slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
-            rec->f44 = -0x50 - (s32)((r >> 2) & 3);
+            slot->fA = rec->pos.x - ((sample & 0xF) + 0x1900);
+            rec->f44 = -0x50 - (s32)((sample >> 2) & 3);
         } else {
-            slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
-            rec->f44 = ((r >> 2) & 3) + 0x50;
+            slot->fA = rec->pos.x + ((sample & 0xF) + 0x1900);
+            rec->f44 = ((sample >> 2) & 3) + 0x50;
         }
         rec->f46 = 0;
         rec->f48 = 0;
```

### halfword-for-mode-two

Retain the untruncated result for mode 0/1. Give mode two its own halfword sample for its independently masked offset, vertical speed and phase.

Normal 3/15, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3018,29 +3020,29 @@
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
         *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
```

### mode-sample-from-direct-return

Keep the actual signed return type at the boundary; use its unsigned low bits in modes zero and one and its signed halfword in mode two.

Normal 0/0, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,8 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s16 sample;
+    s32 draw;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2996,7 +2998,8 @@
     slot->f1 = 0;
     slot->f4 = 0;
     slot->f6 = 0;
-    r = rand();
+    sample = draw = rand();
+    r = draw;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3014,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### mode-two-shifted-sample

Use a distinct high-bit stream for the vertical velocity and remaining slot displacement in mode two.

Normal 21/490, 660/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -3014,7 +3014,8 @@
         *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
         *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
         break;
-    case 2:
+    case 2: {
+        u32 upper = r >> 3;
         switch (rec->f0C) {
         case 0:
         case 7:
@@ -3034,18 +3035,19 @@
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)(upper & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = (upper & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (upper >> 3) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
         *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
         *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
         break;
+    }
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
     *(u16 *)&rec->f98 = 0x40;
```

### negate-speed-magnitude

Form a positive speed magnitude from the base speed and random jitter before negating it.

Normal 17/1445, 660/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -(0x20 + (sample & 0xF));
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -(0x10 + (sample & 7));
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -(0x20 + ((sample >> 3) & 0xF));
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### owned-full-sample

Give the size and motion words declared members adjacent to the existing sprite prefix. Test the mode-two s32 sample from r.

Normal 86/2107, 684/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2983,10 +2983,22 @@
 #endif

 #ifdef NON_MATCHING
+/* The drift initializer writes sprite coordinates, two shape bytes, a halfword at
+ * +0x98 and four aligned motion words. The sprite prefix is shared with its step. */
+typedef struct {
+    StgEffectMotionRec effect;
+    s16 size;
+    u8 pad09A[0xBC - 0x9A];
+    s32 motion[4];
+} St17DriftMotion;
+PS1_LAYOUT(St17DriftMotion, 0xCC);
+
 /* Starts one effect: marks the record, copies its position block, clears the slot and seeds it and the record's velocity from one rand()
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s32 sample;
+    St17DriftMotion *drift = (St17DriftMotion *)rec;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +3009,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3024,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        drift->effect.shape_u = D_8011C210[0];
+        drift->effect.shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        drift->effect.shape_u = D_8011C21C[0];
+        drift->effect.shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
-    rec->fC4 = 0;
-    rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    drift->size = 0x40;
+    drift->motion[3] = 0;
+    drift->motion[2] = 0;
+    drift->motion[1] = 0;
+    drift->motion[0] = 0;
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    drift->effect.effect_x = rec->pos.x;
+    drift->effect.effect_y = rec->pos.y;
+    drift->effect.effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### owned-half-ten-bit

Give the size and motion words declared members adjacent to the existing sprite prefix. Test the mode-two s16 sample from r & 1023.

Normal 83/1897, 684/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2983,10 +2983,22 @@
 #endif

 #ifdef NON_MATCHING
+/* The drift initializer writes sprite coordinates, two shape bytes, a halfword at
+ * +0x98 and four aligned motion words. The sprite prefix is shared with its step. */
+typedef struct {
+    StgEffectMotionRec effect;
+    s16 size;
+    u8 pad09A[0xBC - 0x9A];
+    s32 motion[4];
+} St17DriftMotion;
+PS1_LAYOUT(St17DriftMotion, 0xCC);
+
 /* Starts one effect: marks the record, copies its position block, clears the slot and seeds it and the record's velocity from one rand()
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s16 sample;
+    St17DriftMotion *drift = (St17DriftMotion *)rec;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +3009,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r & 1023;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3024,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        drift->effect.shape_u = D_8011C210[0];
+        drift->effect.shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        drift->effect.shape_u = D_8011C21C[0];
+        drift->effect.shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
-    rec->fC4 = 0;
-    rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    drift->size = 0x40;
+    drift->motion[3] = 0;
+    drift->motion[2] = 0;
+    drift->motion[1] = 0;
+    drift->motion[0] = 0;
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    drift->effect.effect_x = rec->pos.x;
+    drift->effect.effect_y = rec->pos.y;
+    drift->effect.effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### owned-signed-half

Give the size and motion words declared members adjacent to the existing sprite prefix. Test the mode-two s16 sample from r.

Normal 83/1607, 688/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2983,10 +2983,22 @@
 #endif

 #ifdef NON_MATCHING
+/* The drift initializer writes sprite coordinates, two shape bytes, a halfword at
+ * +0x98 and four aligned motion words. The sprite prefix is shared with its step. */
+typedef struct {
+    StgEffectMotionRec effect;
+    s16 size;
+    u8 pad09A[0xBC - 0x9A];
+    s32 motion[4];
+} St17DriftMotion;
+PS1_LAYOUT(St17DriftMotion, 0xCC);
+
 /* Starts one effect: marks the record, copies its position block, clears the slot and seeds it and the record's velocity from one rand()
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s16 sample;
+    St17DriftMotion *drift = (St17DriftMotion *)rec;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +3009,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3024,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        drift->effect.shape_u = D_8011C210[0];
+        drift->effect.shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        drift->effect.shape_u = D_8011C21C[0];
+        drift->effect.shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
-    rec->fC4 = 0;
-    rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    drift->size = 0x40;
+    drift->motion[3] = 0;
+    drift->motion[2] = 0;
+    drift->motion[1] = 0;
+    drift->motion[0] = 0;
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    drift->effect.effect_x = rec->pos.x;
+    drift->effect.effect_y = rec->pos.y;
+    drift->effect.effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### owned-ten-bit

Give the size and motion words declared members adjacent to the existing sprite prefix. Test the mode-two u32 sample from r & 1023.

Normal 83/1897, 684/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2983,10 +2983,22 @@
 #endif

 #ifdef NON_MATCHING
+/* The drift initializer writes sprite coordinates, two shape bytes, a halfword at
+ * +0x98 and four aligned motion words. The sprite prefix is shared with its step. */
+typedef struct {
+    StgEffectMotionRec effect;
+    s16 size;
+    u8 pad09A[0xBC - 0x9A];
+    s32 motion[4];
+} St17DriftMotion;
+PS1_LAYOUT(St17DriftMotion, 0xCC);
+
 /* Starts one effect: marks the record, copies its position block, clears the slot and seeds it and the record's velocity from one rand()
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u32 sample;
+    St17DriftMotion *drift = (St17DriftMotion *)rec;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +3009,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r & 1023;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3024,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        drift->effect.shape_u = D_8011C210[0];
+        drift->effect.shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        drift->effect.shape_u = D_8011C21C[0];
+        drift->effect.shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
-    rec->fC4 = 0;
-    rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    drift->size = 0x40;
+    drift->motion[3] = 0;
+    drift->motion[2] = 0;
+    drift->motion[1] = 0;
+    drift->motion[0] = 0;
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    drift->effect.effect_x = rec->pos.x;
+    drift->effect.effect_y = rec->pos.y;
+    drift->effect.effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### signed-half-speed-magnitude

Use a separate s16 speed magnitude at each negative assignment. Test whether the unsigned RNG copy can coexist with signed velocity arithmetic.

Normal 17/1445, 660/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,60 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
-    case 2:
+    case 2: {
+        s16 speed;
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            speed = 0x20 + (sample & 0xF);
+            rec->f4C = -speed;
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            speed = 0x10 + (sample & 7);
+            rec->f4C = -speed;
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            speed = 0x20 + ((sample >> 3) & 0xF);
+            rec->f4E = -speed;
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
+    }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### signed-half-unsigned-shifts

Keep the actual signed return type at the boundary; use its unsigned low bits in modes zero and one and its signed halfword in mode two.

Normal 0/0, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = (s32)r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)(((u32)(s32)sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = (((u32)(s32)sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = ((u32)(s32)sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### signed-halfword-for-mode-two

The original uses separate full and narrow samples in the two branches. Sign-extend the mode-two sample before applying its small unsigned masks.

Normal 0/0, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3018,29 +3020,29 @@
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
         *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
```

### signed-int-for-first-modes

Use a signed displacement sample in the common modes and keep the unsigned bits for the drift mode.

Normal 35/1315, 672/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s32 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,15 +2998,16 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
         if (rec->f0C == 0) {
-            slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
-            rec->f44 = -0x50 - (s32)((r >> 2) & 3);
+            slot->fA = rec->pos.x - ((sample & 0xF) + 0x1900);
+            rec->f44 = -0x50 - (s32)((sample >> 2) & 3);
         } else {
-            slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
-            rec->f44 = ((r >> 2) & 3) + 0x50;
+            slot->fA = rec->pos.x + ((sample & 0xF) + 0x1900);
+            rec->f44 = ((sample >> 2) & 3) + 0x50;
         }
         rec->f46 = 0;
         rec->f48 = 0;
```

### signed-mask-operands

Read the mode sample as a signed speed in the masked expressions. The PRNG output always fits the signed halfword.

Normal 0/0, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - ((s16)sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - ((s16)sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (((s16)sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### signed-rand-and-mode-bits

Keep the actual signed return type at the boundary; use its unsigned low bits in modes zero and one and its signed halfword in mode two.

Normal 35/765, 676/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,7 +2987,8 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
-    u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */
+    s16 sample;
+    s32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
     ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
@@ -2997,69 +2998,70 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
         if (rec->f0C == 0) {
             slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
-            rec->f44 = -0x50 - (s32)((r >> 2) & 3);
+            rec->f44 = -0x50 - (s32)(((u32)r >> 2) & 3);
         } else {
             slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
-            rec->f44 = ((r >> 2) & 3) + 0x50;
+            rec->f44 = (((u32)r >> 2) & 3) + 0x50;
         }
         rec->f46 = 0;
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### signed-rand-and-two-samples

Keep the actual signed return type at the boundary; use its unsigned low bits in modes zero and one and its signed halfword in mode two.

Normal 27/325, 676/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,8 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s16 sample;
+    s32 draw;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2996,7 +2998,9 @@
     slot->f1 = 0;
     slot->f4 = 0;
     slot->f6 = 0;
-    r = rand();
+    draw = rand();
+    r = draw;
+    sample = draw;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3015,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### signed-return-unsigned-copy

Separate the signed return or velocity arithmetic from the unsigned bit shifts in mode two.

Normal 38/780, 676/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,7 +2987,8 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
-    u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */
+    u16 sample;
+    s32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
     ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
@@ -2997,69 +2998,70 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
         if (rec->f0C == 0) {
             slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
-            rec->f44 = -0x50 - (s32)((r >> 2) & 3);
+            rec->f44 = -0x50 - (s32)(((u32)r >> 2) & 3);
         } else {
             slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
-            rec->f44 = ((r >> 2) & 3) + 0x50;
+            rec->f44 = (((u32)r >> 2) & 3) + 0x50;
         }
         rec->f46 = 0;
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### signed-word-magnitude

Use a separate s32 speed magnitude at each negative assignment. Test whether the unsigned RNG copy can coexist with signed velocity arithmetic.

Normal 17/1445, 660/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,60 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
-    case 2:
+    case 2: {
+        s32 speed;
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            speed = 0x20 + (sample & 0xF);
+            rec->f4C = -speed;
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            speed = 0x10 + (sample & 7);
+            rec->f4C = -speed;
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            speed = 0x20 + ((sample >> 3) & 0xF);
+            rec->f4E = -speed;
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
+    }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### split-stores-masked-word

Use named partial-word and constant lane stores at +0x98, +0xBC, +0xC8 and the existing sprite fields. Compare a s32 mode-two result.

Normal 3/600, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s32 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r & 0x7fff;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### split-stores-signed-sample

Use named partial-word and constant lane stores at +0x98, +0xBC, +0xC8 and the existing sprite fields. Compare a s16 mode-two result.

Normal 0/0, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### split-stores-unsigned-sample

Use named partial-word and constant lane stores at +0x98, +0xBC, +0xC8 and the existing sprite fields. Compare a u16 mode-two result.

Normal 3/15, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### split-stores-word-sample

Use named partial-word and constant lane stores at +0x98, +0xBC, +0xC8 and the existing sprite fields. Compare a s32 mode-two result.

Normal 25/610, 664/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s32 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### subtract-first-jitter

Subtract the signed bounded jitter from zero, then subtract the mode base speed.

Normal 17/1445, 660/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -((sample & 0xF)) - 0x20;
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -((sample & 7)) - 0x10;
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -(((sample >> 3) & 0xF)) - 0x20;
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### unpack-displacement-on-mode

Keep the packed random bits in their actual 16-bit unsigned domain for the common mode dispatch. Only the low ten bits are consumed.

Normal 6/30, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,7 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
-    u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */
+    u16 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
     ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
```

### unsigned-positive-sample

Measure the separate mode-two random sample with u16 storage and the explicit source r & 0x7fff.

Normal 4/215, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r & 0x7fff;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3018,29 +3020,29 @@
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
         *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
```

### unsigned-speed-magnitudes

Compute negative velocities in unsigned word arithmetic, then assign the result to a PS1 velocity lane.

Normal 3/15, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = 0u - 0x20u - (u32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = 0u - 0x10u - (u32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = 0u - 0x20u - (u32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### unsigned-word-magnitude

Use a separate u32 speed magnitude at each negative assignment. Test whether the unsigned RNG copy can coexist with signed velocity arithmetic.

Normal 17/1445, 660/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u16 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,60 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
-    case 2:
+    case 2: {
+        u32 speed;
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            speed = 0x20 + (sample & 0xF);
+            rec->f4C = -speed;
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            speed = 0x10 + (sample & 7);
+            rec->f4C = -speed;
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            speed = 0x20 + ((sample >> 3) & 0xF);
+            rec->f4E = -speed;
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
+    }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### wide-positive-sample

Measure the separate mode-two random sample with s32 storage and the explicit source r & 0x7fff.

Normal 3/600, 668/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s32 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r & 0x7fff;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3018,29 +3020,29 @@
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
         *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
```

### wide-signed-copy

Measure the separate mode-two random sample with s32 storage and the explicit source r.

Normal 25/610, 664/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s32 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3018,29 +3020,29 @@
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
         *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
```

### wide-ten-bit

Measure the separate mode-two random sample with u32 storage and the explicit source r & 1023.

Normal 6/320, 664/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u32 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r & 1023;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3018,29 +3020,29 @@
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
         *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
```

### wide-unsigned-copy

Measure the separate mode-two random sample with u32 storage and the explicit source r.

Normal 23/210, 664/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    u32 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3018,29 +3020,29 @@
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)((sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = ((sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = (sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
         *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
```

### word-mode-two-masked-shifts

Separate the signed return or velocity arithmetic from the unsigned bit shifts in mode two.

Normal 26/415, 664/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s32 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)(((sample & 1023u) >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = (((sample & 1023u) >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = ((sample & 1023u) >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

### word-mode-two-unsigned-shifts

Separate the signed return or velocity arithmetic from the unsigned bit shifts in mode two.

Normal 23/210, 664/668 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -2987,6 +2987,7 @@
  * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
 void St17_init_random_drift_motion(StgRec *rec, s32 *slot_raw) {
     StgSlotAB *slot = (StgSlotAB *)slot_raw;
+    s32 sample;
     u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

     rec->f00 |= 2;
@@ -2997,6 +2998,7 @@
     slot->f4 = 0;
     slot->f6 = 0;
     r = rand();
+    sample = r;
     switch (rec->f03) {
     case 0:
     case 1:
@@ -3011,55 +3013,55 @@
         rec->f48 = 0;
         rec->f88 = 0x3D08000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C210[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C211[0];
         break;
     case 2:
         switch (rec->f0C) {
         case 0:
         case 7:
-            rec->f4C = -0x20 - (s32)(r & 0xF);
+            rec->f4C = -0x20 - (s32)(sample & 0xF);
             break;
         case 1:
         case 6:
-            rec->f4C = -0x10 - (s32)(r & 7);
+            rec->f4C = -0x10 - (s32)(sample & 7);
             break;
         case 2:
         case 5:
-            rec->f4C = (r & 7) + 0x10;
+            rec->f4C = (sample & 7) + 0x10;
             break;
         case 3:
         case 4:
-            rec->f4C = (r & 0xF) + 0x20;
+            rec->f4C = (sample & 0xF) + 0x20;
             break;
         }
         if (!(rec->f0C & 1)) {
-            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
+            rec->f4E = -0x20 - (s32)(((u32)sample >> 3) & 0xF);
             rec->f50 = -0x10;
         } else {
-            rec->f4E = ((r >> 3) & 0xF) + 0x20;
+            rec->f4E = (((u32)sample >> 3) & 0xF) + 0x20;
             rec->f50 = -0x10;
         }
-        slot->fE = (r >> 6) & 0xF;
+        slot->fE = ((u32)sample >> 6) & 0xF;
         rec->f88 = 0x3C48000E;
         rec->f8C = 0x2C808080;
-        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
-        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
+        ((StgEffectMotionRec *)rec)->shape_u = D_8011C21C[0];
+        ((StgEffectMotionRec *)rec)->shape_v = D_8011C21D[0];
         break;
     }
     slot->fC = (s8)rec->f0F + rec->f0D * 2;
-    *(u16 *)&rec->f98 = 0x40;
-    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
+    PS1_SET_WORD_HALF(rec->f98, 0, 0x40);
+    PS1_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* PS1-layout */
     rec->fC4 = 0;
     rec->fC0 = 0;
-    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout: a word over fBC and fBE */
     rec->f08 = 1;
     rec->f09 = 0;
     rec->state = 0;
     rec->f0B = 0;
-    *(u16 *)&rec->f90 = rec->pos.x;
-    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
-    *(u16 *)&rec->f94 = rec->pos.z;
+    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
+    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y; /* PS1-layout */
+    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/point_actors_shots", St17_init_random_drift_motion);
```

## Stg_actor_init (st14/interactive_and_patrol_actors)

### aligned-lane-aggregate

Both lane groups start at a multiple of four. Retain all three fields and copy a same-type zero aggregate to each aligned member.

Normal 0/0, 300/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,33 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} __attribute__((aligned(4))) ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
+    ActorHitLanes cleared = {0, 0, 0};
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1938,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    state->hit = cleared;
+    state->heading = cleared;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### aligned-lane-memset

Align the known four-byte lane groups and clear each complete member by its exact size.

Normal 17/1810, 320/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,32 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} __attribute__((aligned(4))) ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1937,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    __builtin_memset(&state->hit, 0, sizeof(state->hit));
+    __builtin_memset(&state->heading, 0, sizeof(state->heading));
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### combined-aligned-clear

Group the two consecutive four-byte records into a two-element array and zero its eight bytes.

Normal 15/1410, 304/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,32 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} __attribute__((aligned(4))) ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes lanes[2];
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, lanes[0]) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, lanes[1]) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1937,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    __builtin_memset(state->lanes, 0, sizeof(state->lanes));
+
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### constant-lane-macros-with-owner

Use the named constant stores on members of the owned header, separating each typed field from the general record pointer used for the descriptor lookup.

Normal 8/420, 300/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,32 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1937,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### copy-second-from-first

The second lane group takes the same cleared value as the first. Copy between the actual aligned member types without reading past either object.

Normal 5/215, 300/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,32 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} __attribute__((aligned(4))) ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1937,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    state->heading = state->hit;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### declared-lane-value

Reset two distinct declared halfword/byte/byte records through ordinary aggregate assignment; halfword and heading byte ownership stays visible.

Normal 27/2352, 340/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,32 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1937,21 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    { ActorHitLanes cleared = {0, 0, 0}; state->hit = cleared; state->heading = cleared; }
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### descriptor-before-heading

Place the second descriptor pointer fetch between the distinct hit and heading clears, while delaying its byte read until both clears have executed.

Normal 5/125, 300/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,32 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1937,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### descriptor-elements-before-clears

Capture both the second root and the kind before the four clears. Delay the indexed pointer load until the clears are complete.

Normal 11/640, 300/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,34 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    u32 root_addr;
+    u8 kind;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1939,24 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    root_addr = D_80098844;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    kind = actor->f02;
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, root_addr)[kind]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### descriptor-kind-after-ground

Bind one operand of the descriptor lookup independently at the two status clears; keep the other operand at the original lookup.

Normal 8/420, 300/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,33 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
+    u8 second;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1938,23 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    second = actor->f02;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[second]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### descriptor-kind-before-hit

Bind one operand of the descriptor lookup independently at the two status clears; keep the other operand at the original lookup.

Normal 8/420, 300/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,33 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
+    u8 second;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1938,23 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    second = actor->f02;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[second]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### descriptor-root-after-hit

Bind one operand of the descriptor lookup independently at the two status clears; keep the other operand at the original lookup.

Normal 12/835, 300/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,33 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
+    u32 second;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1938,23 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    second = D_80098844;
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, second)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### descriptor-root-before-hit

Bind one operand of the descriptor lookup independently at the two status clears; keep the other operand at the original lookup.

Normal 11/640, 300/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,33 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
+    u32 second;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1938,23 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    second = D_80098844;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, second)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### kind-then-root

Read the kind before the two chase clears, but bind the root after writing current HP.

Normal 11/640, 300/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,34 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    u32 root_addr;
+    u8 kind;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1939,24 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    kind = actor->f02;
+    actor->f6E = life << 4;
+    root_addr = D_80098844;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, root_addr)[kind]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### root-at-scale-kind-after-life

Capture the root before shifting life to HP, and use the second kind read after both HP writes and before the auxiliary halfword clear.

Normal 20/1225, 288/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,34 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    u32 root_addr;
+    u8 kind;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1939,24 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
+    root_addr = D_80098844;
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, root_addr)[kind]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### root-then-kind

Bind the second descriptor root after the byte clear, and its kind just before the chase and hit stores.

Normal 11/640, 300/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,34 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    u32 root_addr;
+    u8 kind;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1939,24 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    root_addr = D_80098844;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, root_addr)[kind]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### zero-two-declared-lanes

Zero each entire declared member by size. Its representation consists exclusively of the real three fields; the start offsets are statically proved.

Normal 17/1810, 320/300 B.

```diff
--- src/ovl/st14/interactive_and_patrol_actors.c
+++ src/ovl/st14/interactive_and_patrol_actors.c
@@ -1899,12 +1899,32 @@
 /* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st14_Stg_actor_init.c). The best plain form of this asm is 8 to 11 differing lines (docs/hard/hard-m7-families3.md): the four word stores at
  * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order. Same asm as st1a's Stg_actor_init (they differ in the address stored at +0x78). */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -1917,18 +1937,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80115BE0);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    __builtin_memset(&state->hit, 0, sizeof(state->hit));
+    __builtin_memset(&state->heading, 0, sizeof(state->heading));
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

## Stg_spawn_linked_records (st17/air_battle_timeline)

### declare-both-pool-links

Declare separate parent fields for the two pool sizes and measure how the child-link address at +0x328 affects the owner-mode live range.

Normal 25/625, 1092/1096 B.

```diff
--- src/ovl/st17/air_battle_timeline.c
+++ src/ovl/st17/air_battle_timeline.c
@@ -375,6 +375,15 @@
  * D_800C1B6C stock raised or reset), then a camera record (owner f03 0) or a pod record with a HUD row (Hud_row_take), each
  * kept in D_80122B4C / D_80122B50. */
 #ifdef NON_MATCHING
+/* Parent links in the class20 and class40 actors initialized here. */
+typedef struct {
+    u8 prefix[0x328];
+    u32 parent;
+} St17BattleActorLink;
+typedef struct {
+    u8 prefix[0x3C0];
+    u32 parent;
+} St17BattlePodLink;
 void Stg_spawn_linked_records(StgRec *owner) {
     StgRec *pool_rec;
     u16 *level;
@@ -403,7 +412,7 @@
         ((StgMove *)pool_rec)->pos2 = ((StgMove *)pool_rec)->pos;
         ((StgMove *)pool_rec)->fix2 = ((StgMove *)pool_rec)->fix;
         ((StgMove *)pool_rec)->rot2 = ((StgMove *)pool_rec)->rot;
-        *(u32 *)((u8 *)pool_rec + 0x328) = PS1_A(owner); /* PS1-layout */
+        ((St17BattleActorLink *)pool_rec)->parent = PS1_A(owner); /* PS1-layout */
         if (pool_rec->f03 == 0) {
             D_800C1B6C = D_800C1B6E;
             pool_rec->fAC = 0;
@@ -484,7 +493,7 @@
             ((StgMove *)pod)->fix2 = ((StgMove *)pod)->fix;
             ((StgMove *)pod)->rot2 = ((StgMove *)pod)->rot;
             if (pod->f02 == 0x12) {
-                *(u32 *)((u8 *)pod + 0x3C0) = PS1_A(owner); /* PS1-layout */
+                ((St17BattlePodLink *)pod)->parent = PS1_A(owner); /* PS1-layout */
             }
             D_80122B50 = PS1_A(pod);
         }
```

### mode-after-x

Sample the owner variant separately from its child store, near pool_rec->pos.x = 0; and pool_rec->pos.y = -0x400; to shorten the saved live value at +0x750.

Normal 25/625, 1092/1096 B.

```diff
--- src/ovl/st17/air_battle_timeline.c
+++ src/ovl/st17/air_battle_timeline.c
@@ -375,9 +375,19 @@
  * D_800C1B6C stock raised or reset), then a camera record (owner f03 0) or a pod record with a HUD row (Hud_row_take), each
  * kept in D_80122B4C / D_80122B50. */
 #ifdef NON_MATCHING
+/* Parent links in the class20 and class40 actors initialized here. */
+typedef struct {
+    u8 prefix[0x328];
+    u32 parent;
+} St17BattleActorLink;
+typedef struct {
+    u8 prefix[0x3C0];
+    u32 parent;
+} St17BattlePodLink;
 void Stg_spawn_linked_records(StgRec *owner) {
     StgRec *pool_rec;
     u16 *level;
+    u32 child_mode;
     StgRec *cam;
     StgRec *pod;

@@ -387,8 +397,9 @@
         pool_rec->f00 = 1;
         pool_rec->f02 = 0xA;
         pool_rec->f04 = 1;
-        pool_rec->f03 = owner->f03;
+        child_mode = owner->f03;
         pool_rec->pos.x = 0;
+        pool_rec->f03 = child_mode;
         pool_rec->pos.y = -0x400;
         pool_rec->pos.z = 0;
         pool_rec->f58 = 0;
@@ -403,7 +414,7 @@
         ((StgMove *)pool_rec)->pos2 = ((StgMove *)pool_rec)->pos;
         ((StgMove *)pool_rec)->fix2 = ((StgMove *)pool_rec)->fix;
         ((StgMove *)pool_rec)->rot2 = ((StgMove *)pool_rec)->rot;
-        *(u32 *)((u8 *)pool_rec + 0x328) = PS1_A(owner); /* PS1-layout */
+        ((St17BattleActorLink *)pool_rec)->parent = PS1_A(owner); /* PS1-layout */
         if (pool_rec->f03 == 0) {
             D_800C1B6C = D_800C1B6E;
             pool_rec->fAC = 0;
@@ -484,7 +495,7 @@
             ((StgMove *)pod)->fix2 = ((StgMove *)pod)->fix;
             ((StgMove *)pod)->rot2 = ((StgMove *)pod)->rot;
             if (pod->f02 == 0x12) {
-                *(u32 *)((u8 *)pod + 0x3C0) = PS1_A(owner); /* PS1-layout */
+                ((St17BattlePodLink *)pod)->parent = PS1_A(owner); /* PS1-layout */
             }
             D_80122B50 = PS1_A(pod);
         }
```

### mode-at-first-scale

Sample the owner variant separately from its child store, near pool_rec->f44 = 0; and pool_rec->f1C = to shorten the saved live value at +0x750.

Normal 30/1980, 1092/1096 B.

```diff
--- src/ovl/st17/air_battle_timeline.c
+++ src/ovl/st17/air_battle_timeline.c
@@ -375,9 +375,19 @@
  * D_800C1B6C stock raised or reset), then a camera record (owner f03 0) or a pod record with a HUD row (Hud_row_take), each
  * kept in D_80122B4C / D_80122B50. */
 #ifdef NON_MATCHING
+/* Parent links in the class20 and class40 actors initialized here. */
+typedef struct {
+    u8 prefix[0x328];
+    u32 parent;
+} St17BattleActorLink;
+typedef struct {
+    u8 prefix[0x3C0];
+    u32 parent;
+} St17BattlePodLink;
 void Stg_spawn_linked_records(StgRec *owner) {
     StgRec *pool_rec;
     u16 *level;
+    u32 child_mode;
     StgRec *cam;
     StgRec *pod;

@@ -387,7 +397,6 @@
         pool_rec->f00 = 1;
         pool_rec->f02 = 0xA;
         pool_rec->f04 = 1;
-        pool_rec->f03 = owner->f03;
         pool_rec->pos.x = 0;
         pool_rec->pos.y = -0x400;
         pool_rec->pos.z = 0;
@@ -396,14 +405,16 @@
         pool_rec->f54 = 0;
         pool_rec->f48 = 0;
         pool_rec->f46 = 0;
+        child_mode = owner->f03;
         pool_rec->f44 = 0;
+        pool_rec->f03 = child_mode;
         pool_rec->f1C = (u32)(s32)pool_rec->pos.x << 16;
         pool_rec->f24 = (u32)(s32)pool_rec->pos.z << 16;
         pool_rec->f20 = (u32)(s32)pool_rec->pos.y << 16;
         ((StgMove *)pool_rec)->pos2 = ((StgMove *)pool_rec)->pos;
         ((StgMove *)pool_rec)->fix2 = ((StgMove *)pool_rec)->fix;
         ((StgMove *)pool_rec)->rot2 = ((StgMove *)pool_rec)->rot;
-        *(u32 *)((u8 *)pool_rec + 0x328) = PS1_A(owner); /* PS1-layout */
+        ((St17BattleActorLink *)pool_rec)->parent = PS1_A(owner); /* PS1-layout */
         if (pool_rec->f03 == 0) {
             D_800C1B6C = D_800C1B6E;
             pool_rec->fAC = 0;
@@ -484,7 +495,7 @@
             ((StgMove *)pod)->fix2 = ((StgMove *)pod)->fix;
             ((StgMove *)pod)->rot2 = ((StgMove *)pod)->rot;
             if (pod->f02 == 0x12) {
-                *(u32 *)((u8 *)pod + 0x3C0) = PS1_A(owner); /* PS1-layout */
+                ((St17BattlePodLink *)pod)->parent = PS1_A(owner); /* PS1-layout */
             }
             D_80122B50 = PS1_A(pod);
         }
```

### mode-before-enable

Sample the owner variant separately from its child store, near pool_rec->f00 = 1; and pool_rec->pos.x = 0; to shorten the saved live value at +0x750.

Normal 31/1285, 1092/1096 B.

```diff
--- src/ovl/st17/air_battle_timeline.c
+++ src/ovl/st17/air_battle_timeline.c
@@ -375,19 +375,30 @@
  * D_800C1B6C stock raised or reset), then a camera record (owner f03 0) or a pod record with a HUD row (Hud_row_take), each
  * kept in D_80122B4C / D_80122B50. */
 #ifdef NON_MATCHING
+/* Parent links in the class20 and class40 actors initialized here. */
+typedef struct {
+    u8 prefix[0x328];
+    u32 parent;
+} St17BattleActorLink;
+typedef struct {
+    u8 prefix[0x3C0];
+    u32 parent;
+} St17BattlePodLink;
 void Stg_spawn_linked_records(StgRec *owner) {
     StgRec *pool_rec;
     u16 *level;
+    u32 child_mode;
     StgRec *cam;
     StgRec *pod;

     D_800C1B6E = PS1_P(u8, PS1_P(u32, D_80098844)[0x28 / 4])[8] << 5;
     pool_rec = (StgRec *)Pool_take_class20_actor();
     if (pool_rec != NULL) {
+        child_mode = owner->f03;
         pool_rec->f00 = 1;
         pool_rec->f02 = 0xA;
         pool_rec->f04 = 1;
-        pool_rec->f03 = owner->f03;
+        pool_rec->f03 = child_mode;
         pool_rec->pos.x = 0;
         pool_rec->pos.y = -0x400;
         pool_rec->pos.z = 0;
@@ -403,7 +414,7 @@
         ((StgMove *)pool_rec)->pos2 = ((StgMove *)pool_rec)->pos;
         ((StgMove *)pool_rec)->fix2 = ((StgMove *)pool_rec)->fix;
         ((StgMove *)pool_rec)->rot2 = ((StgMove *)pool_rec)->rot;
-        *(u32 *)((u8 *)pool_rec + 0x328) = PS1_A(owner); /* PS1-layout */
+        ((St17BattleActorLink *)pool_rec)->parent = PS1_A(owner); /* PS1-layout */
         if (pool_rec->f03 == 0) {
             D_800C1B6C = D_800C1B6E;
             pool_rec->fAC = 0;
@@ -484,7 +495,7 @@
             ((StgMove *)pod)->fix2 = ((StgMove *)pod)->fix;
             ((StgMove *)pod)->rot2 = ((StgMove *)pod)->rot;
             if (pod->f02 == 0x12) {
-                *(u32 *)((u8 *)pod + 0x3C0) = PS1_A(owner); /* PS1-layout */
+                ((St17BattlePodLink *)pod)->parent = PS1_A(owner); /* PS1-layout */
             }
             D_80122B50 = PS1_A(pod);
         }
```

### owner-mode-after-position

Test the two header enables sharing a read, or capture the owner byte after initializing the independent three position lanes.

Normal 32/1630, 1092/1096 B.

```diff
--- src/ovl/st17/air_battle_timeline.c
+++ src/ovl/st17/air_battle_timeline.c
@@ -375,6 +375,15 @@
  * D_800C1B6C stock raised or reset), then a camera record (owner f03 0) or a pod record with a HUD row (Hud_row_take), each
  * kept in D_80122B4C / D_80122B50. */
 #ifdef NON_MATCHING
+/* Parent links in the class20 and class40 actors initialized here. */
+typedef struct {
+    u8 prefix[0x328];
+    u32 parent;
+} St17BattleActorLink;
+typedef struct {
+    u8 prefix[0x3C0];
+    u32 parent;
+} St17BattlePodLink;
 void Stg_spawn_linked_records(StgRec *owner) {
     StgRec *pool_rec;
     u16 *level;
@@ -387,10 +396,10 @@
         pool_rec->f00 = 1;
         pool_rec->f02 = 0xA;
         pool_rec->f04 = 1;
-        pool_rec->f03 = owner->f03;
         pool_rec->pos.x = 0;
         pool_rec->pos.y = -0x400;
         pool_rec->pos.z = 0;
+        pool_rec->f03 = owner->f03;
         pool_rec->f58 = 0;
         pool_rec->f56 = 0;
         pool_rec->f54 = 0;
@@ -403,7 +412,7 @@
         ((StgMove *)pool_rec)->pos2 = ((StgMove *)pool_rec)->pos;
         ((StgMove *)pool_rec)->fix2 = ((StgMove *)pool_rec)->fix;
         ((StgMove *)pool_rec)->rot2 = ((StgMove *)pool_rec)->rot;
-        *(u32 *)((u8 *)pool_rec + 0x328) = PS1_A(owner); /* PS1-layout */
+        ((St17BattleActorLink *)pool_rec)->parent = PS1_A(owner); /* PS1-layout */
         if (pool_rec->f03 == 0) {
             D_800C1B6C = D_800C1B6E;
             pool_rec->fAC = 0;
@@ -484,7 +493,7 @@
             ((StgMove *)pod)->fix2 = ((StgMove *)pod)->fix;
             ((StgMove *)pod)->rot2 = ((StgMove *)pod)->rot;
             if (pod->f02 == 0x12) {
-                *(u32 *)((u8 *)pod + 0x3C0) = PS1_A(owner); /* PS1-layout */
+                ((St17BattlePodLink *)pod)->parent = PS1_A(owner); /* PS1-layout */
             }
             D_80122B50 = PS1_A(pod);
         }
```

### reuse-child-enabled

Test the two header enables sharing a read, or capture the owner byte after initializing the independent three position lanes.

Normal 27/930, 1096/1096 B.

```diff
--- src/ovl/st17/air_battle_timeline.c
+++ src/ovl/st17/air_battle_timeline.c
@@ -375,6 +375,15 @@
  * D_800C1B6C stock raised or reset), then a camera record (owner f03 0) or a pod record with a HUD row (Hud_row_take), each
  * kept in D_80122B4C / D_80122B50. */
 #ifdef NON_MATCHING
+/* Parent links in the class20 and class40 actors initialized here. */
+typedef struct {
+    u8 prefix[0x328];
+    u32 parent;
+} St17BattleActorLink;
+typedef struct {
+    u8 prefix[0x3C0];
+    u32 parent;
+} St17BattlePodLink;
 void Stg_spawn_linked_records(StgRec *owner) {
     StgRec *pool_rec;
     u16 *level;
@@ -386,7 +395,7 @@
     if (pool_rec != NULL) {
         pool_rec->f00 = 1;
         pool_rec->f02 = 0xA;
-        pool_rec->f04 = 1;
+        pool_rec->f04 = pool_rec->f00;
         pool_rec->f03 = owner->f03;
         pool_rec->pos.x = 0;
         pool_rec->pos.y = -0x400;
@@ -403,7 +412,7 @@
         ((StgMove *)pool_rec)->pos2 = ((StgMove *)pool_rec)->pos;
         ((StgMove *)pool_rec)->fix2 = ((StgMove *)pool_rec)->fix;
         ((StgMove *)pool_rec)->rot2 = ((StgMove *)pool_rec)->rot;
-        *(u32 *)((u8 *)pool_rec + 0x328) = PS1_A(owner); /* PS1-layout */
+        ((St17BattleActorLink *)pool_rec)->parent = PS1_A(owner); /* PS1-layout */
         if (pool_rec->f03 == 0) {
             D_800C1B6C = D_800C1B6E;
             pool_rec->fAC = 0;
@@ -484,7 +493,7 @@
             ((StgMove *)pod)->fix2 = ((StgMove *)pod)->fix;
             ((StgMove *)pod)->rot2 = ((StgMove *)pod)->rot;
             if (pod->f02 == 0x12) {
-                *(u32 *)((u8 *)pod + 0x3C0) = PS1_A(owner); /* PS1-layout */
+                ((St17BattlePodLink *)pod)->parent = PS1_A(owner); /* PS1-layout */
             }
             D_80122B50 = PS1_A(pod);
         }
```

## Stg_actor_init (st1a/ground_actors)

### aligned-lane-aggregate

Both lane groups start at a multiple of four. Retain all three fields and copy a same-type zero aggregate to each aligned member.

Normal 0/0, 300/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,33 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} __attribute__((aligned(4))) ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
+    ActorHitLanes cleared = {0, 0, 0};
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +728,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    state->hit = cleared;
+    state->heading = cleared;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### aligned-lane-memset

Align the known four-byte lane groups and clear each complete member by its exact size.

Normal 17/1810, 320/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,32 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} __attribute__((aligned(4))) ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +727,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    __builtin_memset(&state->hit, 0, sizeof(state->hit));
+    __builtin_memset(&state->heading, 0, sizeof(state->heading));
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### combined-aligned-clear

Group the two consecutive four-byte records into a two-element array and zero its eight bytes.

Normal 15/1410, 304/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,32 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} __attribute__((aligned(4))) ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes lanes[2];
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, lanes[0]) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, lanes[1]) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +727,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    __builtin_memset(state->lanes, 0, sizeof(state->lanes));
+
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### constant-lane-macros-with-owner

Use the named constant stores on members of the owned header, separating each typed field from the general record pointer used for the descriptor lookup.

Normal 8/420, 300/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,32 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +727,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### copy-second-from-first

The second lane group takes the same cleared value as the first. Copy between the actual aligned member types without reading past either object.

Normal 5/215, 300/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,32 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} __attribute__((aligned(4))) ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +727,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    state->heading = state->hit;
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### declared-lane-value

Reset two distinct declared halfword/byte/byte records through ordinary aggregate assignment; halfword and heading byte ownership stays visible.

Normal 27/2352, 340/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,32 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +727,21 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    { ActorHitLanes cleared = {0, 0, 0}; state->hit = cleared; state->heading = cleared; }
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### descriptor-before-heading

Place the second descriptor pointer fetch between the distinct hit and heading clears, while delaying its byte read until both clears have executed.

Normal 5/125, 300/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,32 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +727,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### descriptor-elements-before-clears

Capture both the second root and the kind before the four clears. Delay the indexed pointer load until the clears are complete.

Normal 11/640, 300/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,34 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    u32 root_addr;
+    u8 kind;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +729,24 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    root_addr = D_80098844;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    kind = actor->f02;
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, root_addr)[kind]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### descriptor-kind-after-ground

Bind one operand of the descriptor lookup independently at the two status clears; keep the other operand at the original lookup.

Normal 8/420, 300/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,33 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
+    u8 second;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +728,23 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    second = actor->f02;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[second]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### descriptor-kind-before-hit

Bind one operand of the descriptor lookup independently at the two status clears; keep the other operand at the original lookup.

Normal 8/420, 300/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,33 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
+    u8 second;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +728,23 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    second = actor->f02;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[second]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### descriptor-root-after-hit

Bind one operand of the descriptor lookup independently at the two status clears; keep the other operand at the original lookup.

Normal 12/835, 300/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,33 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
+    u32 second;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +728,23 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    second = D_80098844;
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, second)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### descriptor-root-before-hit

Bind one operand of the descriptor lookup independently at the two status clears; keep the other operand at the original lookup.

Normal 11/640, 300/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,33 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
+    u32 second;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +728,23 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    second = D_80098844;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, second)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### kind-then-root

Read the kind before the two chase clears, but bind the root after writing current HP.

Normal 11/640, 300/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,34 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    u32 root_addr;
+    u8 kind;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +729,24 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    kind = actor->f02;
+    actor->f6E = life << 4;
+    root_addr = D_80098844;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, root_addr)[kind]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### root-at-scale-kind-after-life

Capture the root before shifting life to HP, and use the second kind read after both HP writes and before the auxiliary halfword clear.

Normal 20/1225, 288/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,34 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    u32 root_addr;
+    u8 kind;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +729,24 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
+    root_addr = D_80098844;
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, root_addr)[kind]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### root-then-kind

Bind the second descriptor root after the byte clear, and its kind just before the chase and hit stores.

Normal 11/640, 300/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,34 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    u32 root_addr;
+    u8 kind;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +729,24 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    life = descriptor[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    root_addr = D_80098844;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    PS1_SET_HALF_BYTE_BYTE(state->hit.half, state->hit.byte2, state->hit.byte3, 0, 0, 0);
+    PS1_SET_HALF_BYTE_BYTE(state->heading.half, state->heading.byte2, state->heading.byte3, 0, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, root_addr)[kind]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

### zero-two-declared-lanes

Zero each entire declared member by size. Its representation consists exclusively of the real three fields; the start offsets are statically proved.

Normal 17/1810, 320/300 B.

```diff
--- src/ovl/st1a/ground_actors.c
+++ src/ovl/st1a/ground_actors.c
@@ -689,12 +689,32 @@
  * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
  * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
 #ifdef NON_MATCHING
+typedef struct {
+    u16 half;
+    u8 byte2, byte3;
+} ActorHitLanes;
+typedef struct {
+    STG_REC_HEAD
+    STG_REC_350_GENERIC
+    u32 reserved354;
+    s32 chase_result;
+    u32 ground_flags;
+    StgPos hit_position;
+    ActorHitLanes hit, heading;
+} ChaseActorHeader;
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, hit) == 0x368, chase_actor_hit);
+STATIC_ASSERT(STG_OFF(ChaseActorHeader, heading) == 0x36c, chase_actor_heading);
 void Stg_actor_init(StgRec *actor) {
+    ChaseActorHeader *state = (ChaseActorHeader *)actor;
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    u8 *descriptor;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
     actor->f48 = 0;
@@ -707,18 +727,22 @@
     func_8002F9C4((u8 *)actor, 0);
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_80131E50);
+    /* NEEDED: caching the two f02 reads changes 18 linked lines, 300 -> 292 B. */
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
+    state->chase_result = 0;
+    state->ground_flags = 0;
+    __builtin_memset(&state->hit, 0, sizeof(state->hit));
+    __builtin_memset(&state->heading, 0, sizeof(state->heading));
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
+    type_flags = descriptor[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    PS1_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
     actor->f09 = 0;
```

## St19_step_point_fx_then_flag (st19/near_actors_and_gun_foes)

### cache-countdown-s16

Cache the two initial countdown reads after the sound call, using a s16 local. Leave the post-allocation decrement as a fresh record access.

Normal 0/0, 440/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3676,10 +3676,34 @@
  * plays 0x52/0xA4 and bumps f09 if Player_disable_hits_if_alive() is set, else re-arms f35E = 0x78. */
 #ifdef NON_MATCHING
 typedef struct {
-    u8 b[8];
-} Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
-extern u8 D_80117B86[];
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    STG_REC_HEAD_PREFIX
+    u8 f0F;
+    STG_REC_010
+    STG_REC_0C4_GENERIC
+    STG_REC_0CC
+    STG_REC_180_GENERIC
+    u8 reserved2C8[0x20];
+    PointEffectWork effect;
+} St19PointEffectRecord;
+PS1_LAYOUT(St19PointEffectRecord, 0x36C);
+
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[8];
+
 s32 Player_disable_hits_if_alive(void);

 /* Runs only when fA7 is -1: plays sound 0x1B5 once (f36A), then while the f35E countdown runs spawns kind 5 effects
@@ -3687,35 +3711,40 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
+    PointEffectWork *work = &((St19PointEffectRecord *)r)->effect;
+    u32 slot;
+    u8 position_row;
+    s16 countdown;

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
+        countdown = work->countdown;
+        if (countdown != 0) {
+            if ((countdown & 3) == 0) {
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                work->offset = D_80117B84[position_row].offset;
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->offset.x;
+                    fx->f38.y = r->f180[slot].vy + work->offset.y;
+                    fx->f38.z = r->f180[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
             func_8001A050(0xA4, &r->pos);
             r->f09++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### cache-countdown-s32

Cache the two initial countdown reads after the sound call, using a s32 local. Leave the post-allocation decrement as a fresh record access.

Normal 20/219, 436/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3676,10 +3676,34 @@
  * plays 0x52/0xA4 and bumps f09 if Player_disable_hits_if_alive() is set, else re-arms f35E = 0x78. */
 #ifdef NON_MATCHING
 typedef struct {
-    u8 b[8];
-} Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
-extern u8 D_80117B86[];
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    STG_REC_HEAD_PREFIX
+    u8 f0F;
+    STG_REC_010
+    STG_REC_0C4_GENERIC
+    STG_REC_0CC
+    STG_REC_180_GENERIC
+    u8 reserved2C8[0x20];
+    PointEffectWork effect;
+} St19PointEffectRecord;
+PS1_LAYOUT(St19PointEffectRecord, 0x36C);
+
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[8];
+
 s32 Player_disable_hits_if_alive(void);

 /* Runs only when fA7 is -1: plays sound 0x1B5 once (f36A), then while the f35E countdown runs spawns kind 5 effects
@@ -3687,35 +3711,40 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
+    PointEffectWork *work = &((St19PointEffectRecord *)r)->effect;
+    u32 slot;
+    u8 position_row;
+    s32 countdown;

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
+        countdown = work->countdown;
+        if (countdown != 0) {
+            if ((countdown & 3) == 0) {
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                work->offset = D_80117B84[position_row].offset;
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->offset.x;
+                    fx->f38.y = r->f180[slot].vy + work->offset.y;
+                    fx->f38.z = r->f180[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
             func_8001A050(0xA4, &r->pos);
             r->f09++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### cache-countdown-u32

Cache the two initial countdown reads after the sound call, using a u32 local. Leave the post-allocation decrement as a fresh record access.

Normal 20/219, 436/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3676,10 +3676,34 @@
  * plays 0x52/0xA4 and bumps f09 if Player_disable_hits_if_alive() is set, else re-arms f35E = 0x78. */
 #ifdef NON_MATCHING
 typedef struct {
-    u8 b[8];
-} Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
-extern u8 D_80117B86[];
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    STG_REC_HEAD_PREFIX
+    u8 f0F;
+    STG_REC_010
+    STG_REC_0C4_GENERIC
+    STG_REC_0CC
+    STG_REC_180_GENERIC
+    u8 reserved2C8[0x20];
+    PointEffectWork effect;
+} St19PointEffectRecord;
+PS1_LAYOUT(St19PointEffectRecord, 0x36C);
+
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[8];
+
 s32 Player_disable_hits_if_alive(void);

 /* Runs only when fA7 is -1: plays sound 0x1B5 once (f36A), then while the f35E countdown runs spawns kind 5 effects
@@ -3687,35 +3711,40 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
+    PointEffectWork *work = &((St19PointEffectRecord *)r)->effect;
+    u32 slot;
+    u8 position_row;
+    u32 countdown;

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
+        countdown = work->countdown;
+        if (countdown != 0) {
+            if ((countdown & 3) == 0) {
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                work->offset = D_80117B84[position_row].offset;
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->offset.x;
+                    fx->f38.y = r->f180[slot].vy + work->offset.y;
+                    fx->f38.z = r->f180[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
             func_8001A050(0xA4, &r->pos);
             r->f09++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### narrow-slot-wide-point

Promote the loaded byte slot at the coordinate uses, separately from the masked table index.

Normal 0/0, 440/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3678,7 +3678,22 @@
 typedef struct {
     u8 b[8];
 } Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
+typedef struct {
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[];
 extern u8 D_80117B86[];
 s32 Player_disable_hits_if_alive(void);

@@ -3687,35 +3702,40 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
+    PointEffectWork *work = (PointEffectWork *)((u8 *)r + 0x2E8); /* PS1-layout */
     u8 slot;
+    u32 point_index;
+    u8 position_row;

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
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                PS1_COPY_BYTES8(work->offset, D_80117B84[position_row].offset);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    point_index = slot;
+                    fx->f38.x = r->f180[point_index].vx + work->offset.x;
+                    fx->f38.y = r->f180[point_index].vy + work->offset.y;
+                    fx->f38.z = r->f180[point_index].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
             func_8001A050(0xA4, &r->pos);
             r->f09++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### owned-effect-aggregate

Use a native position assignment on the embedded typed record.

Normal 13/176, 444/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3676,10 +3676,36 @@
  * plays 0x52/0xA4 and bumps f09 if Player_disable_hits_if_alive() is set, else re-arms f35E = 0x78. */
 #ifdef NON_MATCHING
 typedef struct {
-    u8 b[8];
-} Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
-extern u8 D_80117B86[];
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    u8 prefix[9];
+    u8 phase;
+    u8 pad0A[0x14 - 0x0A];
+    StgPos pos;
+    u8 pad1C[0xA7 - 0x1C];
+    s8 owner;
+    u8 padA8[0x180 - 0xA8];
+    SVECTOR points[11];
+    u8 pad1D8[0x2E8 - 0x1D8];
+    PointEffectWork effect;
+} St19PointEffectRecord;
+PS1_LAYOUT(St19PointEffectRecord, 0x36C);
+
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[8];
+
 s32 Player_disable_hits_if_alive(void);

 /* Runs only when fA7 is -1: plays sound 0x1B5 once (f36A), then while the f35E countdown runs spawns kind 5 effects
@@ -3687,35 +3713,39 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
-
-    if (r->fA7 == -1) {
-        if (*(u8 *)&r->f36A == 0) {
-            func_8001A050(0x1B5, &r->pos);
-            *(u8 *)&r->f36A = 1;
-        }
-        if (r->f35E != 0) {
-            if ((r->f35E & 3) == 0) {
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+    St19PointEffectRecord *actor = (St19PointEffectRecord *)r; /* PS1-layout */
+    PointEffectWork *work = &actor->effect;
+    u32 slot;
+    u8 position_row;
+
+    if (actor->owner == -1) {
+        if (work->sound_played == 0) {
+            func_8001A050(0x1B5, &actor->pos);
+            work->sound_played = 1;
+        }
+        if (work->countdown != 0) {
+            if ((work->countdown & 3) == 0) {
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                work->offset = D_80117B84[position_row].offset;
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = actor->points[slot].vx + work->offset.x;
+                    fx->f38.y = actor->points[slot].vy + work->offset.y;
+                    fx->f38.z = actor->points[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
-            func_8001A050(0xA4, &r->pos);
-            r->f09++;
+            func_8001A050(0xA4, &actor->pos);
+            actor->phase++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### owned-effect-subrecord

Embed the multi-field effect state in its kind-specific owner at the address held across the allocation. The base and subrecord are both declared members of this layout.

Normal 13/176, 444/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3676,10 +3676,36 @@
  * plays 0x52/0xA4 and bumps f09 if Player_disable_hits_if_alive() is set, else re-arms f35E = 0x78. */
 #ifdef NON_MATCHING
 typedef struct {
-    u8 b[8];
-} Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
-extern u8 D_80117B86[];
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    u8 prefix[9];
+    u8 phase;
+    u8 pad0A[0x14 - 0x0A];
+    StgPos pos;
+    u8 pad1C[0xA7 - 0x1C];
+    s8 owner;
+    u8 padA8[0x180 - 0xA8];
+    SVECTOR points[11];
+    u8 pad1D8[0x2E8 - 0x1D8];
+    PointEffectWork effect;
+} St19PointEffectRecord;
+PS1_LAYOUT(St19PointEffectRecord, 0x36C);
+
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[8];
+
 s32 Player_disable_hits_if_alive(void);

 /* Runs only when fA7 is -1: plays sound 0x1B5 once (f36A), then while the f35E countdown runs spawns kind 5 effects
@@ -3687,35 +3713,39 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
-
-    if (r->fA7 == -1) {
-        if (*(u8 *)&r->f36A == 0) {
-            func_8001A050(0x1B5, &r->pos);
-            *(u8 *)&r->f36A = 1;
-        }
-        if (r->f35E != 0) {
-            if ((r->f35E & 3) == 0) {
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+    St19PointEffectRecord *actor = (St19PointEffectRecord *)r; /* PS1-layout */
+    PointEffectWork *work = &actor->effect;
+    u32 slot;
+    u8 position_row;
+
+    if (actor->owner == -1) {
+        if (work->sound_played == 0) {
+            func_8001A050(0x1B5, &actor->pos);
+            work->sound_played = 1;
+        }
+        if (work->countdown != 0) {
+            if ((work->countdown & 3) == 0) {
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                PS1_COPY_BYTES8(work->offset, D_80117B84[position_row].offset);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = actor->points[slot].vx + work->offset.x;
+                    fx->f38.y = actor->points[slot].vy + work->offset.y;
+                    fx->f38.z = actor->points[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
-            func_8001A050(0xA4, &r->pos);
-            r->f09++;
+            func_8001A050(0xA4, &actor->pos);
+            actor->phase++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### owned-effect-wide-index

Remove the byte projection alone from the embedded-subrecord form.

Normal 20/501, 432/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3676,10 +3676,36 @@
  * plays 0x52/0xA4 and bumps f09 if Player_disable_hits_if_alive() is set, else re-arms f35E = 0x78. */
 #ifdef NON_MATCHING
 typedef struct {
-    u8 b[8];
-} Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
-extern u8 D_80117B86[];
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    u8 prefix[9];
+    u8 phase;
+    u8 pad0A[0x14 - 0x0A];
+    StgPos pos;
+    u8 pad1C[0xA7 - 0x1C];
+    s8 owner;
+    u8 padA8[0x180 - 0xA8];
+    SVECTOR points[11];
+    u8 pad1D8[0x2E8 - 0x1D8];
+    PointEffectWork effect;
+} St19PointEffectRecord;
+PS1_LAYOUT(St19PointEffectRecord, 0x36C);
+
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[8];
+
 s32 Player_disable_hits_if_alive(void);

 /* Runs only when fA7 is -1: plays sound 0x1B5 once (f36A), then while the f35E countdown runs spawns kind 5 effects
@@ -3687,35 +3713,39 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
-
-    if (r->fA7 == -1) {
-        if (*(u8 *)&r->f36A == 0) {
-            func_8001A050(0x1B5, &r->pos);
-            *(u8 *)&r->f36A = 1;
-        }
-        if (r->f35E != 0) {
-            if ((r->f35E & 3) == 0) {
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+    St19PointEffectRecord *actor = (St19PointEffectRecord *)r; /* PS1-layout */
+    PointEffectWork *work = &actor->effect;
+    u32 slot;
+    u32 position_row;
+
+    if (actor->owner == -1) {
+        if (work->sound_played == 0) {
+            func_8001A050(0x1B5, &actor->pos);
+            work->sound_played = 1;
+        }
+        if (work->countdown != 0) {
+            if ((work->countdown & 3) == 0) {
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                PS1_COPY_BYTES8(work->offset, D_80117B84[position_row].offset);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = actor->points[slot].vx + work->offset.x;
+                    fx->f38.y = actor->points[slot].vy + work->offset.y;
+                    fx->f38.z = actor->points[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
-            func_8001A050(0xA4, &r->pos);
-            r->f09++;
+            func_8001A050(0xA4, &actor->pos);
+            actor->phase++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### owner-native-copy-control

Keep the bounded selector but replace the registered unaligned-safe eight-byte transfer with a native aggregate assignment.

Normal 12/843, 432/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3675,11 +3675,34 @@
  * and every 4th tick drops a spark effect at one of eight offsets of the table at D_80117B84; at 0 it
  * plays 0x52/0xA4 and bumps f09 if Player_disable_hits_if_alive() is set, else re-arms f35E = 0x78. */
 #ifdef NON_MATCHING
+/* The kind-specific point-effect fields through the last byte touched by this step. */
 typedef struct {
-    u8 b[8];
-} Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
-extern u8 D_80117B86[];
+    u8 pad000[9];
+    u8 phase;
+    u8 pad00A[0x14 - 0x0A];
+    StgPos pos;
+    u8 pad01C[0xA7 - 0x1C];
+    s8 owner;
+    u8 pad0A8[0x180 - 0xA8];
+    SVECTOR points[11];
+    u8 pad1D8[0x30C - 0x1D8];
+    StgPos offset;
+    u8 pad314[0x35E - 0x314];
+    s16 countdown;
+    u8 selector;
+    u8 pad361[9];
+    u8 sound_played;
+} St19PointEffectRecord;
+PS1_LAYOUT(St19PointEffectRecord, 0x36C);
+
+/* Eight authored rows select a joint and supply its local displacement. */
+typedef struct {
+    u8 slot;
+    u8 pad;
+    StgPos offset;
+} St19PointEffectRow;
+PS1_LAYOUT(St19PointEffectRow, 10);
+extern St19PointEffectRow D_80117B84[8];
 s32 Player_disable_hits_if_alive(void);

 /* Runs only when fA7 is -1: plays sound 0x1B5 once (f36A), then while the f35E countdown runs spawns kind 5 effects
@@ -3687,35 +3710,38 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
-
-    if (r->fA7 == -1) {
-        if (*(u8 *)&r->f36A == 0) {
-            func_8001A050(0x1B5, &r->pos);
-            *(u8 *)&r->f36A = 1;
-        }
-        if (r->f35E != 0) {
-            if ((r->f35E & 3) == 0) {
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+    St19PointEffectRecord *work = (St19PointEffectRecord *)r; /* PS1-layout */
+    u32 slot;
+    u8 position_row;
+
+    if (work->owner == -1) {
+        if (work->sound_played == 0) {
+            func_8001A050(0x1B5, &work->pos);
+            work->sound_played = 1;
+        }
+        if (work->countdown != 0) {
+            if ((work->countdown & 3) == 0) {
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                work->offset = D_80117B84[position_row].offset;
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = work->points[slot].vx + work->offset.x;
+                    fx->f38.y = work->points[slot].vy + work->offset.y;
+                    fx->f38.z = work->points[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
-            func_8001A050(0xA4, &r->pos);
-            r->f09++;
+            func_8001A050(0xA4, &work->pos);
+            work->phase++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### owner-wide-row-control

Ablate just the register-only projection on the owning record. The result measures the device independently of the table and field representations.

Normal 23/1208, 420/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3675,11 +3675,34 @@
  * and every 4th tick drops a spark effect at one of eight offsets of the table at D_80117B84; at 0 it
  * plays 0x52/0xA4 and bumps f09 if Player_disable_hits_if_alive() is set, else re-arms f35E = 0x78. */
 #ifdef NON_MATCHING
+/* The kind-specific point-effect fields through the last byte touched by this step. */
 typedef struct {
-    u8 b[8];
-} Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
-extern u8 D_80117B86[];
+    u8 pad000[9];
+    u8 phase;
+    u8 pad00A[0x14 - 0x0A];
+    StgPos pos;
+    u8 pad01C[0xA7 - 0x1C];
+    s8 owner;
+    u8 pad0A8[0x180 - 0xA8];
+    SVECTOR points[11];
+    u8 pad1D8[0x30C - 0x1D8];
+    StgPos offset;
+    u8 pad314[0x35E - 0x314];
+    s16 countdown;
+    u8 selector;
+    u8 pad361[9];
+    u8 sound_played;
+} St19PointEffectRecord;
+PS1_LAYOUT(St19PointEffectRecord, 0x36C);
+
+/* Eight authored rows select a joint and supply its local displacement. */
+typedef struct {
+    u8 slot;
+    u8 pad;
+    StgPos offset;
+} St19PointEffectRow;
+PS1_LAYOUT(St19PointEffectRow, 10);
+extern St19PointEffectRow D_80117B84[8];
 s32 Player_disable_hits_if_alive(void);

 /* Runs only when fA7 is -1: plays sound 0x1B5 once (f36A), then while the f35E countdown runs spawns kind 5 effects
@@ -3687,35 +3710,38 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
-
-    if (r->fA7 == -1) {
-        if (*(u8 *)&r->f36A == 0) {
-            func_8001A050(0x1B5, &r->pos);
-            *(u8 *)&r->f36A = 1;
-        }
-        if (r->f35E != 0) {
-            if ((r->f35E & 3) == 0) {
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+    St19PointEffectRecord *work = (St19PointEffectRecord *)r; /* PS1-layout */
+    u32 slot;
+    u32 position_row;
+
+    if (work->owner == -1) {
+        if (work->sound_played == 0) {
+            func_8001A050(0x1B5, &work->pos);
+            work->sound_played = 1;
+        }
+        if (work->countdown != 0) {
+            if ((work->countdown & 3) == 0) {
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                PS1_COPY_BYTES8(work->offset, D_80117B84[position_row].offset);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = work->points[slot].vx + work->offset.x;
+                    fx->f38.y = work->points[slot].vy + work->offset.y;
+                    fx->f38.z = work->points[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
-            func_8001A050(0xA4, &r->pos);
-            r->f09++;
+            func_8001A050(0xA4, &work->pos);
+            work->phase++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### owning-point-effect-record

One kind-specific actor layout owns the byte selector at +0x360, sound latch at +0x36A, offsets at +0x30C, eleven vectors, owner byte and phase; use the actual table extent of eight rows.

Normal 12/843, 432/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3675,11 +3675,34 @@
  * and every 4th tick drops a spark effect at one of eight offsets of the table at D_80117B84; at 0 it
  * plays 0x52/0xA4 and bumps f09 if Player_disable_hits_if_alive() is set, else re-arms f35E = 0x78. */
 #ifdef NON_MATCHING
+/* The kind-specific point-effect fields through the last byte touched by this step. */
 typedef struct {
-    u8 b[8];
-} Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
-extern u8 D_80117B86[];
+    u8 pad000[9];
+    u8 phase;
+    u8 pad00A[0x14 - 0x0A];
+    StgPos pos;
+    u8 pad01C[0xA7 - 0x1C];
+    s8 owner;
+    u8 pad0A8[0x180 - 0xA8];
+    SVECTOR points[11];
+    u8 pad1D8[0x30C - 0x1D8];
+    StgPos offset;
+    u8 pad314[0x35E - 0x314];
+    s16 countdown;
+    u8 selector;
+    u8 pad361[9];
+    u8 sound_played;
+} St19PointEffectRecord;
+PS1_LAYOUT(St19PointEffectRecord, 0x36C);
+
+/* Eight authored rows select a joint and supply its local displacement. */
+typedef struct {
+    u8 slot;
+    u8 pad;
+    StgPos offset;
+} St19PointEffectRow;
+PS1_LAYOUT(St19PointEffectRow, 10);
+extern St19PointEffectRow D_80117B84[8];
 s32 Player_disable_hits_if_alive(void);

 /* Runs only when fA7 is -1: plays sound 0x1B5 once (f36A), then while the f35E countdown runs spawns kind 5 effects
@@ -3687,35 +3710,38 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
-
-    if (r->fA7 == -1) {
-        if (*(u8 *)&r->f36A == 0) {
-            func_8001A050(0x1B5, &r->pos);
-            *(u8 *)&r->f36A = 1;
-        }
-        if (r->f35E != 0) {
-            if ((r->f35E & 3) == 0) {
-                slot = D_80117B84[(*(u8 *)&r->f360 & 7) * 10];
-                *(Bytes8 *)((u8 *)r + 0x30C) /* PS1-layout */ = *(Bytes8 *)&D_80117B86[(*(u8 *)&r->f360 & 7) * 10];
+    St19PointEffectRecord *work = (St19PointEffectRecord *)r; /* PS1-layout */
+    u32 slot;
+    u8 position_row;
+
+    if (work->owner == -1) {
+        if (work->sound_played == 0) {
+            func_8001A050(0x1B5, &work->pos);
+            work->sound_played = 1;
+        }
+        if (work->countdown != 0) {
+            if ((work->countdown & 3) == 0) {
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                PS1_COPY_BYTES8(work->offset, D_80117B84[position_row].offset);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = work->points[slot].vx + work->offset.x;
+                    fx->f38.y = work->points[slot].vy + work->offset.y;
+                    fx->f38.z = work->points[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
-            func_8001A050(0xA4, &r->pos);
-            r->f09++;
+            func_8001A050(0xA4, &work->pos);
+            work->phase++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### shared-prefix-native-copy

Use the ordinary StgPos assignment in the declared owner.

Normal 0/0, 440/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3676,10 +3676,34 @@
  * plays 0x52/0xA4 and bumps f09 if Player_disable_hits_if_alive() is set, else re-arms f35E = 0x78. */
 #ifdef NON_MATCHING
 typedef struct {
-    u8 b[8];
-} Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
-extern u8 D_80117B86[];
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    STG_REC_HEAD_PREFIX
+    u8 f0F;
+    STG_REC_010
+    STG_REC_0C4_GENERIC
+    STG_REC_0CC
+    STG_REC_180_GENERIC
+    u8 reserved2C8[0x20];
+    PointEffectWork effect;
+} St19PointEffectRecord;
+PS1_LAYOUT(St19PointEffectRecord, 0x36C);
+
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[8];
+
 s32 Player_disable_hits_if_alive(void);

 /* Runs only when fA7 is -1: plays sound 0x1B5 once (f36A), then while the f35E countdown runs spawns kind 5 effects
@@ -3687,35 +3711,38 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
+    PointEffectWork *work = &((St19PointEffectRecord *)r)->effect;
+    u32 slot;
+    u8 position_row;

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
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                work->offset = D_80117B84[position_row].offset;
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->offset.x;
+                    fx->f38.y = r->f180[slot].vy + work->offset.y;
+                    fx->f38.z = r->f180[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
             func_8001A050(0xA4, &r->pos);
             r->f09++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### shared-prefix-owned-work

Use the existing common prefix for the actual owner and reference its declared effect member directly, as in St19_choose_direction.

Normal 0/0, 440/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3676,10 +3676,34 @@
  * plays 0x52/0xA4 and bumps f09 if Player_disable_hits_if_alive() is set, else re-arms f35E = 0x78. */
 #ifdef NON_MATCHING
 typedef struct {
-    u8 b[8];
-} Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
-extern u8 D_80117B86[];
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    STG_REC_HEAD_PREFIX
+    u8 f0F;
+    STG_REC_010
+    STG_REC_0C4_GENERIC
+    STG_REC_0CC
+    STG_REC_180_GENERIC
+    u8 reserved2C8[0x20];
+    PointEffectWork effect;
+} St19PointEffectRecord;
+PS1_LAYOUT(St19PointEffectRecord, 0x36C);
+
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[8];
+
 s32 Player_disable_hits_if_alive(void);

 /* Runs only when fA7 is -1: plays sound 0x1B5 once (f36A), then while the f35E countdown runs spawns kind 5 effects
@@ -3687,35 +3711,38 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
+    PointEffectWork *work = &((St19PointEffectRecord *)r)->effect;
+    u32 slot;
+    u8 position_row;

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
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                PS1_COPY_BYTES8(work->offset, D_80117B84[position_row].offset);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->offset.x;
+                    fx->f38.y = r->f180[slot].vy + work->offset.y;
+                    fx->f38.z = r->f180[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
             func_8001A050(0xA4, &r->pos);
             r->f09++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### shared-prefix-wide-selector

Widen the second masked selector independently on the shared-prefix form.

Normal 13/375, 428/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3676,10 +3676,34 @@
  * plays 0x52/0xA4 and bumps f09 if Player_disable_hits_if_alive() is set, else re-arms f35E = 0x78. */
 #ifdef NON_MATCHING
 typedef struct {
-    u8 b[8];
-} Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
-extern u8 D_80117B86[];
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    STG_REC_HEAD_PREFIX
+    u8 f0F;
+    STG_REC_010
+    STG_REC_0C4_GENERIC
+    STG_REC_0CC
+    STG_REC_180_GENERIC
+    u8 reserved2C8[0x20];
+    PointEffectWork effect;
+} St19PointEffectRecord;
+PS1_LAYOUT(St19PointEffectRecord, 0x36C);
+
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[8];
+
 s32 Player_disable_hits_if_alive(void);

 /* Runs only when fA7 is -1: plays sound 0x1B5 once (f36A), then while the f35E countdown runs spawns kind 5 effects
@@ -3687,35 +3711,38 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
+    PointEffectWork *work = &((St19PointEffectRecord *)r)->effect;
+    u32 slot;
+    u32 position_row;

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
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                PS1_COPY_BYTES8(work->offset, D_80117B84[position_row].offset);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->offset.x;
+                    fx->f38.y = r->f180[slot].vy + work->offset.y;
+                    fx->f38.z = r->f180[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
             func_8001A050(0xA4, &r->pos);
             r->f09++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### single-ten-byte-table

Use a single typed 10-byte row for the slot and copied position with an independently bounded row selector.

Normal 0/0, 440/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3678,7 +3678,22 @@
 typedef struct {
     u8 b[8];
 } Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
+typedef struct {
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[];
 extern u8 D_80117B86[];
 s32 Player_disable_hits_if_alive(void);

@@ -3687,35 +3702,38 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
+    PointEffectWork *work = (PointEffectWork *)((u8 *)r + 0x2E8); /* PS1-layout */
+    u32 slot;
+    u8 position_row;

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
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                PS1_COPY_BYTES8(work->offset, D_80117B84[position_row].offset);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + work->offset.x;
+                    fx->f38.y = r->f180[slot].vy + work->offset.y;
+                    fx->f38.z = r->f180[slot].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
             func_8001A050(0xA4, &r->pos);
             r->f09++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### slot-copy-at-point

Keep the loaded slot wide across allocation, then assign its point index at the three coordinate reads.

Normal 0/0, 440/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3678,7 +3678,22 @@
 typedef struct {
     u8 b[8];
 } Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
+typedef struct {
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[];
 extern u8 D_80117B86[];
 s32 Player_disable_hits_if_alive(void);

@@ -3687,35 +3702,39 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
+    PointEffectWork *work = (PointEffectWork *)((u8 *)r + 0x2E8); /* PS1-layout */
+    u32 slot, point_index;
+    u8 position_row;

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
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                PS1_COPY_BYTES8(work->offset, D_80117B84[position_row].offset);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    point_index = slot;
+                    fx->f38.x = r->f180[point_index].vx + work->offset.x;
+                    fx->f38.y = r->f180[point_index].vy + work->offset.y;
+                    fx->f38.z = r->f180[point_index].vz + work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
             func_8001A050(0xA4, &r->pos);
             r->f09++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

### unsigned-position-lanes

Expose the halfword addition as the unsigned offset lane consumed by the effect store.

Normal 0/0, 440/440 B.

```diff
--- src/ovl/st19/near_actors_and_gun_foes.c
+++ src/ovl/st19/near_actors_and_gun_foes.c
@@ -3678,7 +3678,22 @@
 typedef struct {
     u8 b[8];
 } Bytes8; /* unaligned-capable 8-byte copy unit */
-extern u8 D_80117B84[];
+typedef struct {
+    u8 before_offset[0x24];
+    StgPos offset;
+    u8 before_countdown[0x76 - 0x2C];
+    s16 countdown;
+    u8 selector;
+    u8 before_sound[9];
+    u8 sound_played;
+} PointEffectWork;
+PS1_LAYOUT(PointEffectWork, 0x84);
+typedef struct {
+    u8 slot, pad;
+    StgPos offset;
+} PointEffectRow;
+PS1_LAYOUT(PointEffectRow, 10);
+extern PointEffectRow D_80117B84[];
 extern u8 D_80117B86[];
 s32 Player_disable_hits_if_alive(void);

@@ -3687,35 +3702,38 @@
  * func_8001DA8C(0x52), sound 0xA4 and f09 advances, or the countdown restarts. */
 void St19_step_point_fx_then_flag(StgRec *r) {
     StgFx *fx;
-    u8 slot;
+    PointEffectWork *work = (PointEffectWork *)((u8 *)r + 0x2E8); /* PS1-layout */
+    u32 slot;
+    u8 position_row;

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
+                slot = D_80117B84[work->selector & 7].slot;
+                position_row = work->selector & 7;
+                PS1_COPY_BYTES8(work->offset, D_80117B84[position_row].offset);
                 fx = (StgFx *)func_80031618();
                 if (fx != NULL) {
                     fx->kind = 5;
                     fx->f2 = 0x80;
                     fx->f3 = 0x40;
-                    fx->f0D = r->f360 & 3;
-                    fx->f38.x = r->f180[slot].vx + r->f30C;
-                    fx->f38.y = r->f180[slot].vy + r->f30E;
-                    fx->f38.z = r->f180[slot].vz + r->f310;
+                    fx->f0D = work->selector & 3;
+                    fx->f38.x = r->f180[slot].vx + (u16)work->offset.x;
+                    fx->f38.y = r->f180[slot].vy + (u16)work->offset.y;
+                    fx->f38.z = r->f180[slot].vz + (u16)work->offset.z;
                 }
             }
-            r->f35E--;
+            work->countdown--;
         } else if (Player_disable_hits_if_alive() != 0) {
             func_8001DA8C(0x52);
             func_8001A050(0xA4, &r->pos);
             r->f09++;
         } else {
-            r->f35E = 0x78;
+            work->countdown = 0x78;
         }
     }
 }
```

## Stg_track_player_pitch (st11/npcs_and_shooters)

### exclusive-angle-halves

Express the mutually exclusive angle halves as a single decision before the calls. This shortens both local lifetimes beyond the step call.

Normal 60/2806, 396/456 B.

```diff
--- src/ovl/st11/npcs_and_shooters.c
+++ src/ovl/st11/npcs_and_shooters.c
@@ -1602,8 +1602,7 @@
                 } else {
                     Stg_step_angle_toward(r, target, current);
                 }
-            }
-            if (target >= 0x800 && target < 0xfff) {
+            } else if (target < 0xfff) {
                 if (current < 0x800) {
                     Stg_step_angle_away(r, target, current);
                 } else {
@@ -1623,8 +1622,7 @@
             } else {
                 Stg_retarget_angle_toward(r, current, target);
             }
-        }
-        if (current >= 0x800 && current < 0xfff) {
+        } else if (current < 0xfff) {
             if (target < 0x800) {
                 Stg_retarget_angle_away(r, current, target);
             } else {
```

### half-turn-bit-and-sentinel

Test the half-turn bit separately from the 0xfff sentinel on all already-masked angles.

Normal 66/4810, 504/456 B.

```diff
--- src/ovl/st11/npcs_and_shooters.c
+++ src/ovl/st11/npcs_and_shooters.c
@@ -1597,13 +1597,13 @@
             target = r->f368 & 0xfff;
             current = r->f328 & 0xfff;
             if (target < 0x800) {
-                if (current >= 0x800 && current < 0xfff) {
+                if ((current & 0x800) && current != 0xfff) {
                     Stg_step_angle_away(r, target, current);
                 } else {
                     Stg_step_angle_toward(r, target, current);
                 }
             }
-            if (target >= 0x800 && target < 0xfff) {
+            if ((target & 0x800) && target != 0xfff) {
                 if (current < 0x800) {
                     Stg_step_angle_away(r, target, current);
                 } else {
@@ -1618,13 +1618,13 @@
         r->f368 = target;
         r->f328 = target;
         if (current < 0x800) {
-            if (target >= 0x800 && target < 0xfff) {
+            if ((target & 0x800) && target != 0xfff) {
                 Stg_retarget_angle_away(r, current, target);
             } else {
                 Stg_retarget_angle_toward(r, current, target);
             }
         }
-        if (current >= 0x800 && current < 0xfff) {
+        if ((current & 0x800) && current != 0xfff) {
             if (target < 0x800) {
                 Stg_retarget_angle_away(r, current, target);
             } else {
```

### unsigned-half-window

Select the high angular interval by its unsigned distance from 0x800. The sentinel 0xfff remains excluded.

Normal 36/295, 452/456 B.

```diff
--- src/ovl/st11/npcs_and_shooters.c
+++ src/ovl/st11/npcs_and_shooters.c
@@ -1597,13 +1597,13 @@
             target = r->f368 & 0xfff;
             current = r->f328 & 0xfff;
             if (target < 0x800) {
-                if (current >= 0x800 && current < 0xfff) {
+                if ((u32)(current - 0x800) < 0x7ffu) {
                     Stg_step_angle_away(r, target, current);
                 } else {
                     Stg_step_angle_toward(r, target, current);
                 }
             }
-            if (target >= 0x800 && target < 0xfff) {
+            if ((u32)(target - 0x800) < 0x7ffu) {
                 if (current < 0x800) {
                     Stg_step_angle_away(r, target, current);
                 } else {
@@ -1618,13 +1618,13 @@
         r->f368 = target;
         r->f328 = target;
         if (current < 0x800) {
-            if (target >= 0x800 && target < 0xfff) {
+            if ((u32)(target - 0x800) < 0x7ffu) {
                 Stg_retarget_angle_away(r, current, target);
             } else {
                 Stg_retarget_angle_toward(r, current, target);
             }
         }
-        if (current >= 0x800 && current < 0xfff) {
+        if ((u32)(current - 0x800) < 0x7ffu) {
             if (target < 0x800) {
                 Stg_retarget_angle_away(r, current, target);
             } else {
```

## St1a_choose_next_state (st1a/foe_combat)

### count-repeats-first

Check the suppression count before evaluating the previous-state table lookup. The globals are ordinary stage data.

Normal 60/1375, 472/480 B.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2252,7 +2252,7 @@
     }
     weightSum = 0;
     for (weightIndex = 0; weightIndex < 5; weightIndex++) {
-        if (choice->previous == D_80132EDC[weightIndex] && choice->repeats >= 2) {
+        if (choice->repeats >= 2 && choice->previous == D_80132EDC[weightIndex]) {
             D_80132ED4[weightIndex] = 0;
         } else {
             weightSum += weights[weightIndex];
```

### dedicated-prefix-index

Give the sampling pass its own signed halfword cursor, distinct from the mask-building pass.

Normal 35/580, 480/480 B.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2239,6 +2239,7 @@
     s16 weightSum;
     s16 prefixWeight;
     s16 weightIndex;
+    s16 sampleIndex;

     if (!(choice->flags & 0x40)) {
         choice->flags |= 0x40;
@@ -2260,13 +2261,13 @@
         }
     }
     prefixWeight = 0;
-    for (weightIndex = 0; weightIndex < 5; weightIndex++) {
-        prefixWeight += weights[weightIndex];
+    for (sampleIndex = 0; sampleIndex < 5; sampleIndex++) {
+        prefixWeight += weights[sampleIndex];
         if ((s32)choice->random % weightSum < prefixWeight) { /* PS1-layout: random halfword */
             break;
         }
     }
-    rec->f09 = D_80132EDC[weightIndex];
+    rec->f09 = D_80132EDC[sampleIndex];
     *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: clear both state bytes */
     if (rec->f09 == 5) {
         choice->movement = 1; /* PS1-layout: movement flag */
```

### hold-filtered-weight

Retain the table byte across the two consumers within the eligible branch.

Normal 24/525, 480/480 B.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2255,8 +2255,9 @@
         if (choice->previous == D_80132EDC[weightIndex] && choice->repeats >= 2) {
             D_80132ED4[weightIndex] = 0;
         } else {
-            weightSum += weights[weightIndex];
-            D_80132ED4[weightIndex] = weights[weightIndex];
+            u8 weight = weights[weightIndex];
+            D_80132ED4[weightIndex] = weight;
+            weightSum += weight;
         }
     }
     prefixWeight = 0;
```

## St1a_draw_packet_row (st1a/effects)

### panel-offset-induction

Use a running signed X coordinate for the nine positions. Keep the independent bounded panel counter and deterministic fourth halfword.

Normal 53/4588, 192/252 B.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1042,10 +1042,11 @@
     StgFx *rec = record;
     u8 panelIndex; /* ASM andi at 80129758/801297D4 narrows the counter; u32: 54 lines, 188/252 B versus 44 lines, 204/252 B. */
     u32 *packet;
-
-    for (panelIndex = 0; panelIndex < 9; panelIndex++) {
+    s32 x = -200;
+
+    for (panelIndex = 0; panelIndex < 9; panelIndex++, x += 50) {
         union { s16 half[4]; u32 word[2]; } point;
-        point.half[0] = panelIndex * 50 - 200;
+        point.half[0] = x;
         point.half[1] = rec->f1E;
         point.half[2] = 512;
         point.half[3] = 0;
```

### scalar-panel-point

Build each defined point word from explicit unsigned halfwords before allocating. Remove the union and keep the width and depth live across the allocation.

Normal 57/3620, 208/252 B.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1044,11 +1044,10 @@
     u32 *packet;

     for (panelIndex = 0; panelIndex < 9; panelIndex++) {
-        union { s16 half[4]; u32 word[2]; } point;
-        point.half[0] = panelIndex * 50 - 200;
-        point.half[1] = rec->f1E;
-        point.half[2] = 512;
-        point.half[3] = 0;
+        u32 xy, zp;
+        xy = (u16)(panelIndex * 50 - 200);
+        xy |= (u32)(u16)rec->f1E << 16;
+        zp = 512;
         packet = Effect_take_sprite_primitive();
         /* Texture/color fields, then the captured point and panel coordinates. */
         packet[1] = 0x2E202020;
@@ -1056,8 +1055,8 @@
         packet[5] = 0x002E005F;
         packet[7] = 0x1F40;
         packet[9] = 0x1F5F;
-        packet[2] = point.word[0];
-        packet[4] = point.word[1];
+        packet[2] = xy;
+        packet[4] = zp;
         packet[6] = 0x40;
         packet[8] = 0;
     }
```

### texture-halfword-pairs

Write the texture address and CLUT as their packed sixteen-bit halves, while preserving both initialized point words. Test the lifetime of the per-loop texture constants.

Normal 42/3564, 220/252 B.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1052,8 +1052,8 @@
         packet = Effect_take_sprite_primitive();
         /* Texture/color fields, then the captured point and panel coordinates. */
         packet[1] = 0x2E202020;
-        packet[3] = 0x3D480040;
-        packet[5] = 0x002E005F;
+        ((u16 *)&packet[3])[0] = 0x40; ((u16 *)&packet[3])[1] = 0x3D48;
+        ((u16 *)&packet[5])[0] = 0x5F; ((u16 *)&packet[5])[1] = 0x2E;
         packet[7] = 0x1F40;
         packet[9] = 0x1F5F;
         packet[2] = point.word[0];
```

## Stg_init_scaled_motion (st1a/boss_and_shots)

### sample-speed-table-offset

Share the mode displacement for the two post-call speed reads, after the initializer can update the record.

Normal 56/2685, 672/684 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2575,6 +2575,7 @@
 void Stg_init_scaled_motion(StgRec *record) {
     StgMove *motion=(StgMove *)record;
     VECTOR scale;
+    u32 table_offset = record->f03 * 2u;
     if (record->f03 < 2) {
         record->f78=PS1_A(D_801330E4);
         *(u32 *)((u8 *)record+0xBC)=0; /* PS1-layout: two adjacent halfwords. */
@@ -2583,10 +2584,11 @@
         record->f02=0x30; record->f00|=6;
         func_8002F9C4((u8 *)record,D_80133108);
         record->f02=0x32;
+        table_offset = record->f03 * 2u;
         record->f6E=0; record->f44=0;
-        record->f46=*PS1_P(u16,PS1_A(D_801330F0)+record->f03*2);
+        record->f46=*PS1_P(u16,PS1_A(D_801330F0)+table_offset);
         record->f48=0; record->f4C=0;
-        record->f4E=*PS1_P(u16,PS1_A(D_801330F8)+record->f03*2);
+        record->f4E=*PS1_P(u16,PS1_A(D_801330F8)+table_offset);
         motion->fix.x=(u32)(s32)motion->pos.x<<16;
         *(s16 *)((u8 *)record+0xAC)=motion->pos.x; /* PS1-layout: saved x halfword. */
         record->f50=0; record->fAE=motion->pos.y; record->fB0=motion->pos.z;
```

### scale-components-from-one-sample

Sample the signed scale after rotation and store its axes in Y/Z/X order, changing when the stack scale becomes live.

Normal 47/2333, 680/684 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2597,7 +2597,7 @@
         record->f09=rand()&15;
         record->f8C=0x200; record->f90=0; record->f94=0x200; record->f98=0; record->f9C=0x200;
         RotMatrixY((u32)record->f09<<8,(MATRIX *)((u8 *)record+0x8C)); /* PS1-layout */
-        scale.vx=scale.vy=scale.vz=record->f6E;
+        { s32 magnitude = record->f6E; scale.vy=magnitude; scale.vz=magnitude; scale.vx=magnitude; }
         ScaleMatrix((MATRIX *)((u8 *)record+0x8C),&scale); /* PS1-layout */
         MainGate_queue_scaled_motion_near_object(record);
     } else {
```

### signed-horizontal-velocity-pair

The horizontal velocity inputs and the multiplier are each signed halfwords. Both products fit s32. Capture the operands together before resetting any motion fields.

Normal 50/3620, 692/684 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2601,8 +2601,10 @@
         ScaleMatrix((MATRIX *)((u8 *)record+0x8C),&scale); /* PS1-layout */
         MainGate_queue_scaled_motion_near_object(record);
     } else {
+        s16 factor = D_801330F4[0];
+        s16 vx = record->f44, vz = record->f48;
         record->f46=0;
-        record->f44=(s32)((u32)(s32)record->f44*(u32)(s32)D_801330F4[0])>>8;
+        record->f44=(s32)(vx*factor)>>8;
         record->f78=PS1_A(D_801330E4);
         motion->fix.x=(u32)(s32)motion->pos.x<<16;
         record->f4C=0; record->f4E=0; record->f50=0;
@@ -2612,7 +2614,7 @@
         *(s16 *)((u8 *)record+0xAC)=motion->pos.x; /* PS1-layout */
         motion->fix.y=(u32)(s32)motion->pos.y<<16;
         motion->fix.z=(u32)(s32)motion->pos.z<<16;
-        record->f48=(s32)((u32)(s32)record->f48*(u32)(s32)D_801330F4[0])>>8;
+        record->f48=(s32)(vz*factor)>>8;
         motion->fix2=motion->fix; motion->pos2=motion->pos;
         record->f08=3;
     }
```

## St1d_step_burst_then_fade (st1d/stage_entry_and_path_actor)

### coordinate-origin-vector

Start from the real position-vector member, translate its PS1 address, then add a full unsigned index offset.

Normal 1/10, 520/520 B.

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
+                    fx->f38.x = PS1_P(SVECTOR, (u32)point_index * sizeof(SVECTOR) + PS1_A(&rec->f180[0]))[0].vx + sub->f38.x;
+                    fx->f38.y = PS1_P(SVECTOR, (u32)point_index * sizeof(SVECTOR) + PS1_A(&rec->f180[0]))[0].vy + sub->f38.y;
+                    fx->f38.z = PS1_P(SVECTOR, (u32)point_index * sizeof(SVECTOR) + PS1_A(&rec->f180[0]))[0].vz + sub->f38.z;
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

### index-first-vector

Use the byte offset as the first operand of the full-domain PS1 address addition.

Normal 1/10, 520/520 B.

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
+                    fx->f38.x = PS1_P(SVECTOR, (u32)point_index * sizeof(SVECTOR) + PS1_A(rec))[48].vx + sub->f38.x;
+                    fx->f38.y = PS1_P(SVECTOR, (u32)point_index * sizeof(SVECTOR) + PS1_A(rec))[48].vy + sub->f38.y;
+                    fx->f38.z = PS1_P(SVECTOR, (u32)point_index * sizeof(SVECTOR) + PS1_A(rec))[48].vz + sub->f38.z;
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

### owned-range-or-ram

Read owned points through the real vector array when the unsigned selector is within its eleven entries. Translate full PS1 addresses for every larger selector.

Normal 19/670, 528/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,25 +1370,26 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
+    SVECTOR *point;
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
+                    point = (u32)point_index < sizeof(rec->f180) / sizeof(rec->f180[0]) ? &rec->f180[point_index] : PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * sizeof(SVECTOR));
                     fx->f38.x = point->vx + sub->f38.x;
                     fx->f38.y = point->vy + sub->f38.y;
                     fx->f38.z = point->vz + sub->f38.z;
@@ -1406,8 +1407,11 @@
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

### point-address-early

Carry a full translated vector address rather than the index across allocation.

Normal 40/948, 516/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,29 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
+    u32 point_address;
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
+                point_address = (u32)point_index * sizeof(SVECTOR) + PS1_A(&rec->f180[0]);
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
+                    fx->f38.x = PS1_P(SVECTOR, point_address)[0].vx + sub->f38.x;
+                    fx->f38.y = PS1_P(SVECTOR, point_address)[0].vy + sub->f38.y;
+                    fx->f38.z = PS1_P(SVECTOR, point_address)[0].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1407,11 @@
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

### point-offset-early

Compute byte displacement from the table slot before the allocator, independently of the saved owner address.

Normal 23/410, 516/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,29 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
+    u32 point_offset;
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
+                point_offset = (u32)point_index * sizeof(SVECTOR);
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
+                    fx->f38.x = PS1_P(SVECTOR, point_offset + PS1_A(rec))[48].vx + sub->f38.x;
+                    fx->f38.y = PS1_P(SVECTOR, point_offset + PS1_A(rec))[48].vy + sub->f38.y;
+                    fx->f38.z = PS1_P(SVECTOR, point_offset + PS1_A(rec))[48].vz + sub->f38.z;
                 }
             }
         } else {
@@ -1406,8 +1407,11 @@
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

### ram-or-owned-range

Select the translated path first for the out-of-range case, using the actual address of the first owned slot as the integer base.

Normal 19/670, 528/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,25 +1370,26 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
+    SVECTOR *point;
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
+                    point = (u32)point_index >= 11u ? PS1_P(SVECTOR, PS1_A(&rec->f180[0]) + (u32)point_index * sizeof(SVECTOR)) : &rec->f180[point_index];
                     fx->f38.x = point->vx + sub->f38.x;
                     fx->f38.y = point->vy + sub->f38.y;
                     fx->f38.z = point->vz + sub->f38.z;
@@ -1406,8 +1407,11 @@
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

### separate-read-domains

Use separate, completely bounded native and translated reads of the three coordinates. This exposes the native element addressing independently of the full-domain fallback.

Normal 19/670, 528/520 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -1370,28 +1370,36 @@
 #ifdef NON_MATCHING
 void St1d_step_burst_then_fade(StgRec *rec) {
     St1dFxGrp *sub = (St1dFxGrp *)((u8 *)rec + 0x3E0); /* PS1-layout */
-    u32 row_index;
+    u8 position_row;
     s32 point_index;
+    SVECTOR *point;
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
+                    if ((u32)point_index < 11u) {
+                        point = &rec->f180[point_index];
+                        fx->f38.x = point->vx + sub->f38.x;
+                        fx->f38.y = point->vy + sub->f38.y;
+                        fx->f38.z = point->vz + sub->f38.z;
+                    } else {
+                        point = PS1_P(SVECTOR, PS1_A(rec) + 0x180u + (u32)point_index * sizeof(SVECTOR));
+                        fx->f38.x = point->vx + sub->f38.x;
+                        fx->f38.y = point->vy + sub->f38.y;
+                        fx->f38.z = point->vz + sub->f38.z;
+                    }
                 }
             }
         } else {
@@ -1406,8 +1414,11 @@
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

## Stg_step_scaled_motion (st1a/boss_and_shots)

### derive-saved-height-from-fixed

Derive the saved Y coordinate directly from the fixed accumulator too, preserving its data dependency through the two horizontal stores.

Normal 47/2301, 704/704 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2648,12 +2648,12 @@
     record->f46=(u16)record->f46+(u16)record->f4E;
     if(record->f03 == 0) { lower=record->f46; upper=limit=D_80133100[0]; }
     else { lower=limit=*PS1_P(s16,PS1_A(D_80133100)+record->f03*2); upper=record->f46; }
-    if(lower<upper) record->f46=limit;
+    if(lower<upper) { record->f46=limit; }
     ((StgMove *)record)->fix.y=(u32)((StgMove *)record)->fix.y+(u32)(record->f46*1024);
-    position->y=(u32)((StgMove *)record)->fix.y>>16;
+    { s32 y = ((StgMove *)record)->fix.y; position->y = y >> 16; }
     *(s16 *)((u8 *)record+0xAC)=position->x=(u32)((StgMove *)record)->fix.x>>16; /* PS1-layout: saved coordinate halfword. */
     record->fB0=position->z=(u32)((StgMove *)record)->fix.z>>16;
-    record->fAE=position->y;
+    record->fAE=((StgMove *)record)->fix.y >> 16;
     record->f6E=(u16)record->f6E+0x100;
     if(record->f6E<0) record->f6E=0;
     if(record->f03 != 0) {
```

### effect-position-snapshot

Use an actual position record for the three effect coordinates. Its fourth lane stays private. Check whether the extra stack object gives the missing frame.

Normal 78/3283, 740/704 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2640,8 +2640,9 @@
         record->state=8; record->f08++;
         effect=(StgFx *)func_80031618();
         if(effect != NULL) {
+            StgPos snapshot = *position;
             effect->kind=5; effect->f2=0x1D; effect->f0D=1; effect->f0E=1; effect->f3=2;
-            effect->f38.x=position->x; effect->f38.y=position->y; effect->f38.z=position->z;
+            effect->f38.x=snapshot.x; effect->f38.y=snapshot.y; effect->f38.z=snapshot.z;
         }
     }
     ((StgMove *)record)->fix2=((StgMove *)record)->fix; ((StgMove *)record)->pos2=((StgMove *)record)->pos;
```

### scale-components-from-one-sample

Sample the signed scale after rotation and store its axes in Y/Z/X order, changing when the stack scale becomes live.

Normal 49/2314, 704/704 B.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -2668,7 +2668,7 @@
     if(record->f6E>0x1000) record->f6E=0x1000;
     record->f8C=0x200; record->f90=0; record->f94=0x200; record->f98=0; record->f9C=0x200;
     RotMatrixY((u32)record->f09<<8,(MATRIX *)((u8 *)record+0x8C)); /* PS1-layout */
-    scale.vx=scale.vy=scale.vz=record->f6E;
+    { s32 magnitude = record->f6E; scale.vy=magnitude; scale.vz=magnitude; scale.vx=magnitude; }
     ScaleMatrix((MATRIX *)((u8 *)record+0x8C),&scale); /* PS1-layout */
     MainGate_queue_scaled_motion_near_object(record);
 }
```

## Stg_place_owner_orbit_sprite (st1a/effects)

### capture-geometry-index-at-final-trig

Reload the signed geometry index after the second trig call and use the same game offset for the radial distance and primitive size.

Normal 48/3920, 524/536 B.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1265,6 +1265,7 @@
     StgRec *player;
     s32 angle;
     s32 offset;
+    s32 geometry;
     u32 shade;
     u16 scene;

@@ -1278,17 +1279,22 @@
     sprite->f1C += offset;
     sprite->f1E -= *PS1_P(u16, PS1_A(D_80138DEC) + (s8)sprite->f0E * 8);
     offset = rcos(angle);
-    offset = (s32)((u32)offset * (u32)(s32)*PS1_P(s16, PS1_A(D_80138DEA) + (s8)sprite->f0E * 8)) >> 12;
+    geometry = (s8)sprite->f0E * 8;
+    offset = (s32)((u32)offset * (u32)(s32)*PS1_P(s16, PS1_A(D_80138DEA) + geometry)) >> 12;
     sprite->f20 += offset;
     sprite->f22 = *PS1_P(u8, PS1_A(D_80138D6C) + sprite->f0F * 2);
     sprite->f23 = *PS1_P(u8, PS1_A(D_80138D6D) + sprite->f0F * 2);
-    sprite->f24 = *PS1_P(s16, PS1_A(D_80138DE8) + (s8)sprite->f0E * 8);
+    sprite->f24 = *PS1_P(s16, PS1_A(D_80138DE8) + geometry);
     shade = sprite->f0B * 6u;
     sprite->f18 = 0x2E000000u | shade | (shade << 8) | (shade << 16);
     sprite->f14 = 0x3DC0002E;
     sprite->f26 = *PS1_P(u32, PS1_A(D_80138DC8) + (s8)sprite->f0D * 4);
     scene = *(u16 *)(D_800C4C48 + 8); /* PS1-layout: complete scene record halfword. */
-    if ((u16)(scene - 0x1B00) <= 0x100 && (scene & 255) == 0) {
+    if (scene == 0x1B00) {
+        sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);
+        scene = *(u16 *)(D_800C4C48 + 8);
+    }
+    if (scene == 0x1C00) {
         sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);
     }
 }
```

### scene-reload-and-high-shade

Restore the reload between two scene-specific stores. Assemble the doubled shade from high byte to low to preserve the data dependency.

Normal 54/3958, 532/536 B.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1284,11 +1284,15 @@
     sprite->f23 = *PS1_P(u8, PS1_A(D_80138D6D) + sprite->f0F * 2);
     sprite->f24 = *PS1_P(s16, PS1_A(D_80138DE8) + (s8)sprite->f0E * 8);
     shade = sprite->f0B * 6u;
-    sprite->f18 = 0x2E000000u | shade | (shade << 8) | (shade << 16);
+    sprite->f18 = ((shade << 16) | ((shade << 8) | 0x2E000000u)) | shade;
     sprite->f14 = 0x3DC0002E;
     sprite->f26 = *PS1_P(u32, PS1_A(D_80138DC8) + (s8)sprite->f0D * 4);
     scene = *(u16 *)(D_800C4C48 + 8); /* PS1-layout: complete scene record halfword. */
-    if ((u16)(scene - 0x1B00) <= 0x100 && (scene & 255) == 0) {
+    if (scene == 0x1B00) {
+        sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);
+        scene = *(u16 *)(D_800C4C48 + 8);
+    }
+    if (scene == 0x1C00) {
         sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);
     }
 }
```

### scene-reload-shade-product

Use the repeated-byte multiplier for the untruncated six-times intensity and measure the scene-reload and colour sequence.

Normal 58/3753, 532/536 B.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -1283,12 +1283,16 @@
     sprite->f22 = *PS1_P(u8, PS1_A(D_80138D6C) + sprite->f0F * 2);
     sprite->f23 = *PS1_P(u8, PS1_A(D_80138D6D) + sprite->f0F * 2);
     sprite->f24 = *PS1_P(s16, PS1_A(D_80138DE8) + (s8)sprite->f0E * 8);
-    shade = sprite->f0B * 6u;
-    sprite->f18 = 0x2E000000u | shade | (shade << 8) | (shade << 16);
+    shade = sprite->f0B * 3u;
+    sprite->f18 = (shade << 17) | ((shade << 9) | 0x2E000000u) | (shade << 1);
     sprite->f14 = 0x3DC0002E;
     sprite->f26 = *PS1_P(u32, PS1_A(D_80138DC8) + (s8)sprite->f0D * 4);
     scene = *(u16 *)(D_800C4C48 + 8); /* PS1-layout: complete scene record halfword. */
-    if ((u16)(scene - 0x1B00) <= 0x100 && (scene & 255) == 0) {
+    if (scene == 0x1B00) {
+        sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);
+        scene = *(u16 *)(D_800C4C48 + 8);
+    }
+    if (scene == 0x1C00) {
         sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);
     }
 }
```

## St17_draw_sphere_quads (st17/point_actors_shots)

### angle-pair-cursor-and-red

Use the current pair as an induction pointer. The elevation is consumed before the first two trig calls and azimuth afterwards.

Normal 71/4392, 456/496 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -4151,6 +4151,7 @@
     StgPos pos;
     u32 i;
     u32 c;
+    u32 red;
     s32 radius;
     s32 sy;
     s16 h;
@@ -4160,24 +4161,25 @@
     PS1_RESIDUE(pos.w); /* never written: the primitive copies the whole word */
     ang = (u8 *)fx + 0x28; /* PS1-layout: the 12 angle pairs of the record */
     c = (u8)(fx->f0F * 6);
+    red = c << 16;
     radius = (s8)fx->f0D * 2 + 0x64;
     i = 0;
     do {
-        a = ang[(i & 0xFF) * 2 + 1] << 7;
+        a = ang[1] << 7;
         sy = rsin(a) * radius >> 12;
         h = rcos(a) * radius >> 12;
-        b = ang[(i & 0xFF) * 2] << 7;
+        b = ang[0] << 7;
         pos.x = fx->f1C + (rcos(b) * h >> 12);
         pos.z = fx->f20 + (rsin(b) * h >> 12);
         pos.y = fx->f1E + sy;
         packet = Effect_take_sprite_primitive();
-        packet[1] = (c << 16) | (c << 8 | 0x2E000000) | c;
+        packet[1] = red | ((c << 8) | (0x2E000000 | c));
         packet[3] = 0x3D480040;
         packet[5] = 0x4E005F;
         packet[7] = 0x1F40;
         packet[9] = 0x1F5F;
-        packet[2] = *(u32 *)&pos.x;     /* PS1-layout: x, y */
-        packet[4] = *(u32 *)&pos.z;     /* PS1-layout: z, w */
+        packet[2] = PS1_GET_HALF_PAIR_WORD(pos.x, pos.y);     /* PS1-layout: x, y */
+        packet[4] = PS1_GET_HALF_PAIR_WORD(pos.z, pos.w);     /* PS1-layout: z, w */
         switch (D_800C4C50) {
         case 5:
         default:
@@ -4187,6 +4189,7 @@
             packet[6] = (s8)fx->f0D + 0x82;
             break;
         }
+        ang += 2;
         i++;
         packet[8] = 0;
     } while ((i & 0xFF) < 0xC);
```

### signed-radius-and-mode-depth

Separate signed size and scene-dependent primitive depth. Retain the call-visible depth reload after allocation.

Normal 41/2315, 480/496 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -4151,7 +4151,8 @@
     StgPos pos;
     u32 i;
     u32 c;
-    s32 radius;
+    u32 red;
+    s16 radius;
     s32 sy;
     s16 h;
     u32 a;
@@ -4160,6 +4161,7 @@
     PS1_RESIDUE(pos.w); /* never written: the primitive copies the whole word */
     ang = (u8 *)fx + 0x28; /* PS1-layout: the 12 angle pairs of the record */
     c = (u8)(fx->f0F * 6);
+    red = c << 16;
     radius = (s8)fx->f0D * 2 + 0x64;
     i = 0;
     do {
@@ -4171,20 +4173,20 @@
         pos.z = fx->f20 + (rsin(b) * h >> 12);
         pos.y = fx->f1E + sy;
         packet = Effect_take_sprite_primitive();
-        packet[1] = (c << 16) | (c << 8 | 0x2E000000) | c;
+        packet[1] = red | ((c << 8) | (0x2E000000 | c));
         packet[3] = 0x3D480040;
         packet[5] = 0x4E005F;
         packet[7] = 0x1F40;
         packet[9] = 0x1F5F;
-        packet[2] = *(u32 *)&pos.x;     /* PS1-layout: x, y */
-        packet[4] = *(u32 *)&pos.z;     /* PS1-layout: z, w */
+        packet[2] = PS1_GET_HALF_PAIR_WORD(pos.x, pos.y);     /* PS1-layout: x, y */
+        packet[4] = PS1_GET_HALF_PAIR_WORD(pos.z, pos.w);     /* PS1-layout: z, w */
         switch (D_800C4C50) {
         case 5:
         default:
-            packet[6] = (s8)fx->f0D + 0x50;
+            packet[6] = (s32)(s8)fx->f0D + 0x50;
             break;
         case 7:
-            packet[6] = (s8)fx->f0D + 0x82;
+            packet[6] = (s32)(s8)fx->f0D + 0x82;
             break;
         }
         i++;
```

### split-position-and-high-red

Keep the high shade lane across trig calls. Read the assembled coordinate pairs with the registered primitive macros.

Normal 65/4189, 464/496 B.

```diff
--- src/ovl/st17/point_actors_shots.c
+++ src/ovl/st17/point_actors_shots.c
@@ -4151,6 +4151,7 @@
     StgPos pos;
     u32 i;
     u32 c;
+    u32 red;
     s32 radius;
     s32 sy;
     s16 h;
@@ -4160,6 +4161,7 @@
     PS1_RESIDUE(pos.w); /* never written: the primitive copies the whole word */
     ang = (u8 *)fx + 0x28; /* PS1-layout: the 12 angle pairs of the record */
     c = (u8)(fx->f0F * 6);
+    red = c << 16;
     radius = (s8)fx->f0D * 2 + 0x64;
     i = 0;
     do {
@@ -4171,13 +4173,13 @@
         pos.z = fx->f20 + (rsin(b) * h >> 12);
         pos.y = fx->f1E + sy;
         packet = Effect_take_sprite_primitive();
-        packet[1] = (c << 16) | (c << 8 | 0x2E000000) | c;
+        packet[1] = red | ((c << 8) | (0x2E000000 | c));
         packet[3] = 0x3D480040;
         packet[5] = 0x4E005F;
         packet[7] = 0x1F40;
         packet[9] = 0x1F5F;
-        packet[2] = *(u32 *)&pos.x;     /* PS1-layout: x, y */
-        packet[4] = *(u32 *)&pos.z;     /* PS1-layout: z, w */
+        packet[2] = PS1_GET_HALF_PAIR_WORD(pos.x, pos.y);     /* PS1-layout: x, y */
+        packet[4] = PS1_GET_HALF_PAIR_WORD(pos.z, pos.w);     /* PS1-layout: z, w */
         switch (D_800C4C50) {
         case 5:
         default:
```

## St19_sparks_step_draw (st19/sparks_and_particles)

### indexed-counter-and-next

Retain the pre-update counter as a byte, derive the next counter into a second byte and use that value for the vertex shade. Preserve the post-rsin reload.

Normal 75/4641, 376/436 B.

```diff
--- src/ovl/st19/sparks_and_particles.c
+++ src/ovl/st19/sparks_and_particles.c
@@ -559,12 +559,10 @@
         s32 shade, radius;
         s16 vertex_words[4];
         u32 counter_value;
-        if (*spark_counter < 0x80) {
-            *spark_counter = *spark_counter + 1;
-        } else {
-            *spark_counter = 0;
-        }
-        shade = 0x40 - ((*spark_counter >> 3) << 2);
+        u8 current = *spark_counter;
+        u8 next = current < 0x80 ? current + 1 : 0;
+        *spark_counter = next;
+        shade = 0x40 - ((next >> 3) << 2);
         radius = ((rsin((rec->f0E & 0x7F) << 5) * 0x3C) >> 12) + 0x50;
         counter_value = *spark_counter;
         vertex_words[0] = rec->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
```

### loop-over-record-pairs

Walk a counter pointer together with the bounded byte index. Keep the pointer live across both trig calls and primitive allocation.

Normal 77/4467, 376/436 B.

```diff
--- src/ovl/st19/sparks_and_particles.c
+++ src/ovl/st19/sparks_and_particles.c
@@ -553,8 +553,8 @@
 u32 *Effect_take_sprite_primitive(void);
 void St19_sparks_step_draw(StgRec *rec) {
     u8 spark_index;
-    for (spark_index = 0; spark_index < 16; spark_index++) {
-        u8 *spark_counter = (u8 *)rec + 0x28 + spark_index * 2; /* PS1-layout: the counter bytes at +0x28, 2 apart */
+    u8 *spark_counter = (u8 *)rec + 0x28;
+    for (spark_index = 0; spark_index < 16; spark_index++, spark_counter += 2) { /* PS1-layout: the counter bytes at +0x28, 2 apart */
         u32 *pkt;
         s32 shade, radius;
         s16 vertex_words[4];
```

### rotate-sample-after-primitive

Keep vertex and shade calculations before the allocator. Bind the unsigned width once, before packet setup, separate from the trig argument.

Normal 78/4056, 384/436 B.

```diff
--- src/ovl/st19/sparks_and_particles.c
+++ src/ovl/st19/sparks_and_particles.c
@@ -559,6 +559,7 @@
         s32 shade, radius;
         s16 vertex_words[4];
         u32 counter_value;
+        u16 width;
         if (*spark_counter < 0x80) {
             *spark_counter = *spark_counter + 1;
         } else {
@@ -570,6 +571,7 @@
         vertex_words[0] = rec->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
         vertex_words[2] = *(u16 *)&rec->f20; /* PS1-layout: the low halfword */
         vertex_words[1] = *(u16 *)((u8 *)rec + 0x1E) - (*spark_counter << 2); /* PS1-layout */
+        width = (counter_value >> 1) + 0x14;
         pkt = Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
         shade &= 0xFF;
         pkt[3] = 0x3D480040;
@@ -577,7 +579,7 @@
         pkt[5] = 0x2E005F;
         pkt[7] = 0x1F40;
         pkt[9] = 0x1F5F;
-        pkt[6] = (u16)((counter_value >> 1) + 0x14);
+        pkt[6] = width;
         pkt[8] = 0;
         PS1_RESIDUE(vertex_words[3]); /* the word copy below takes vertex_words[3] too; the original leaves it as stack residue */
         pkt[2] = *(u32 *)&vertex_words[0]; /* PS1-layout */
```

## Stg_watch_update (st0e/text_80109094)

### falling-bit-mask

Test previous-and-not-current directly in each handler. This removes a live XOR operand before the class-specific action and keeps the post-call id reload.

Normal 87/3925, 1212/1216 B.

```diff
--- src/ovl/st0e/text_80109094.c
+++ src/ovl/st0e/text_80109094.c
@@ -113,7 +113,7 @@
                             switch (Pool_class_of_id(code[0])) {
                             case 0x20:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_80110CCC, code[0]) != 0) {
+                                if (((~(u32)D_800987E8 & (u32)D_80110CCC) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
@@ -122,7 +122,7 @@
                                 break;
                             case 0x40:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_80110CC8, code[0]) != 0) {
+                                if (((~(u32)D_80098B20[0] & (u32)D_80110CC8) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -131,7 +131,7 @@
                                 break;
                             case 0x60:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_80110CD0, code[0]) != 0) {
+                                if (((~(u32)D_800987CC & (u32)D_80110CD0) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -140,7 +140,7 @@
                                 break;
                             case 0xE0:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_80110CD4, code[0]) != 0) {
+                                if (((~(u32)D_800989CC & (u32)D_80110CD4) & (0x80000000u >> (code[0] & 31))) != 0) {
                                 notify:
                                     code += 2;
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
@@ -186,7 +186,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if (((~(u32)cur & (u32)prev) & (0x80000000u >> (code[0] & 31))) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
                     }
                     code += 2;
```

### falling-bit-sign-position

Shift the changed-and-previous word toward its high bit. This places the class mask in the variable shift operand without moving a load across a callback.

Normal 78/4835, 1212/1216 B.

```diff
--- src/ovl/st0e/text_80109094.c
+++ src/ovl/st0e/text_80109094.c
@@ -113,7 +113,7 @@
                             switch (Pool_class_of_id(code[0])) {
                             case 0x20:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_80110CCC, code[0]) != 0) {
+                                if ((((~(u32)D_800987E8 & (u32)D_80110CCC) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
@@ -122,7 +122,7 @@
                                 break;
                             case 0x40:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_80110CC8, code[0]) != 0) {
+                                if ((((~(u32)D_80098B20[0] & (u32)D_80110CC8) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -131,7 +131,7 @@
                                 break;
                             case 0x60:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_80110CD0, code[0]) != 0) {
+                                if ((((~(u32)D_800987CC & (u32)D_80110CD0) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -140,7 +140,7 @@
                                 break;
                             case 0xE0:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_80110CD4, code[0]) != 0) {
+                                if ((((~(u32)D_800989CC & (u32)D_80110CD4) << (code[0] & 31)) & 0x80000000u) != 0) {
                                 notify:
                                     code += 2;
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
@@ -186,7 +186,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if ((((~(u32)cur & (u32)prev) << (code[0] & 31)) & 0x80000000u) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
                     }
                     code += 2;
```

### short-circuit-previous

Split only the equal-key notification path into a prior-bit gate followed by the current-bit test to change the saved values at dispatch convergence.

Normal 79/2675, 1216/1216 B.

```diff
--- src/ovl/st0e/text_80109094.c
+++ src/ovl/st0e/text_80109094.c
@@ -186,7 +186,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if ((prev & (0x80000000u >> (code[0] & 31))) && !(cur & (0x80000000u >> (code[0] & 31)))) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
                     }
                     code += 2;
```

## Stg_watch_update (st14/stage_objects)

### falling-bit-mask

Test previous-and-not-current directly in each handler. This removes a live XOR operand before the class-specific action and keeps the post-call id reload.

Normal 87/3925, 1212/1216 B.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -143,7 +143,7 @@
                             switch (Pool_class_of_id(code[0])) {
                             case 0x20:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_80116254, code[0]) != 0) {
+                                if (((~(u32)D_800987E8 & (u32)D_80116254) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
@@ -152,7 +152,7 @@
                                 break;
                             case 0x40:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_80116250, code[0]) != 0) {
+                                if (((~(u32)D_80098B20[0] & (u32)D_80116250) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -161,7 +161,7 @@
                                 break;
                             case 0x60:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_80116258, code[0]) != 0) {
+                                if (((~(u32)D_800987CC & (u32)D_80116258) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -170,7 +170,7 @@
                                 break;
                             case 0xE0:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_8011625C, code[0]) != 0) {
+                                if (((~(u32)D_800989CC & (u32)D_8011625C) & (0x80000000u >> (code[0] & 31))) != 0) {
                                 notify:
                                     code += 2;
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
@@ -216,7 +216,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if (((~(u32)cur & (u32)prev) & (0x80000000u >> (code[0] & 31))) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
                     }
                     code += 2;
```

### falling-bit-sign-position

Shift the changed-and-previous word toward its high bit. This places the class mask in the variable shift operand without moving a load across a callback.

Normal 78/4835, 1212/1216 B.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -143,7 +143,7 @@
                             switch (Pool_class_of_id(code[0])) {
                             case 0x20:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_80116254, code[0]) != 0) {
+                                if ((((~(u32)D_800987E8 & (u32)D_80116254) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
@@ -152,7 +152,7 @@
                                 break;
                             case 0x40:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_80116250, code[0]) != 0) {
+                                if ((((~(u32)D_80098B20[0] & (u32)D_80116250) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -161,7 +161,7 @@
                                 break;
                             case 0x60:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_80116258, code[0]) != 0) {
+                                if ((((~(u32)D_800987CC & (u32)D_80116258) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -170,7 +170,7 @@
                                 break;
                             case 0xE0:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_8011625C, code[0]) != 0) {
+                                if ((((~(u32)D_800989CC & (u32)D_8011625C) << (code[0] & 31)) & 0x80000000u) != 0) {
                                 notify:
                                     code += 2;
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
@@ -216,7 +216,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if ((((~(u32)cur & (u32)prev) << (code[0] & 31)) & 0x80000000u) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
                     }
                     code += 2;
```

### short-circuit-previous

Split only the equal-key notification path into a prior-bit gate followed by the current-bit test to change the saved values at dispatch convergence.

Normal 79/2675, 1216/1216 B.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -216,7 +216,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if ((prev & (0x80000000u >> (code[0] & 31))) && !(cur & (0x80000000u >> (code[0] & 31)))) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
                     }
                     code += 2;
```

## Stg_fx_sparks_update (st0e/text_80109094)

### inline-height

Compute height directly into the stored Y coordinate after the yaw projections, removing the height live range. Trig calls are the pure lookup helpers.

Normal 144/8167, 892/864 B.

```diff
--- src/ovl/st0e/text_80109094.c
+++ src/ovl/st0e/text_80109094.c
@@ -2623,18 +2623,16 @@
         if (ents[i].f2 == 0) {
             s32 angle = (s16)((u32)ents[i].f1 << 8);
             s32 yaw = ents[i].f0 << 7;
-            s32 radial, height, brightness;
+            s32 radial, brightness;
             SVECTOR p0, p1;
             radial = (rsin(angle) * ents[i].f6) >> 12;
-            height = (rcos(angle) * ents[i].f6) >> 12;
             p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
             p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p0.vy = owner->f38.y + height;
+            p0.vy = owner->f38.y + ((rcos(angle) * ents[i].f6) >> 12);
             radial = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            height = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
             p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
             p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            p1.vy = owner->f38.y + ((rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12);
             brightness = ents[i].f6 >= 24 ? 16 : ents[i].f6 - 8;
             {
                 /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
```

### padded-vector-copy

Initialize the two endpoint pads and use fixed-width byte copies from the defined SVECTOR representations to the by-value point arguments. Compare the 0x60 target frame and outgoing word moves.

Normal 92/4835, 848/864 B.

```diff
--- src/ovl/st0e/text_80109094.c
+++ src/ovl/st0e/text_80109094.c
@@ -2639,8 +2639,11 @@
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

### radial-halfword

The next two yaw projections take only the signed low half of radial. Define that actual intermediate width and preserve the height computation.

Normal 103/5603, 904/864 B.

```diff
--- src/ovl/st0e/text_80109094.c
+++ src/ovl/st0e/text_80109094.c
@@ -2623,17 +2623,18 @@
         if (ents[i].f2 == 0) {
             s32 angle = (s16)((u32)ents[i].f1 << 8);
             s32 yaw = ents[i].f0 << 7;
-            s32 radial, height, brightness;
+            s16 radial;
+            s32 height, brightness;
             SVECTOR p0, p1;
             radial = (rsin(angle) * ents[i].f6) >> 12;
             height = (rcos(angle) * ents[i].f6) >> 12;
-            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p0.vx = owner->f38.x + ((rsin(yaw) * radial) >> 12);
+            p0.vz = owner->f38.z + ((rcos(yaw) * radial) >> 12);
             p0.vy = owner->f38.y + height;
             radial = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
             height = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p1.vx = owner->f38.x + ((rsin(yaw) * radial) >> 12);
+            p1.vz = owner->f38.z + ((rcos(yaw) * radial) >> 12);
             p1.vy = owner->f38.y + height;
             brightness = ents[i].f6 >= 24 ? 16 : ents[i].f6 - 8;
             {
```

## Stg_fx_sparks_update (st1a/effects)

### inline-height

Compute height directly into the stored Y coordinate after the yaw projections, removing the height live range. Trig calls are the pure lookup helpers.

Normal 144/8167, 892/864 B.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -841,18 +841,16 @@
         if (ents[i].b2 == 0) {
             s32 angle = (s16)((u32)ents[i].b1 << 8);
             s32 yaw = ents[i].b0 << 7;
-            s32 radial, height, brightness;
+            s32 radial, brightness;
             SVECTOR p0, p1;
             radial = (rsin(angle) * ents[i].h6) >> 12;
-            height = (rcos(angle) * ents[i].h6) >> 12;
             p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
             p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p0.vy = owner->f38.y + height;
+            p0.vy = owner->f38.y + ((rcos(angle) * ents[i].h6) >> 12);
             radial = (rsin(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
-            height = (rcos(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
             p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
             p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            p1.vy = owner->f38.y + ((rcos(angle) * (ents[i].h6 + ents[i].b3)) >> 12);
             brightness = ents[i].h6 >= 24 ? 16 : ents[i].h6 - 8;
             {
                 /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
```

### padded-vector-copy

Initialize the two endpoint pads and use fixed-width byte copies from the defined SVECTOR representations to the by-value point arguments. Compare the 0x60 target frame and outgoing word moves.

Normal 92/4835, 848/864 B.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -857,8 +857,11 @@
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
             if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents[i].b4 != 2)
```

### radial-halfword

The next two yaw projections take only the signed low half of radial. Define that actual intermediate width and preserve the height computation.

Normal 103/5603, 904/864 B.

```diff
--- src/ovl/st1a/effects.c
+++ src/ovl/st1a/effects.c
@@ -841,17 +841,18 @@
         if (ents[i].b2 == 0) {
             s32 angle = (s16)((u32)ents[i].b1 << 8);
             s32 yaw = ents[i].b0 << 7;
-            s32 radial, height, brightness;
+            s16 radial;
+            s32 height, brightness;
             SVECTOR p0, p1;
             radial = (rsin(angle) * ents[i].h6) >> 12;
             height = (rcos(angle) * ents[i].h6) >> 12;
-            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p0.vx = owner->f38.x + ((rsin(yaw) * radial) >> 12);
+            p0.vz = owner->f38.z + ((rcos(yaw) * radial) >> 12);
             p0.vy = owner->f38.y + height;
             radial = (rsin(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
             height = (rcos(angle) * (ents[i].h6 + ents[i].b3)) >> 12;
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p1.vx = owner->f38.x + ((rsin(yaw) * radial) >> 12);
+            p1.vz = owner->f38.z + ((rcos(yaw) * radial) >> 12);
             p1.vy = owner->f38.y + height;
             brightness = ents[i].h6 >= 24 ? 16 : ents[i].h6 - 8;
             {
```

## Stg_fx_sparks_update (st14/stage_objects)

### inline-height

Compute height directly into the stored Y coordinate after the yaw projections, removing the height live range. Trig calls are the pure lookup helpers.

Normal 144/8319, 892/864 B.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -2488,21 +2488,19 @@
         if (ents[i].f2 == 0) {
             s32 angle = (s16)((u32)ents[i].f1 << 8);
             s32 yaw = ents[i].f0 << 7;
-            s32 radial, height, brightness;
+            s32 radial, brightness;
             SVECTOR p0, p1;
             /* The asm leaves sp+0x28..0x37 unused, covered by same-file
              * Stg_door_open_on_flag_7B1_at_tile (11-07 rule); 8 bytes of locals give the 0x60 frame. */
             s32 unused[2];
             radial = (rsin(angle) * ents[i].f6) >> 12;
-            height = (rcos(angle) * ents[i].f6) >> 12;
             p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
             p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p0.vy = owner->f38.y + height;
+            p0.vy = owner->f38.y + ((rcos(angle) * ents[i].f6) >> 12);
             radial = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            height = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
             p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
             p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
-            p1.vy = owner->f38.y + height;
+            p1.vy = owner->f38.y + ((rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12);
             brightness = ents[i].f6 >= 24 ? 16 : ents[i].f6 - 8;
             {
                 /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
```

### padded-vector-copy

Initialize the two endpoint pads and use fixed-width byte copies from the defined SVECTOR representations to the by-value point arguments. Compare the 0x60 target frame and outgoing word moves.

Normal 92/4995, 848/864 B.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -2507,8 +2507,11 @@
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

### radial-halfword

The next two yaw projections take only the signed low half of radial. Define that actual intermediate width and preserve the height computation.

Normal 103/5771, 904/864 B.

```diff
--- src/ovl/st14/stage_objects.c
+++ src/ovl/st14/stage_objects.c
@@ -2488,20 +2488,21 @@
         if (ents[i].f2 == 0) {
             s32 angle = (s16)((u32)ents[i].f1 << 8);
             s32 yaw = ents[i].f0 << 7;
-            s32 radial, height, brightness;
+            s16 radial;
+            s32 height, brightness;
             SVECTOR p0, p1;
             /* The asm leaves sp+0x28..0x37 unused, covered by same-file
              * Stg_door_open_on_flag_7B1_at_tile (11-07 rule); 8 bytes of locals give the 0x60 frame. */
             s32 unused[2];
             radial = (rsin(angle) * ents[i].f6) >> 12;
             height = (rcos(angle) * ents[i].f6) >> 12;
-            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p0.vx = owner->f38.x + ((rsin(yaw) * radial) >> 12);
+            p0.vz = owner->f38.z + ((rcos(yaw) * radial) >> 12);
             p0.vy = owner->f38.y + height;
             radial = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
             height = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
-            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
-            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
+            p1.vx = owner->f38.x + ((rsin(yaw) * radial) >> 12);
+            p1.vz = owner->f38.z + ((rcos(yaw) * radial) >> 12);
             p1.vy = owner->f38.y + height;
             brightness = ents[i].f6 >= 24 ? 16 : ents[i].f6 - 8;
             {
```

## Stg_watch_update (st13/objects_and_actors)

### falling-bit-mask

Test previous-and-not-current directly in each handler. This removes a live XOR operand before the class-specific action and keeps the post-call id reload.

Normal 110/4581, 1212/1216 B.

```diff
--- src/ovl/st13/objects_and_actors.c
+++ src/ovl/st13/objects_and_actors.c
@@ -194,7 +194,7 @@
                             switch (Pool_class_of_id(code[0])) {
                             case 0x20:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_80118C90, code[0]) != 0) {
+                                if (((~(u32)D_800987E8 & (u32)D_80118C90) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
@@ -203,7 +203,7 @@
                                 break;
                             case 0x40:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_80118C8C, code[0]) != 0) {
+                                if (((~(u32)D_80098B20[0] & (u32)D_80118C8C) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -212,7 +212,7 @@
                                 break;
                             case 0x60:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_80118C94, code[0]) != 0) {
+                                if (((~(u32)D_800987CC & (u32)D_80118C94) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -221,7 +221,7 @@
                                 break;
                             case 0xE0:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_80118C98, code[0]) != 0) {
+                                if (((~(u32)D_800989CC & (u32)D_80118C98) & (0x80000000u >> (code[0] & 31))) != 0) {
                                 notify:
                                     code += 2;
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
@@ -267,7 +267,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if (((~(u32)cur & (u32)prev) & (0x80000000u >> (code[0] & 31))) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                     }
                     code += 2;
```

### falling-bit-sign-position

Shift the changed-and-previous word toward its high bit. This places the class mask in the variable shift operand without moving a load across a callback.

Normal 101/5516, 1212/1216 B.

```diff
--- src/ovl/st13/objects_and_actors.c
+++ src/ovl/st13/objects_and_actors.c
@@ -194,7 +194,7 @@
                             switch (Pool_class_of_id(code[0])) {
                             case 0x20:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_80118C90, code[0]) != 0) {
+                                if ((((~(u32)D_800987E8 & (u32)D_80118C90) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
@@ -203,7 +203,7 @@
                                 break;
                             case 0x40:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_80118C8C, code[0]) != 0) {
+                                if ((((~(u32)D_80098B20[0] & (u32)D_80118C8C) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -212,7 +212,7 @@
                                 break;
                             case 0x60:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_80118C94, code[0]) != 0) {
+                                if ((((~(u32)D_800987CC & (u32)D_80118C94) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -221,7 +221,7 @@
                                 break;
                             case 0xE0:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_80118C98, code[0]) != 0) {
+                                if ((((~(u32)D_800989CC & (u32)D_80118C98) << (code[0] & 31)) & 0x80000000u) != 0) {
                                 notify:
                                     code += 2;
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
@@ -267,7 +267,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if ((((~(u32)cur & (u32)prev) << (code[0] & 31)) & 0x80000000u) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                     }
                     code += 2;
```

### short-circuit-previous

Split only the equal-key notification path into a prior-bit gate followed by the current-bit test to change the saved values at dispatch convergence.

Normal 102/3331, 1216/1216 B.

```diff
--- src/ovl/st13/objects_and_actors.c
+++ src/ovl/st13/objects_and_actors.c
@@ -267,7 +267,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if ((prev & (0x80000000u >> (code[0] & 31))) && !(cur & (0x80000000u >> (code[0] & 31)))) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                     }
                     code += 2;
```

## Stg_watch_update (st1a/quad_actors_shutters)

### falling-bit-mask

Test previous-and-not-current directly in each handler. This removes a live XOR operand before the class-specific action and keeps the post-call id reload.

Normal 110/4581, 1212/1216 B.

```diff
--- src/ovl/st1a/quad_actors_shutters.c
+++ src/ovl/st1a/quad_actors_shutters.c
@@ -112,7 +112,7 @@
                             switch (Pool_class_of_id(code[0])) {
                             case 0x20:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_80139750, code[0]) != 0) {
+                                if (((~(u32)D_800987E8 & (u32)D_80139750) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
@@ -121,7 +121,7 @@
                                 break;
                             case 0x40:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_8013974C, code[0]) != 0) {
+                                if (((~(u32)D_80098B20[0] & (u32)D_8013974C) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -130,7 +130,7 @@
                                 break;
                             case 0x60:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_80139754, code[0]) != 0) {
+                                if (((~(u32)D_800987CC & (u32)D_80139754) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -139,7 +139,7 @@
                                 break;
                             case 0xE0:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_80139758, code[0]) != 0) {
+                                if (((~(u32)D_800989CC & (u32)D_80139758) & (0x80000000u >> (code[0] & 31))) != 0) {
                                 notify:
                                     code += 2;
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
@@ -185,7 +185,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if (((~(u32)cur & (u32)prev) & (0x80000000u >> (code[0] & 31))) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                     }
                     code += 2;
```

### falling-bit-sign-position

Shift the changed-and-previous word toward its high bit. This places the class mask in the variable shift operand without moving a load across a callback.

Normal 101/5516, 1212/1216 B.

```diff
--- src/ovl/st1a/quad_actors_shutters.c
+++ src/ovl/st1a/quad_actors_shutters.c
@@ -112,7 +112,7 @@
                             switch (Pool_class_of_id(code[0])) {
                             case 0x20:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_80139750, code[0]) != 0) {
+                                if ((((~(u32)D_800987E8 & (u32)D_80139750) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
@@ -121,7 +121,7 @@
                                 break;
                             case 0x40:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_8013974C, code[0]) != 0) {
+                                if ((((~(u32)D_80098B20[0] & (u32)D_8013974C) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -130,7 +130,7 @@
                                 break;
                             case 0x60:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_80139754, code[0]) != 0) {
+                                if ((((~(u32)D_800987CC & (u32)D_80139754) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -139,7 +139,7 @@
                                 break;
                             case 0xE0:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_80139758, code[0]) != 0) {
+                                if ((((~(u32)D_800989CC & (u32)D_80139758) << (code[0] & 31)) & 0x80000000u) != 0) {
                                 notify:
                                     code += 2;
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
@@ -185,7 +185,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if ((((~(u32)cur & (u32)prev) << (code[0] & 31)) & 0x80000000u) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                     }
                     code += 2;
```

### short-circuit-previous

Split only the equal-key notification path into a prior-bit gate followed by the current-bit test to change the saved values at dispatch convergence.

Normal 102/3331, 1216/1216 B.

```diff
--- src/ovl/st1a/quad_actors_shutters.c
+++ src/ovl/st1a/quad_actors_shutters.c
@@ -185,7 +185,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if ((prev & (0x80000000u >> (code[0] & 31))) && !(cur & (0x80000000u >> (code[0] & 31)))) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                     }
                     code += 2;
```

## Stg_watch_update (st1d/key_door)

### falling-bit-mask

Test previous-and-not-current directly in each handler. This removes a live XOR operand before the class-specific action and keeps the post-call id reload.

Normal 110/4581, 1212/1216 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -103,7 +103,7 @@
                             switch (Pool_class_of_id(code[0])) {
                             case 0x20:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_8011A6CC, code[0]) != 0) {
+                                if (((~(u32)D_800987E8 & (u32)D_8011A6CC) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
@@ -112,7 +112,7 @@
                                 break;
                             case 0x40:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_8011A6C8, code[0]) != 0) {
+                                if (((~(u32)D_80098B20[0] & (u32)D_8011A6C8) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -121,7 +121,7 @@
                                 break;
                             case 0x60:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_8011A6D0, code[0]) != 0) {
+                                if (((~(u32)D_800987CC & (u32)D_8011A6D0) & (0x80000000u >> (code[0] & 31))) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -130,7 +130,7 @@
                                 break;
                             case 0xE0:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_8011A6D4, code[0]) != 0) {
+                                if (((~(u32)D_800989CC & (u32)D_8011A6D4) & (0x80000000u >> (code[0] & 31))) != 0) {
                                 notify:
                                     code += 2;
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
@@ -176,7 +176,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if (((~(u32)cur & (u32)prev) & (0x80000000u >> (code[0] & 31))) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                     }
                     code += 2;
```

### falling-bit-sign-position

Shift the changed-and-previous word toward its high bit. This places the class mask in the variable shift operand without moving a load across a callback.

Normal 101/5516, 1212/1216 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -103,7 +103,7 @@
                             switch (Pool_class_of_id(code[0])) {
                             case 0x20:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_8011A6CC, code[0]) != 0) {
+                                if ((((~(u32)D_800987E8 & (u32)D_8011A6CC) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
@@ -112,7 +112,7 @@
                                 break;
                             case 0x40:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_8011A6C8, code[0]) != 0) {
+                                if ((((~(u32)D_80098B20[0] & (u32)D_8011A6C8) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -121,7 +121,7 @@
                                 break;
                             case 0x60:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_8011A6D0, code[0]) != 0) {
+                                if ((((~(u32)D_800987CC & (u32)D_8011A6D0) << (code[0] & 31)) & 0x80000000u) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
@@ -130,7 +130,7 @@
                                 break;
                             case 0xE0:
                                 object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_8011A6D4, code[0]) != 0) {
+                                if ((((~(u32)D_800989CC & (u32)D_8011A6D4) << (code[0] & 31)) & 0x80000000u) != 0) {
                                 notify:
                                     code += 2;
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
@@ -176,7 +176,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if ((((~(u32)cur & (u32)prev) << (code[0] & 31)) & 0x80000000u) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                     }
                     code += 2;
```

### short-circuit-previous

Split only the equal-key notification path into a prior-bit gate followed by the current-bit test to change the saved values at dispatch convergence.

Normal 102/3331, 1216/1216 B.

```diff
--- src/ovl/st1d/key_door.c
+++ src/ovl/st1d/key_door.c
@@ -176,7 +176,7 @@
                         code += 2;
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if ((prev & (0x80000000u >> (code[0] & 31))) && !(cur & (0x80000000u >> (code[0] & 31)))) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                     }
                     code += 2;
```

## Stg_draw_radial_bands (st1a/foe_combat)

### combat-block-origin

The prologue forms the +0x440 combat address and adds the byte slot before loading age at +0x72. Use it for the links word at +0x60 too.

Normal 108/4775, 632/680 B.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2180,6 +2180,7 @@
  * The allocator is required to return the packet the original code dereferences. */
 void Stg_draw_radial_bands(StgRec *record, s32 index) {
     u32 slot = (u8)index;
+    u32 combat = PS1_A(record) + 0x440;
     /* ASM 0x8011C03C/0x8011C044 masks the counter to a byte.
      * Wide counter: 120 lines, 624/680 B; byte counter: 112 lines, 632/680 B. */
     u8 band;
@@ -2191,20 +2192,20 @@
     u32 shade;

     for (band = 0; band < 24; band++) {
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, combat + slot + 0x72);
         if (D_80132DFC[band].start < age && age < D_80132DFC[band].start + 16) {
             packet = Effect_take_sprite_primitive();
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, combat + slot + 0x72);
             delta = age - (u16)D_80132DFC[band].start;
             angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
             height = (s16)(D_80132DFC[band].height - delta * (D_80132DFC[band].height / 16));
             radius = (s16)(D_80132DFC[band].radius - delta * (D_80132DFC[band].radius / 16));
             shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
             offset = (s32)((u32)rsin(angle) * (u32)radius) >> 12;
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            position.x = *PS1_P(u16, *PS1_P(u32, combat + 0x60) + slot * 0x10C + 0x14) + offset;
             offset = (s32)((u32)rcos(angle) * (u32)radius) >> 12;
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
+            position.z = *PS1_P(u16, *PS1_P(u32, combat + 0x60) + slot * 0x10C + 0x18) + offset;
+            position.y = *PS1_P(u16, *PS1_P(u32, combat + 0x60) + slot * 0x10C + 0x16) + height;
             packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
             packet[2] = ((u32)(s32)position.y << 16) + (u32)(s32)position.x;
             packet[7] = 0x3F40;
```

### declared-combat-and-ram-age

Bind the combat member of the enclosing actor and keep the age access in game RAM for the full byte slot domain.

Normal 112/4620, 636/680 B.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2169,6 +2169,13 @@
 }

 #ifdef NON_MATCHING
+typedef struct {
+    u8 prefix[0x440];
+    struct {
+        u8 prefix[0x60];
+        u32 slots;
+    } combat;
+} St1aBandActor;
 /* PS1-layout: the 24 radial-emission bands, eight bytes each. */
 typedef struct { s16 start, radius, angle, height; } StgRingBand;
 PS1_LAYOUT(StgRingBand, 8);
@@ -2180,6 +2187,7 @@
  * The allocator is required to return the packet the original code dereferences. */
 void Stg_draw_radial_bands(StgRec *record, s32 index) {
     u32 slot = (u8)index;
+    u32 combat = PS1_A(&((St1aBandActor *)record)->combat);
     /* ASM 0x8011C03C/0x8011C044 masks the counter to a byte.
      * Wide counter: 120 lines, 624/680 B; byte counter: 112 lines, 632/680 B. */
     u8 band;
@@ -2191,20 +2199,20 @@
     u32 shade;

     for (band = 0; band < 24; band++) {
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, combat + slot + 0x72);
         if (D_80132DFC[band].start < age && age < D_80132DFC[band].start + 16) {
             packet = Effect_take_sprite_primitive();
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, combat + slot + 0x72);
             delta = age - (u16)D_80132DFC[band].start;
             angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
             height = (s16)(D_80132DFC[band].height - delta * (D_80132DFC[band].height / 16));
             radius = (s16)(D_80132DFC[band].radius - delta * (D_80132DFC[band].radius / 16));
             shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
             offset = (s32)((u32)rsin(angle) * (u32)radius) >> 12;
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            position.x = *PS1_P(u16, ((St1aBandActor *)record)->combat.slots + slot * 0x10C + 0x14) + offset;
             offset = (s32)((u32)rcos(angle) * (u32)radius) >> 12;
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
+            position.z = *PS1_P(u16, ((St1aBandActor *)record)->combat.slots + slot * 0x10C + 0x18) + offset;
+            position.y = *PS1_P(u16, ((St1aBandActor *)record)->combat.slots + slot * 0x10C + 0x16) + height;
             packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
             packet[2] = ((u32)(s32)position.y << 16) + (u32)(s32)position.x;
             packet[7] = 0x3F40;
```

### reload-position-row-at-trig

Use a game-address row for the horizontal coordinate after sin, then reload it after cos for the last two coordinates.

Normal 114/4659, 628/680 B.

```diff
--- src/ovl/st1a/foe_combat.c
+++ src/ovl/st1a/foe_combat.c
@@ -2180,31 +2180,35 @@
  * The allocator is required to return the packet the original code dereferences. */
 void Stg_draw_radial_bands(StgRec *record, s32 index) {
     u32 slot = (u8)index;
+    u32 combat = PS1_A(record) + 0x440;
     /* ASM 0x8011C03C/0x8011C044 masks the counter to a byte.
      * Wide counter: 120 lines, 624/680 B; byte counter: 112 lines, 632/680 B. */
     u8 band;
     u32 *packet;
     s32 age, angle, offset;
+    u32 slot_row;
     s32 delta;
     s16 radius, height;
     StgPos position;
     u32 shade;

     for (band = 0; band < 24; band++) {
-        age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+        age = *PS1_P(s8, combat + slot + 0x72);
         if (D_80132DFC[band].start < age && age < D_80132DFC[band].start + 16) {
             packet = Effect_take_sprite_primitive();
-            age = *PS1_P(s8, PS1_A(record) + 0x4B2 + slot);
+            age = *PS1_P(s8, combat + slot + 0x72);
             delta = age - (u16)D_80132DFC[band].start;
             angle = (D_80132DFC[band].angle + (s16)delta * 24) & 0xFFF;
             height = (s16)(D_80132DFC[band].height - delta * (D_80132DFC[band].height / 16));
             radius = (s16)(D_80132DFC[band].radius - delta * (D_80132DFC[band].radius / 16));
             shade = (s16)delta < 16 ? ((s16)delta + 1) * 8 : 128;
             offset = (s32)((u32)rsin(angle) * (u32)radius) >> 12;
-            position.x = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x14) + offset;
+            slot_row = *PS1_P(u32, combat + 0x60) + slot * 0x10C;
+            position.x = *PS1_P(u16, slot_row + 0x14) + offset;
             offset = (s32)((u32)rcos(angle) * (u32)radius) >> 12;
-            position.z = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x18) + offset;
-            position.y = *PS1_P(u16, ((StgRecSlots *)record)->f4A0 + slot * 0x10C + 0x16) + height;
+            slot_row = *PS1_P(u32, combat + 0x60) + slot * 0x10C;
+            position.z = *PS1_P(u16, slot_row + 0x18) + offset;
+            position.y = *PS1_P(u16, slot_row + 0x16) + height;
             packet[1] = 0x2E000000u | ((shade & 255) << 16) | ((shade & 255) << 8) | (shade & 255);
             packet[2] = ((u32)(s32)position.y << 16) + (u32)(s32)position.x;
             packet[7] = 0x3F40;
```

## St1d_step_damage_dispatch (st1d/stage_entry_and_path_actor)

### borrow-threshold-test

Use the unsigned difference of the two bounded values to test whether the threshold was reached.

Normal 12/370, 1312/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -250,17 +250,18 @@
     St1dFx3E0 *fx = &rec->st1dFx;
     s32 damage;
     u16 health;
+    u8 threshold;
     s32 accumulated;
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
+                threshold = (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9];
+                if (((u32)(u16)accumulated - threshold) <= 65535u) {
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

### byte-threshold-local

Load the threshold into its own byte value between the halfword store and the comparison.

Normal 2/120, 1304/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -250,17 +250,18 @@
     St1dFx3E0 *fx = &rec->st1dFx;
     s32 damage;
     u16 health;
+    u8 threshold;
     s32 accumulated;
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
+                threshold = (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9];
+                if ((u16)accumulated >= threshold) {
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

### negated-threshold-test

Place the threshold at the left of the unsigned comparison in its own variable.

Normal 2/120, 1304/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -250,17 +250,18 @@
     St1dFx3E0 *fx = &rec->st1dFx;
     s32 damage;
     u16 health;
+    u8 threshold;
     s32 accumulated;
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
+                threshold = (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9];
+                if (!(threshold > (u16)accumulated)) {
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

### threshold-after-store

Combine the halfword commit with its comparison after reading the descriptor byte; private scheduling test, requires checking possible descriptor aliases.

Normal 25/1025, 1300/1304 B.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -250,17 +250,18 @@
     St1dFx3E0 *fx = &rec->st1dFx;
     s32 damage;
     u16 health;
+    u8 threshold;
     s32 accumulated;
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
@@ -270,9 +271,9 @@
                 fx->f42C = 0x3C;
             } else {
                 accumulated = (u32)fx->f434 + (u32)damage;
-                fx->f434 = accumulated;
                 sound_id = 0xA0;
-                if ((u16)accumulated >= (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9]) {
+                threshold = (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9];
+                if (threshold <= (u16)(fx->f434 = accumulated)) {
                     sound_id = 0xA2;
                     sound_pos = &rec->pos;
                     fx->f434 = 0;
@@ -317,10 +318,10 @@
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
@@ -328,38 +329,31 @@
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

## Support_draw_weapon_gauge (support/text)

### precalculate-vertical-edges

Compute top and bottom row offsets once and use the same two coordinates in all three packet emitters.

Normal 187/10754, 844/892 B.

```diff
--- src/ovl/support/text.c
+++ src/ovl/support/text.c
@@ -1424,6 +1424,9 @@
     s32 width, scale;
     u32 x, y, y2, tag_word, right, display_buffer;

+    u32 top = (u32)row_offset + 0x60u;
+    u32 bottom = top + 8u;
+
     if (length == 0xFF) {
         if (sup_ld16s(&SUPSCR->f0A) == 0 && highlighted == 0) {
             primitive = sup_prim_new();
@@ -1436,7 +1439,7 @@
             SH(primitive, x1, x);
             y = sup_ld16u((u16 *)&SUPSCR->y);
             tag_word = sup_ld32((u32 *)primitive);
-            y = y + (u32)(row_offset + 0x60);
+            y = y + top;
             SH(primitive, y1, y);
             SH(primitive, y0, y);
             y2 = sup_ld16u((u16 *)&SUPSCR->y);
@@ -1450,7 +1453,7 @@
             SB(primitive, u2, 0);
             SB(primitive, u0, 0);
             SH(primitive, tpage, 0xC);
-            y2 = y2 + (u32)(row_offset + 0x60) + 8;
+            y2 = y2 + bottom;
             SH(primitive, y3, y2);
             SH(primitive, y2, y2);
             display_buffer = sup_ld32(&D_80098934[0]);
@@ -1476,7 +1479,7 @@
     SH(primitive, x1, x);
     y = sup_ld16u((u16 *)&SUPSCR->y);
     tag_word = sup_ld32((u32 *)primitive);
-    y = y + (u32)(row_offset + 0x60);
+    y = y + top;
     SH(primitive, y1, y);
     SH(primitive, y0, y);
     y2 = sup_ld16u((u16 *)&SUPSCR->y);
@@ -1491,7 +1494,7 @@
     display_buffer = sup_ld32(&D_80098934[0]);
     SH(primitive, clut, 0x3D09);
     SH(primitive, tpage, 0xC);
-    y2 = y2 + (u32)(row_offset + 0x60) + 8;
+    y2 = y2 + bottom;
     SH(primitive, y3, y2);
     SH(primitive, y2, y2);
     sup_link(primitive, tag_word, SUP_OT(display_buffer));
@@ -1506,7 +1509,7 @@
     SH(primitive, x1, x);
     y = sup_ld16u((u16 *)&SUPSCR->y);
     tag_word = sup_ld32((u32 *)primitive);
-    y = y + (u32)(row_offset + 0x60);
+    y = y + top;
     SH(primitive, y1, y);
     SH(primitive, y0, y);
     y2 = sup_ld16u((u16 *)&SUPSCR->y);
@@ -1521,7 +1524,7 @@
     display_buffer = sup_ld32(&D_80098934[0]);
     SH(primitive, clut, 0x3D09);
     SH(primitive, tpage, 0xC);
-    y2 = y2 + (u32)(row_offset + 0x60) + 8;
+    y2 = y2 + bottom;
     SH(primitive, y3, y2);
     SH(primitive, y2, y2);
     sup_link(primitive, tag_word, SUP_OT(display_buffer));
```

### project-u8-texture-row

Compute the bounded eight-bit texture coordinates once; both foreground packets stamp the same two byte values.

Normal 199/11936, 868/892 B.

```diff
--- src/ovl/support/text.c
+++ src/ovl/support/text.c
@@ -1424,6 +1424,9 @@
     s32 width, scale;
     u32 x, y, y2, tag_word, right, display_buffer;

+    u8 texture_top = (u32)highlighted << 3;
+    u8 texture_bottom = texture_top + 8;
+
     if (length == 0xFF) {
         if (sup_ld16s(&SUPSCR->f0A) == 0 && highlighted == 0) {
             primitive = sup_prim_new();
@@ -1484,10 +1487,10 @@
     SB(primitive, u0, 0x88);
     SB(primitive, u3, 0xB8);
     SB(primitive, u1, 0xB8);
-    SB(primitive, v1, (u32)highlighted << 3);
-    SB(primitive, v0, (u32)highlighted << 3);
-    SB(primitive, v3, ((u32)highlighted << 3) + 8);
-    SB(primitive, v2, ((u32)highlighted << 3) + 8);
+    SB(primitive, v1, texture_top);
+    SB(primitive, v0, texture_top);
+    SB(primitive, v3, texture_bottom);
+    SB(primitive, v2, texture_bottom);
     display_buffer = sup_ld32(&D_80098934[0]);
     SH(primitive, clut, 0x3D09);
     SH(primitive, tpage, 0xC);
@@ -1514,10 +1517,10 @@
     SB(primitive, u0, 0xB8);
     SB(primitive, u3, 0xBA);
     SB(primitive, u1, 0xBA);
-    SB(primitive, v1, (u32)highlighted << 3);
-    SB(primitive, v0, (u32)highlighted << 3);
-    SB(primitive, v3, ((u32)highlighted << 3) + 8);
-    SB(primitive, v2, ((u32)highlighted << 3) + 8);
+    SB(primitive, v1, texture_top);
+    SB(primitive, v0, texture_top);
+    SB(primitive, v3, texture_bottom);
+    SB(primitive, v2, texture_bottom);
     display_buffer = sup_ld32(&D_80098934[0]);
     SH(primitive, clut, 0x3D09);
     SH(primitive, tpage, 0xC);
```

### separate-packet-coordinates

Limit X, Y and tag lifetimes to a single packet; keep only width and the right edge across the second allocation.

Normal 191/11725, 852/892 B.

```diff
--- src/ovl/support/text.c
+++ src/ovl/support/text.c
@@ -1422,11 +1422,13 @@
 void Support_draw_weapon_gauge(s32 length, s32 row_offset, s32 highlighted) {
     POLY_FT4 *primitive;
     s32 width, scale;
-    u32 x, y, y2, tag_word, right, display_buffer;
+    u32 right;

     if (length == 0xFF) {
         if (sup_ld16s(&SUPSCR->f0A) == 0 && highlighted == 0) {
-            primitive = sup_prim_new();
+            {
+        u32 x, y, y2, tag_word, display_buffer;
+        primitive = sup_prim_new();
             sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
             x = sup_ld16u((u16 *)&SUPSCR->x) + 0x4E;
             SH(primitive, x2, x);
@@ -1455,6 +1457,7 @@
             SH(primitive, y2, y2);
             display_buffer = sup_ld32(&D_80098934[0]);
             sup_link(primitive, tag_word, SUP_OT(display_buffer));
+    }
         }
         length = 0x58;
     }
@@ -1466,7 +1469,9 @@
         return;
     }
     right = (u32)width + 0x36;
-    primitive = sup_prim_new();
+    {
+        u32 x, y, y2, tag_word, display_buffer;
+        primitive = sup_prim_new();
     sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
     x = sup_ld16u((u16 *)&SUPSCR->x) + 0x36;
     SH(primitive, x2, x);
@@ -1495,8 +1500,11 @@
     SH(primitive, y3, y2);
     SH(primitive, y2, y2);
     sup_link(primitive, tag_word, SUP_OT(display_buffer));
-
-    primitive = sup_prim_new();
+    }
+
+    {
+        u32 x, y, y2, tag_word, display_buffer;
+        primitive = sup_prim_new();
     sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
     x = sup_ld16u((u16 *)&SUPSCR->x) + right - 2;
     SH(primitive, x2, x);
@@ -1525,6 +1533,7 @@
     SH(primitive, y3, y2);
     SH(primitive, y2, y2);
     sup_link(primitive, tag_word, SUP_OT(display_buffer));
+    }
 }
 #else
 INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", Support_draw_weapon_gauge);
```

## Forms rejected by cc1

These four patches have no linked figure and are excluded from measured-form counts.

**P165 Stg_colour_fade_step / interleaved-channel-assignments**

Compute each argument by adding its old-colour contribution to an initialized destination weight before dividing it. The bundled cc1 rejected this initializer. No linked measurement.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3251,10 +3251,20 @@

     if (fade->steps != 0) {
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        struct { s32 x,y,z,w; } blend;
+        blend.x = fade->to.x * left;
+        blend.x += fade->from.x * step;
+        blend.x /= fade->steps;
+        blend.y = fade->to.y * left;
+        blend.y += fade->from.y * step;
+        blend.y /= fade->steps;
+        blend.z = fade->to.z * left;
+        blend.z += fade->from.z * step;
+        blend.z /= fade->steps;
+        blend.w = fade->to.w * left;
+        blend.w += fade->from.w * step;
+        blend.w /= fade->steps;
+        Fog_set_far_color_and_near(blend.x, blend.y, blend.z, blend.w);
         fade->step++;
         if (fade->steps < fade->step) {
             func_800318D8((u8 *)fade);
```

**P165 Stg_colour_fade_step / separate-channel-aggregate**

Compute into the four named members of a result aggregate to change the interference between the argument values and product. The bundled cc1 rejected this initializer. No linked measurement.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3251,10 +3251,12 @@

     if (fade->steps != 0) {
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        struct { s32 x,y,z,w; } blend;
+        blend.x = (fade->to.x * left + fade->from.x * step) / fade->steps;
+        blend.y = (fade->to.y * left + fade->from.y * step) / fade->steps;
+        blend.z = (fade->to.z * left + fade->from.z * step) / fade->steps;
+        blend.w = (fade->to.w * left + fade->from.w * step) / fade->steps;
+        Fog_set_far_color_and_near(blend.x, blend.y, blend.z, blend.w);
         fade->step++;
         if (fade->steps < fade->step) {
             func_800318D8((u8 *)fade);
```

**P166 Stg_colour_fade_step_alt / interleaved-channel-assignments**

Compute each argument by adding its old-colour contribution to an initialized destination weight before dividing it. The bundled cc1 rejected this initializer. No linked measurement.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3276,10 +3276,20 @@

     if (fade->steps != 0) {
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        struct { s32 x,y,z,w; } blend;
+        blend.x = fade->to.x * left;
+        blend.x += fade->from.x * step;
+        blend.x /= fade->steps;
+        blend.y = fade->to.y * left;
+        blend.y += fade->from.y * step;
+        blend.y /= fade->steps;
+        blend.z = fade->to.z * left;
+        blend.z += fade->from.z * step;
+        blend.z /= fade->steps;
+        blend.w = fade->to.w * left;
+        blend.w += fade->from.w * step;
+        blend.w /= fade->steps;
+        Fog_set_far_color_and_near(blend.x, blend.y, blend.z, blend.w);
         fade->step++;
         if (fade->steps < fade->step) {
             func_800318D8((u8 *)fade);
```

**P166 Stg_colour_fade_step_alt / separate-channel-aggregate**

Compute into the four named members of a result aggregate to change the interference between the argument values and product. The bundled cc1 rejected this initializer. No linked measurement.

```diff
--- src/ovl/st1a/boss_and_shots.c
+++ src/ovl/st1a/boss_and_shots.c
@@ -3276,10 +3276,12 @@

     if (fade->steps != 0) {
         left = fade->steps - step;
-        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
-                       (fade->to.y * left + fade->from.y * step) / fade->steps,
-                       (fade->to.z * left + fade->from.z * step) / fade->steps,
-                       (fade->to.w * left + fade->from.w * step) / fade->steps);
+        struct { s32 x,y,z,w; } blend;
+        blend.x = (fade->to.x * left + fade->from.x * step) / fade->steps;
+        blend.y = (fade->to.y * left + fade->from.y * step) / fade->steps;
+        blend.z = (fade->to.z * left + fade->from.z * step) / fade->steps;
+        blend.w = (fade->to.w * left + fade->from.w * step) / fade->steps;
+        Fog_set_far_color_and_near(blend.x, blend.y, blend.z, blend.w);
         fade->step++;
         if (fade->steps < fade->step) {
             func_800318D8((u8 *)fade);
```
