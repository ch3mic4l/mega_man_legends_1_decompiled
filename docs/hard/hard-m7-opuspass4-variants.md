# opuspass4 source-only near-match variants

Final retained candidates; no production C changed. These are not promotions.
Each diff changes only the named function relative to the task BASE body.
F1, volatile and narrow-latch forms would need the appropriate FAKEMATCH marker and retained fixture evidence on an exact result.
No assembly listings or game bytes are included.

## Stg_step_sprite_sequences (F126)

### F126 retained best

Measured normal-unit linked 8 differing lines; scratch seed `F126-final/f1-cursor.c`.

```diff
--- src/ovl/st00/text_8010A9C8.c (BASE body)
+++ F126 near-match body
@@ -1,35 +1,40 @@
 void Stg_step_sprite_sequences(StgRec *obj) {
-    StgSeq *p;
+    StgSeq *p, *id_entry;
+    u16 *counter;
     u32 c, next; /* the cursor and its next entry as the PS1 addresses stored (any alias, 0 included), never rebuilt from p */
     s16 t;
     u16 n;

-    n = D_8012247C + 1;
-    D_8012247C = n;
+    counter = &D_8012247C;
+    n = (*counter) + 1;
+    (*counter) = n;
     c = D_80122478;
     p = PS1_P_LOW(StgSeq, c);
     if ((s16)n == p->ticks) {
         next = c + 4;
-        D_80122478 = next;
+        do { D_80122478 = next; } while (0);
         t = p[1].ticks;
         if (t <= 0) {
             D_80122478 = next + t * 4;
         }
-        D_8012247C = 0;
-        Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, D_80122478)->id, 0x2A, 0x33, 6));
+        id_entry = PS1_P_LOW(StgSeq, D_80122478);
+        (*counter) = 0;
+        Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
     }
-    n = D_80122484 + 1;
-    D_80122484 = n;
+    counter = &D_80122484;
+    n = (*counter) + 1;
+    (*counter) = n;
     c = D_80122480;
     p = PS1_P_LOW(StgSeq, c);
     if ((s16)n == p->ticks) {
         next = c + 4;
-        D_80122480 = next;
+        do { D_80122480 = next; } while (0);
         t = p[1].ticks;
         if (t <= 0) {
             D_80122480 = next + t * 4;
         }
-        D_80122484 = 0;
-        Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, D_80122480)->id, 0x2A, 0x33, 6));
+        id_entry = PS1_P_LOW(StgSeq, D_80122480);
+        (*counter) = 0;
+        Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
     }
 }
```

## Stg_step_sprite_sequences_alt (F127)

### F127 retained best

Measured normal-unit linked 8 differing lines; scratch seed `F127-final/f1-cursor.c`.

```diff
--- src/ovl/st00/text_8010A9C8.c (BASE body)
+++ F127 near-match body
@@ -1,35 +1,40 @@
 void Stg_step_sprite_sequences_alt(StgRec *obj) {
-    StgSeq *p;
+    StgSeq *p, *id_entry;
+    u16 *counter;
     u32 c, next; /* the cursor and its next entry as the PS1 addresses stored (any alias, 0 included), never rebuilt from p */
     s16 t;
     u16 n;

-    n = D_80122494 + 1;
-    D_80122494 = n;
+    counter = &D_80122494;
+    n = (*counter) + 1;
+    (*counter) = n;
     c = D_80122490;
     p = PS1_P_LOW(StgSeq, c);
     if ((s16)n == p->ticks) {
         next = c + 4;
-        D_80122490 = next;
+        do { D_80122490 = next; } while (0);
         t = p[1].ticks;
         if (t <= 0) {
             D_80122490 = next + t * 4;
         }
-        D_80122494 = 0;
-        Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, D_80122490)->id, 0x2A, 0x33, 6));
+        id_entry = PS1_P_LOW(StgSeq, D_80122490);
+        (*counter) = 0;
+        Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
     }
-    n = D_8012249C + 1;
-    D_8012249C = n;
+    counter = &D_8012249C;
+    n = (*counter) + 1;
+    (*counter) = n;
     c = D_80122498;
     p = PS1_P_LOW(StgSeq, c);
     if ((s16)n == p->ticks) {
         next = c + 4;
-        D_80122498 = next;
+        do { D_80122498 = next; } while (0);
         t = p[1].ticks;
         if (t <= 0) {
             D_80122498 = next + t * 4;
         }
-        D_8012249C = 0;
-        Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, D_80122498)->id, 0x2A, 0x33, 6));
+        id_entry = PS1_P_LOW(StgSeq, D_80122498);
+        (*counter) = 0;
+        Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
     }
 }
```

