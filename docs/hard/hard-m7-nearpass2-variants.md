# nearpass2 private linked C measurements

BASE `29ad65dadf7b9096bdd158f2586d7995debb413b`. All source patches below apply independently to BASE. No game bytes or generated assembly are retained here. Candidate sources, objects and private links were task scratch, never production edits.

There are 36 private builds: five current-body baselines, 29 new forms (one withdrawn as inadmissible), one prior damage-seed control, and one joint-tail reproduction control. The st14 row was excluded after sweep hits appeared. Every private build compiled and linked successfully; every per-function comparison remained a mismatch. Scores are asm-differ scores, not differing-line counts.

The compiler was the unit's configured GCC 2.7.2-psx / -O2 / -G0 / unsigned-char / maspsx 2.56 pipeline, via `gprobe.compile_c`. Only the named FUNCTIONAL arm was enabled; the joint-tail control enabled both adjacent arms. The private linker script replaced exactly the selected unit object in the ordinary overlay link. `diff.diff_function` read the private ELF and the original symbol map, so relocations were resolved. A mismatching comparison returns figures, rather than setting the helper's process status: the batch commands exited 0, while their comparisons had outcome DIFFERENT. No permuter was run by this task.

Each section gives the actual batch command and its trial label, then the complete C delta. The helper and drivers retained at the end can recreate those commands after recreating the task scratch directory. Wrapper activation is a measurement-only step in the helper and is excluded from each C delta. Baselines have no C delta. The former task's seed is explicitly a control, not a newly discovered form.

## St1a_actor_init_with_owner

Current-body private baseline: 1/5, 76/76 B. Required full FUNCTIONAL command: `.venv/bin/python tools/diff.py St1a_actor_init_with_owner --nonmatching`; same line count and extent.

### parameter-access

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row1.py`; trial `parameter-access`.

Result: 1/5, 76/76 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2406,7 +2406,7 @@
     StgRec *rec = (StgRec *)record;

     St1a_init_record_eighth_scale(rec);
-    rec->f08++;
+    ((StgRec *)record)->f08++;
     MainGate_step_kind_13_scene_indexed_mode(rec, owner);
 }
 #else
```

### parameter-calls

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row1.py`; trial `parameter-calls`.

Result: 1/5, 76/76 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2405,9 +2405,9 @@
 void St1a_actor_init_with_owner(void *record, void *owner) {
     StgRec *rec = (StgRec *)record;

-    St1a_init_record_eighth_scale(rec);
+    St1a_init_record_eighth_scale(record);
     rec->f08++;
-    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
+    MainGate_step_kind_13_scene_indexed_mode(record, owner);
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/actor_chaser", St1a_actor_init_with_owner);
```

### no-alias

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row1.py`; trial `no-alias`.

Result: 1/5, 76/76 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2403,11 +2403,10 @@
  * stage handler; the initializer may change f08 before the increment. */
 #ifdef NON_MATCHING
 void St1a_actor_init_with_owner(void *record, void *owner) {
-    StgRec *rec = (StgRec *)record;
-
-    St1a_init_record_eighth_scale(rec);
-    rec->f08++;
-    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
+
+    St1a_init_record_eighth_scale(record);
+    ((StgRec *)record)->f08++;
+    MainGate_step_kind_13_scene_indexed_mode(record, owner);
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/actor_chaser", St1a_actor_init_with_owner);
```

### explicit-return

WITHDRAWN: a return expression in a void function violates C99 6.8.6.4. Compiler acceptance as an extension does not make this an admissible trial; retained below as measured historical evidence only.

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row1.py`; trial `explicit-return`.

Result: 1/5, 76/76 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2407,7 +2407,7 @@

     St1a_init_record_eighth_scale(rec);
     rec->f08++;
-    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
+    return MainGate_step_kind_13_scene_indexed_mode(rec, owner);
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/actor_chaser", St1a_actor_init_with_owner);
```

### assign-increment

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row1.py`; trial `assign-increment`.

Result: 1/5, 76/76 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2406,7 +2406,7 @@
     StgRec *rec = (StgRec *)record;

     St1a_init_record_eighth_scale(rec);
-    rec->f08++;
+    rec->f08 = rec->f08 + 1;
     MainGate_step_kind_13_scene_indexed_mode(rec, owner);
 }
 #else
```

