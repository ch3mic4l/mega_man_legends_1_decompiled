# Astra batch 8 FUNCTIONAL retries

All eight rows were tried from `0a9cd0d04b8aeb5c412e620ec7b7a95ff25785e8`. Each stays FUNCTIONAL. The table counts differing linked lines. The census recorded 69 for both shared-file rows. Their fresh baselines were 72 and 79.

| Row | Function | Before → best | Minutes (approx.) | Trials | C forms and stopping point |
|---|---|---:|---:|---:|---|
| F101 | `Camera_build_eye` | 63 → 6 | 39 | 169 | Branched on the camera mode, evaluated follow-object Z before the XY stores and used unsigned fixed-point sums. Compared scalar fields, two vectors, a typed object and an explicit Z load at the call. The six-line form still reloads Z and allocates the call arguments differently. The farm’s score 20 uses an uninitialized third argument. |
| F111 | `func_8002EA50` | 68 → 66 | 27 | 82 | Varied the signed stage byte, player source, record walk and spawn-word initialization. Writing the two distinct destination words in reverse C order produces the same linked count and score as the farm-derived source snapshot, with no carry temporary. The player halfword base and pool flag addressing still differ. |
| F086 | `Moji_cmd_B8_answer_list_build` | 72 → 72 | 8 | 32 | Compared shared-entry tails, early exit at five answers, range filters, per-answer masks and unsigned script addresses. Same size and score as the fresh baseline. The first farm attempt queued out. The subsequent retry incorrectly skipped the file after mml-m7-opuspass4-r1 claimed different functions (Moji_cmd_CE_name_entry and Map_trigger_lookup). Same-file/different-function claims did not block this pass. F086 is under-worked (8 of about 25 minutes) and returns to the retry pool. |
| F084 | `Contact_push_out` | 79 → 78 | 25 | 39 | Compared one record cursor with two cursors, reject masks, M41 shared adjustment tails and the eight-byte origin copy. Removing the parallel cursor saves one differing line. The farm’s lower score reuses the displacement dy to hold a scratch address. |
| F143 | `St04_step_face_player_message` | 71 → 58 | 27 | 90 | Declared the actor tail first, captured the player flag byte before the message-byte store, and compared wrapped turn, timer and coordinate-load forms. The two position bases and message/global stores still schedule differently. |
| F066 | `Effect_scale_start` | 71 → 54 | 26 | 73 | Compared overlap-safe two-word, scalar, byte, vector and memmove copies, shared dispatch tails, and storing the distance result in the observed entry slot. cc1 spills and reloads the local copy. Direct aggregate assignment gives 39 lines but requires disjoint or identical ranges. The supported records may partially overlap. Farm score 2388 parks the copy length amid unrelated matrix stores. |
| F219 | `St19_sparks_step_draw` | 72 → 40 | 24 | 80 | Indexed the counter from the record, advanced after its last read, packed the shade and loaded the position halfwords separately. The loop lacks the target’s saved zero and packet-constant registers. The 39-line experiment applies a byte-area accessor to a word field and is excluded. The farm’s best mixes the shift count with the packet index. |
| F183 | `Stg_fx_spawn_radial_burst` | 72 → 50 | 25 | 69 | Selected the actual A/B row, copied its speed after rsin and its three adjacent halfwords after rcos. Compared independent live field reads, typed prefix copies and both loop directions. The best frame is 0x58 versus 0x48. The refused D17 disjoint-arm union cast stays out. The farm replaced the live table/effect index with the countdown. |

Minutes include each row’s bounded farm client and an estimate of its local comparing and review time. Rows overlap during local compilation or a farm run. Trials are full-unit compilations with linked relocation and jump-table comparison, including controls, tied forms and excluded experiments.

The initial claim and both sweep ledgers were checked before the rows. F086 and F084 shared a file with astrapass7, astrapass6 and fablepass2, each working a different body. The later opuspass4 claim covered different functions and did not prevent another F086 search; the historical skip was a claim-reading error, not an authorized exclusion. Neither sweep had a hit on the eight functions.

## Farm attempts

The deadline is seconds from the start on a node. The queue cap and compute budgets are separate. The searches used the project farm permuter with its host selector set to any.