## Stg_step_sequences_ab (F125)

### F125 retained best

Measured normal-unit linked 12 differing lines; scratch seed `F125-register/direct-volatile.c`.

```diff
--- src/ovl/st00/text_8010A9C8.c (BASE body)
+++ F125 near-match body
@@ -1,34 +1,38 @@
 void Stg_step_sequences_ab(StgRec *a) {
     StgSeq *p;
+    u16 *counter;
+    volatile u32 *cursor_word;
     u32 c; /* the cursor as the PS1 address stored (any alias, 0 included), never rebuilt from p */
-    s16 d;
+    s32 d;
     u16 n;
     d = PS1_P_LOW(StgSeq, D_80122460)->ticks;
     if (d <= 0) {
         D_80122464 = 0;
-        D_80122460 += d * 4;
+        do { (*(volatile u32 *)&D_80122460) += d * 4; } while (0);
     }
-    n = D_80122464 + 1;
-    D_80122464 = n;
+    counter = &D_80122464;
+    n = (*counter) + 1;
+    (*counter) = n;
     c = D_80122460;
     p = PS1_P_LOW(StgSeq, c);
     if ((s16)n == p->ticks) {
         D_80122460 = c + 4;
-        D_80122464 = 0;
+        (*counter) = 0;
         Model_rows_copy_with_delta(a->f88, 0x110010, Math_pack_divmod_scaled(p[1].id, 0x2A, 0x33, 6));
     }
     d = PS1_P_LOW(StgSeq, D_80122468)->ticks;
     if (d <= 0) {
         D_8012246C = 0;
-        D_80122468 += d * 4;
+        do { (*(volatile u32 *)&D_80122468) += d * 4; } while (0);
     }
-    n = D_8012246C + 1;
-    D_8012246C = n;
+    counter = &D_8012246C;
+    n = (*counter) + 1;
+    (*counter) = n;
     c = D_80122468;
     p = PS1_P_LOW(StgSeq, c);
     if ((s16)n == p->ticks) {
         D_80122468 = c + 4;
-        D_8012246C = 0;
+        (*counter) = 0;
         Model_rows_copy_with_delta(a->f88, 0x130012, Math_pack_divmod_scaled(p[1].id, 0x2A, 0x33, 6));
     }
 }
```

## Stg_step_sequences_ab (F136)

### F136 retained best

Measured normal-unit linked 12 differing lines; scratch seed `F136-register/direct-volatile.c`.

```diff
--- src/ovl/st02/text.c (BASE body)
+++ F136 near-match body
@@ -1,34 +1,38 @@
 void Stg_step_sequences_ab(StgRec *rec) {
     StgSeqEnt *entry;
+    u16 *counter;
+    volatile u32 *cursor_word;
     u32 cursor; /* the cursor as the PS1 address stored (any alias, 0 included), never rebuilt from entry */
-    s16 duration;
+    s32 duration;
     u16 elapsed_ticks;
     duration = PS1_P_LOW(StgSeqEnt, D_8010A5F8)->ticks;
     if (duration <= 0) {
         D_8010A5FC = 0;
-        D_8010A5F8 += duration * 4;
+        do { (*(volatile u32 *)&D_8010A5F8) += duration * 4; } while (0);
     }
-    elapsed_ticks = D_8010A5FC + 1;
-    D_8010A5FC = elapsed_ticks;
+    counter = &D_8010A5FC;
+    elapsed_ticks = (*counter) + 1;
+    (*counter) = elapsed_ticks;
     cursor = D_8010A5F8;
     entry = PS1_P_LOW(StgSeqEnt, cursor);
     if ((s16)elapsed_ticks == entry->ticks) {
         D_8010A5F8 = cursor + 4;
-        D_8010A5FC = 0;
+        (*counter) = 0;
         Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
     }
     duration = PS1_P_LOW(StgSeqEnt, D_8010A600)->ticks;
     if (duration <= 0) {
         D_8010A604 = 0;
-        D_8010A600 += duration * 4;
+        do { (*(volatile u32 *)&D_8010A600) += duration * 4; } while (0);
     }
-    elapsed_ticks = D_8010A604 + 1;
-    D_8010A604 = elapsed_ticks;
+    counter = &D_8010A604;
+    elapsed_ticks = (*counter) + 1;
+    (*counter) = elapsed_ticks;
     cursor = D_8010A600;
     entry = PS1_P_LOW(StgSeqEnt, cursor);
     if ((s16)elapsed_ticks == entry->ticks) {
         D_8010A600 = cursor + 4;
-        D_8010A604 = 0;
+        (*counter) = 0;
         Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
     }
 }
```