### add-increment

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row1.py`; trial `add-increment`.

Result: 1/5, 76/76 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2406,7 +2406,7 @@
     StgRec *rec = (StgRec *)record;

     St1a_init_record_eighth_scale(rec);
-    rec->f08++;
+    rec->f08 += 1;
     MainGate_step_kind_13_scene_indexed_mode(rec, owner);
 }
 #else
```

### prefix-increment

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row1.py`; trial `prefix-increment`.

Result: 1/5, 76/76 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2406,7 +2406,7 @@
     StgRec *rec = (StgRec *)record;

     St1a_init_record_eighth_scale(rec);
-    rec->f08++;
+    ++rec->f08;
     MainGate_step_kind_13_scene_indexed_mode(rec, owner);
 }
 #else
```

### void-parameter-return

WITHDRAWN: a return expression in a void function violates C99 6.8.6.4. Compiler acceptance as an extension does not make this an admissible trial; retained below as measured historical evidence only.

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row1.py`; trial `void-parameter-return`.

Result: 1/5, 76/76 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/st1a/actor_chaser.c
+++ src/ovl/st1a/actor_chaser.c
@@ -2403,11 +2403,10 @@
  * stage handler; the initializer may change f08 before the increment. */
 #ifdef NON_MATCHING
 void St1a_actor_init_with_owner(void *record, void *owner) {
-    StgRec *rec = (StgRec *)record;
-
-    St1a_init_record_eighth_scale(rec);
-    rec->f08++;
-    MainGate_step_kind_13_scene_indexed_mode(rec, owner);
+
+    St1a_init_record_eighth_scale(record);
+    ((StgRec *)record)->f08++;
+    return MainGate_step_kind_13_scene_indexed_mode(record, owner);
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/actor_chaser", St1a_actor_init_with_owner);
```

## Shl_append_beam_segments

Current-body private baseline: 4/210, 768/776 B. Required full FUNCTIONAL command: `.venv/bin/python tools/diff.py Shl_append_beam_segments --nonmatching`; same line count and extent.

### commuted-products

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2.py`; trial `commuted-products`.

Result: 16/330, 768/776 B; DIFFERENT, compiler/link exit 0.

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
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + end_step * (u32)step.vx) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + end_step * (u32)step.vy) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + end_step * (u32)step.vz) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + start_step * (u32)step.vx) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + start_step * (u32)step.vy) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + start_step * (u32)step.vz) >> 16;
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
+        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + end_step * (u32)step.vx) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + end_step * (u32)step.vy) >> 16;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + end_step * (u32)step.vz) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + start_step * (u32)step.vx) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + start_step * (u32)step.vy) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + start_step * (u32)step.vz) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
```

### wide-loop-end-index

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2.py`; trial `wide-loop-end-index`.

Result: 46/1040, 760/776 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -221,7 +221,7 @@
     Shl0dBeam *beam;
     u8 segment;
     s32 segment_offset;
-    u8 end_step;
+    u32 end_step;
     u8 start_step;
     s32 tail_steps;

```

### wide-loop-start-index

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2.py`; trial `wide-loop-start-index`.

Result: 72/1415, 780/776 B; DIFFERENT, compiler/link exit 0.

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
```

### wide-both-indices

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2.py`; trial `wide-both-indices`.

Result: 85/1770, 768/776 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -221,8 +221,8 @@
     Shl0dBeam *beam;
     u8 segment;
     s32 segment_offset;
-    u8 end_step;
-    u8 start_step;
+    u32 end_step;
+    u32 start_step;
     s32 tail_steps;

     PS1_RESIDUE(end_pos.pad);
```

### start-index-first

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2.py`; trial `start-index-first`.

Result: 4/210, 768/776 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -233,8 +233,8 @@
     beam = (Shl0dBeam *)((u8 *)rec + 0xBC); /* PS1-layout */
     for (segment = 0; segment < (beam->count >> 3); segment++) {
         segment_offset = segment * 8;
+        start_step = segment_offset | 1;
         end_step = segment_offset | 6;
-        start_step = segment_offset | 1;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
```