| Job ID | Row | State/outcome | Deadline |
|---|---|---|---:|
| 4jf1ylq0 | F101 | Queue cap 180 s, cancelled, client exit 2 (j2820). | 1500 s |
| 4juh4eko | F101 | Queue cap 360 s, cancelled. | 1200 s |
| 4k330ru1 | F111 | Queue cap 360 s, cancelled. | 1200 s |
| 4kbrr2e9 | F086 | Queue cap 360 s, cancelled. | 1200 s |
| 4kkhj8ax | F084 | Completed, score 568, invalid displacement reuse. | 1200 s |
| 4le1qqwu | F143 | Queue cap 360 s, cancelled. | 1200 s |
| 4lmnw80w | F066 | Queue cap 360 s, cancelled. | 1200 s |
| 4lv7prl8 | F219 | Completed, score 1759, wrong index lifetime. | 1200 s |
| 4mixhe4l | F183 | Completed, score 2102, wrong effect/table index. | 1200 s |
| 4n8dc4v8 | F101 | Completed, score 20, Z offset used before assignment. | 1000 s |
| 4ns6liad | F111 | Completed, score 1052, ported load snapshot links at 66 lines. | 1000 s |
| 4obj06yf | F143 | Queue cap 210 s, cancelled. | 1000 s |
| 4ojb9j05 | F066 | Completed in 888 s, score 2388. The copy length stays live across unrelated matrix stores. | 1000 s |
| 4p2agsmi | F143 | Completed in 758 s, score 1126. The final flags update moved to the opposite branch. | 1000 s |

j2822 and j2835 both exited 0 after processing their rows. The per-row queue cancellations above have client exit 2. No search produced a verified match.

## Reproducing the best lines

Apply one block at a time to a clean copy of the BASE source with `git apply --unidiff-zero`. Run `make expected`, then `nice make` and the command under the row heading. The blocks contain C changes only. The byte counts below give trial size / expected size.

### F101 Camera_build_eye

Baseline: `diff: Camera_build_eye (main/game_8001DDE4) (nonmatching): 63 differing lines, size 364 vs 368 bytes (score 2503)`.

Trial `wrapped-fields-explicit-call-z`: 6 differing lines, 372/368 B, score 125.

`.venv/bin/python tools/diff.py Camera_build_eye --unit main/game_8001DDE4 --nonmatching`

```diff
--- a/src/main/game_8001DDE4.c
+++ b/src/main/game_8001DDE4.c
@@ -315,3 +315,2 @@
-    /* The original leaves this fourth stack word uninitialised, so eye[3] reaches Camera_follow_position / Camera_orbit_vector[3] with whatever the stack held;
-     * zero here is a deliberate value, and the boot RAM compare may see that word differ. */
-    eye[3] = 0;
+    /* The fourth copied word carries stack residue on PS1. */
+    PS1_RESIDUE(eye[3]);
@@ -320,2 +319,2 @@
-        s32 x = Camera_motion_pos_x + Camera_view_offset_x;
-        s32 y = Camera_motion_pos_y[0] + D_800BC7D4;
+        s32 x = (s32)((u32)Camera_motion_pos_x + (u32)Camera_view_offset_x);
+        s32 y = (s32)((u32)Camera_motion_pos_y[0] + (u32)D_800BC7D4);
@@ -325 +324 @@
-        eye_z_fixed = Camera_motion_pos_z + Camera_view_offset_z;
+        eye[2] = ((s32)((u32)Camera_motion_pos_z + (u32)Camera_view_offset_z)) >> 16;
@@ -329,2 +328,3 @@
-        Camera_motion_pos_x = *(s32 *)(t + 0x1C) + Camera_follow_offset_x; /* PS1-layout */
-        Camera_motion_pos_y[0] = *(s32 *)(t + 0x20) + Camera_follow_offset_y;
+        Camera_motion_pos_x = (s32)((u32)*(s32 *)(t + 0x1C) + (u32)Camera_follow_offset_x); /* PS1-layout */
+        Camera_motion_pos_y[0] = (s32)((u32)*(s32 *)(t + 0x20) + (u32)Camera_follow_offset_y);
+        eye_z_fixed = (s32)((u32)*(s32 *)(t + 0x24) + (u32)Camera_follow_offset_z); /* PS1-layout */
@@ -333 +332,0 @@
-        eye_z_fixed = *(s32 *)(t + 0x24) + Camera_follow_offset_z; /* PS1-layout */
@@ -335,2 +334,2 @@
-    }
-    eye[2] = eye_z_fixed >> 16;
+        eye[2] = eye_z_fixed >> 16;
+    }
@@ -341,2 +340,3 @@
-    target[0] = (*(s32 *)(obj + 0x70) + *(s32 *)(obj + 0xA0)) >> 16;
-    target[1] = (*(s32 *)(obj + 0x74) + *(s32 *)(obj + 0xA4)) >> 16;
+    target[0] = (s32)((u32)*(s32 *)(obj + 0x70) + (u32)*(s32 *)(obj + 0xA0)) >> 16;
+    target[1] = (s32)((u32)*(s32 *)(obj + 0x74) + (u32)*(s32 *)(obj + 0xA4)) >> 16;
+    target[2] = (s32)((u32)*(s32 *)(obj + 0x78) + (u32)*(s32 *)(obj + 0xA8)) >> 16;
@@ -344 +343,0 @@
-    target[2] = (*(s32 *)(obj + 0x78) + target_z_offset) >> 16;
```