## Stg_step_sequences_cd (F137)

### F137 retained best

Measured normal-unit linked 12 differing lines; scratch seed `F137-register/direct-volatile-local-type.c`.

```diff
--- src/ovl/st02/text.c (BASE body)
+++ F137 near-match body
@@ -1,34 +1,39 @@
 void Stg_step_sequences_cd(StgRec *rec) {
+    typedef struct { u8 id; u8 pad; s16 ticks; } StgSeqEnt;
     StgSeqEnt *entry;
+    u16 *counter;
+    volatile u32 *cursor_word;
     u32 cursor;
-    s16 duration;
+    s32 duration;
     u16 elapsed_ticks;
     duration = PS1_P_LOW(StgSeqEnt, D_8010A610)->ticks;
     if (duration <= 0) {
         D_8010A614 = 0;
-        D_8010A610 += duration * 4;
+        do { (*(volatile u32 *)&D_8010A610) += duration * 4; } while (0);
     }
-    elapsed_ticks = D_8010A614 + 1;
-    D_8010A614 = elapsed_ticks;
+    counter = &D_8010A614;
+    elapsed_ticks = (*counter) + 1;
+    (*counter) = elapsed_ticks;
     cursor = D_8010A610;
     entry = PS1_P_LOW(StgSeqEnt, cursor);
     if ((s16)elapsed_ticks == entry->ticks) {
         D_8010A610 = cursor + 4;
-        D_8010A614 = 0;
+        (*counter) = 0;
         Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(entry[1].id, 0x33, 0x37, 5));
     }
     duration = PS1_P_LOW(StgSeqEnt, D_8010A618)->ticks;
     if (duration <= 0) {
         D_8010A61C = 0;
-        D_8010A618 += duration * 4;
+        do { (*(volatile u32 *)&D_8010A618) += duration * 4; } while (0);
     }
-    elapsed_ticks = D_8010A61C + 1;
-    D_8010A61C = elapsed_ticks;
+    counter = &D_8010A61C;
+    elapsed_ticks = (*counter) + 1;
+    (*counter) = elapsed_ticks;
     cursor = D_8010A618;
     entry = PS1_P_LOW(StgSeqEnt, cursor);
     if ((s16)elapsed_ticks == entry->ticks) {
         D_8010A618 = cursor + 4;
-        D_8010A61C = 0;
+        (*counter) = 0;
         Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(entry[1].id, 0x33, 0x37, 5));
     }
 }
```

## Moji_cmd_CE_name_entry (F088)

### F088 retained best

Measured normal-unit linked 28 differing lines; scratch seed `F088-schedule/all-loads.c`.

