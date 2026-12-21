# Far FUNCTIONAL retries, batch 8

Both historical candidates reproduced. F118 and F247 remain FUNCTIONAL. The source patches below reproduce the retained trials at `7da9d6407d9bcba41b6de1c723b56cf888cbc1e6`, which includes the concurrent support data rename. Sizes in the table are candidate / target.

| Function | Committed C | Earlier candidate rebuilt | Retained candidate | Active C form work |
|---|---|---|---|---:|
| F118, `main:Nearobj_pair_collide` | 363 differing lines, score 22,672, 2,360 / 2,060 B | 267, score 18,220, 2,164 / 2,060 B ([batch 4](hard-m7-astrafar4.md)) | **159**, score 13,493, 2,060 / 2,060 B | ≥41 min |
| F247, `support:Support_draw_weapon_list` | 574 differing lines, score 20,384, 2,864 / 2,920 B | 298, score 10,523, 2,876 / 2,920 B ([batch 5](hard-m7-astrafar5.md)) | **229**, score 10,902, 2,896 / 2,920 B | ≥44 min |

The twenty MJS sweeps compared compiled C against the normal linked image. Candidate selection used the fewest differing lines among forms reproduced in isolation and exercised by the registered fixture. Active time covers writing and revising C. Setup, measurement, waits, fixture execution and report writing are excluded.

## F118 collision endpoints and contact writes

The target takes two index pointers and writes four endpoint halfwords in its frame at offsets +8 through +0xE. The calling loop reuses that stack depth. A merged first record writes all four halfwords, and a later stationary first record can use that endpoint when it writes the peer’s contact position. The FUNCTIONAL caller carries the endpoint in a third argument, `keep`, initialized to zero at the start of a pass. In the original, the first call inherits whatever occupied those stack slots. In the two-call fixture control, retaining the endpoint gives 52 and clearing it gives 37. Reading an uninitialized automatic object would violate P5.

Deferring contact geometry until a hit and moving the merged endpoint into caller-owned history reached 166 differing lines. Selecting the low-halfword increment using the peer’s contact word reached 164, score 9,218. Copying the next `NearRec`’s three coordinate halfwords separately and decoding its flag field reached 162, score 13,173, 2,052 B. The retained trial expresses the first sampling stride as `1 << (3 - first_merge)` on the merged paths. That change brought the compiled function to the target’s 2,060 bytes and 159 differing lines. Other trials varied bounds-test order, signed interpolation with truncation toward zero, endpoint lifetimes and reciprocal writes when records alias.

Both functions are leaves. The target uses a 56-byte frame, six saved-register slots, 50 stack-relative loads and 24 stores. The candidate uses 48 bytes, four slots, 56 loads and 30 stores. The committed C uses 72 bytes and 69 loads / 54 stores. Entry and bounds handling still account for 47 regional diff marks, and endpoint decoding accounts for 53. A promotion would also need a defined representation of the cross-call stack history and a justified exact-size source view for the eight-byte copies from the start of a larger record.

## F247 packet colour, ordering table and model passes

A callback can change the selected weapon, so each of the five ordinary gauge calls reloads its signed column. The highlighted gauge reads an unsigned stat column from a different table origin. Moving its band addition after the column load reached 270 differing lines. Packing the signed pulse through unsigned shifts reached 249, score 9,301. An explicit static material command reached 239. Capturing the full DMA tag at three static panels and retaining its high length byte reached 233.

The retained candidate obtains packets through the declared `SUP_POOL`. At both pulsing colour sites and four static material sites, it copies a command word into four bytes of the enclosing `POLY_FT4`, starting at the `r0` member offset. It captures the full DMA tag before relinking the three static panels and updates the ordering-table slots as words. These operations reached 229 differing lines with the selected guard alone and again in the full FUNCTIONAL unit. Other trials varied coordinate-store order, ordering-table and packet-cursor lifetimes, and model setup and draw order.

The candidate and target both have 15 static call sites, including six gauge calls and two flag tests. The committed C has 11 sites, including two gauge calls. The target saves eight registers in a 64-byte frame, with eight stack-relative loads and eight stores. The candidate saves eight in 136 bytes, with eight loads and fourteen stores. The indicator still accounts for 40 regional diff marks and the static panel builders for 85. Packet and address lifetimes across the gauge and model calls remain open.

## Equivalence fixtures

The F118 fixture exercised 89,806 cases and passed 89,969 checks, including 333 reads of prior history and 28,511 writes. The fixture compares all 2,097,152 bytes of restored RAM and 8,192 bytes of scratchpad against their entry images. For F247, 4,920 of 4,960 generated scenes passed the model’s address filter. A wrapper seeded RAM and scratchpad and compared both full regions again after the registered fixture returned. Both comparisons returned zero, bringing the wrapper run to 67 checks. The production implementations and both retained candidates passed. MJS `261203-071159-799de4` records the seeded production checks. MJS `261203-083632-f725c1` records the two retained sources, their linked comparisons and the candidate fixture results.

## Reproducing the comparison

The patches apply independently to the production C at `7da9d6407d9bcba41b6de1c723b56cf888cbc1e6`. Each SHA-256 covers the replacement text from the original definition through the line before its `#else`, excluding the newline introducing `#else`. This includes the inserted header and any inline helpers within that guard.

In a disposable MJS checkout, run `make check` and `make expected` for the linked references. Apply the corresponding patch with `git apply --unidiff-zero`. For the isolated comparison enable only the selected definition’s `#ifdef NON_MATCHING` in a copy of the unit. The measurement used `m2ctx.unit_compiler`, `gprobe.compile_c` with the unit’s original flags and its own directory on the include path, and `diff.diff_function` against the expected object and the ELF and original symbols from `diff.diff_elf`. For the native check, preserve the normal guards, configure and build the PC harness, then run `build/pc/pc_functest --only Nearobj_pair_collide` and `build/pc/pc_functest --only support_Support_draw_weapon_list`.

### F118 C patch

F118 candidate SHA-256 `52fece9bd3804f9761f0fd173fc33925c2918e253de5336ab4f858b22f9f192a`