### F111 func_8002EA50

Baseline: `diff: func_8002EA50 (main/game_8002D004) (nonmatching): 68 differing lines, size 1096 vs 1088 bytes (score 2245)`.

Trial `reverse-stage-byte`: 66 differing lines, 1096/1088 B, score 1795.

`.venv/bin/python tools/diff.py func_8002EA50 --unit main/game_8002D004 --nonmatching`

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -957,0 +958 @@
+                *(u32 *)(q - 0x4C) = r->w8;
@@ -959 +959,0 @@
-                *(u32 *)(q - 0x4C) = r->w8;
@@ -987 +987 @@
-            if (r->h2.b[0] == 0x11 && (D_800C1B88[0] == 0 || ((s32)(*(u32 *)D_800C1B88 << 8) >> 16) != *(s16 *)Game_stage)) {
+            if (r->h2.b[0] == 0x11 && ((s8)D_800C1B88[0] == 0 || ((s32)(*(u32 *)D_800C1B88 << 8) >> 16) != *(s16 *)Game_stage)) {
```

### F086 Moji_cmd_B8_answer_list_build

Baseline: `diff: Moji_cmd_B8_answer_list_build (main/game_800485E4) (nonmatching): 72 differing lines (score 2533)`.

Trial `addr1-base-base`: 72 differing lines, 928/928 B, score 2533.

`.venv/bin/python tools/diff.py Moji_cmd_B8_answer_list_build --unit main/game_800485E4 --nonmatching`

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6364,2 +6364,2 @@
-    s32 text_base, text_pos;
-    s32 pos;
+    u32 text_base, text_pos;
+    u32 pos;
```

### F084 Contact_push_out

Baseline: `diff: Contact_push_out (main/game_800485E4) (nonmatching): 79 differing lines (score 1126)`.

Trial `origin-record-copy-each`: 78 differing lines, 1620/1620 B, score 1126.

`.venv/bin/python tools/diff.py Contact_push_out --unit main/game_800485E4 --nonmatching`

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4412 +4412 @@
-    *(Bytes8 *)org = *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
+    __builtin_memcpy(org, MEMMAP_PTR(SCRATCHPAD(0xC0)), sizeof(org));
@@ -4453 +4453 @@
-                        if (!((*(u16 *)(q + 2) & (mode ^ 0x8000)) & 0x8000)) {
+                        if (!((*(u16 *)(part + 6) & (mode ^ 0x8000)) & 0x8000)) {
@@ -4456 +4456 @@
-                            hit = Map_part_collide(box, *(u16 *)q, res);
+                            hit = Map_part_collide(box, *(u16 *)(part + 4), res);
@@ -4462 +4462 @@
-                        q += 8; /* PS1-layout */
+                        /* record cursor only */ /* PS1-layout */
```

### F143 St04_step_face_player_message

Baseline: `diff: St04_step_face_player_message (st04/text_801061D8) (nonmatching): 71 differing lines, size 740 vs 744 bytes (score 2559)`.

Trial `coord-fields-wrapped-assign`: 58 differing lines, 740/744 B, score 2090.

`.venv/bin/python tools/diff.py St04_step_face_player_message --unit st04/text_801061D8 --nonmatching`

```diff
--- a/src/ovl/st04/text_801061D8.c
+++ b/src/ovl/st04/text_801061D8.c
@@ -868,0 +869 @@
+    StgSub64 *tail = (StgSub64 *)((u8 *)obj + 0x348); /* PS1-layout */
@@ -870 +870,0 @@
-    StgSub64 *tail = (StgSub64 *)((u8 *)obj + 0x348); /* PS1-layout */
@@ -871,0 +872 @@
+    u8 player_flags;
@@ -881 +882 @@
-            turn = -func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
+            turn = 0u - (u32)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
@@ -888,0 +890 @@
+        player_flags = player->f00;
@@ -891 +893 @@
-        player->f00 = player->f00 & 0xFD;
+        player->f00 = player_flags & 0xFD;
@@ -906,2 +908 @@
-        obj->f56 = (u16)obj->f56 + turn;
-        obj->f56 &= 0xFFF;
+        obj->f56 = ((u16)obj->f56 + (u32)turn) & 0xFFF;
```

### F066 Effect_scale_start

Baseline: `diff: Effect_scale_start (main/game_80047318) (nonmatching): 71 differing lines, size 868 vs 848 bytes (score 3948)`.

Trial `snapshot-word-pair-entry-local`: 54 differing lines, 880/848 B, score 3193.

`.venv/bin/python tools/diff.py Effect_scale_start --unit main/game_80047318 --nonmatching`

```diff
--- a/src/main/game_80047318.c
+++ b/src/main/game_80047318.c
@@ -60 +60 @@
-    mode = rec[3] & 15;
+    mode = rec[3];
@@ -63 +63 @@
-        switch (mode) {
+        switch (mode & 15) {
@@ -118 +118 @@
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
+            struct { u32 lo, hi; } position; /* both source words are read before either store: the records may overlap */
@@ -121,2 +121,2 @@
-                memcpy(position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
-                memcpy(child + 0x38, position, 8); /* PS1-layout: child position +0x38 */
+                __builtin_memcpy(&position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
+                __builtin_memcpy(child + 0x38, &position, 8); /* PS1-layout: child position +0x38 */
@@ -127 +127 @@
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
+            struct { u32 lo, hi; } position; /* both source words are read before either store: the records may overlap */
@@ -130,2 +130,2 @@
-                memcpy(position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
-                memcpy(child + 0x38, position, 8); /* PS1-layout: child position +0x38 */
+                __builtin_memcpy(&position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
+                __builtin_memcpy(child + 0x38, &position, 8); /* PS1-layout: child position +0x38 */
@@ -158 +158 @@
-    Math_distance_3s16((s16 *)(rec + 0x38), D_800B51C4);
+    entry = Math_distance_3s16((s16 *)(rec + 0x38), D_800B51C4);
```

### F219 St19_sparks_step_draw

Baseline: `diff: St19_sparks_step_draw (st19/text_8010F628) (nonmatching): 72 differing lines, size 384 vs 436 bytes (score 4021)`.

Trial `packet-indexed`: 40 differing lines, 404/436 B, score 1849.

`.venv/bin/python tools/diff.py St19_sparks_step_draw --unit st19/text_8010F628 --nonmatching`

```diff
--- a/src/ovl/st19/text_8010F628.c
+++ b/src/ovl/st19/text_8010F628.c
@@ -556,2 +556,3 @@
-    for (spark_index = 0; spark_index < 16; spark_index++) {
-        u8 *spark_counter = (u8 *)rec + 0x28 + spark_index * 2; /* PS1-layout: the counter bytes at +0x28, 2 apart */
+    u8 *counters = (u8 *)rec + 0x28;
+    for (spark_index = 0; spark_index < 16; ) {
+        u8 *spark_counter = counters + 2 * spark_index; /* PS1-layout: the counter bytes at +0x28, 2 apart */
@@ -567 +568 @@
-        shade = 0x40 - ((*spark_counter >> 3) << 2);
+        shade = 0x40 - ((counters[2 * spark_index] >> 3) << 2);
@@ -569,4 +570,5 @@
-        counter_value = *spark_counter;
-        vertex_words[0] = rec->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
-        vertex_words[2] = *(u16 *)&rec->f20; /* PS1-layout: the low halfword */
-        vertex_words[1] = *(u16 *)((u8 *)rec + 0x1E) - (*spark_counter << 2); /* PS1-layout */
+        counter_value = counters[2 * spark_index];
+        vertex_words[0] = (u16)rec->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
+        __builtin_memcpy(&vertex_words[2], &rec->f20, sizeof(vertex_words[2])); /* PS1-layout: the low halfword */
+        vertex_words[1] = PS1_GET_WORD_HI_U16(rec->f1C) - (counters[2 * spark_index] << 2); /* PS1-layout */
+        ++spark_index;
@@ -574,0 +577 @@
+        shade = 0x2E000000u | (shade << 8) | (shade << 16) | shade;
@@ -576 +579 @@
-        pkt[1] = ((u32)shade << 16) | ((u32)shade << 8) | 0x2E000000 | shade;
+        pkt[1] = shade;
@@ -583,2 +586,2 @@
-        pkt[2] = *(u32 *)&vertex_words[0]; /* PS1-layout */
-        pkt[4] = *(u32 *)&vertex_words[2]; /* PS1-layout */
+        pkt[2] = PS1_GET_HALF_PAIR_WORD(vertex_words[0], vertex_words[1]); /* PS1-layout */
+        pkt[4] = PS1_GET_HALF_PAIR_WORD(vertex_words[2], vertex_words[3]); /* PS1-layout */
```

### F183 Stg_fx_spawn_radial_burst

Baseline: `diff: Stg_fx_spawn_radial_burst (st0b/text_8010A110) (nonmatching): 72 differing lines, size 540 vs 520 bytes (score 2982)`.

Trial `selected-row-halfwords`: 50 differing lines, 564/520 B, score 1817.

`.venv/bin/python tools/diff.py Stg_fx_spawn_radial_burst --unit st0b/text_8010A110 --nonmatching`

```diff
--- a/src/ovl/st0b/text_8010A110.c
+++ b/src/ovl/st0b/text_8010A110.c
@@ -5798 +5797,0 @@
-    s16 *origin = (s16 *)pos;
@@ -5800 +5799 @@
-    s32 step = 0x1000 / count;
+    s32 step = PS1_DIV(0x1000, count);
@@ -5803 +5802,4 @@
-    s16 *speed_row;
+    const u8 *row;
+    s32 wave;
+    s16 speed;
+    u16 extras[3];
@@ -5813,3 +5815,3 @@
-            fx->f1C = origin[0];
-            fx->f1E = origin[1];
-            fx->f20 = origin[2];
+            fx->f1C = pos->x;
+            fx->f1E = pos->y;
+            fx->f20 = pos->z;
@@ -5818,0 +5821 @@
+                row = (const u8 *)b;
@@ -5820,3 +5823,3 @@
-                *(u32 *)((u8 *)fx + 0x38) /* PS1-layout */ = b->fC;
-                *(u32 *)((u8 *)fx + 0x3C) /* PS1-layout */ = b->f10;
-                speed_row = (s16 *)b;
+                PS1_SET_HALF_PAIR_WORD(fx->f38.x, fx->f38.y, b->fC);
+                PS1_SET_HALF_PAIR_WORD(fx->f38.z, fx->f38.w, b->f10);
+
@@ -5825,0 +5829 @@
+                row = (const u8 *)a;
@@ -5829 +5833 @@
-                speed_row = (s16 *)a;
+
@@ -5831,7 +5835,13 @@
-            *(s16 *)((u8 *)fx + 0x28) /* PS1-layout */ = (rsin(angle) * speed_row[0]) >> 12;
-            *(s16 *)((u8 *)fx + 0x2C) /* PS1-layout */ = (rcos(angle) * speed_row[0]) >> 12;
-            *(u16 *)((u8 *)fx + 0x2A) /* PS1-layout */ = speed_row[1];
-            *(u16 *)((u8 *)fx + 0x2E) /* PS1-layout */ = speed_row[2];
-            fx->f24 = speed_row[3];
-        }
-        angle += step + (rand() & 0x3F);
+            wave = rsin(angle);
+            __builtin_memcpy(&speed, row, sizeof(speed));
+            PS1_SET_WORD_HALF(fx->f28, 0, (wave * speed) >> 12);
+            wave = rcos(angle);
+            PS1_SET_WORD_HALF(fx->f2C, 0, (wave * speed) >> 12);
+            __builtin_memcpy(extras, row + 2, sizeof(extras));
+            PS1_SET_WORD_HALF(fx->f28, 1, extras[0]);
+
+            PS1_SET_WORD_HALF(fx->f2C, 1, extras[1]);
+
+            fx->f24 = extras[2];
+        }
+        angle = (u32)angle + (u32)step + (rand() & 0x3F);
```