```diff
--- src/main/game_800485E4.c (BASE body)
+++ F088 near-match body
@@ -1,7 +1,7 @@
 s32 Moji_cmd_CE_name_entry(MojiSlot *slot) {
     u32 buttons;
     u16 i;
-    s32 ret;
+    u16 ret;
     u8 cur;

 #define NAME_CELL(k) PS1_P(u8, slot->w6C - ((s8)slot->b72 - (k)) * 3)
@@ -21,8 +21,8 @@
         for (i = 0; i < (s8)slot->b72; i++)
             NAME_CELL(i)[2] = Moji_name_entry_glyphs[0];
     }
-    cur = slot->b71;
-    buttons = slot->pad.w; /* the pad word (MojiSlot +0xB8/+0xBA union, user ruling 2026-11-18 (d)) */
+    do { cur = slot->b71; } while (0);
+    do { buttons = slot->pad.w; } while (0); /* the pad word (MojiSlot +0xB8/+0xBA union, user ruling 2026-11-18 (d)) */
     slot->flags |= 0x10000000;
     if (buttons & 0x40200000) {
         slot->b71 = cur + 1;
@@ -79,14 +79,15 @@
     if (slot->h86 < 0)
         slot->h86 = 0x24;
     if ((u16)ret == 0) {
-        u8 step;
+        u8 step, blink;

         for (i = 0; i < (s8)slot->b72; i++)
             NAME_CELL(i)[1] = 0x50;
         NAME_CELL((s8)slot->b71)[2] = Moji_name_entry_glyphs[slot->h86];
         NAME_CELL((s8)slot->b71)[1] = Moji_name_entry_blink_colour;
+        blink = Moji_name_entry_blink_colour;
         step = Moji_name_entry_blink_step;
-        Moji_name_entry_blink_colour += step;
+        Moji_name_entry_blink_colour = blink + step;
         if (Moji_name_entry_blink_colour == 0x90 || Moji_name_entry_blink_colour == 0x60)
             Moji_name_entry_blink_step = -step;
     } else {
```

## St03_step_area_2_scene_select (F139)

### F139 retained best

Measured normal-unit linked 36 differing lines; scratch seed `F139-schedule/store-f1.c`.

```diff
--- src/ovl/st03/text.c (BASE body)
+++ F139 near-match body
@@ -68,7 +68,7 @@
     case 4:
         val = D_800C4C6C[0];
         Scene_start_transition(0x60);
-        D_800C4C6C[0] = val;
+        do { D_800C4C6C[0] = val; } while (0);
         ctl->state = 5;
         break;
     case 5:
```

## Map_trigger_lookup (F082)

### F082 retained best

Measured normal-unit linked 34 differing lines; scratch seed `F082-f1-combinations/best-8.c`.

```diff
--- src/main/game_800485E4.c (BASE body)
+++ F082 near-match body
@@ -6,20 +6,19 @@
     SVECTOR fwd;
     SVECTOR rot;
     MATRIX m;
-    u32 *mw = (u32 *)&m; /* PS1-layout: the identity is set a word at a time, as the asm does (the pad halfword after m[2][2] cleared with it) */
     s32 n;

     mov = *(SVECTOR *)(rec + 0x14); /* PS1-layout */
     pos = mov;
     n = Map_cells_around_point(&pos, 0);
-    mw[1] = 0;
-    mw[2] = 0x1000;
-    mw[3] = 0;
-    mw[4] = 0x1000;
-    mw[5] = 0;
-    mw[6] = 0;
-    mw[7] = 0;
-    mw[0] = 0x1000;
+    PS1_SET_HALF_PAIR(m.m[0][2], m.m[1][0], 0, 0);
+    PS1_SET_HALF_PAIR(m.m[1][1], m.m[1][2], 0x1000, 0);
+    PS1_SET_HALF_PAIR(m.m[2][0], m.m[2][1], 0, 0);
+    PS1_SET_MATRIX_PAD_WORD(m, 0x1000);
+    m.t[0] = 0;
+    m.t[1] = 0;
+    m.t[2] = 0;
+    PS1_SET_HALF_PAIR(m.m[0][0], m.m[0][1], 0x1000, 0);
     RotMatrixY(*(s16 *)(rec + 0x56), &m); /* PS1-layout */
     fwd.vx = 0;
     fwd.vy = 0;
@@ -100,7 +99,7 @@
                     } while (--cnt != 0);
                 }
             }
-            ent += 0x10; /* PS1-layout */
+            do { ent += 0x10; } while (0); /* PS1-layout */
         } while (*(u32 *)(ent + 8) != 0); /* PS1-layout */
     }
     out->type = 0;
```


## opuspass4fix1 diagnostic candidates — excluded from eligible best

These are source-only scratch diffs, retained to explain rejected lower counts. They are not production edits or promotion seeds. Existing retained-best sections remain authoritative.

### F126 fix-round diagnostic