```diff
--- a/src/main/nearobj_collide.c
+++ b/src/main/nearobj_collide.c
@@ -90,0 +91 @@
+#include "ps1ops.h"
@@ -95,6 +96,9 @@
-    u8 *obj;
-
-    memcpy(&first_end, keep, sizeof(first_end));
-    second_end.x = second_end.y = second_end.z = second_end.w = 0;
-    first_start = *(NearPt *)&Nearobj_table[*pi];
-    second_start = *(NearPt *)&Nearobj_table[*pj];
+    typedef struct {
+        u32 word;
+        u8 gap[4];
+        s16 x, y, z, mode;
+    } HitObject;
+    HitObject *obj;
+
+    PS1_COPY_BYTES8_VIEW(first_start, *(const NearSrc8 *)(const void *)&Nearobj_table[*pi]);
+    PS1_COPY_BYTES8_VIEW(second_start, *(const NearSrc8 *)(const void *)&Nearobj_table[*pj]);
@@ -122,9 +126,7 @@
-        first_end.x = Nearobj_table[*pi + 1].x;
-        first_end.y = Nearobj_table[*pi + 1].y;
-        first_end.z = Nearobj_table[*pi + 1].z;
-        first_end.w = (Nearobj_table[*pi + 1].flags & 0x1FF) * 4;
-        keep[0] = first_end.x;
-        keep[1] = first_end.y;
-        keep[2] = first_end.z;
-        keep[3] = first_end.w;
-        first_step = 8 >> first_merge;
+        const NearRec *next = &Nearobj_table[*pi + 1];
+        memcpy(&first_end.x, &next->x, sizeof(first_end.x));
+        memcpy(&first_end.y, &next->y, sizeof(first_end.y));
+        memcpy(&first_end.z, &next->z, sizeof(first_end.z));
+        first_end.w = (next->flags & 0x1ffu) * 4;
+        memcpy(keep, &first_end, sizeof(first_end));
+        first_step = 1 << (3 - first_merge);
@@ -132 +134,4 @@
-    }
+    } else {
+        memcpy(&first_end, keep, sizeof(first_end));
+    }
+    second_end = second_start;
@@ -156,3 +161,2 @@
-            obj = PS1_P(u8, (link & 0x7FFFFF) + PS1_KSEG0_BASE);
-            memcpy(&word, obj, 4);
-            word |= second_gword & (0xFFu << 24);
+            obj = PS1_KUSEG_P(HitObject, link & 0x7fffffu);
+            word = obj->word | (second_gword & 0xff000000u);
@@ -160,5 +164,3 @@
-            if ((s32)((first_gword & 0xFF0000) << (cls + 8)) >= 0) {
-                word += second_gword & 0xFFFF;
-            }
-            PS1_ORDER();
-            memcpy(obj, &word, 4);
+            word += ((s32)((first_gword & 0xff0000u) << (cls + 8)) >= 0) ? (u16)second_gword : 0;
+            PS1_ORDER();
+            obj->word = word;
@@ -167,7 +169,8 @@
-                s16 hit_pos[4];
-
-                if (second_merge != 0) {
-                    hit_pos[0] = second_start.x - second_end.x;
-                    hit_pos[1] = second_start.y - second_end.y;
-                    hit_pos[2] = second_start.z - second_end.z;
-                    hit_pos[3] = 0;
+                dx = second_start.x - second_end.x;
+                dy = second_start.y - second_end.y;
+                dz = second_start.z - second_end.z;
+                if (second_merge == 0) {
+                    obj->x = (second_start.x * second_start_weight + second_end.x * second_end_weight) / 8;
+                    obj->y = (second_start.y * second_start_weight + second_end.y * second_end_weight) / 8;
+                    obj->z = (second_start.z * second_start_weight + second_end.z * second_end_weight) / 8;
+                    obj->mode = 1;
@@ -175,4 +178,4 @@
-                    hit_pos[0] = (second_start.x * second_start_weight + second_end.x * second_end_weight) / 8;
-                    hit_pos[1] = (second_start.y * second_start_weight + second_end.y * second_end_weight) / 8;
-                    hit_pos[2] = (second_start.z * second_start_weight + second_end.z * second_end_weight) / 8;
-                    hit_pos[3] = 1;
+                    obj->x = dx;
+                    obj->y = dy;
+                    obj->z = dz;
+                    obj->mode = 0;
@@ -180 +182,0 @@
-                memcpy(obj + 8, hit_pos, 8); /* PS1-layout */
@@ -186,3 +188,2 @@
-            obj = PS1_P(u8, (link & 0x7FFFFF) + PS1_KSEG0_BASE);
-            memcpy(&word, obj, 4);
-            word |= first_gword & (0xFFu << 24);
+            obj = PS1_KUSEG_P(HitObject, link & 0x7fffffu);
+            word = obj->word | (first_gword & 0xff000000u);
@@ -190,5 +191,3 @@
-            if ((s32)((second_gword & 0xFF0000) << (cls + 8)) >= 0) {
-                word += first_gword & 0xFFFF;
-            }
-            PS1_ORDER();
-            memcpy(obj, &word, 4);
+            word += ((s32)((second_gword & 0xff0000u) << (cls + 8)) >= 0) ? (u16)first_gword : 0;
+            PS1_ORDER();
+            obj->word = word;
@@ -197,7 +196,8 @@
-                s16 hit_pos[4];
-
-                if (first_merge != 0) {
-                    hit_pos[0] = first_start.x - first_end.x;
-                    hit_pos[1] = first_start.y - first_end.y;
-                    hit_pos[2] = first_start.z - first_end.z;
-                    hit_pos[3] = 0;
+                dx = first_start.x - first_end.x;
+                dy = first_start.y - first_end.y;
+                dz = first_start.z - first_end.z;
+                if (first_merge == 0) {
+                    obj->x = (first_start.x * second_start_weight + first_end.x * second_end_weight) / 8;
+                    obj->y = (first_start.y * second_start_weight + first_end.y * second_end_weight) / 8;
+                    obj->z = (first_start.z * second_start_weight + first_end.z * second_end_weight) / 8;
+                    obj->mode = 1;
@@ -205,4 +205,4 @@
-                    hit_pos[0] = (first_start.x * second_start_weight + first_end.x * second_end_weight) / 8;
-                    hit_pos[1] = (first_start.y * second_start_weight + first_end.y * second_end_weight) / 8;
-                    hit_pos[2] = (first_start.z * second_start_weight + first_end.z * second_end_weight) / 8;
-                    hit_pos[3] = 1;
+                    obj->x = dx;
+                    obj->y = dy;
+                    obj->z = dz;
+                    obj->mode = 0;
@@ -210 +209,0 @@
-                memcpy(obj + 8, hit_pos, 8); /* PS1-layout */
@@ -215,0 +215 @@
+
```