### separate-end-sums

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2.py`; trial `separate-end-sums`.

Result: 71/780, 768/776 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -235,9 +235,9 @@
         segment_offset = segment * 8;
         end_step = segment_offset | 6;
         start_step = segment_offset | 1;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
+        { u32 projected = (u32)step.vx * end_step; projected += (u32)((StgMove *)rec)->fix.x; end_pos.vx = (s32)projected >> 16; }
+        { u32 projected = (u32)step.vy * end_step; projected += (u32)((StgMove *)rec)->fix.y; end_pos.vy = (s32)projected >> 16; }
+        { u32 projected = (u32)step.vz * end_step; projected += (u32)((StgMove *)rec)->fix.z; end_pos.vz = (s32)projected >> 16; }
         start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
         start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
@@ -250,9 +250,9 @@
         s32 tail_offset = segment * 8;
         end_step = tail_offset | tail_steps;
         start_step = tail_offset;
-        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
+        { u32 projected = (u32)step.vx * end_step; projected += (u32)((StgMove *)rec)->fix.x; end_pos.vx = (s32)projected >> 16; }
+        { u32 projected = (u32)step.vy * end_step; projected += (u32)((StgMove *)rec)->fix.y; end_pos.vy = (s32)projected >> 16; }
+        { u32 projected = (u32)step.vz * end_step; projected += (u32)((StgMove *)rec)->fix.z; end_pos.vz = (s32)projected >> 16; }
         start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
         start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
```

### decl-start-before-end

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2.py`; trial `decl-start-before-end`.

Result: 20/326, 768/776 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -216,8 +216,8 @@
  * nops (the 8 B) and one v0/v1 choice for start_step. The PS1 build retains the assembly. */
 void Shl_append_beam_segments(StgRec *rec) {
     VECTOR step;
+    SVECTOR start_pos;
     SVECTOR end_pos;
-    SVECTOR start_pos;
     Shl0dBeam *beam;
     u8 segment;
     s32 segment_offset;
```

### unsigned-offset

Command: `timeout 240 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2.py`; trial `unsigned-offset`.

Result: 4/210, 768/776 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -220,7 +220,7 @@
     SVECTOR start_pos;
     Shl0dBeam *beam;
     u8 segment;
-    s32 segment_offset;
+    u32 segment_offset;
     u8 end_step;
     u8 start_step;
     s32 tail_steps;