Rejected: first counter clear moved into duration branch; raw pointer casts and early ID reads. 5 differing lines, 316 vs 312 B; not semantically equivalent.

```diff
--- src/ovl/st00/text_8010A9C8.c
+++ F126 scratch candidate
@@ -1752,40 +1752,61 @@
  * D_80122478 / D_80122480 stays on an entry for `ticks` calls (counter D_8012247C / D_80122484), then moves to the next entry
  * (a next entry with ticks <= 0 jumps back by -ticks entries), restarts the count and sets that entry's sprite id. A cursor of 0
  * reads the bottom of RAM, as the original does (PS1_P_LOW); a step adds to the stored address, keeping its alias. */
-void Stg_step_sprite_sequences(StgRec *obj) {
-    StgSeq *p;
-    u32 c, next; /* the cursor and its next entry as the PS1 addresses stored (any alias, 0 included), never rebuilt from p */
-    s16 t;
-    u16 n;
-
-    n = D_8012247C + 1;
-    D_8012247C = n;
-    c = D_80122478;
-    p = PS1_P_LOW(StgSeq, c);
-    if ((s16)n == p->ticks) {
-        next = c + 4;
-        D_80122478 = next;
-        t = p[1].ticks;
-        if (t <= 0) {
-            D_80122478 = next + t * 4;
-        }
-        D_8012247C = 0;
-        Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, D_80122478)->id, 0x2A, 0x33, 6));
-    }
-    n = D_80122484 + 1;
-    D_80122484 = n;
-    c = D_80122480;
-    p = PS1_P_LOW(StgSeq, c);
-    if ((s16)n == p->ticks) {
-        next = c + 4;
-        D_80122480 = next;
-        t = p[1].ticks;
-        if (t <= 0) {
-            D_80122480 = next + t * 4;
-        }
-        D_80122484 = 0;
-        Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, D_80122480)->id, 0x2A, 0x33, 6));
-    }
+void Stg_step_sprite_sequences(StgRec *obj)
+{
+  StgSeq *p;
+  StgSeq *id_entry;
+  u16 *counter;
+  StgSeq *new_var;
+  u32 c;
+  u32 next;
+  s16 t;
+  u16 n;
+  counter = &D_8012247C;
+  n = (*counter) + 1;
+  *counter = n;
+  c = D_80122478;
+  new_var = (StgSeq *) c;
+  p = new_var;
+  if (((s16) n) == p->ticks)
+  {
+    next = c + 4;
+    do
+    {
+      D_80122478 = next;
+    }
+    while (0);
+    t = p[1].ticks;
+    if (t <= 0)
+    {
+      D_80122478 = next + (t * 4);
+      *counter = 0;
+    }
+    id_entry = (StgSeq *) D_80122478;
+    Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
+  }
+  counter = &D_80122484;
+  n = (*counter) + 1;
+  *counter = n;
+  c = D_80122480;
+  p = (StgSeq *) c;
+  if (((s16) n) == p->ticks)
+  {
+    next = c + 4;
+    do
+    {
+      D_80122480 = next;
+    }
+    while (0);
+    t = p[1].ticks;
+    if (t <= 0)
+    {
+      D_80122480 = next + (t * 4);
+    }
+    id_entry = (StgSeq *) D_80122480;
+    *counter = 0;
+    Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
+  }
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text_8010A9C8", Stg_step_sprite_sequences);
```

### F127 fix-round diagnostic

Rejected: first counter clear moved into duration branch; raw pointer casts and early ID reads. 5 differing lines, 316 vs 312 B; not semantically equivalent.