### F247 C patch

F247 candidate SHA-256 `f653e8633d83d66b8d50b4ee53b9e967941019fe7368bc5df7c1f1d3bd430aec`

```diff
--- a/src/ovl/support/support_screen.c
+++ b/src/ovl/support/support_screen.c
@@ -1053,0 +1054,66 @@
+#include "ps1ops.h"
+static inline u32 weapon_monochrome_word(u32 command, s32 shade) {
+    u32 lanes = (u32)shade;
+    u32 green_command = command | (lanes << 8);
+    return ((lanes << 16) | green_command) | lanes;
+}
+static inline void weapon_place_record(SupWorkRec *record, s32 record_index, s32 selected, SupWorkRec *shadow, u32 menu_origin) {
+    s32 value;
+    value = record_index;
+    if (record_index - selected >= 7) {
+        value = record_index - 13;
+    }
+    if (value - selected < -6) {
+        value = record_index + 13;
+    }
+    record->w18 = 0x200;
+    record->w1C = 0;
+    record->w20 = 0x200;
+    record->w24 = 0;
+    record->w28 = 0x200;
+    {
+        s32 x = (*PS1_P(s16, menu_origin)) * 2 - 0x97 - (s32)((u32)(selected - value) << 5);
+        *(s16 *)((u8 *)shadow + 0x3A) = x;
+        *(s16 *)((u8 *)record + 0x3A) = x;
+    } /* PS1-layout */
+    RotMatrixY((*PS1_P(s16, menu_origin)) * 256, (MATRIX *)((u8 *)record + 0x18)); /* PS1-layout: the matrix of the record */
+    shadow->w18 = 0x200;
+    shadow->w1C = 0;
+    shadow->w20 = 0x200;
+    shadow->w24 = 0;
+    shadow->w28 = 0x200;
+    RotMatrixY((*PS1_P(s16, menu_origin)) * 256, (MATRIX *)((u8 *)shadow + 0x18)); /* PS1-layout */
+    if (record_index == selected) {
+        if ((*PS1_P(s16, menu_origin)) == 0) {
+            shadow->w40 = 0x808080;
+        } else {
+            shadow->w40 = 0x4040;
+        }
+    } else {
+        shadow->w40 = 0x4040;
+    }
+}
+static inline void weapon_set_right_u(POLY_FT4 *primitive, s32 value) {
+    PS1_ORDER();
+    primitive->u3 = value;
+    PS1_ORDER();
+    primitive->u1 = value;
+}
+static inline void weapon_set_top_v(POLY_FT4 *primitive, s32 value) {
+    PS1_ORDER();
+    primitive->v1 = value;
+    PS1_ORDER();
+    primitive->v0 = value;
+}
+static inline void weapon_set_bottom_v(POLY_FT4 *primitive, s32 value) {
+    PS1_ORDER();
+    primitive->v3 = value;
+    PS1_ORDER();
+    primitive->v2 = value;
+}
+static inline void weapon_set_left_u(POLY_FT4 *primitive, s32 value) {
+    PS1_ORDER();
+    primitive->u2 = value;
+    PS1_ORDER();
+    primitive->u0 = value;
+}
@@ -1054,0 +1121 @@
+    u32 menu_origin;
@@ -1059 +1125,0 @@
-    u32 tag_word, display_buffer;
@@ -1072,2 +1138,2 @@
-    if (SUPSCR->f02 == 3 && (u8)(SUPSCR->f03 - 5) < 5) {
-        u32 intensity, gauge_row, frame;
+    if (SUPSCR->f02 == 3 && (u32)((s32)SUPSCR->f03 - 5) < 5u) {
+        u32 gauge_row, frame;
@@ -1076,31 +1142,50 @@
-        primitive = sup_prim_new();
-        frame = sup_ld16u(MEMMAP_PTR(SCRATCHPAD(2)));
-        intensity = (u32)(sup_ld16s(&D_800BBCF8[(frame & 0xF) * 2]) >> 5);
-        sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2E000000 | (intensity << 16) | (intensity << 8) | intensity);
-        x = sup_ld16s(&SUPSCR->x);
-        SH(primitive, x2, x + 0x11);
-        SH(primitive, x0, x + 0x11);
-        x = sup_ld16s(&SUPSCR->x);
-        SH(primitive, x3, x + 0x31);
-        SH(primitive, x1, x + 0x31);
-        gauge_row = sup_ld16s(&SUPSCR->col);
-        tag_word = sup_ld32((u32 *)primitive);
-        y = sup_ld16s(&SUPSCR->y);
-        SH(primitive, y1, gauge_row * 12 + 0x60 + y);
-        SH(primitive, y0, gauge_row * 12 + 0x60 + y);
-        gauge_row = sup_ld16s(&SUPSCR->col);
-        y = sup_ld16s(&SUPSCR->y);
-        SB(primitive, u3, 8);
-        SB(primitive, u1, 8);
-        SB(primitive, v1, 0xF8);
-        SB(primitive, v0, 0xF8);
-        SB(primitive, v3, 0xFF);
-        SB(primitive, v2, 0xFF);
-        SH(primitive, clut, 0x3D09);
-        SB(primitive, u2, 0);
-        SB(primitive, u0, 0);
-        SH(primitive, tpage, 0xC);
-        SH(primitive, y3, gauge_row * 12 + 0x68 + y);
-        SH(primitive, y2, gauge_row * 12 + 0x68 + y);
-        display_buffer = sup_ld32(&D_80098934[0]);
-        sup_link(primitive, tag_word, SUP_OT(display_buffer));
+        {
+            P_TAG tag_word;
+            u32 display_buffer;
+            u32 primitive_address = sup_ld32(SUP_POOL);
+            primitive = PS1_P(POLY_FT4, primitive_address);
+            sup_st32(SUP_POOL, primitive_address + sizeof(*primitive));
+            PS1_ORDER();
+            setTagLen(primitive, 9u);
+            frame = sup_ld16u(MEMMAP_PTR(SCRATCHPAD(2)));
+            record_index = (s16)sup_ld16u(&D_800BBCF8[(frame & 0xF) * 2]);
+            record_index >>= 5;
+            {
+                u32 word = weapon_monochrome_word(0x2E000000u, record_index);
+                PS1_ORDER();
+                memcpy((u8 *)primitive + STG_OFF(POLY_FT4, r0), &word, sizeof(word));
+            }
+            x = sup_ld16s(&SUPSCR->x);
+            SH(primitive, x2, x + 0x11);
+            SH(primitive, x0, x + 0x11);
+            x = sup_ld16s(&SUPSCR->x);
+            SH(primitive, x3, x + 0x31);
+            SH(primitive, x1, x + 0x31);
+            gauge_row = sup_ld16s(&SUPSCR->col);
+            PS1_ORDER();
+            tag_word = primitive->tag;
+            y = sup_ld16s(&SUPSCR->y);
+            SH(primitive, y1, gauge_row * 12 + 0x60 + y);
+            SH(primitive, y0, gauge_row * 12 + 0x60 + y);
+            gauge_row = sup_ld16s(&SUPSCR->col);
+            y = sup_ld16s(&SUPSCR->y);
+            weapon_set_right_u(primitive, 8);
+            weapon_set_top_v(primitive, 0xF8);
+            weapon_set_bottom_v(primitive, 0xFF);
+            SH(primitive, clut, 0x3D09);
+            weapon_set_left_u(primitive, 0);
+            SH(primitive, tpage, 0xC);
+            SH(primitive, y3, gauge_row * 12 + 0x68 + y);
+            SH(primitive, y2, gauge_row * 12 + 0x68 + y);
+            display_buffer = sup_ld32(&D_80098934[0]);
+            {
+                u32 *head = SUP_OT(display_buffer);
+                PS1_ORDER();
+                tag_word.addr = getaddr(head);
+                PS1_ORDER();
+                primitive->tag = tag_word;
+                PS1_ORDER();
+                setaddr(head, PSX_LINK(primitive));
+                PS1_ORDER();
+            }
+        }
@@ -1110 +1195 @@
-        u32 gauge_index, selected_index;
+        u32 selected_index;
@@ -1114,45 +1199,98 @@
-        for (gauge_index = 0; gauge_index < 5; gauge_index++) {
-            Support_draw_weapon_gauge(*SUP_AT(D_8008D7E8, (u32)selected * 20 + 4 * gauge_index + (u32)(s32)(s8)*SUP_AT(D_800B56A4, (u32)*entry * 8 + gauge_index)), 12 * gauge_index, 0);
-        }
-        primitive = sup_prim_new();
-        value = sup_ld16s(&SUPSCR->f0A);
-        if (value < 0) {
-            value = value + 0x10;
-        } else {
-            value = 0x10 - value;
-        }
-        value = value * 8;
-        sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C000000 | ((u32)value << 16) | ((u32)value << 8) | (u32)value);
-        x = sup_ld16s(&SUPSCR->x);
-        SH(primitive, x2, x + 0x1A);
-        SH(primitive, x0, x + 0x1A);
-        x = sup_ld16s(&SUPSCR->x);
-        SH(primitive, x3, x + 0x62);
-        SH(primitive, x1, x + 0x62);
-        y = sup_ld16s(&SUPSCR->y);
-        SH(primitive, y1, y + 0x51);
-        SH(primitive, y0, y + 0x51);
-        y = sup_ld16s(&SUPSCR->y);
-        SH(primitive, y3, y + 0x58);
-        SH(primitive, y2, y + 0x58);
-        selected_index = sup_ld32(&SUPSCR->sel);
-        tex_coord = sup_ld8(&D_801DC158[selected_index * 2]);
-        SB(primitive, u2, tex_coord);
-        SB(primitive, u0, tex_coord);
-        selected_index = sup_ld32(&SUPSCR->sel);
-        tex_coord = sup_ld8(&D_801DC158[selected_index * 2]);
-        SB(primitive, u3, tex_coord + 0x48);
-        SB(primitive, u1, tex_coord + 0x48);
-        selected_index = sup_ld32(&SUPSCR->sel);
-        tex_coord = sup_ld8(&D_801DC159[selected_index * 2]);
-        SB(primitive, v1, tex_coord);
-        SB(primitive, v0, tex_coord);
-        selected_index = sup_ld32(&SUPSCR->sel);
-        tag_word = sup_ld32((u32 *)primitive);
-        tex_coord = sup_ld8(&D_801DC159[selected_index * 2]);
-        SH(primitive, clut, 0x3D08);
-        SB(primitive, v3, tex_coord + 7);
-        SB(primitive, v2, tex_coord + 7);
-        display_buffer = sup_ld32(&D_80098934[0]);
-        SH(primitive, tpage, 0xC);
-        sup_link(primitive, tag_word, SUP_OT(display_buffer));
+        typedef struct { s8 column[5]; u8 unused[3]; } StatColumns;
+        u32 level_origin = PS1_A(D_8008D7E8);
+        u32 row_offset = (u32)selected * 20u;
+        {
+            u32 weapon = (u32)*entry;
+            const StatColumns *stats = PS1_P(StatColumns, PS1_A(D_800B56A4) + weapon * sizeof(StatColumns));
+            s32 column = stats->column[0];
+            u32 level_lane = level_origin + 0u;
+            Support_draw_weapon_gauge(*PS1_P(u8, row_offset + level_lane + (u32)column), 0, 0);
+        }
+        {
+            u32 weapon = (u32)*entry;
+            const StatColumns *stats = PS1_P(StatColumns, PS1_A(D_800B56A4) + weapon * sizeof(StatColumns));
+            s32 column = stats->column[1];
+            u32 level_lane = level_origin + 4u;
+            Support_draw_weapon_gauge(*PS1_P(u8, row_offset + level_lane + (u32)column), 12, 0);
+        }
+        {
+            u32 weapon = (u32)*entry;
+            const StatColumns *stats = PS1_P(StatColumns, PS1_A(D_800B56A4) + weapon * sizeof(StatColumns));
+            s32 column = stats->column[2];
+            u32 level_lane = level_origin + 8u;
+            Support_draw_weapon_gauge(*PS1_P(u8, row_offset + level_lane + (u32)column), 24, 0);
+        }
+        {
+            u32 weapon = (u32)*entry;
+            const StatColumns *stats = PS1_P(StatColumns, PS1_A(D_800B56A4) + weapon * sizeof(StatColumns));
+            s32 column = stats->column[3];
+            u32 level_lane = level_origin + 12u;
+            Support_draw_weapon_gauge(*PS1_P(u8, row_offset + level_lane + (u32)column), 36, 0);
+        }
+        {
+            u32 weapon = (u32)*entry;
+            const StatColumns *stats = PS1_P(StatColumns, PS1_A(D_800B56A4) + weapon * sizeof(StatColumns));
+            s32 column = stats->column[4];
+            u32 level_lane = level_origin + 16u;
+            Support_draw_weapon_gauge(*PS1_P(u8, row_offset + level_lane + (u32)column), 48, 0);
+        }
+        {
+            P_TAG tag_word;
+            u32 display_buffer;
+            u32 primitive_address = sup_ld32(SUP_POOL);
+            primitive = PS1_P(POLY_FT4, primitive_address);
+            sup_st32(SUP_POOL, primitive_address + sizeof(*primitive));
+            PS1_ORDER();
+            setTagLen(primitive, 9u);
+            value = sup_ld16s(&SUPSCR->f0A);
+            if (value < 0) {
+                value = value + 0x10;
+            } else {
+                value = 0x10 - value;
+            }
+            value = value * 8;
+            {
+                u32 word = weapon_monochrome_word(0x2C000000u, value);
+                PS1_ORDER();
+                memcpy((u8 *)primitive + STG_OFF(POLY_FT4, r0), &word, sizeof(word));
+            }
+            x = sup_ld16s(&SUPSCR->x);
+            SH(primitive, x2, x + 0x1A);
+            SH(primitive, x0, x + 0x1A);
+            x = sup_ld16s(&SUPSCR->x);
+            SH(primitive, x3, x + 0x62);
+            SH(primitive, x1, x + 0x62);
+            y = sup_ld16s(&SUPSCR->y);
+            SH(primitive, y1, y + 0x51);
+            SH(primitive, y0, y + 0x51);
+            y = sup_ld16s(&SUPSCR->y);
+            SH(primitive, y3, y + 0x58);
+            SH(primitive, y2, y + 0x58);
+            selected_index = sup_ld32(&SUPSCR->sel);
+            tex_coord = sup_ld8(&D_801DC158[selected_index * 2]);
+            weapon_set_left_u(primitive, tex_coord);
+            selected_index = sup_ld32(&SUPSCR->sel);
+            tex_coord = sup_ld8(&D_801DC158[selected_index * 2]);
+            weapon_set_right_u(primitive, tex_coord + 0x48);
+            selected_index = sup_ld32(&SUPSCR->sel);
+            tex_coord = sup_ld8(&D_801DC159[selected_index * 2]);
+            weapon_set_top_v(primitive, tex_coord);
+            selected_index = sup_ld32(&SUPSCR->sel);
+            PS1_ORDER();
+            tag_word = primitive->tag;
+            tex_coord = sup_ld8(&D_801DC159[selected_index * 2]);
+            SH(primitive, clut, 0x3D08);
+            weapon_set_bottom_v(primitive, tex_coord + 7);
+            display_buffer = sup_ld32(&D_80098934[0]);
+            SH(primitive, tpage, 0xC);
+            {
+                u32 *head = SUP_OT(display_buffer);
+                PS1_ORDER();
+                tag_word.addr = getaddr(head);
+                PS1_ORDER();
+                primitive->tag = tag_word;
+                PS1_ORDER();
+                setaddr(head, PSX_LINK(primitive));
+                PS1_ORDER();
+            }
+        }
@@ -1163 +1301,5 @@
-        value = *SUP_AT(D_8008D7E9, (((u32)gauge_row + (u32)selected * 5) << 2) + *SUP_AT(D_800B56A4, (u32)D_801DC0C8[selected] * 8 + (u32)gauge_row));
+        {
+            u32 column = *SUP_AT(D_800B56A4, (u32)D_801DC0C8[selected] * 8u + (u32)gauge_row);
+            u32 offset = ((u32)selected * 5u + (u32)gauge_row) * 4u;
+            value = *SUP_AT(D_8008D7E9, offset + column);
+        }
@@ -1171,90 +1313,157 @@
-        primitive = sup_prim_new();
-        sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
-        x = sup_ld16s(&SUPSCR->x);
-        SH(primitive, x2, x);
-        SH(primitive, x0, x);
-        x = sup_ld16s(&SUPSCR->x);
-        tag_word = sup_ld32((u32 *)primitive);
-        SH(primitive, x3, x + 0x80);
-        SH(primitive, x1, x + 0x80);
-        y = sup_ld16s(&SUPSCR->y);
-        SH(primitive, y1, y);
-        SH(primitive, y0, y);
-        y2 = sup_ld16s(&SUPSCR->y);
-        SB(primitive, u2, 0);
-        SB(primitive, u0, 0);
-        SB(primitive, u3, 0x80);
-        SB(primitive, u1, 0x80);
-        SB(primitive, v1, 0);
-        SB(primitive, v0, 0);
-        SB(primitive, v3, 0x5D);
-        SB(primitive, v2, 0x5D);
-        display_buffer = sup_ld32(&D_80098934[0]);
-        SH(primitive, clut, 0x3D09);
-        SH(primitive, tpage, 0xC);
-        SH(primitive, y3, y2 + 0x5D);
-        SH(primitive, y2, y2 + 0x5D);
-        sup_link(primitive, tag_word, SUP_OT(display_buffer));
-
-        primitive = sup_prim_new();
-        sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
-        x = sup_ld16s(&SUPSCR->x);
-        SH(primitive, x2, x + 0x80);
-        SH(primitive, x0, x + 0x80);
-        x = sup_ld16s(&SUPSCR->x);
-        SH(primitive, x3, x + 0xC8);
-        SH(primitive, x1, x + 0xC8);
-        y = sup_ld16s(&SUPSCR->y);
-        tag_word = sup_ld32((u32 *)primitive);
-        SH(primitive, y1, y + 0x18);
-        SH(primitive, y0, y + 0x18);
-        y2 = sup_ld16s(&SUPSCR->y);
-        SB(primitive, u3, 0xC8);
-        SB(primitive, u1, 0xC8);
-        SB(primitive, v1, 0x18);
-        SB(primitive, v0, 0x18);
-        SB(primitive, u2, 0x80);
-        SB(primitive, u0, 0x80);
-        SB(primitive, v3, 0x50);
-        SB(primitive, v2, 0x50);
-        display_buffer = sup_ld32(&D_80098934[0]);
-        SH(primitive, clut, 0x3D09);
-        SH(primitive, tpage, 0xC);
-        SH(primitive, y3, y2 + 0x50);
-        SH(primitive, y2, y2 + 0x50);
-        sup_link(primitive, tag_word, SUP_OT(display_buffer));
-
-        primitive = sup_prim_new();
-        sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
-        x = sup_ld16s(&SUPSCR->x);
-        SH(primitive, x2, x + 8);
-        SH(primitive, x0, x + 8);
-        x = sup_ld16s(&SUPSCR->x);
-        SH(primitive, x3, x + 0x3A);
-        SH(primitive, x1, x + 0x3A);
-        y = sup_ld16s(&SUPSCR->y);
-        tag_word = sup_ld32((u32 *)primitive);
-        SH(primitive, y1, y + 0x5D);
-        SH(primitive, y0, y + 0x5D);
-        y2 = sup_ld16s(&SUPSCR->y);
-        SB(primitive, u2, 8);
-        SB(primitive, u0, 8);
-        SB(primitive, u3, 0x3A);
-        SB(primitive, u1, 0x3A);
-        SB(primitive, v1, 0x5D);
-        SB(primitive, v0, 0x5D);
-        SB(primitive, v3, 0x9C);
-        SB(primitive, v2, 0x9C);
-        display_buffer = sup_ld32(&D_80098934[0]);
-        SH(primitive, clut, 0x3D09);
-        SH(primitive, tpage, 0xC);
-        SH(primitive, y3, y2 + 0x9C);
-        SH(primitive, y2, y2 + 0x9C);
-        sup_link(primitive, tag_word, SUP_OT(display_buffer));
-    }
-    record = records;
-    for (record_index = 0; record_index < 13; record_index++, record++) {
-        if (record_index == selected && SUPSCR->x >= 0) {
-            if (Sce_flag_test(D_801DC0C8[SUPSCR->sel] + 0x4C0) != 0) {
-                if (SUPSCR->f0A != 0) {
-                    value = SUPSCR->f0A;
+        {
+            u32 sampled_tag;
+            u32 display_buffer;
+            u32 primitive_address = sup_ld32(SUP_POOL);
+            primitive = PS1_P(POLY_FT4, primitive_address);
+            sup_st32(SUP_POOL, primitive_address + sizeof(*primitive));
+            PS1_ORDER();
+            setTagLen(primitive, 9u);
+            {
+                u32 material = 0x2C808080u;
+                PS1_ORDER();
+                memcpy((u8 *)primitive + STG_OFF(POLY_FT4, r0), &material, sizeof(material));
+            }
+            x = sup_ld16s(&SUPSCR->x);
+            SH(primitive, x2, x);
+            SH(primitive, x0, x);
+            x = sup_ld16s(&SUPSCR->x);
+            PS1_ORDER();
+            sampled_tag = PSX_TAG_WORD(primitive) & ~PSX_TAG_ADDR_MASK;
+            SH(primitive, x3, x + 0x80);
+            SH(primitive, x1, x + 0x80);
+            y = sup_ld16s(&SUPSCR->y);
+            SH(primitive, y1, y);
+            SH(primitive, y0, y);
+            y2 = sup_ld16s(&SUPSCR->y);
+            weapon_set_left_u(primitive, 0);
+            weapon_set_right_u(primitive, 0x80);
+            weapon_set_top_v(primitive, 0);
+            weapon_set_bottom_v(primitive, 0x5D);
+            display_buffer = sup_ld32(&D_80098934[0]);
+            SH(primitive, clut, 0x3D09);
+            SH(primitive, tpage, 0xC);
+            SH(primitive, y3, y2 + 0x5D);
+            SH(primitive, y2, y2 + 0x5D);
+            {
+                u32 *head = SUP_OT(display_buffer);
+                u32 next, updated;
+                PS1_ORDER();
+                next = getaddr(head);
+                PS1_ORDER();
+                PS1_SET_TAG_WORD(primitive->tag, sampled_tag | next);
+                PS1_ORDER();
+                updated = PSX_TAG_WORD(head);
+                updated = (updated & ~PSX_TAG_ADDR_MASK) | PSX_LINK(primitive);
+                PS1_ORDER();
+                *head = updated;
+                PS1_ORDER();
+            }
+        }
+
+        {
+            u32 sampled_tag;
+            u32 display_buffer;
+            u32 primitive_address = sup_ld32(SUP_POOL);
+            primitive = PS1_P(POLY_FT4, primitive_address);
+            sup_st32(SUP_POOL, primitive_address + sizeof(*primitive));
+            PS1_ORDER();
+            setTagLen(primitive, 9u);
+            {
+                u32 material = 0x2C808080u;
+                PS1_ORDER();
+                memcpy((u8 *)primitive + STG_OFF(POLY_FT4, r0), &material, sizeof(material));
+            }
+            x = sup_ld16s(&SUPSCR->x);
+            SH(primitive, x2, x + 0x80);
+            SH(primitive, x0, x + 0x80);
+            x = sup_ld16s(&SUPSCR->x);
+            SH(primitive, x3, x + 0xC8);
+            SH(primitive, x1, x + 0xC8);
+            y = sup_ld16s(&SUPSCR->y);
+            PS1_ORDER();
+            sampled_tag = PSX_TAG_WORD(primitive) & ~PSX_TAG_ADDR_MASK;
+            SH(primitive, y1, y + 0x18);
+            SH(primitive, y0, y + 0x18);
+            y2 = sup_ld16s(&SUPSCR->y);
+            weapon_set_right_u(primitive, 0xC8);
+            weapon_set_top_v(primitive, 0x18);
+            weapon_set_left_u(primitive, 0x80);
+            weapon_set_bottom_v(primitive, 0x50);
+            display_buffer = sup_ld32(&D_80098934[0]);
+            SH(primitive, clut, 0x3D09);
+            SH(primitive, tpage, 0xC);
+            SH(primitive, y3, y2 + 0x50);
+            SH(primitive, y2, y2 + 0x50);
+            {
+                u32 *head = SUP_OT(display_buffer);
+                u32 next, updated;
+                PS1_ORDER();
+                next = getaddr(head);
+                PS1_ORDER();
+                PS1_SET_TAG_WORD(primitive->tag, sampled_tag | next);
+                PS1_ORDER();
+                updated = PSX_TAG_WORD(head);
+                updated = (updated & ~PSX_TAG_ADDR_MASK) | PSX_LINK(primitive);
+                PS1_ORDER();
+                *head = updated;
+                PS1_ORDER();
+            }
+        }
+
+        {
+            u32 sampled_tag;
+            u32 display_buffer;
+            u32 primitive_address = sup_ld32(SUP_POOL);
+            primitive = PS1_P(POLY_FT4, primitive_address);
+            sup_st32(SUP_POOL, primitive_address + sizeof(*primitive));
+            PS1_ORDER();
+            setTagLen(primitive, 9u);
+            {
+                u32 material = 0x2C808080u;
+                PS1_ORDER();
+                memcpy((u8 *)primitive + STG_OFF(POLY_FT4, r0), &material, sizeof(material));
+            }
+            x = sup_ld16s(&SUPSCR->x);
+            SH(primitive, x2, x + 8);
+            SH(primitive, x0, x + 8);
+            x = sup_ld16s(&SUPSCR->x);
+            SH(primitive, x3, x + 0x3A);
+            SH(primitive, x1, x + 0x3A);
+            y = sup_ld16s(&SUPSCR->y);
+            PS1_ORDER();
+            sampled_tag = PSX_TAG_WORD(primitive) & ~PSX_TAG_ADDR_MASK;
+            SH(primitive, y1, y + 0x5D);
+            SH(primitive, y0, y + 0x5D);
+            y2 = sup_ld16s(&SUPSCR->y);
+            weapon_set_left_u(primitive, 8);
+            weapon_set_right_u(primitive, 0x3A);
+            weapon_set_top_v(primitive, 0x5D);
+            weapon_set_bottom_v(primitive, 0x9C);
+            display_buffer = sup_ld32(&D_80098934[0]);
+            SH(primitive, clut, 0x3D09);
+            SH(primitive, tpage, 0xC);
+            SH(primitive, y3, y2 + 0x9C);
+            SH(primitive, y2, y2 + 0x9C);
+            {
+                u32 *head = SUP_OT(display_buffer);
+                u32 next, updated;
+                PS1_ORDER();
+                next = getaddr(head);
+                PS1_ORDER();
+                PS1_SET_TAG_WORD(primitive->tag, sampled_tag | next);
+                PS1_ORDER();
+                updated = PSX_TAG_WORD(head);
+                updated = (updated & ~PSX_TAG_ADDR_MASK) | PSX_LINK(primitive);
+                PS1_ORDER();
+                *head = updated;
+                PS1_ORDER();
+            }
+        }
+    }
+    menu_origin = PS1_A(Support_view_or_scroll_frames);
+    for (record_index = 0; record_index < 13; record_index++) {
+        record = &records[record_index];
+        if (record_index == selected && (*PS1_P(s16, menu_origin + STG_OFF(SupScreen, x) - STG_OFF(SupScreen, f0A))) >= 0) {
+            if (Sce_flag_test(D_801DC0C8[(*PS1_P(s32, menu_origin + STG_OFF(SupScreen, sel) - STG_OFF(SupScreen, f0A)))] + 0x4C0) != 0) {
+                if ((*PS1_P(s16, menu_origin)) != 0) {
+                    value = (*PS1_P(s16, menu_origin));
@@ -1270,3 +1479,3 @@
-                RotMatrix((SVECTOR *)((u8 *)SUPSCR + 0x88), (MATRIX *)((u8 *)&record[26] + 0x18)); /* PS1-layout: the angles of the state block, the matrix of the record */
-                ScaleMatrix((MATRIX *)((u8 *)&record[26] + 0x18), (VECTOR *)((u8 *)SUPSCR + 0x78)); /* PS1-layout */
-                SUPSCR->ay = SUPSCR->ay + 0x30;
+                RotMatrix((SVECTOR *)PS1_P(u8, menu_origin + 0x88 - STG_OFF(SupScreen, f0A)), (MATRIX *)((u8 *)&record[26] + 0x18)); /* PS1-layout: the angles of the state block, the matrix of the record */
+                ScaleMatrix((MATRIX *)((u8 *)&record[26] + 0x18), (VECTOR *)PS1_P(u8, menu_origin + 0x78 - STG_OFF(SupScreen, f0A))); /* PS1-layout */
+                (*PS1_P(s16, menu_origin + STG_OFF(SupScreen, ay) - STG_OFF(SupScreen, f0A))) = (*PS1_P(s16, menu_origin + STG_OFF(SupScreen, ay) - STG_OFF(SupScreen, f0A))) + 0x30;
@@ -1278,31 +1487,3 @@
-    record = records;
-    for (record_index = 0; record_index < 13; record_index++, record++) {
-        value = record_index;
-        if (record_index - selected >= 7) {
-            value = record_index - 13;
-        }
-        if (value - selected < -6) {
-            value = record_index + 13;
-        }
-        record->w18 = 0x200;
-        record->w1C = 0;
-        record->w20 = 0x200;
-        record->w24 = 0;
-        record->w28 = 0x200;
-        *(s16 *)((u8 *)&record[13] + 0x3A) = *(s16 *)((u8 *)record + 0x3A) = SUPSCR->f0A * 2 - 0x97 - (s32)((u32)(selected - value) << 5); /* PS1-layout */
-        RotMatrixY(SUPSCR->f0A * 256, (MATRIX *)((u8 *)record + 0x18)); /* PS1-layout: the matrix of the record */
-        record[13].w18 = 0x200;
-        record[13].w1C = 0;
-        record[13].w20 = 0x200;
-        record[13].w24 = 0;
-        record[13].w28 = 0x200;
-        RotMatrixY(SUPSCR->f0A * 256, (MATRIX *)((u8 *)&record[13] + 0x18)); /* PS1-layout */
-        if (record_index == selected) {
-            if (SUPSCR->f0A == 0) {
-                record[13].w40 = 0x808080;
-            } else {
-                record[13].w40 = 0x4040;
-            }
-        } else {
-            record[13].w40 = 0x4040;
-        }
+    for (record_index = 0; record_index < 13; record_index++) {
+        record = &records[record_index];
+        weapon_place_record(record, record_index, selected, record + 13, menu_origin);
@@ -1317 +1498 @@
-        ScaleMatrix((MATRIX *)((u8 *)record + 0x18) /* PS1-layout */, (VECTOR *)((u8 *)SUPSCR + 0x68)); /* PS1-layout */
+        ScaleMatrix((MATRIX *)((u8 *)record + 0x18) /* PS1-layout */, (VECTOR *)PS1_P(u8, menu_origin + 0x68 - STG_OFF(SupScreen, f0A))); /* PS1-layout */
@@ -1326,29 +1507,47 @@
-        primitive = sup_prim_new();
-        sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C010101);
-        x = sup_ld16s(&SUPSCR->x);
-        SH(primitive, x2, x + 0x10);
-        SH(primitive, x0, x + 0x10);
-        x = sup_ld16s(&SUPSCR->x);
-        SH(primitive, x3, x + 0x70);
-        SH(primitive, x1, x + 0x70);
-        y = sup_ld16s(&SUPSCR->y);
-        tag_word = sup_ld32((u32 *)primitive);
-        SH(primitive, y1, y + 0x10);
-        SH(primitive, y0, y + 0x10);
-        y2 = sup_ld16s(&SUPSCR->y);
-        SB(primitive, u2, 0x88);
-        SB(primitive, u0, 0x88);
-        SB(primitive, u3, 0x90);
-        SB(primitive, u1, 0x90);
-        SB(primitive, v3, 7);
-        SB(primitive, v2, 7);
-        SB(primitive, v1, 0);
-        SB(primitive, v0, 0);
-        SH(primitive, clut, 0x3D09);
-        SH(primitive, y3, y2 + 0x50);
-        SH(primitive, y2, y2 + 0x50);
-        list_head = &PS1_P(u32, sup_ld32(SUP_HEAD))[0xA0 / 4];
-        SH(primitive, tpage, 0xC);
-        sup_link(primitive, tag_word, list_head);
-    }
-}
+        {
+            P_TAG tag_word;
+            u32 primitive_address = sup_ld32(SUP_POOL);
+            primitive = PS1_P(POLY_FT4, primitive_address);
+            sup_st32(SUP_POOL, primitive_address + sizeof(*primitive));
+            PS1_ORDER();
+            setTagLen(primitive, 9u);
+            {
+                u32 material = 0x2C010101u;
+                PS1_ORDER();
+                memcpy((u8 *)primitive + STG_OFF(POLY_FT4, r0), &material, sizeof(material));
+            }
+            x = sup_ld16s(&SUPSCR->x);
+            SH(primitive, x2, x + 0x10);
+            SH(primitive, x0, x + 0x10);
+            x = sup_ld16s(&SUPSCR->x);
+            SH(primitive, x3, x + 0x70);
+            SH(primitive, x1, x + 0x70);
+            y = sup_ld16s(&SUPSCR->y);
+            PS1_ORDER();
+            tag_word = primitive->tag;
+            SH(primitive, y1, y + 0x10);
+            SH(primitive, y0, y + 0x10);
+            y2 = sup_ld16s(&SUPSCR->y);
+            weapon_set_left_u(primitive, 0x88);
+            weapon_set_right_u(primitive, 0x90);
+            weapon_set_bottom_v(primitive, 7);
+            weapon_set_top_v(primitive, 0);
+            SH(primitive, clut, 0x3D09);
+            SH(primitive, y3, y2 + 0x50);
+            SH(primitive, y2, y2 + 0x50);
+            list_head = &PS1_P(u32, sup_ld32(SUP_HEAD))[0xA0 / 4];
+            SH(primitive, tpage, 0xC);
+            {
+                u32 *head = list_head;
+                PS1_ORDER();
+                tag_word.addr = getaddr(head);
+                PS1_ORDER();
+                primitive->tag = tag_word;
+                PS1_ORDER();
+                setaddr(head, PSX_LINK(primitive));
+                PS1_ORDER();
+            }
+        }
+    }
+}
+
```