@@ -247,7 +247,7 @@
     }
     tail_steps = beam->count & 7;
     if (tail_steps != 0 && segment < 8) {
-        s32 tail_offset = segment * 8;
+        u32 tail_offset = segment * 8;
         end_step = tail_offset | tail_steps;
         start_step = tail_offset;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
```

### axis-pairs

Command: `timeout 180 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2b.py`; trial `axis-pairs`.

Result: 75/1990, 776/776 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -236,10 +236,10 @@
         end_step = segment_offset | 6;
         start_step = segment_offset | 1;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
@@ -251,10 +251,10 @@
         end_step = tail_offset | tail_steps;
         start_step = tail_offset;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
```

### start-end-axis-pairs

Command: `timeout 180 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2b.py`; trial `start-end-axis-pairs`.

Result: 82/2337, 772/776 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -235,12 +235,12 @@
         segment_offset = segment * 8;
         end_step = segment_offset | 6;
         start_step = segment_offset | 1;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
@@ -250,12 +250,12 @@
         s32 tail_offset = segment * 8;
         end_step = tail_offset | tail_steps;
         start_step = tail_offset;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
```

### start-then-end

Command: `timeout 180 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2b.py`; trial `start-then-end`.

Result: 22/636, 764/776 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -235,12 +235,12 @@
         segment_offset = segment * 8;
         end_step = segment_offset | 6;
         start_step = segment_offset | 1;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
@@ -250,12 +250,12 @@
         s32 tail_offset = segment * 8;
         end_step = tail_offset | tail_steps;
         start_step = tail_offset;
+        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
         end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
-        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
```

### reverse-axes

Command: `timeout 180 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2b.py`; trial `reverse-axes`.

Result: 24/314, 768/776 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -235,12 +235,12 @@
         segment_offset = segment * 8;
         end_step = segment_offset | 6;
         start_step = segment_offset | 1;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
@@ -250,12 +250,12 @@
         s32 tail_offset = segment * 8;
         end_step = tail_offset | tail_steps;
         start_step = tail_offset;
+        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
-        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
+        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
-        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
```

### y-x-z

Command: `timeout 180 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row2b.py`; trial `y-x-z`.

Result: 24/282, 768/776 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/shl_0d/text.c
+++ src/ovl/shl_0d/text.c
@@ -235,11 +235,11 @@
         segment_offset = segment * 8;
         end_step = segment_offset | 6;
         start_step = segment_offset | 1;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
@@ -250,11 +250,11 @@
         s32 tail_offset = segment * 8;
         end_step = tail_offset | tail_steps;
         start_step = tail_offset;
+        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
-        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
         end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
+        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
-        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
         start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
         Nearobj_append_pair((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
         *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
```

## St1d_step_damage_dispatch

Current-body private baseline: 117/7248, 1436/1304 B. Required full FUNCTIONAL command: `.venv/bin/python tools/diff.py St1d_step_damage_dispatch --nonmatching`; same line count and extent.

### prior-seed-control

Command: `timeout 300 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row4.py`; trial `prior-seed-control`.

Result: 2/120, 1304/1304 B; DIFFERENT, compiler/link exit 0.

Reproduces fnlstage11 byte-threshold-local without claiming a new lever.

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

### halfword-accumulator

Command: `timeout 300 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row4.py`; trial `halfword-accumulator`.

Result: 2/120, 1304/1304 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -250,17 +250,18 @@
     St1dFx3E0 *fx = &rec->st1dFx;
     s32 damage;
     u16 health;
-    s32 accumulated;
+    u8 threshold;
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

### explicit-accumulator-mask

Command: `timeout 300 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row4.py`; trial `explicit-accumulator-mask`.

Result: 10/200, 1308/1304 B; DIFFERENT, compiler/link exit 0.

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
@@ -269,10 +270,11 @@
                 rec->state = 0;
                 fx->f42C = 0x3C;
             } else {
-                accumulated = (u32)fx->f434 + (u32)damage;
+                accumulated = ((u32)fx->f434 + (u32)damage) & 0xFFFF;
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

### reload-stored-accumulator

Command: `timeout 300 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row4.py`; trial `reload-stored-accumulator`.

Result: 2/120, 1304/1304 B; DIFFERENT, compiler/link exit 0.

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
+                if (fx->f434 >= threshold) {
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

### threshold-before-add

Command: `timeout 300 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row4.py`; trial `threshold-before-add`.

Result: 25/1025, 1300/1304 B; DIFFERENT, compiler/link exit 0.

WITHDRAWN: this experiment moves the threshold load above an independent store. M26 refuses that scheduling form. It is retained for the measurement record, excluded from admissible best results, and was never landed.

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
@@ -269,10 +270,11 @@
                 rec->state = 0;
                 fx->f42C = 0x3C;
             } else {
+                threshold = (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9];
                 accumulated = (u32)fx->f434 + (u32)damage;
                 fx->f434 = accumulated;
                 sound_id = 0xA0;
-                if ((u16)accumulated >= (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9]) {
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

### sound-before-add

Command: `timeout 300 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row4.py`; trial `sound-before-add`.

Result: 2/120, 1304/1304 B; DIFFERENT, compiler/link exit 0.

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
@@ -269,10 +270,11 @@
                 rec->state = 0;
                 fx->f42C = 0x3C;
             } else {
+                sound_id = 0xA0;
                 accumulated = (u32)fx->f434 + (u32)damage;
                 fx->f434 = accumulated;
-                sound_id = 0xA0;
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

### store-after-sound-default

Command: `timeout 300 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row4.py`; trial `store-after-sound-default`.

Result: 2/120, 1304/1304 B; DIFFERENT, compiler/link exit 0.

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
@@ -270,9 +271,10 @@
                 fx->f42C = 0x3C;
             } else {
                 accumulated = (u32)fx->f434 + (u32)damage;
+                sound_id = 0xA0;
                 fx->f434 = accumulated;
-                sound_id = 0xA0;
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

### sum-operands-commuted

Command: `timeout 300 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row4.py`; trial `sum-operands-commuted`.

Result: 3/130, 1304/1304 B; DIFFERENT, compiler/link exit 0.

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
@@ -269,10 +270,11 @@
                 rec->state = 0;
                 fx->f42C = 0x3C;
             } else {
-                accumulated = (u32)fx->f434 + (u32)damage;
+                accumulated = (u32)damage + (u32)fx->f434;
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

### separate-narrow-value

Command: `timeout 300 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/row4.py`; trial `separate-narrow-value`.

Result: 2/120, 1304/1304 B; DIFFERENT, compiler/link exit 0.

```diff
--- src/ovl/st1d/stage_entry_and_path_actor.c
+++ src/ovl/st1d/stage_entry_and_path_actor.c
@@ -250,17 +250,19 @@
     St1dFx3E0 *fx = &rec->st1dFx;
     s32 damage;
     u16 health;
+    u8 threshold;
+    u16 bounded;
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
@@ -270,9 +272,11 @@
                 fx->f42C = 0x3C;
             } else {
                 accumulated = (u32)fx->f434 + (u32)damage;
-                fx->f434 = accumulated;
+                bounded = accumulated;
+                fx->f434 = bounded;
                 sound_id = 0xA0;
-                if ((u16)accumulated >= (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9]) {
+                threshold = (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9];
+                if (bounded >= threshold) {
                     sound_id = 0xA2;
                     sound_pos = &rec->pos;
                     fx->f434 = 0;
@@ -317,10 +321,10 @@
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
@@ -328,38 +332,31 @@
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

## St03_step_idle

Current-body private baseline: 1/100, 32/28 B. Required full FUNCTIONAL command: `.venv/bin/python tools/diff.py St03_step_idle --nonmatching`; same line count and extent.

## Stg_face_near_obj_step

Current-body private baseline: 16/494, 176/192 B. Required full FUNCTIONAL command: `.venv/bin/python tools/diff.py Stg_face_near_obj_step --nonmatching`; same line count and extent.

### joint-tail-control

Command: `timeout 120 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/probe.py /home/chris/.cache/mml-tmp/nearpass2/joint.py`; trial `joint-tail-control`.

Result: 1/100, 188/192 B; DIFFERENT, compiler/link exit 0.

Both bodies enabled together: idle is 32 B and face is 188 B. Combined range is 220 B and byte-identical; one external call word differs in the full overlay. See the joint analysis in the hard log.

```diff
--- src/ovl/st03/text_8010CD68.c
+++ src/ovl/st03/text_8010CD68.c
@@ -488,6 +488,9 @@
  * delay slot of St03_step_idle's `jr`, and the table entry D_80117110[2] is the address after it (the PC build's table has that address as a second entry of this function: tools/pc/closure.py,
  * R4_ENTRY_ALIASES), so the PS1 build keeps the asm (docs/hard-ptrorder.md, St03_step_idle). Equivalence: src/pc/functest/st03_Stg_face_near_obj_step.c. */
 void Stg_face_near_obj_step(StgRec *rec) {
+    typedef struct { StgSub sub; u8 pad08[4]; StgPos target; } NearpassApproachTail;
+    PS1_LAYOUT(NearpassApproachTail, 0x14);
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

## Reproduction helper and drivers

Save each fenced Python block under the task scratch path named before it. The damage driver needs `st1d-seed.c`: apply the complete prior-seed-control diff above to a scratch copy of BASE `src/ovl/st1d/stage_entry_and_path_actor.c`. The helper uses existing build and expected objects prepared by `make check` and `make expected`.

`probe.py`:

```python
import sys,json,subprocess,re,difflib
from pathlib import Path
ROOT=Path('/home/chris/MML1-lane3'); sys.path[:0]=[str(ROOT),str(ROOT/'tools')]
import configure,gprobe,diff
W=Path('/home/chris/.cache/mml-tmp/nearpass2')
UNITS={u['name']:u for u in diff.load_units(ROOT)} if False else {u['name']:u for u in json.loads((ROOT/'objdiff.json').read_text())['units']}
rows=json.loads((W/'results.json').read_text()) if (W/'results.json').exists() else []
def body(s,fn):
 m=re.search(r'\n(?:void|s32) '+re.escape(fn)+r'\([^\n]*\)\s*\{',s); assert m,fn
 a=m.start()+1; b=s.index('{',a); depth=1; e=b+1
 while depth:
  depth+=(s[e]=='{')-(s[e]=='}'); e+=1
 return a,e,s[a:e]
def trial(unit,fn,label,transform,extra_fns=()):
 u=UNITS[unit]; src=ROOT/u['metadata']['source_path']; orig=src.read_text(); a,b,old=body(orig,fn)
 new=transform(old); text=orig[:a]+new+orig[b:]
 for f in (fn,*extra_fns):
  at=body(text,f)[0]; k=text.rfind('#ifdef NON_MATCHING',0,at); assert k>=0
  text=text[:k]+text[k:].replace('#ifdef NON_MATCHING','#if 1',1)
 d=W/(fn+'-'+label); d.mkdir(exist_ok=True); c=d/src.name; c.write_text(text)
 obj=d/'candidate.o'; link=unit.split('/')[0]; comp=configure.unit_compiler(configure.load_yaml('config/compilers.yaml'),configure.load_units('us')[link]['compiler'],str(src.relative_to(ROOT)),'us')
 try:
  gprobe.compile_c(ROOT,c,comp,comp['g'],obj)
  ld0=ROOT/f'build/us/ovl/{link}.ld'; ld=d/'private.ld'
  ld.write_text(ld0.read_text().replace(u['base_path'],str(obj)))
  cmd=subprocess.check_output(['ninja','-t','commands',f'build/us/ovl/{link}.elf'],cwd=ROOT,text=True).splitlines()[-1]
  elf=d/'private.elf'; cmd=cmd.replace('config/../'+str(ld0.relative_to(ROOT)),str(ld)).replace(f'-Map build/us/ovl/{link}.map','-Map '+str(d/'private.map')).replace(f'-o build/us/ovl/{link}.elf','-o '+str(elf))
  r=subprocess.run(cmd,shell=True,cwd=ROOT,capture_output=True,text=True); (d/'link.log').write_text(r.stdout+r.stderr)
  if r.returncode: raise Exception('link: '+r.stderr[-500:])
  score,n,listing,size=diff.diff_function(ROOT,fn,obj,ROOT/u['target_path'],elf=elf,original=diff.original_symbols(ROOT,dict(base=u["base_path"],target=u["target_path"],name=u["name"])),context=2)
  built=diff.function_table(obj)[fn][1]; expected=diff.function_table(ROOT/u['target_path'])[fn][1]
  (d/'listing.txt').write_text(listing); patch=''.join(difflib.unified_diff(orig.splitlines(True),(orig[:a]+new+orig[b:]).splitlines(True),fromfile=str(src.relative_to(ROOT)),tofile=str(src.relative_to(ROOT))))
  (d/'source.diff').write_text(patch)
  row=dict(unit=unit,fn=fn,label=label,lines=n,score=score,built=built,expected=expected,dir=str(d))
 except Exception as e: row=dict(unit=unit,fn=fn,label=label,error=str(e))
 rows.append(row); print(json.dumps(row),flush=True); (W/'results.json').write_text(json.dumps(rows,indent=2))
 return row
if __name__=='__main__':
 exec(Path(sys.argv[1]).read_text())
```

`row1.py`:

```python
u='st1a/actor_chaser'; f='St1a_actor_init_with_owner'
trial(u,f,'baseline',lambda s:s)
variants={
 'parameter-access':lambda s:s.replace('rec->f08++;','((StgRec *)record)->f08++;'),
 'parameter-calls':lambda s:s.replace('eighth_scale(rec)','eighth_scale(record)').replace('indexed_mode(rec, owner)','indexed_mode(record, owner)'),
 'no-alias':lambda s:s.replace('    StgRec *rec = (StgRec *)record;\n','').replace('eighth_scale(rec)','eighth_scale(record)').replace('rec->f08++','((StgRec *)record)->f08++').replace('indexed_mode(rec, owner)','indexed_mode(record, owner)'),
 'explicit-return':lambda s:s.replace('    MainGate_step','    return MainGate_step'),
 'assign-increment':lambda s:s.replace('rec->f08++;','rec->f08 = rec->f08 + 1;'),
 'add-increment':lambda s:s.replace('rec->f08++;','rec->f08 += 1;'),
 'prefix-increment':lambda s:s.replace('rec->f08++;','++rec->f08;'),
 'void-parameter-return':lambda s:s.replace('    StgRec *rec = (StgRec *)record;\n','').replace('eighth_scale(rec)','eighth_scale(record)').replace('rec->f08++','((StgRec *)record)->f08++').replace('    MainGate_step_kind_13_scene_indexed_mode(rec, owner);','    return MainGate_step_kind_13_scene_indexed_mode(record, owner);'),
}
for label,t in variants.items():trial(u,f,label,t)
```

`row2.py`:

```python
u='shl_0d/text'; f='Shl_append_beam_segments'
trial(u,f,'baseline',lambda s:s)
variants={
 'commuted-products':lambda s:re.sub(r'\(u32\)step\.(v[xyz]) \* (end_step|start_step)',r'\2 * (u32)step.\1',s),
 'wide-loop-end-index':lambda s:s.replace('u8 end_step;','u32 end_step;'),
 'wide-loop-start-index':lambda s:s.replace('u8 start_step;','u32 start_step;'),
 'wide-both-indices':lambda s:s.replace('u8 end_step;','u32 end_step;').replace('u8 start_step;','u32 start_step;'),
 'start-index-first':lambda s:s.replace('end_step = segment_offset | 6;\n        start_step = segment_offset | 1;','start_step = segment_offset | 1;\n        end_step = segment_offset | 6;'),
 'separate-end-sums':lambda s:re.sub(r'end_pos\.(v[xyz]) = \(s32\)\(\(u32\)\(\(StgMove \*\)rec\)->fix\.([xyz]) \+ \(u32\)step\.\1 \* end_step\) >> 16;',r'{ u32 projected = (u32)step.\1 * end_step; projected += (u32)((StgMove *)rec)->fix.\2; end_pos.\1 = (s32)projected >> 16; }',s),
 'decl-start-before-end':lambda s:s.replace('SVECTOR end_pos;\n    SVECTOR start_pos;','SVECTOR start_pos;\n    SVECTOR end_pos;'),
 'unsigned-offset':lambda s:s.replace('s32 segment_offset;','u32 segment_offset;').replace('s32 tail_offset','u32 tail_offset'),
}
for label,t in variants.items():trial(u,f,label,t)
```

`row2b.py`:

```python
u='shl_0d/text'; f='Shl_append_beam_segments'
def reorder(s,order):
 pattern=r'(        end_pos.vx =[^\n]+\n        end_pos.vy =[^\n]+\n        end_pos.vz =[^\n]+\n        start_pos.vx =[^\n]+\n        start_pos.vy =[^\n]+\n        start_pos.vz =[^\n]+\n)'
 def sub(m):
  lines=m[1].splitlines(True)
  return ''.join(lines[i] for i in order)
 return re.sub(pattern,sub,s)
for label,order in [('axis-pairs',(0,3,1,4,2,5)),('start-end-axis-pairs',(3,0,4,1,5,2)),('start-then-end',(3,4,5,0,1,2)),('reverse-axes',(2,1,0,5,4,3)),('y-x-z',(1,0,2,4,3,5))]:
 trial(u,f,label,lambda s,order=order:reorder(s,order))
```

`row4.py`:

```python
u='st1d/stage_entry_and_path_actor'; f='St1d_step_damage_dispatch'
seed=body((W/'st1d-seed.c').read_text(),f)[2]
trial(u,f,'baseline',lambda s:s)
trial(u,f,'prior-seed-control',lambda s:seed)
variants={
 'halfword-accumulator':lambda s:s.replace('s32 accumulated;','u16 accumulated;'),
 'explicit-accumulator-mask':lambda s:s.replace('accumulated = (u32)fx->f434 + (u32)damage;','accumulated = ((u32)fx->f434 + (u32)damage) & 0xFFFF;'),
 'reload-stored-accumulator':lambda s:s.replace('if ((u16)accumulated >= threshold)','if (fx->f434 >= threshold)'),
 'threshold-before-add':lambda s:s.replace('                threshold = (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9];\n','').replace('                accumulated =','                threshold = (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9];\n                accumulated ='),
 'sound-before-add':lambda s:s.replace('                sound_id = 0xA0;\n','').replace('                accumulated =','                sound_id = 0xA0;\n                accumulated ='),
 'store-after-sound-default':lambda s:s.replace('                fx->f434 = accumulated;\n                sound_id = 0xA0;','                sound_id = 0xA0;\n                fx->f434 = accumulated;'),
 'sum-operands-commuted':lambda s:s.replace('(u32)fx->f434 + (u32)damage','(u32)damage + (u32)fx->f434'),
 'separate-narrow-value':lambda s:s.replace('u8 threshold;','u8 threshold;\n    u16 bounded;').replace('                fx->f434 = accumulated;','                bounded = accumulated;\n                fx->f434 = bounded;').replace('(u16)accumulated >= threshold','bounded >= threshold'),
}
for label,t in variants.items():trial(u,f,label,lambda s,t=t:t(seed))
```

`joint.py`:

```python
u='st03/text_8010CD68'; f='Stg_face_near_obj_step'; idle='St03_step_idle'
trial(u,idle,'baseline',lambda s:s)
trial(u,f,'baseline',lambda s:s)
def tail(s):
 s=s.replace('{\n    StgRec *target;','{\n    typedef struct { StgSub sub; u8 pad08[4]; StgPos target; } NearpassApproachTail;\n    PS1_LAYOUT(NearpassApproachTail, 0x14);\n    NearpassApproachTail *tail = (NearpassApproachTail *)((u8 *)rec + 0x348); /* PS1-layout */\n    StgRec *target;',1)
 return s.replace('rec->f354 = target->pos;','tail->target = target->pos;').replace('(SVECTOR *)&rec->pos, (SVECTOR *)&rec->f354','PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(tail->target)')
trial(u,f,'joint-tail-control',tail,extra_fns=(idle,))
```


`boundary.py` (run `timeout 60 .venv/bin/python /home/chris/.cache/mml-tmp/nearpass2/boundary.py`; exit 0, joint 220/220 bytes identical, exactly one whole-overlay word differs at 0x8010519C):

```python
from pathlib import Path
from elftools.elf.elffile import ELFFile
import struct
scratch = Path('/home/chris/.cache/mml-tmp/nearpass2')
paths = [Path('build/us/ovl/st03.elf'), scratch / 'Stg_face_near_obj_step-joint-tail-control/private.elf']
images = []
for path in paths:
    with path.open('rb') as stream:
        elf = ELFFile(stream)
        table = elf.get_section_by_name('.symtab')
        sections = {s.name: (s['sh_addr'], s.data()) for s in elf.iter_sections()
                    if s['sh_type'] == 'SHT_PROGBITS' and s['sh_flags'] & 2}
        def read(address, size):
            return next(data[address-base:address-base+size] for base, data in sections.values()
                        if base <= address and address + size <= base + len(data))
        print(path.name)
        for name in ['St03_step_idle', 'Stg_face_near_obj_step']:
            symbol = table.get_symbol_by_name(name)[0]
            print(name, hex(symbol['st_value']), symbol['st_size'])
        print('handler[2]', hex(struct.unpack('<I', read(0x80117118, 4))[0]))
        images.append((sections, read(0x8010D3E4, 220)))
assert images[0][1] == images[1][1]
print('joint range: 220/220 bytes identical')
assert images[0][0].keys() == images[1][0].keys()
differences = []
for name, (base, data) in images[0][0].items():
    other_base, other_data = images[1][0][name]
    assert base == other_base and len(data) == len(other_data)
    differences.extend(base + offset for offset in range(0, len(data), 4)
                       if data[offset:offset+4] != other_data[offset:offset+4])
assert differences == [0x8010519C], differences
print('allocated section extents: identical')
print('whole-overlay differing words:', len(differences), [hex(a) for a in differences])
```