```diff
--- src/ovl/st00/text_8010A9C8.c
+++ F127 scratch candidate
@@ -2157,40 +2157,59 @@
  * D_80122490 / D_80122498 stays on an entry for `ticks` calls (counter D_80122494 / D_8012249C), then moves to the next entry
  * (a next entry with ticks <= 0 jumps back by -ticks entries), restarts the count and sets that entry's sprite id. A cursor of 0
  * reads the bottom of RAM, as the original does (PS1_P_LOW); a step adds to the stored address, keeping its alias. */
-void Stg_step_sprite_sequences_alt(StgRec *obj) {
-    StgSeq *p;
-    u32 c, next; /* the cursor and its next entry as the PS1 addresses stored (any alias, 0 included), never rebuilt from p */
-    s16 t;
-    u16 n;
-
-    n = D_80122494 + 1;
-    D_80122494 = n;
-    c = D_80122490;
-    p = PS1_P_LOW(StgSeq, c);
-    if ((s16)n == p->ticks) {
-        next = c + 4;
-        D_80122490 = next;
-        t = p[1].ticks;
-        if (t <= 0) {
-            D_80122490 = next + t * 4;
-        }
-        D_80122494 = 0;
-        Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, D_80122490)->id, 0x2A, 0x33, 6));
-    }
-    n = D_8012249C + 1;
-    D_8012249C = n;
-    c = D_80122498;
-    p = PS1_P_LOW(StgSeq, c);
-    if ((s16)n == p->ticks) {
-        next = c + 4;
-        D_80122498 = next;
-        t = p[1].ticks;
-        if (t <= 0) {
-            D_80122498 = next + t * 4;
-        }
-        D_8012249C = 0;
-        Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, D_80122498)->id, 0x2A, 0x33, 6));
-    }
+void Stg_step_sprite_sequences_alt(StgRec *obj)
+{
+  StgSeq *p;
+  StgSeq *id_entry;
+  u16 *counter;
+  u32 c;
+  u32 next;
+  s16 t;
+  u16 n;
+  counter = &D_80122494;
+  n = (*counter) + 1;
+  *counter = n;
+  c = D_80122490;
+  p = (StgSeq *) c;
+  if (((s16) n) == p->ticks)
+  {
+    next = c + 4;
+    do
+    {
+      D_80122490 = next;
+    }
+    while (0);
+    t = p[1].ticks;
+    if (t <= 0)
+    {
+      D_80122490 = next + (t * 4);
+      *counter = 0;
+    }
+    id_entry = (StgSeq *) D_80122490;
+    Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
+  }
+  counter = &D_8012249C;
+  n = (*counter) + 1;
+  *counter = n;
+  c = D_80122498;
+  p = (StgSeq *) c;
+  if (((s16) n) == p->ticks)
+  {
+    next = c + 4;
+    do
+    {
+      D_80122498 = next;
+    }
+    while (0);
+    t = p[1].ticks;
+    if (t <= 0)
+    {
+      D_80122498 = next + (t * 4);
+    }
+    id_entry = (StgSeq *) D_80122498;
+    *counter = 0;
+    Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
+  }
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text_8010A9C8", Stg_step_sprite_sequences_alt);
```

### F137 fix-round diagnostic

Diagnostic only: 4 differing lines, no size pair returned; no exact result or improved eligible best claimed. Volatile/F1 forms require FAKEMATCH and retained fixture gates on exact match.

```diff
--- src/ovl/st02/text.c
+++ F137 scratch candidate
@@ -1997,36 +1997,41 @@
 /* The twin of Stg_step_sequences_ab over cursors D_8010A610 and D_8010A618 (id call 0x33, 0x37, 5), in its form. FUNCTIONAL: 39 lines, 356 B vs
  * the 360 B original; the rest needs the counter's address held early (the refused `&counter` device); docs/hard/hard-m7-stagesingle1.md. */
 void Stg_step_sequences_cd(StgRec *rec) {
+    typedef struct { u8 id; u8 pad; s16 ticks; } StgSeqEnt;
     StgSeqEnt *entry;
+    u16 *counter;
+    volatile u32 *cursor_word;
     u32 cursor;
-    s16 duration;
+    s32 duration;
     u16 elapsed_ticks;
     duration = PS1_P_LOW(StgSeqEnt, D_8010A610)->ticks;
     if (duration <= 0) {
         D_8010A614 = 0;
-        D_8010A610 += duration * 4;
-    }
-    elapsed_ticks = D_8010A614 + 1;
-    D_8010A614 = elapsed_ticks;
+        (*(volatile u32 *)&D_8010A610) += duration * 4;
+    }
+    counter = &D_8010A614;
+    elapsed_ticks = (*counter) + 1;
+    (*counter) = elapsed_ticks;
     cursor = D_8010A610;
     entry = PS1_P_LOW(StgSeqEnt, cursor);
     if ((s16)elapsed_ticks == entry->ticks) {
         D_8010A610 = cursor + 4;
-        D_8010A614 = 0;
+        (*counter) = 0;
         Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(entry[1].id, 0x33, 0x37, 5));
     }
     duration = PS1_P_LOW(StgSeqEnt, D_8010A618)->ticks;
     if (duration <= 0) {
         D_8010A61C = 0;
-        D_8010A618 += duration * 4;
-    }
-    elapsed_ticks = D_8010A61C + 1;
-    D_8010A61C = elapsed_ticks;
+        (*(volatile u32 *)&D_8010A618) += duration * 4;
+    }
+    counter = &D_8010A61C;
+    elapsed_ticks = (*counter) + 1;
+    (*counter) = elapsed_ticks;
     cursor = D_8010A618;
     entry = PS1_P_LOW(StgSeqEnt, cursor);
     if ((s16)elapsed_ticks == entry->ticks) {
         D_8010A618 = cursor + 4;
-        D_8010A61C = 0;
+        (*counter) = 0;
         Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(entry[1].id, 0x33, 0x37, 5));
     }
 }
```

### F139 fix-round diagnostic

Rejected: introduced inline_fn call and raw expanded access; 13 differing lines without a size pair. No eligible gain claimed.

```diff
--- src/ovl/st03/text.c
+++ F139 scratch candidate
@@ -296,93 +296,133 @@
 void func_8001DA8C(u32 arg0);
 extern u8 D_80116754[];

-void St03_step_area_2_scene_select(TitleCtl *ctl) {
-    u8 *spawned; /* the object Scene_spawn_record returns for the table at D_80116754 */
-    ObjHdr *actor;
-    u32 val; /* the first actor slot saved across the scene change in state 4 */
-
-    switch (ctl->state) {
+void St03_step_area_2_scene_select(TitleCtl *ctl)
+{
+  u8 *spawned;
+  ObjHdr *actor;
+  u32 val;
+  switch (ctl->state)
+  {
     case 0:
-        if (Sce_flag_test(6) != 0) {
-            Stg_spawn_list_by_index(0x10);
-            ctl->state = 0xFF;
-        } else if (Sce_flag_test(0x17) != 0) {
-            Stg_spawn_list_by_index(0xC);
-            ctl->state = 2;
-        } else if (Sce_flag_test(1) != 0 && Sce_flag_test(2) != 0) {
-            ctl->state = 2;
-            Scene_start_transition(8);
-            SCENE_STATE_BYTE = 3;
-        } else if (Sce_flag_test(0x1A) != 0) {
-            Stg_spawn_list_by_index(0xA);
-            ctl->state = 0xFF;
-        } else if (Sce_flag_test(0xC) != 0) {
-            Stg_spawn_list_by_index(9);
-            if (Sce_flag_test(0x22) != 0 && Sce_flag_test(0x45) == 0) {
-                Stg_run_queued_obj_slot(0);
-                spawned = Scene_spawn_record(D_80116754);
-                spawned[6] &= 0xDF; /* PS1-layout */
-            }
-            ctl->state = 0xFF;
-        } else if (Sce_flag_test(0xE) != 0) {
-            Stg_spawn_list_by_index(8);
-            ctl->state = 0xFF;
-        } else {
-            if (Sce_flag_test(0xD) != 0) {
-                Stg_spawn_list_by_index(7);
-                func_8001DA8C(0x60A);
-                ctl->state = 0xFF;
-                break;
-            }
-            if (Sce_flag_test(4) != 0) {
-                Stg_spawn_list_by_index(6);
-                func_8001DA8C(0x60A);
-                ctl->state = 0xFF;
-                break;
-            }
-            Stg_spawn_list_by_index(6);
-            func_8001DA8C(0x60A);
-            ctl->state = 0xFF;
-            break;
-        }
-        break;
+      if (Sce_flag_test(6) != 0)
+    {
+      Stg_spawn_list_by_index(0x10);
+      ctl->state = 0xFF;
+    }
+    else
+      if (Sce_flag_test(0x17) != 0)
+    {
+      Stg_spawn_list_by_index(0xC);
+      ctl->state = 2;
+    }
+    else
+      if ((Sce_flag_test(1) != 0) && (Sce_flag_test(2) != 0))
+    {
+      ctl->state = 2;
+      Scene_start_transition(8);
+      *((u8 *) (&D_800C4C4C)) = 3;
+    }
+    else
+      if (Sce_flag_test(0x1A) != 0)
+    {
+      Stg_spawn_list_by_index(0xA);
+      ctl->state = 0xFF;
+    }
+    else
+      if (Sce_flag_test(0xC) != 0)
+    {
+      Stg_spawn_list_by_index(9);
+      if ((Sce_flag_test(0x22) != 0) && (Sce_flag_test(0x45) == 0))
+      {
+        Stg_run_queued_obj_slot(0);
+        spawned = Scene_spawn_record(D_80116754);
+        spawned[6] &= 0xDF;
+      }
+      ctl->state = 0xFF;
+    }
+    else
+      if (Sce_flag_test(0xE) != 0)
+    {
+      Stg_spawn_list_by_index(8);
+      ctl->state = 0xFF;
+    }
+    else
+    {
+      if (Sce_flag_test(0xD) != 0)
+      {
+        Stg_spawn_list_by_index(7);
+        func_8001DA8C(0x60A);
+        ctl->state = 0xFF;
+        break;
+      }
+      if (Sce_flag_test(4) != 0)
+      {
+        Stg_spawn_list_by_index(6);
+        func_8001DA8C(0x60A);
+        ctl->state = 0xFF;
+        break;
+      }
+      Stg_spawn_list_by_index(6);
+      func_8001DA8C(0x60A);
+      ctl->state = 0xFF;
+      break;
+    }
+      break;
+
     case 2:
-        if (Sce_flag_test(6) != 0) {
-            ctl->state = 0xFF;
-        } else if (Sce_flag_test(0x604) != 0) {
-            Sce_flag_clear(0x604);
-            Scene_start_transition(8);
-            SCENE_STATE_BYTE = 4;
-        }
-        break;
+      if (Sce_flag_test(6) != 0)
+    {
+      ctl->state = 0xFF;
+    }
+    else
+      if (Sce_flag_test(0x604) != 0)
+    {
+      Sce_flag_clear(0x604);
+      Scene_start_transition(8);
+      *((u8 *) (&D_800C4C4C)) = 4;
+    }
+      break;
+
     case 3:
-        if (Sce_flag_test(0x1A) != 0) {
-            func_80053A08(0, 0x67);
-            Stg_run_queued_obj_handlers();
-            Stg_spawn_list_by_index(0xA);
-            ctl->state = 0xFF;
-        }
-        break;
+      if (Sce_flag_test(0x1A) != 0)
+    {
+      func_80053A08(0, 0x67);
+      Stg_run_queued_obj_handlers();
+      Stg_spawn_list_by_index(0xA);
+      ctl->state = 0xFF;
+    }
+      break;
+
     case 4:
-        val = D_800C4C6C[0];
-        Scene_start_transition(0x60);
-        D_800C4C6C[0] = val;
-        ctl->state = 5;
-        break;
+      val = inline_fn();
+      Scene_start_transition(0x60);
+      do
+    {
+      D_800C4C6C[0] = val;
+    }
+    while (0);
+      ctl->state = 5;
+      break;
+
     case 5:
-        if (Sce_flag_test(0x45) != 0) {
-            actor = PS1_P(ObjHdr, D_800C4C6C[0]);
-            if (actor->flag != 0) {
-                func_80031824((u8 *)actor);
-            }
-            Scene_start_transition(0x61);
-            func_8001DA8C(0x46);
-            ctl->state = 0xFF;
-        }
-        break;
+      if (Sce_flag_test(0x45) != 0)
+    {
+      actor = (ObjHdr *) inline_fn();
+      if (actor->flag != 0)
+      {
+        func_80031824((u8 *) actor);
+      }
+      Scene_start_transition(0x61);
+      func_8001DA8C(0x46);
+      ctl->state = 0xFF;
+    }
+      break;
+
     case 0xFF:
-        break;
-    }
+      break;
+
+  }
+
 }
 #else
 INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", St03_step_area_2_scene_select);
```
