# Stage pass 7 measured C variants

Each patch is relative to the BASE C with the measured function selected, or to the earlier variant named beside it. Figures are linked differing lines, score, built bytes and expected bytes.

## st0a/woods_boss / Stg_woods_boss_step_circle / normal-control

Parent: BASE. Stg_woods_boss_step_circle 4/420, 1092/1092 B, Stg_woods_boss_choose_attack 0/0, 592/592 B, St0a_woods_boss_pick_next_attack 0/0, 108/108 B.

Identical C to the parent.

## st0a/woods_boss / Stg_woods_boss_step_circle / u32-all-calls

Parent: BASE. Stg_woods_boss_step_circle 0/0, 1092/1092 B, Stg_woods_boss_choose_attack 0/0, 592/592 B, St0a_woods_boss_pick_next_attack 0/0, 108/108 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -2451,5 +2451,5 @@
 PS1_LAYOUT(StgRecB440, 0x88);

-s8 St0a_woods_boss_pick_next_attack(StgRec *, u8 *);
+s8 St0a_woods_boss_pick_next_attack(StgRec *, u32);

 #define ABS(x) ((x) < 0 ? -(x) : (x)) /* evaluates its operand twice, as the original does */
@@ -2479,10 +2479,10 @@
                 return;
             }
-            rec->f0D = St0a_woods_boss_pick_next_attack(rec, (u8 *)pl);
+            rec->f0D = St0a_woods_boss_pick_next_attack(rec, PS1_A(pl));
         } else {
             cnt = r->f4 - 1;
             r->f4 = cnt;
             if ((s16)cnt < 0) {
-                rec->f0D = St0a_woods_boss_pick_next_attack(rec, (u8 *)pl);
+                rec->f0D = St0a_woods_boss_pick_next_attack(rec, PS1_A(pl));
             } else {
                 if ((s16)r->f40 != 0) {
@@ -3053,10 +3053,10 @@
                 break;
             }
-            rec->f0D = St0a_woods_boss_pick_next_attack(rec, NULL); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
+            rec->f0D = St0a_woods_boss_pick_next_attack(rec, w3); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
         } else {
             cnt = r->f4 - 1;
             r->f4 = cnt;
             if ((s16)cnt < 0) {
-                rec->f0D = St0a_woods_boss_pick_next_attack(rec, NULL);
+                rec->f0D = St0a_woods_boss_pick_next_attack(rec, w3);
             } else {
                 if ((s16)r->f40 != 0) {
@@ -3349,5 +3349,5 @@
  * address): 4 if (the halfword at fC0 + 0x442 & 0xF) < 6; otherwise 4 if (its own +0x442 & 0xF) < 9; else 3. The second
  * parameter is unused. */
-s8 St0a_woods_boss_pick_next_attack(StgRec *r, u8 *unused) {
+s8 St0a_woods_boss_pick_next_attack(StgRec *r, u32 unused) {
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 *blk = (u16 *)((u8 *)r + 0x440); /* PS1-layout */
~~~

## st09/ground_objects / Stg_enemy_hit_step / st1a-typed-hit-tail

Parent: BASE. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -3104,36 +3104,33 @@
 /* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
 s32 Stg_enemy_hit_step(StgRec *rec) {
-    u8 *ext;
-    u32 flags;
-    u32 step;
+    StgSubTail *tail;
+    u32 hit_word;
+    u32 damage;
     s32 hit;
-    s32 lim; /* int, not u8: the compare below is signed (slt) */
-    /* kept s8: widening replaces the return-path byte sign extension and shrinks the function by 4 bytes */
-    s8 ret;
+    s32 limit; /* int, not u8: the compare below is signed (slt) */
+    s8 ret; /* the callers test the signed byte */

     ret = 0;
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
         rec->fB2 = rec->f6E;
-        left = (u16)rec->f6E - step;
-        rec->f6E = left;
-        if ((s16)left < 0) {
+        life_left = (u16)rec->f6E - damage;
+        rec->f6E = life_left;
+        if ((s16)life_left < 0) {
             rec->f6E = 0;
         }
-        hit = func_80031F84(&rec->pos, (u8 *)rec + 0x370 /* PS1-layout */, rec->f56, 0);
-        *(u32 *)&rec->f354 = hit;
+        hit = func_80031F84(&rec->pos, (u8 *)&rec->f370, rec->f56, 0);
+        STG_SET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y, hit);
         rec->f15E = 0x7FFF;
-        /* assignment inside the short-circuit condition kept: a plain ret = 1 before the if changes the scheduling */
-        if (lim < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
+        if (limit < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
             ret = -1;
             rec->f354.w = 0;
             func_8001A050(0xA2, &rec->pos);
-            if (*(u32 *)&rec->f354 & 0xFFFF0000) {
+            if (PS1_GET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y) & 0xFFFF0000) {
                 rec->sub.flags |= 0x10;
             } else {
@@ -3143,10 +3140,9 @@
             func_8001A050(0xA0, &rec->pos);
         }
-        hit = *(u32 *)(ext + 0xC) /* PS1-layout */;
+        hit = tail->fC;
         if (hit & 0xFFFF0000) {
-            *(u32 *)(ext + 0xC) = hit + 0x800; /* PS1-layout */
-        }
-        /* word-wide high-half clear kept: a halfword store sh replaces the lhu/nop/sw and shrinks the function by 8 bytes */
-        *(u32 *)(ext + 0xC) = *(u16 *)(ext + 0xC); /* PS1-layout */
+            tail->fC = hit + 0x800;
+        }
+        tail->fC = (u16)tail->fC; /* the word keeps its low half: the high half is cleared */
     }
     return ret;
~~~

## st13/text_80104F90 / Stg_enemy_hit_step / st1a-typed-hit-tail

Parent: BASE. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -6390,36 +6390,33 @@
 /* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
 s32 Stg_enemy_hit_step(StgRec *rec) {
-    u8 *ext;
-    u32 flags;
-    u32 step;
+    StgSubTail *tail;
+    u32 hit_word;
+    u32 damage;
     s32 hit;
-    s32 lim; /* int, not u8: the compare below is signed (slt) */
-    /* kept s8: widening replaces the return-path byte sign extension and shrinks the function by 4 bytes */
-    s8 ret;
+    s32 limit; /* int, not u8: the compare below is signed (slt) */
+    s8 ret; /* the callers test the signed byte */

     ret = 0;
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
         rec->fB2 = rec->f6E;
-        left = (u16)rec->f6E - step;
-        rec->f6E = left;
-        if ((s16)left < 0) {
+        life_left = (u16)rec->f6E - damage;
+        rec->f6E = life_left;
+        if ((s16)life_left < 0) {
             rec->f6E = 0;
         }
-        hit = func_80031F84(&rec->pos, (u8 *)rec + 0x370 /* PS1-layout */, rec->f56, 0);
-        *(u32 *)&rec->f354 = hit;
+        hit = func_80031F84(&rec->pos, (u8 *)&rec->f370, rec->f56, 0);
+        STG_SET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y, hit);
         rec->f15E = 0x7FFF;
-        /* assignment inside the short-circuit condition kept: a plain ret = 1 before the if changes the scheduling */
-        if (lim < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
+        if (limit < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
             ret = -1;
             rec->f354.w = 0;
             func_8001A050(0xA2, &rec->pos);
-            if (*(u32 *)&rec->f354 & 0xFFFF0000) {
+            if (PS1_GET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y) & 0xFFFF0000) {
                 rec->sub.flags |= 0x10;
             } else {
@@ -6429,10 +6426,9 @@
             func_8001A050(0xA0, &rec->pos);
         }
-        hit = *(u32 *)(ext + 0xC) /* PS1-layout */;
+        hit = tail->fC;
         if (hit & 0xFFFF0000) {
-            *(u32 *)(ext + 0xC) = hit + 0x800; /* PS1-layout */
-        }
-        /* word-wide high-half clear kept: a halfword store sh replaces the lhu/nop/sw and shrinks the function by 8 bytes */
-        *(u32 *)(ext + 0xC) = *(u16 *)(ext + 0xC); /* PS1-layout */
+            tail->fC = hit + 0x800;
+        }
+        tail->fC = (u16)tail->fC; /* the word keeps its low half: the high half is cleared */
     }
     return ret;
~~~

## st0c/turning_and_leashed_actors / Stg_route_turn_advance / owning-sibling

Parent: BASE. Stg_route_turn_advance 0/0, 424/424 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -2145,35 +2145,39 @@
 void Stg_route_turn_advance(StgRec *rec) {
     St0cRoute *route = (St0cRoute *)((u8 *)rec + 0xCC); /* PS1-layout */
-    s16 facing = rec->f56;
-    s16 heading = route->heading;
-    s32 gap = facing - heading;
-    gap = abs(gap);
-    if (gap >= 0x800) {
-        if (heading < facing) {
-            rec->f56 = (facing + 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || rec->f56 < heading) goto move;
-        } else {
-            rec->f56 = (facing - 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || heading < rec->f56) goto move;
-        }
-    } else if (heading < facing) {
-        rec->f56 = (facing - 0x14) & 0xFFF;
-        heading = route->heading;
-        if (heading < rec->f56) goto move;
-    } else {
-        rec->f56 = (facing + 0x14) & 0xFFF;
-        heading = route->heading;
-        if (rec->f56 < heading) goto move;
-    }
-    rec->f56 = heading;
-    rec->f09 = 3;
-    Stg_route_point_event(rec);
-move:
+    s32 diff;
+
+    diff = rec->f56 - route->heading;
+    if (abs(diff) >= 0x800) {
+        if (route->heading < rec->f56) {
+            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 >= route->heading) {
+                rec->f56 = route->heading;
+                rec->f09 = 3;
+                Stg_route_point_event(rec);
+            }
+        } else {
+            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 <= route->heading) {
+                rec->f56 = route->heading;
+                rec->f09 = 3;
+                Stg_route_point_event(rec);
+            }
+        }
+    } else if (route->heading < rec->f56) {
+        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+        if (rec->f56 <= route->heading) {
+            rec->f56 = route->heading;
+            rec->f09 = 3;
+            Stg_route_point_event(rec);
+        }
+    } else {
+        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+        if (rec->f56 >= route->heading) {
+            rec->f56 = route->heading;
+            rec->f09 = 3;
+            Stg_route_point_event(rec);
+        }
+    }
+    /* NEEDED (formlint): caching the f4C speed step across the two branches changes 7 lines, 424 to 420 bytes. */
     if (route->f1A > route->f1C) {
         rec->f44 = rec->f44 - rec->f4C;
~~~

## st12/text_80105994 / Stg_route_turn_advance / owning-sibling

Parent: BASE. Stg_route_turn_advance 0/0, 424/424 B.

~~~diff
--- src/ovl/st12/text_80105994.c
+++ src/ovl/st12/text_80105994.c
@@ -919,36 +919,39 @@
 void Stg_route_turn_advance(StgRec *rec) {
     St12Route *route = (St12Route *)((u8 *)rec + 0xCC); /* PS1-layout */
-    /* s16 as the asm's lh/sh show (signed compares, narrow stores back; the 10-23 narrow rule); this gives the original 0x48 frame. */
-    s16 facing = rec->f56;
-    s16 heading = route->heading;
-    s32 gap = facing - heading;
-    gap = abs(gap);
-    if (gap >= 0x800) {
-        if (heading < facing) {
-            rec->f56 = (facing + 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || rec->f56 < heading) goto move;
+    s32 diff;
+
+    diff = rec->f56 - route->heading;
+    if (abs(diff) >= 0x800) {
+        if (route->heading < rec->f56) {
+            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 >= route->heading) {
+                rec->f56 = route->heading;
+                rec->f09 = 3;
+                Stg_route_point_event(rec);
+            }
         } else {
-            rec->f56 = (facing - 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || heading < rec->f56) goto move;
-        }
-    } else if (heading < facing) {
-        rec->f56 = (facing - 0x14) & 0xFFF;
-        heading = route->heading;
-        if (heading < rec->f56) goto move;
+            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 <= route->heading) {
+                rec->f56 = route->heading;
+                rec->f09 = 3;
+                Stg_route_point_event(rec);
+            }
+        }
+    } else if (route->heading < rec->f56) {
+        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+        if (rec->f56 <= route->heading) {
+            rec->f56 = route->heading;
+            rec->f09 = 3;
+            Stg_route_point_event(rec);
+        }
     } else {
-        rec->f56 = (facing + 0x14) & 0xFFF;
-        heading = route->heading;
-        if (rec->f56 < heading) goto move;
-    }
-    rec->f56 = heading;
-    rec->f09 = 3;
-    Stg_route_point_event(rec);
-move:
+        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+        if (rec->f56 >= route->heading) {
+            rec->f56 = route->heading;
+            rec->f09 = 3;
+            Stg_route_point_event(rec);
+        }
+    }
+    /* NEEDED (formlint): caching the f4C speed step across the two branches changes 7 lines, 424 to 420 bytes. */
     if (route->f1A > route->f1C) {
         rec->f44 = rec->f44 - rec->f4C;
~~~

## st0e/text / Stg_title_controller_init / owning-sibling

Parent: BASE. Stg_title_controller_init 0/0, 252/252 B.

~~~diff
--- src/ovl/st0e/text.c
+++ src/ovl/st0e/text.c
@@ -430,6 +430,15 @@
 /* Title-controller init: sets the flag bits and the facing (f56: 0xC00 or 0x800 by f03), loads the words at +0x158/+0x15C, writes the 0x4210 brightness halfword into each of the 0x18 entries from +0x186
  * (stride 8), sets bit 15 of the halfword at +0x22E, clears the bytes at +0x10B and +0x117, sets the four slot bytes to -1 (+0x143, +0x147, +0x14B, +0x14F) and steps to the next state. */
+typedef struct StgTitleRec {
+STG_REC_HEAD_PREFIX u8 f0F; STG_REC_010 STG_REC_0C4_GENERIC STG_REC_0CC SVECTOR entries[24]; u8 pad240[0x88]; STG_REC_2C8 STG_REC_308
+STG_REC_350_GENERIC STG_REC_354 STG_REC_364_GENERIC STG_REC_36C_PREFIX
+u8 f4E0[0x14]; u32 f4F4; u8 pad4F8[8]; StgTabRec script;
+} StgTitleRec;
+PS1_LAYOUT(StgTitleRec, 0x514);
+STATIC_ASSERT(STG_OFF(StgTitleRec, entries[23].pad) == 0x23E, title_last_entry);
+STATIC_ASSERT(STG_OFF(StgTitleRec, script) == 0x500, title_script);
+
 void Stg_title_controller_init(StgRec *rec) {
-    StgTabRec *sub = (StgTabRec *)((u8 *)rec + 0x500); /* PS1-layout */
+    StgTabRec *sub = &((StgTitleRec *)rec)->script; /* PS1-layout */
     u32 i;

@@ -443,10 +452,10 @@
     rec->f158 = 0x02000200;
     rec->f58 = 0;
-    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout: one word over f15C and f15E */
+    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0); /* PS1-layout: one word over f15C and f15E */
     rec->f15E = 0;
     for (i = 0; i < 0x18; i++) {
-        *(s16 *)((u8 *)rec + 0x186 + i * 8) = 0x4210; /* PS1-layout */
-    }
-    *(u16 *)((u8 *)rec + 0x22E) |= 0x8000; /* PS1-layout */
+        ((StgTitleRec *)rec)->entries[i].pad = 0x4210; /* PS1-layout */
+    }
+    ((StgTitleRec *)rec)->entries[21].pad |= 0x8000; /* PS1-layout */
     func_8002F9C4((u8 *)rec, NULL);
     func_800322A8((u8 *)rec, 0, 0);
~~~

## st13/text_80104F90 / Stg_chase_player_timed / owning-sibling

Parent: BASE. Stg_chase_player_timed 15/1500, 268/208 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4801,20 +4801,22 @@
  * clears mask 0x80 of fCA. The same behaviour as st0e Stg_chase_player_timed. 264 B vs 208 B; the 60 B func_8010D9F8 below is this
  * function's tail, cut off by the split. */
-void Stg_chase_player_timed(StgRec *rec) {
-    if (rec->f03 == 2 && (*(u32 *)((u8 *)rec + 0x08) /* PS1-layout */ & 0xFFFF00) == 0x60000) {
-        if (rec->fCB < 0xB4U) {
-            rec->f56 = (s16)(((u16)rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, rec->f382)) & 0xFFF);
-            func_8002FEA4((u8 *)rec, (s32)rec->f44, 0, 0);
-            rec->fCB++;
+void Stg_chase_player_timed(StgRec *r) {
+    StgTail348 *tail = (StgTail348 *)((u8 *)r + 0x348); /* PS1-layout; D7 R1 (2026-11-11): one use, the f382 step of the last turn; the asm forms the base once at the top (addiu a1, s0, 0x348 in the delay slot of the f03 test) and reads +0x3A through it, with no call on that path */
+
+    if (r->f03 == 2 && (PS1_GET_BYTE_QUAD_WORD(r->f08, r->f09, r->state, r->f0B) & 0xFFFF00) == 0x60000) {
+        if (r->fCB < 0xB4U) {
+            r->f56 = (r->f56 + func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)D_800B51C4, r->f56, r->f382)) & 0xFFF;
+            func_8002FEA4((u8 *)r, (s32)r->f44, 0, 0);
+            r->fCB++;
             return;
         }
-        rec->fCB = 0;
-        rec->f09 = 1;
-        rec->state = 0;
-        rec->fCA &= 0x7F;
+        r->fCB = 0;
+        r->f09 = 1;
+        r->state = 0;
+        r->fCA &= 0x7F;
         return;
     }
-    rec->f56 = (s16)(((u16)rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, rec->f382)) & 0xFFF);
-    func_8002FEA4((u8 *)rec, (s32)rec->f44, 0, 0);
+    r->f56 = (r->f56 + func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)D_800B51C4, r->f56, tail->u38.h.f382)) & 0xFFF;
+    func_8002FEA4((u8 *)r, (s32)r->f44, 0, 0);
 }
~~~

## st0a/woods_boss / Stg_woods_boss_step_circle / whole-target

Parent: u32-all-calls. Stg_woods_boss_step_circle 15/265, 1100/1092 B, Stg_woods_boss_choose_attack 2/10, 592/592 B, St0a_woods_boss_pick_next_attack 5/25, 108/108 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -3003,8 +3003,4 @@
     s32 turn;
     s32 ang;
-    s32 w0; /* the four words are loaded into locals before the stores, as the original does; the last one is also the (unused) second argument of St0a_woods_boss_pick_next_attack */
-    u32 w1;
-    u32 w2;
-    u32 w3;
     s16 t; /* matching form: a halfword; an s32 local changes 42 listing lines and shrinks the function from 1092 to 976 bytes */
     s32 cnt;
@@ -3023,5 +3019,5 @@
     case 1:
         r->pos68 = rec->pos;
-        r->fix70 = *(StgPos32 *)((u8 *)rec + 0x1C); /* PS1-layout */
+        r->fix70 = ((StgMove *)rec)->fix; /* PS1-layout */
         Position_add_rotated_offset((s16 *)&r->pos68, (s32 *)&r->fix70, (rec->f56 + r->f42) & 0xFFF, 0x800, 0, 0);
         turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&r->pos68, rec->f56, 0x20);
@@ -3037,14 +3033,5 @@
         r->f42 = ang & 0xFFF;
         rec->pos = r->pos68;
-        w0 = r->fix70.x;
-        /* device: carry temp across a store, refused 2026-11-02 */
-        w1 = r->fix70.y;
-        /* device: carry temp across a store, refused 2026-11-02 */
-        w2 = r->fix70.z;
-        w3 = r->fix70.w;
-        rec->f1C = w0;
-        rec->f20 = w1;
-        rec->f24 = w2;
-        rec->f28 = w3;
+        ((StgMove *)rec)->fix = r->fix70;
         if ((pl->f76 != 0) && (pl->fC0 == (s32)PS1_A(rec))) {
             cnt = r->f4 - 1;
@@ -3053,10 +3040,10 @@
                 break;
             }
-            rec->f0D = St0a_woods_boss_pick_next_attack(rec, w3); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
+            rec->f0D = St0a_woods_boss_pick_next_attack(rec, ((StgMove *)rec)->fix.w); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
         } else {
             cnt = r->f4 - 1;
             r->f4 = cnt;
             if ((s16)cnt < 0) {
-                rec->f0D = St0a_woods_boss_pick_next_attack(rec, w3);
+                rec->f0D = St0a_woods_boss_pick_next_attack(rec, ((StgMove *)rec)->fix.w);
             } else {
                 if ((s16)r->f40 != 0) {
~~~

## st0a/woods_boss / Stg_woods_boss_step_circle / whole-source

Parent: whole-target. Stg_woods_boss_step_circle 15/265, 1100/1092 B, Stg_woods_boss_choose_attack 2/10, 592/592 B, St0a_woods_boss_pick_next_attack 5/25, 108/108 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -3040,10 +3040,10 @@
                 break;
             }
-            rec->f0D = St0a_woods_boss_pick_next_attack(rec, ((StgMove *)rec)->fix.w); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
+            rec->f0D = St0a_woods_boss_pick_next_attack(rec, r->fix70.w); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
         } else {
             cnt = r->f4 - 1;
             r->f4 = cnt;
             if ((s16)cnt < 0) {
-                rec->f0D = St0a_woods_boss_pick_next_attack(rec, ((StgMove *)rec)->fix.w);
+                rec->f0D = St0a_woods_boss_pick_next_attack(rec, r->fix70.w);
             } else {
                 if ((s16)r->f40 != 0) {
~~~

## st0a/woods_boss / Stg_woods_boss_step_circle / snapshot

Parent: whole-source. Stg_woods_boss_step_circle 43/1339, 1132/1092 B, Stg_woods_boss_choose_attack 2/10, 592/592 B, St0a_woods_boss_pick_next_attack 5/25, 108/108 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -3006,4 +3006,5 @@
     s32 cnt;
     s16 *height;
+    StgPos32 coords;

     switch (rec->state) {
@@ -3033,5 +3034,6 @@
         r->f42 = ang & 0xFFF;
         rec->pos = r->pos68;
-        ((StgMove *)rec)->fix = r->fix70;
+        coords = r->fix70;
+        ((StgMove *)rec)->fix = coords;
         if ((pl->f76 != 0) && (pl->fC0 == (s32)PS1_A(rec))) {
             cnt = r->f4 - 1;
@@ -3040,10 +3042,10 @@
                 break;
             }
-            rec->f0D = St0a_woods_boss_pick_next_attack(rec, r->fix70.w); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
+            rec->f0D = St0a_woods_boss_pick_next_attack(rec, coords.w); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
         } else {
             cnt = r->f4 - 1;
             r->f4 = cnt;
             if ((s16)cnt < 0) {
-                rec->f0D = St0a_woods_boss_pick_next_attack(rec, r->fix70.w);
+                rec->f0D = St0a_woods_boss_pick_next_attack(rec, coords.w);
             } else {
                 if ((s16)r->f40 != 0) {
~~~

## st0a/woods_boss / Stg_woods_boss_step_circle / scalar-direct

Parent: snapshot. Stg_woods_boss_step_circle 25/1280, 1116/1092 B, Stg_woods_boss_choose_attack 2/10, 592/592 B, St0a_woods_boss_pick_next_attack 4/20, 108/108 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -3006,5 +3006,4 @@
     s32 cnt;
     s16 *height;
-    StgPos32 coords;

     switch (rec->state) {
@@ -3034,6 +3033,8 @@
         r->f42 = ang & 0xFFF;
         rec->pos = r->pos68;
-        coords = r->fix70;
-        ((StgMove *)rec)->fix = coords;
+        ((StgMove *)rec)->fix.x = r->fix70.x;
+        ((StgMove *)rec)->fix.y = r->fix70.y;
+        ((StgMove *)rec)->fix.z = r->fix70.z;
+        ((StgMove *)rec)->fix.w = r->fix70.w;
         if ((pl->f76 != 0) && (pl->fC0 == (s32)PS1_A(rec))) {
             cnt = r->f4 - 1;
@@ -3042,10 +3043,10 @@
                 break;
             }
-            rec->f0D = St0a_woods_boss_pick_next_attack(rec, coords.w); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
+            rec->f0D = St0a_woods_boss_pick_next_attack(rec, ((StgMove *)rec)->fix.w); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
         } else {
             cnt = r->f4 - 1;
             r->f4 = cnt;
             if ((s16)cnt < 0) {
-                rec->f0D = St0a_woods_boss_pick_next_attack(rec, coords.w);
+                rec->f0D = St0a_woods_boss_pick_next_attack(rec, ((StgMove *)rec)->fix.w);
             } else {
                 if ((s16)r->f40 != 0) {
~~~

## st0a/woods_boss / Stg_woods_boss_step_circle / typed-carry

Parent: scalar-direct. Stg_woods_boss_step_circle 0/0, 1092/1092 B, Stg_woods_boss_choose_attack 0/0, 592/592 B, St0a_woods_boss_pick_next_attack 0/0, 108/108 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -3003,4 +3003,8 @@
     s32 turn;
     s32 ang;
+    s32 w0; /* the four words are loaded into locals before the stores, as the original does; the last one is also the (unused) second argument of St0a_woods_boss_pick_next_attack */
+    u32 w1;
+    u32 w2;
+    u32 w3;
     s16 t; /* matching form: a halfword; an s32 local changes 42 listing lines and shrinks the function from 1092 to 976 bytes */
     s32 cnt;
@@ -3033,8 +3037,14 @@
         r->f42 = ang & 0xFFF;
         rec->pos = r->pos68;
-        ((StgMove *)rec)->fix.x = r->fix70.x;
-        ((StgMove *)rec)->fix.y = r->fix70.y;
-        ((StgMove *)rec)->fix.z = r->fix70.z;
-        ((StgMove *)rec)->fix.w = r->fix70.w;
+        w0 = r->fix70.x;
+        /* device: carry temp across a store, refused 2026-11-02 */
+        w1 = r->fix70.y;
+        /* device: carry temp across a store, refused 2026-11-02 */
+        w2 = r->fix70.z;
+        w3 = r->fix70.w;
+        ((StgMove *)rec)->fix.x = w0;
+        ((StgMove *)rec)->fix.y = w1;
+        ((StgMove *)rec)->fix.z = w2;
+        ((StgMove *)rec)->fix.w = w3;
         if ((pl->f76 != 0) && (pl->fC0 == (s32)PS1_A(rec))) {
             cnt = r->f4 - 1;
@@ -3043,10 +3053,10 @@
                 break;
             }
-            rec->f0D = St0a_woods_boss_pick_next_attack(rec, ((StgMove *)rec)->fix.w); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
+            rec->f0D = St0a_woods_boss_pick_next_attack(rec, w3); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
         } else {
             cnt = r->f4 - 1;
             r->f4 = cnt;
             if ((s16)cnt < 0) {
-                rec->f0D = St0a_woods_boss_pick_next_attack(rec, ((StgMove *)rec)->fix.w);
+                rec->f0D = St0a_woods_boss_pick_next_attack(rec, w3);
             } else {
                 if ((s16)r->f40 != 0) {
~~~

## st0a/woods_boss / Stg_woods_boss_step_circle / array-arguments

Parent: typed-carry. Stg_woods_boss_step_circle 0/0, 1092/1092 B, Stg_woods_boss_choose_attack 0/0, 592/592 B, St0a_woods_boss_pick_next_attack 0/0, 108/108 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -2600,4 +2600,22 @@
 PS1_LAYOUT(StgRecC440, 0xF4);

+/* The record's block from 0x440 as Stg_woods_boss_step_circle uses it (PS1-layout): the flag word, the counter, the working copy of the position (0x4A8) and of the
+ * fixed-point position (0x4B0), and the flag halfword at 0x532. */
+typedef struct {
+    u16 f0;         /* 0x440 */
+    u8 pad2[2];
+    u16 f4;         /* 0x444 */
+    u8 pad6[0x3A];
+    s16 f40;        /* 0x480 */
+    u16 f42;        /* 0x482 */
+    u16 f44;        /* 0x484 */
+    u8 pad46[0x22];
+    StgPosArr pos68;   /* 0x4A8 */
+    StgPos32Arr fix70; /* 0x4B0 */
+    u8 pad80[0x72];
+    u16 fF2;        /* 0x532 */
+} StgCircle440;
+PS1_LAYOUT(StgCircle440, 0xF4);
+
 extern StgPos D_80116248[1];
 extern StgPos32 D_80116250[1];
@@ -2999,5 +3017,5 @@
  * under 0x600 (step 0x600) gives f0D = 1. When one is picked, f44 = (f56 + f42) & 0xFFF and mask 1 of r->f0 is set. Last, when fA6 is not 0: sound 0xF6. */
 void Stg_woods_boss_step_circle(StgRec *rec) {
-    StgRecC440 *r = (StgRecC440 *)((u8 *)rec + 0x440); /* PS1-layout */
+    StgCircle440 *r = (StgCircle440 *)((u8 *)rec + 0x440); /* PS1-layout */
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     s32 turn;
@@ -3022,25 +3040,25 @@
         /* fall through */
     case 1:
-        r->pos68 = rec->pos;
-        r->fix70 = ((StgMove *)rec)->fix; /* PS1-layout */
-        Position_add_rotated_offset((s16 *)&r->pos68, (s32 *)&r->fix70, (rec->f56 + r->f42) & 0xFFF, 0x800, 0, 0);
-        turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&r->pos68, rec->f56, 0x20);
+        r->pos68.point = rec->pos;
+        r->fix70.point = ((StgMove *)rec)->fix; /* PS1-layout */
+        Position_add_rotated_offset(r->pos68.values, r->fix70.values, (rec->f56 + r->f42) & 0xFFF, 0x800, 0, 0);
+        turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&r->pos68.point, rec->f56, 0x20);
         rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
         r->f42 = (u16)((r->f42 - turn) & 0xFFF);
-        r->pos68 = D_80116248[0];
-        r->fix70 = D_80116250[0];
+        r->pos68.point = D_80116248[0];
+        r->fix70.point = D_80116250[0];
         ang = (u16)rec->f64 + Bearing_between_svec((SVECTOR *)D_80116248, (SVECTOR *)&rec->pos);
-        Position_add_rotated_offset((s16 *)&r->pos68, (s32 *)&r->fix70, ang & 0xFFF, 0x5000, 0, 0);
+        Position_add_rotated_offset(r->pos68.values, r->fix70.values, ang & 0xFFF, 0x5000, 0, 0);
         r->fF2 |= 1;
         ang += (u16)rec->f66; /* matching form: the sum is built in place in ang, as the original does */
         ang -= (u16)rec->f56;
         r->f42 = ang & 0xFFF;
-        rec->pos = r->pos68;
-        w0 = r->fix70.x;
+        rec->pos = r->pos68.point;
+        w0 = r->fix70.point.x;
         /* device: carry temp across a store, refused 2026-11-02 */
-        w1 = r->fix70.y;
+        w1 = r->fix70.point.y;
         /* device: carry temp across a store, refused 2026-11-02 */
-        w2 = r->fix70.z;
-        w3 = r->fix70.w;
+        w2 = r->fix70.point.z;
+        w3 = r->fix70.point.w;
         ((StgMove *)rec)->fix.x = w0;
         ((StgMove *)rec)->fix.y = w1;
~~~

## st0a/woods_boss / Stg_woods_boss_step_circle / readonly-vector-arguments

Parent: array-arguments. Stg_woods_boss_step_circle 0/0, 1092/1092 B, Stg_woods_boss_choose_attack 0/0, 592/592 B, St0a_woods_boss_pick_next_attack 0/0, 108/108 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -3043,10 +3043,10 @@
         r->fix70.point = ((StgMove *)rec)->fix; /* PS1-layout */
         Position_add_rotated_offset(r->pos68.values, r->fix70.values, (rec->f56 + r->f42) & 0xFFF, 0x800, 0, 0);
-        turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&r->pos68.point, rec->f56, 0x20);
+        turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(r->pos68.point), rec->f56, 0x20);
         rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
         r->f42 = (u16)((r->f42 - turn) & 0xFFF);
         r->pos68.point = D_80116248[0];
         r->fix70.point = D_80116250[0];
-        ang = (u16)rec->f64 + Bearing_between_svec((SVECTOR *)D_80116248, (SVECTOR *)&rec->pos);
+        ang = (u16)rec->f64 + Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(D_80116248[0]), PS1_STGPOS_VECTOR_ARG(rec->pos));
         Position_add_rotated_offset(r->pos68.values, r->fix70.values, ang & 0xFFF, 0x5000, 0, 0);
         r->fF2 |= 1;
@@ -3083,5 +3083,5 @@
                 height = &((PL_WORK *)D_800B51B0)->pos.y;
                 if (ABS(*height - rec->pos.y) < 0x200) {
-                    t = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x80);
+                    t = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), (SVECTOR *)&pl->pos, rec->f56, 0x80);
                     if ((ABS(t) < 0x80) && ((u32)rec->f80 <= 0x1FFFFF)) {
                         rec->f0D = 2;
@@ -3092,5 +3092,5 @@
                     }
                 } else {
-                    t = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x600);
+                    t = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), (SVECTOR *)&pl->pos, rec->f56, 0x600);
                     if (ABS(t) < 0x600) {
                         rec->f0D = 1;
~~~

## st09/ground_objects / Stg_enemy_hit_step / pair-tail

Parent: st1a-typed-hit-tail. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -3103,6 +3103,8 @@
 /* The same function as st13's Stg_enemy_hit_step (identical asm: tools/families.py). */
 /* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
+typedef struct { StgSub sub; s16 f350; u16 f352; StgPos position; } StgHitTail;
+STATIC_ASSERT(STG_OFF(StgHitTail, position) == 12, hit_tail_pos);
 s32 Stg_enemy_hit_step(StgRec *rec) {
-    StgSubTail *tail;
+    StgHitTail *tail;
     u32 hit_word;
     u32 damage;
@@ -3112,5 +3114,5 @@

     ret = 0;
-    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
+    tail = (StgHitTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
     hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
     damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
@@ -3140,9 +3142,9 @@
             func_8001A050(0xA0, &rec->pos);
         }
-        hit = tail->fC;
+        hit = PS1_GET_HALF_PAIR_WORD(tail->position.x, tail->position.y);
         if (hit & 0xFFFF0000) {
-            tail->fC = hit + 0x800;
-        }
-        tail->fC = (u16)tail->fC; /* the word keeps its low half: the high half is cleared */
+            STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit + 0x800);
+        }
+        STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, (u16)tail->position.x); /* the word keeps its low half: the high half is cleared */
     }
     return ret;
~~~

## st09/ground_objects / Stg_enemy_hit_step / pair-owner

Parent: pair-tail. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -3120,5 +3120,5 @@
     if (damage != 0 && (hit_word & 0x38000000)) {
         u32 life_left;
-        rec->f354.w = (u16)rec->f354.w + damage;
+        tail->position.w = (u16)tail->position.w + damage;
         rec->fB2 = rec->f6E;
         life_left = (u16)rec->f6E - damage;
@@ -3128,14 +3128,14 @@
         }
         hit = func_80031F84(&rec->pos, (u8 *)&rec->f370, rec->f56, 0);
-        STG_SET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y, hit);
+        STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
         rec->f15E = 0x7FFF;
-        if (limit < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
+        if (limit < (s32)(u16)tail->position.w || (ret = 1, rec->f6E == 0)) {
             ret = -1;
-            rec->f354.w = 0;
+            tail->position.w = 0;
             func_8001A050(0xA2, &rec->pos);
-            if (PS1_GET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y) & 0xFFFF0000) {
-                rec->sub.flags |= 0x10;
+            if (PS1_GET_HALF_PAIR_WORD(tail->position.x, tail->position.y) & 0xFFFF0000) {
+                tail->sub.flags |= 0x10;
             } else {
-                rec->sub.flags |= 8;
+                tail->sub.flags |= 8;
             }
         } else {
~~~

## st09/ground_objects / Stg_enemy_hit_step / actual-pair-member

Parent: pair-owner. Stg_enemy_hit_step 5/25, 384/384 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -3103,8 +3103,6 @@
 /* The same function as st13's Stg_enemy_hit_step (identical asm: tools/families.py). */
 /* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
-typedef struct { StgSub sub; s16 f350; u16 f352; StgPos position; } StgHitTail;
-STATIC_ASSERT(STG_OFF(StgHitTail, position) == 12, hit_tail_pos);
 s32 Stg_enemy_hit_step(StgRec *rec) {
-    StgHitTail *tail;
+    StgPos *pair;
     u32 hit_word;
     u32 damage;
@@ -3114,5 +3112,5 @@

     ret = 0;
-    tail = (StgHitTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
+    pair = &rec->f354; /* PS1-layout: the tail of the record from +0x348 */
     hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
     damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
@@ -3120,5 +3118,5 @@
     if (damage != 0 && (hit_word & 0x38000000)) {
         u32 life_left;
-        tail->position.w = (u16)tail->position.w + damage;
+        rec->f354.w = (u16)rec->f354.w + damage;
         rec->fB2 = rec->f6E;
         life_left = (u16)rec->f6E - damage;
@@ -3128,23 +3126,23 @@
         }
         hit = func_80031F84(&rec->pos, (u8 *)&rec->f370, rec->f56, 0);
-        STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
+        STG_SET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y, hit);
         rec->f15E = 0x7FFF;
-        if (limit < (s32)(u16)tail->position.w || (ret = 1, rec->f6E == 0)) {
+        if (limit < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
             ret = -1;
-            tail->position.w = 0;
+            rec->f354.w = 0;
             func_8001A050(0xA2, &rec->pos);
-            if (PS1_GET_HALF_PAIR_WORD(tail->position.x, tail->position.y) & 0xFFFF0000) {
-                tail->sub.flags |= 0x10;
+            if (PS1_GET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y) & 0xFFFF0000) {
+                rec->sub.flags |= 0x10;
             } else {
-                tail->sub.flags |= 8;
+                rec->sub.flags |= 8;
             }
         } else {
             func_8001A050(0xA0, &rec->pos);
         }
-        hit = PS1_GET_HALF_PAIR_WORD(tail->position.x, tail->position.y);
+        hit = PS1_GET_HALF_PAIR_WORD((*pair).x, (*pair).y);
         if (hit & 0xFFFF0000) {
-            STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit + 0x800);
-        }
-        STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, (u16)tail->position.x); /* the word keeps its low half: the high half is cleared */
+            STG_SET_HALF_PAIR_WORD((*pair).x, (*pair).y, hit + 0x800);
+        }
+        STG_SET_HALF_PAIR_WORD((*pair).x, (*pair).y, (u16)(*pair).x); /* the word keeps its low half: the high half is cleared */
     }
     return ret;
~~~

## st13/text_80104F90 / Stg_enemy_hit_step / pair-tail

Parent: st1a-typed-hit-tail. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -6389,6 +6389,8 @@
  * high half and returns -1; else sound 0xA0 and 1. Returns 0 without a step. */
 /* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
+typedef struct { StgSub sub; s16 f350; u16 f352; StgPos position; } StgHitTail;
+STATIC_ASSERT(STG_OFF(StgHitTail, position) == 12, hit_tail_pos);
 s32 Stg_enemy_hit_step(StgRec *rec) {
-    StgSubTail *tail;
+    StgHitTail *tail;
     u32 hit_word;
     u32 damage;
@@ -6398,5 +6400,5 @@

     ret = 0;
-    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
+    tail = (StgHitTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
     hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
     damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
@@ -6426,9 +6428,9 @@
             func_8001A050(0xA0, &rec->pos);
         }
-        hit = tail->fC;
+        hit = PS1_GET_HALF_PAIR_WORD(tail->position.x, tail->position.y);
         if (hit & 0xFFFF0000) {
-            tail->fC = hit + 0x800;
-        }
-        tail->fC = (u16)tail->fC; /* the word keeps its low half: the high half is cleared */
+            STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit + 0x800);
+        }
+        STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, (u16)tail->position.x); /* the word keeps its low half: the high half is cleared */
     }
     return ret;
~~~

## st13/text_80104F90 / Stg_enemy_hit_step / pair-owner

Parent: pair-tail. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -6406,5 +6406,5 @@
     if (damage != 0 && (hit_word & 0x38000000)) {
         u32 life_left;
-        rec->f354.w = (u16)rec->f354.w + damage;
+        tail->position.w = (u16)tail->position.w + damage;
         rec->fB2 = rec->f6E;
         life_left = (u16)rec->f6E - damage;
@@ -6414,14 +6414,14 @@
         }
         hit = func_80031F84(&rec->pos, (u8 *)&rec->f370, rec->f56, 0);
-        STG_SET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y, hit);
+        STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
         rec->f15E = 0x7FFF;
-        if (limit < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
+        if (limit < (s32)(u16)tail->position.w || (ret = 1, rec->f6E == 0)) {
             ret = -1;
-            rec->f354.w = 0;
+            tail->position.w = 0;
             func_8001A050(0xA2, &rec->pos);
-            if (PS1_GET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y) & 0xFFFF0000) {
-                rec->sub.flags |= 0x10;
+            if (PS1_GET_HALF_PAIR_WORD(tail->position.x, tail->position.y) & 0xFFFF0000) {
+                tail->sub.flags |= 0x10;
             } else {
-                rec->sub.flags |= 8;
+                tail->sub.flags |= 8;
             }
         } else {
~~~

## st13/text_80104F90 / Stg_enemy_hit_step / actual-pair-member

Parent: pair-owner. Stg_enemy_hit_step 5/25, 384/384 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -6389,8 +6389,6 @@
  * high half and returns -1; else sound 0xA0 and 1. Returns 0 without a step. */
 /* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
-typedef struct { StgSub sub; s16 f350; u16 f352; StgPos position; } StgHitTail;
-STATIC_ASSERT(STG_OFF(StgHitTail, position) == 12, hit_tail_pos);
 s32 Stg_enemy_hit_step(StgRec *rec) {
-    StgHitTail *tail;
+    StgPos *pair;
     u32 hit_word;
     u32 damage;
@@ -6400,5 +6398,5 @@

     ret = 0;
-    tail = (StgHitTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
+    pair = &rec->f354; /* PS1-layout: the tail of the record from +0x348 */
     hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
     damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
@@ -6406,5 +6404,5 @@
     if (damage != 0 && (hit_word & 0x38000000)) {
         u32 life_left;
-        tail->position.w = (u16)tail->position.w + damage;
+        rec->f354.w = (u16)rec->f354.w + damage;
         rec->fB2 = rec->f6E;
         life_left = (u16)rec->f6E - damage;
@@ -6414,23 +6412,23 @@
         }
         hit = func_80031F84(&rec->pos, (u8 *)&rec->f370, rec->f56, 0);
-        STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
+        STG_SET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y, hit);
         rec->f15E = 0x7FFF;
-        if (limit < (s32)(u16)tail->position.w || (ret = 1, rec->f6E == 0)) {
+        if (limit < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
             ret = -1;
-            tail->position.w = 0;
+            rec->f354.w = 0;
             func_8001A050(0xA2, &rec->pos);
-            if (PS1_GET_HALF_PAIR_WORD(tail->position.x, tail->position.y) & 0xFFFF0000) {
-                tail->sub.flags |= 0x10;
+            if (PS1_GET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y) & 0xFFFF0000) {
+                rec->sub.flags |= 0x10;
             } else {
-                tail->sub.flags |= 8;
+                rec->sub.flags |= 8;
             }
         } else {
             func_8001A050(0xA0, &rec->pos);
         }
-        hit = PS1_GET_HALF_PAIR_WORD(tail->position.x, tail->position.y);
+        hit = PS1_GET_HALF_PAIR_WORD((*pair).x, (*pair).y);
         if (hit & 0xFFFF0000) {
-            STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit + 0x800);
-        }
-        STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, (u16)tail->position.x); /* the word keeps its low half: the high half is cleared */
+            STG_SET_HALF_PAIR_WORD((*pair).x, (*pair).y, hit + 0x800);
+        }
+        STG_SET_HALF_PAIR_WORD((*pair).x, (*pair).y, (u16)(*pair).x); /* the word keeps its low half: the high half is cleared */
     }
     return ret;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / cell-origin

Parent: BASE. Stg_route_check_entry 16/275, 456/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1610,5 +1610,5 @@
         if (sub->dir & 1) {
             step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 = (cell_z - 0x41) + step;
         } else {
             sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / stored-edge

Parent: BASE. Stg_route_check_entry 18/760, 460/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1610,5 +1610,5 @@
         if (sub->dir & 1) {
             step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 = (sub->f18 - 1) + step;
         } else {
             sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
~~~

## st0a/woods_boss / Stg_launch_from_third_point / destination-position

Parent: BASE. Stg_launch_from_third_point 6/45, 260/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1657,7 +1657,7 @@
         *(u32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */
         rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
+        rec->f1C = (u32)(s32)rec->pos.x << 0x10;
+        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
+        rec->f24 = (u32)(s32)rec->pos.z << 0x10;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0a/woods_boss / Stg_launch_from_third_point / early-live-return

Parent: destination-position. Stg_launch_from_third_point 12/590, 256/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1649,19 +1649,19 @@
         Stage_pickup_drop_first((u8 *)rec, &rec->f180);
     }
-    if (rec->f03 == 0) {
-        rec->f00 = 1;
-        rec->f02 = 0;
-        rec->f03 = 1;
-        rec->f04 = 1;
-        *(u32 *)((u8 *)rec + 0x8) = 0; /* PS1-layout */
-        *(u32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */
-        rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
-        rec->f1C = (u32)(s32)rec->pos.x << 0x10;
-        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
-        rec->f24 = (u32)(s32)rec->pos.z << 0x10;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
-    } else {
+    if (rec->f03 != 0) {
         rec->f08 = 2;
-    }
+        return;
+    }
+    rec->f00 = 1;
+    rec->f02 = 0;
+    rec->f03 = 1;
+    rec->f04 = 1;
+    *(u32 *)((u8 *)rec + 0x8) = 0; /* PS1-layout */
+    *(u32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */
+    rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
+    rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
+    rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
+    rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
+    func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
 }
~~~

## st0a/woods_boss / Stg_launch_from_third_point / destination-early-return

Parent: early-live-return. Stg_launch_from_third_point 12/605, 256/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1660,7 +1660,7 @@
     *(u32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */
     rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
-    rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
-    rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
-    rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
+    rec->f1C = (u32)(s32)rec->pos.x << 0x10;
+    rec->f20 = (u32)(s32)rec->pos.y << 0x10;
+    rec->f24 = (u32)(s32)rec->pos.z << 0x10;
     func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
 }
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / destination-position

Parent: BASE. Stg_launch_from_third_point 7/50, 260/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1451,7 +1451,7 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        rec->f1C = (u32)(s32)rec->pos.x << 16;
+        rec->f20 = (u32)(s32)rec->pos.y << 16;
+        rec->f24 = (u32)(s32)rec->pos.z << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / early-live-return

Parent: destination-position. Stg_launch_from_third_point 13/595, 256/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1443,19 +1443,19 @@
         Stg_effect_bind_pos(rec, &rec->f180);
     }
-    if (rec->f03 == 0) {
-        rec->f00 = 1;
-        rec->f02 = 0;
-        rec->f03 = 1;
-        rec->f04 = 1;
-        PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
-        PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->pos.x << 16;
-        rec->f20 = (u32)(s32)rec->pos.y << 16;
-        rec->f24 = (u32)(s32)rec->pos.z << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
-    } else {
+    if (rec->f03 != 0) {
         rec->f08 = 2;
-    }
+        return;
+    }
+    rec->f00 = 1;
+    rec->f02 = 0;
+    rec->f03 = 1;
+    rec->f04 = 1;
+    PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
+    Stg_copy_position(&rec->pos, &rec->f180[2]);
+    rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
+    rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
+    rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+    func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
 }
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / destination-early-return

Parent: early-live-return. Stg_launch_from_third_point 13/610, 256/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1454,7 +1454,7 @@
     PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
     Stg_copy_position(&rec->pos, &rec->f180[2]);
-    rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-    rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-    rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+    rec->f1C = (u32)(s32)rec->pos.x << 16;
+    rec->f20 = (u32)(s32)rec->pos.y << 16;
+    rec->f24 = (u32)(s32)rec->pos.z << 16;
     func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
 }
~~~

## st10/text_8010558C / Stg_launch_from_third_point / destination-position

Parent: BASE. Stg_launch_from_third_point 7/50, 260/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1606,7 +1606,7 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        rec->f1C = (u32)(s32)rec->pos.x << 16;
+        rec->f20 = (u32)(s32)rec->pos.y << 16;
+        rec->f24 = (u32)(s32)rec->pos.z << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st10/text_8010558C / Stg_launch_from_third_point / early-live-return

Parent: destination-position. Stg_launch_from_third_point 13/595, 256/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1598,19 +1598,19 @@
         Stg_effect_bind_pos(rec, &rec->f180);
     }
-    if (rec->f03 == 0) {
-        rec->f00 = 1;
-        rec->f02 = 0;
-        rec->f03 = 1;
-        rec->f04 = 1;
-        PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
-        PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->pos.x << 16;
-        rec->f20 = (u32)(s32)rec->pos.y << 16;
-        rec->f24 = (u32)(s32)rec->pos.z << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
-    } else {
+    if (rec->f03 != 0) {
         rec->f08 = 2;
-    }
+        return;
+    }
+    rec->f00 = 1;
+    rec->f02 = 0;
+    rec->f03 = 1;
+    rec->f04 = 1;
+    PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
+    PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
+    Stg_copy_position(&rec->pos, &rec->f180[2]);
+    rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
+    rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
+    rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+    func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
 }
~~~

## st10/text_8010558C / Stg_launch_from_third_point / destination-early-return

Parent: early-live-return. Stg_launch_from_third_point 13/610, 256/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1609,7 +1609,7 @@
     PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
     Stg_copy_position(&rec->pos, &rec->f180[2]);
-    rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-    rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-    rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+    rec->f1C = (u32)(s32)rec->pos.x << 16;
+    rec->f20 = (u32)(s32)rec->pos.y << 16;
+    rec->f24 = (u32)(s32)rec->pos.z << 16;
     func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
 }
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / destination-position

Parent: BASE. Stg_launch_from_third_point 6/45, 260/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1566,7 +1566,7 @@
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
         Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        rec->f1C = (u32)(s32)rec->pos.x << 16;
+        rec->f20 = (u32)(s32)rec->pos.y << 16;
+        rec->f24 = (u32)(s32)rec->pos.z << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / early-live-return

Parent: destination-position. Stg_launch_from_third_point 12/590, 256/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1558,19 +1558,19 @@
         Stage_pickup_drop_first(rec, &rec->f180);
     }
-    if (rec->f03 == 0) {
-        rec->f00 = 1;
-        rec->f02 = 0;
-        rec->f03 = 1;
-        rec->f04 = 1;
-        *(u32 *)((u8 *)rec + 0x08) = 0; /* PS1-layout: clear the words at 0x08 and 0x0C */
-        *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->pos.x << 16;
-        rec->f20 = (u32)(s32)rec->pos.y << 16;
-        rec->f24 = (u32)(s32)rec->pos.z << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
-    } else {
+    if (rec->f03 != 0) {
         rec->f08 = 2;
-    }
+        return;
+    }
+    rec->f00 = 1;
+    rec->f02 = 0;
+    rec->f03 = 1;
+    rec->f04 = 1;
+    *(u32 *)((u8 *)rec + 0x08) = 0; /* PS1-layout: clear the words at 0x08 and 0x0C */
+    *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
+    Stg_copy_position(&rec->pos, &rec->f180[2]);
+    rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
+    rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
+    rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+    func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
 }
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / destination-early-return

Parent: early-live-return. Stg_launch_from_third_point 12/605, 256/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1569,7 +1569,7 @@
     *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
     Stg_copy_position(&rec->pos, &rec->f180[2]);
-    rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-    rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-    rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+    rec->f1C = (u32)(s32)rec->pos.x << 16;
+    rec->f20 = (u32)(s32)rec->pos.y << 16;
+    rec->f24 = (u32)(s32)rec->pos.z << 16;
     func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
 }
~~~

## st08/near_actors / Stg_update_bouncing_actor / declared-hit-mask

Parent: BASE. Stg_update_bouncing_actor 7/330, 416/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2081,4 +2081,5 @@
 void Stg_update_bouncing_actor(StgRec *rec) {
     StgMove *motion = (StgMove *)rec;
+    StgSubHit *hit = (StgSubHit *)((u8 *)rec + 0x348); /* PS1-layout */
     motion->pos2 = motion->pos;
     motion->fix2 = motion->fix;
@@ -2090,6 +2091,6 @@
     motion->fix.y = (u32)(s32)rec->pos.y << 16;
     motion->fix.z = (u32)(s32)rec->pos.z << 16;
-    if (rec->pos.z >= 0x400 || (*(u32 *)((u8 *)rec + 0x350) & 0x04000000)) { /* PS1-layout */
-        func_8001A050((*(u32 *)((u8 *)rec + 0x350) & 0x04000000) ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
+    if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) { /* PS1-layout */
+        func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
         if (rec->f44 < 0) {
             rec->f44 = -0x50;
@@ -2101,5 +2102,5 @@
         rec->f09 += 1;
     } else {
-        St08_add_actor_near_entry_raised(rec, (StgSubHit *)((u8 *)rec + 0x348)); /* PS1-layout */
+        St08_add_actor_near_entry_raised(rec, hit); /* PS1-layout */
     }
     rec->f58 = rec->f58 + 0x400;
~~~

## st08/near_actors / Stg_update_bouncing_actor / embedded-hit-record

Parent: declared-hit-mask. Stg_update_bouncing_actor 7/330, 416/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2081,5 +2081,7 @@
 void Stg_update_bouncing_actor(StgRec *rec) {
     StgMove *motion = (StgMove *)rec;
-    StgSubHit *hit = (StgSubHit *)((u8 *)rec + 0x348); /* PS1-layout */
+    struct BounceHitRecord { u8 prefix[0x348]; StgSubHit hit; };
+    struct BounceHitRecord *owner = (struct BounceHitRecord *)rec;
+    StgSubHit *hit = &owner->hit; /* PS1-layout */
     motion->pos2 = motion->pos;
     motion->fix2 = motion->fix;
~~~

## st09/ground_attacker / St09_init_ground_offset_actor / capture-kind-before-last-clears

Parent: BASE. St09_init_ground_offset_actor 6/130, 356/356 B.

~~~diff
--- src/ovl/st09/ground_attacker.c
+++ src/ovl/st09/ground_attacker.c
@@ -926,4 +926,5 @@
 void St09_init_ground_offset_actor(StgRec *actor) {
     s32 hit_points;
+    u32 kind;

     actor->f54 = 0;
@@ -941,8 +942,9 @@
     STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
     STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
+    kind = actor->f02;
     STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
     STG_SET_HALF_PAIR(actor->f360, actor->f362, 0, 0);
     actor->sub.flags = 0xEE;
-    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
+    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[kind])[0xF], -0x60); /* PS1-layout */
     /* the type pointer is read again through f02: cached in a local, 28 differing lines (356 -> 360 B) */
     hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
~~~

## st09/ground_attacker / St09_init_ground_offset_actor / capture-table-word-before-last-clears

Parent: BASE. St09_init_ground_offset_actor 22/1260, 356/356 B.

~~~diff
--- src/ovl/st09/ground_attacker.c
+++ src/ovl/st09/ground_attacker.c
@@ -926,4 +926,5 @@
 void St09_init_ground_offset_actor(StgRec *actor) {
     s32 hit_points;
+    u32 table_address;

     actor->f54 = 0;
@@ -941,8 +942,9 @@
     STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
     STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
+    table_address = D_80098844;
     STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
     STG_SET_HALF_PAIR(actor->f360, actor->f362, 0, 0);
     actor->sub.flags = 0xEE;
-    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
+    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, table_address)[actor->f02])[0xF], -0x60); /* PS1-layout */
     /* the type pointer is read again through f02: cached in a local, 28 differing lines (356 -> 360 B) */
     hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
~~~

## st0a/woods_boss / Stg_track_player_pitch / mask-current-before-target

Parent: BASE. Stg_track_player_pitch 27/195, 456/456 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1687,6 +1687,6 @@
     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
         if ((s16)r->f368 != (s16)r->f328) {
+            second = r->f328 & 0xfff;
             first = r->f368 & 0xfff;
-            second = r->f328 & 0xfff;
             if (first < 0x800) {
                 if (second >= 0x800 && second < 0xfff) {
~~~

## st0a/woods_boss / Stg_track_player_pitch / arm-local-angles

Parent: BASE. Stg_track_player_pitch 28/595, 456/456 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1682,8 +1682,9 @@
     /* first and second are the first and second angle arguments of the step calls: target then current in the
      * first arm, current then the new target in the second (each arm sets both before use) */
-    u16 first, second;
+
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
+        u16 first, second;
         if ((s16)r->f368 != (s16)r->f328) {
             first = r->f368 & 0xfff;
@@ -1705,4 +1706,5 @@
         }
     } else {
+        u16 first, second;
         first = r->f328 & 0xfff;
         pl->fC4 = pl->pos;
~~~

## st0a/woods_boss / Stg_track_player_pitch / arm-local-current-first

Parent: arm-local-angles. Stg_track_player_pitch 28/635, 456/456 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1688,6 +1688,6 @@
         u16 first, second;
         if ((s16)r->f368 != (s16)r->f328) {
+            second = r->f328 & 0xfff;
             first = r->f368 & 0xfff;
-            second = r->f328 & 0xfff;
             if (first < 0x800) {
                 if (second >= 0x800 && second < 0xfff) {
~~~

## st0c/turning_and_leashed_actors / Stg_track_player_pitch / mask-current-before-target

Parent: BASE. Stg_track_player_pitch 27/195, 456/456 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1481,6 +1481,6 @@
     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
         if ((s16)r->f368 != (s16)r->f328) {
+            second = r->f328 & 0xfff;
             first = r->f368 & 0xfff;
-            second = r->f328 & 0xfff;
             if (first < 0x800) {
                 if (second >= 0x800 && second < 0xfff) {
~~~

## st0c/turning_and_leashed_actors / Stg_track_player_pitch / arm-local-angles

Parent: BASE. Stg_track_player_pitch 28/595, 456/456 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1476,8 +1476,9 @@
     /* first and second are the first and second angle arguments of the step calls: target then current in the
      * first arm, current then the new target in the second (each arm sets both before use) */
-    u16 first, second;
+
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
+        u16 first, second;
         if ((s16)r->f368 != (s16)r->f328) {
             first = r->f368 & 0xfff;
@@ -1499,4 +1500,5 @@
         }
     } else {
+        u16 first, second;
         first = r->f328 & 0xfff;
         pl->fC4 = pl->pos;
~~~

## st0c/turning_and_leashed_actors / Stg_track_player_pitch / arm-local-current-first

Parent: arm-local-angles. Stg_track_player_pitch 28/635, 456/456 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1482,6 +1482,6 @@
         u16 first, second;
         if ((s16)r->f368 != (s16)r->f328) {
+            second = r->f328 & 0xfff;
             first = r->f368 & 0xfff;
-            second = r->f328 & 0xfff;
             if (first < 0x800) {
                 if (second >= 0x800 && second < 0xfff) {
~~~

## st10/text_8010558C / Stg_track_player_pitch / mask-current-before-target

Parent: BASE. Stg_track_player_pitch 27/195, 456/456 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1636,6 +1636,6 @@
     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
         if ((s16)r->f368 != (s16)r->f328) {
+            second = r->f328 & 0xfff;
             first = r->f368 & 0xfff;
-            second = r->f328 & 0xfff;
             if (first < 0x800) {
                 if (second >= 0x800 && second < 0xfff) {
~~~

## st10/text_8010558C / Stg_track_player_pitch / arm-local-angles

Parent: BASE. Stg_track_player_pitch 28/595, 456/456 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1631,8 +1631,9 @@
     /* first and second are the first and second angle arguments of the step calls: target then current in the
      * first arm, current then the new target in the second (each arm sets both before use) */
-    u16 first, second;
+
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
+        u16 first, second;
         if ((s16)r->f368 != (s16)r->f328) {
             first = r->f368 & 0xfff;
@@ -1654,4 +1655,5 @@
         }
     } else {
+        u16 first, second;
         first = r->f328 & 0xfff;
         pl->fC4 = pl->pos;
~~~

## st10/text_8010558C / Stg_track_player_pitch / arm-local-current-first

Parent: arm-local-angles. Stg_track_player_pitch 28/635, 456/456 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1637,6 +1637,6 @@
         u16 first, second;
         if ((s16)r->f368 != (s16)r->f328) {
+            second = r->f328 & 0xfff;
             first = r->f368 & 0xfff;
-            second = r->f328 & 0xfff;
             if (first < 0x800) {
                 if (second >= 0x800 && second < 0xfff) {
~~~

## st11/text_801041A4 / Stg_track_player_pitch / mask-current-before-target

Parent: BASE. Stg_track_player_pitch 27/195, 456/456 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1589,44 +1589,45 @@
 void Stg_track_player_pitch(StgRec *r) {
     u8 *sub = (u8 *)r + 0x308; /* PS1-layout */
-    u16 target, current;
+    /* first and second are the first and second angle arguments of the step calls: target then current in the
+     * first arm, current then the new target in the second (each arm sets both before use) */
+    u16 first, second;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
         if ((s16)r->f368 != (s16)r->f328) {
-            target = r->f368 & 0xfff;
-            current = r->f328 & 0xfff;
-            if (target < 0x800) {
-                if (current >= 0x800 && current < 0xfff) {
-                    Stg_step_angle_away(r, target, current);
+            second = r->f328 & 0xfff;
+            first = r->f368 & 0xfff;
+            if (first < 0x800) {
+                if (second >= 0x800 && second < 0xfff) {
+                    Stg_step_angle_away(r, first, second);
                 } else {
-                    Stg_step_angle_toward(r, target, current);
+                    Stg_step_angle_toward(r, first, second);
                 }
             }
-            if (target >= 0x800 && target < 0xfff) {
-                if (current < 0x800) {
-                    Stg_step_angle_away(r, target, current);
+            if (first >= 0x800 && first < 0xfff) {
+                if (second < 0x800) {
+                    Stg_step_angle_away(r, first, second);
                 } else {
-                    Stg_step_angle_toward(r, target, current);
+                    Stg_step_angle_toward(r, first, second);
                 }
             }
         }
     } else {
-        current = r->f328 & 0xfff;
+        first = r->f328 & 0xfff;
         pl->fC4 = pl->pos;
-        target = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
-        r->f368 = target;
-        r->f328 = target;
-        if (current < 0x800) {
-            if (target >= 0x800 && target < 0xfff) {
-                Stg_retarget_angle_away(r, current, target);
+        second = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
+        r->f328 = second;
+        if (first < 0x800) {
+            if (second >= 0x800 && second < 0xfff) {
+                Stg_retarget_angle_away(r, first, second);
             } else {
-                Stg_retarget_angle_toward(r, current, target);
-            }
-        }
-        if (current >= 0x800 && current < 0xfff) {
-            if (target < 0x800) {
-                Stg_retarget_angle_away(r, current, target);
+                Stg_retarget_angle_toward(r, first, second);
+            }
+        }
+        if (first >= 0x800 && first < 0xfff) {
+            if (second < 0x800) {
+                Stg_retarget_angle_away(r, first, second);
             } else {
-                Stg_retarget_angle_toward(r, current, target);
+                Stg_retarget_angle_toward(r, first, second);
             }
         }
~~~

## st11/text_801041A4 / Stg_track_player_pitch / arm-local-angles

Parent: mask-current-before-target. Stg_track_player_pitch 28/595, 456/456 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1591,11 +1591,12 @@
     /* first and second are the first and second angle arguments of the step calls: target then current in the
      * first arm, current then the new target in the second (each arm sets both before use) */
-    u16 first, second;
+
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
+        u16 first, second;
         if ((s16)r->f368 != (s16)r->f328) {
+            first = r->f368 & 0xfff;
             second = r->f328 & 0xfff;
-            first = r->f368 & 0xfff;
             if (first < 0x800) {
                 if (second >= 0x800 && second < 0xfff) {
@@ -1614,4 +1615,5 @@
         }
     } else {
+        u16 first, second;
         first = r->f328 & 0xfff;
         pl->fC4 = pl->pos;
~~~

## st11/text_801041A4 / Stg_track_player_pitch / arm-local-current-first

Parent: arm-local-angles. Stg_track_player_pitch 28/635, 456/456 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1597,6 +1597,6 @@
         u16 first, second;
         if ((s16)r->f368 != (s16)r->f328) {
+            second = r->f328 & 0xfff;
             first = r->f368 & 0xfff;
-            second = r->f328 & 0xfff;
             if (first < 0x800) {
                 if (second >= 0x800 && second < 0xfff) {
~~~

## st09/ground_objects / Stg_enemy_hit_step / tail-bearing-member

Parent: actual-pair-member. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -3103,6 +3103,8 @@
 /* The same function as st13's Stg_enemy_hit_step (identical asm: tools/families.py). */
 /* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
+typedef struct { StgSub sub; s16 f350; u16 f352; StgPos position; s16 reserved35C[6]; u32 hit_word; u32 flags36C; SVECTOR bearing; } StgHitTail;
+STATIC_ASSERT(STG_OFF(StgHitTail, position) == 12, hit_tail_pos);
 s32 Stg_enemy_hit_step(StgRec *rec) {
-    StgPos *pair;
+    StgHitTail *tail;
     u32 hit_word;
     u32 damage;
@@ -3112,5 +3114,5 @@

     ret = 0;
-    pair = &rec->f354; /* PS1-layout: the tail of the record from +0x348 */
+    tail = (StgHitTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
     hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
     damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
@@ -3118,5 +3120,5 @@
     if (damage != 0 && (hit_word & 0x38000000)) {
         u32 life_left;
-        rec->f354.w = (u16)rec->f354.w + damage;
+        tail->position.w = (u16)tail->position.w + damage;
         rec->fB2 = rec->f6E;
         life_left = (u16)rec->f6E - damage;
@@ -3125,24 +3127,24 @@
             rec->f6E = 0;
         }
-        hit = func_80031F84(&rec->pos, (u8 *)&rec->f370, rec->f56, 0);
-        STG_SET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y, hit);
+        hit = func_80031F84(&rec->pos, (u8 *)&tail->bearing, rec->f56, 0);
+        STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
         rec->f15E = 0x7FFF;
-        if (limit < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
+        if (limit < (s32)(u16)tail->position.w || (ret = 1, rec->f6E == 0)) {
             ret = -1;
-            rec->f354.w = 0;
+            tail->position.w = 0;
             func_8001A050(0xA2, &rec->pos);
-            if (PS1_GET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y) & 0xFFFF0000) {
-                rec->sub.flags |= 0x10;
+            if (PS1_GET_HALF_PAIR_WORD(tail->position.x, tail->position.y) & 0xFFFF0000) {
+                tail->sub.flags |= 0x10;
             } else {
-                rec->sub.flags |= 8;
+                tail->sub.flags |= 8;
             }
         } else {
             func_8001A050(0xA0, &rec->pos);
         }
-        hit = PS1_GET_HALF_PAIR_WORD((*pair).x, (*pair).y);
+        hit = PS1_GET_HALF_PAIR_WORD(tail->position.x, tail->position.y);
         if (hit & 0xFFFF0000) {
-            STG_SET_HALF_PAIR_WORD((*pair).x, (*pair).y, hit + 0x800);
-        }
-        STG_SET_HALF_PAIR_WORD((*pair).x, (*pair).y, (u16)(*pair).x); /* the word keeps its low half: the high half is cleared */
+            STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit + 0x800);
+        }
+        STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, (u16)tail->position.x); /* the word keeps its low half: the high half is cleared */
     }
     return ret;
~~~

## st09/ground_objects / Stg_enemy_hit_step / same-record-vectors

Parent: tail-bearing-member. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -21,5 +21,5 @@
 #include "mojislot.h"
 #include "stage_id.h"
-s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
+s32 func_80031F84(SVECTOR *pos, SVECTOR *sub, s16 angle, s32 flag);
 typedef struct {
     u8 b[8];
@@ -3105,5 +3105,8 @@
 typedef struct { StgSub sub; s16 f350; u16 f352; StgPos position; s16 reserved35C[6]; u32 hit_word; u32 flags36C; SVECTOR bearing; } StgHitTail;
 STATIC_ASSERT(STG_OFF(StgHitTail, position) == 12, hit_tail_pos);
+typedef struct { u8 prefix[0x14]; SVECTOR pos; u8 reserved1C[0x32C]; StgHitTail hit; } StgHitRecord;
+STATIC_ASSERT(STG_OFF(StgHitRecord, hit.bearing) == 0x370, hit_bearing_offset);
 s32 Stg_enemy_hit_step(StgRec *rec) {
+    StgHitRecord *actor = (StgHitRecord *)rec;
     StgHitTail *tail;
     u32 hit_word;
@@ -3114,5 +3117,5 @@

     ret = 0;
-    tail = (StgHitTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
+    tail = &actor->hit; /* PS1-layout: the tail of the record from +0x348 */
     hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
     damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
@@ -3127,5 +3130,5 @@
             rec->f6E = 0;
         }
-        hit = func_80031F84(&rec->pos, (u8 *)&tail->bearing, rec->f56, 0);
+        hit = func_80031F84(&actor->pos, &actor->hit.bearing, rec->f56, 0);
         STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
         rec->f15E = 0x7FFF;
~~~

## st09/ground_objects / Stg_enemy_hit_step / same-record-hit-word

Parent: same-record-vectors. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -3118,5 +3118,5 @@
     ret = 0;
     tail = &actor->hit; /* PS1-layout: the tail of the record from +0x348 */
-    hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
+    hit_word = actor->hit.hit_word;
     damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
     limit = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]; /* PS1-layout: limit byte at descriptor +9 */
~~~

## st13/text_80104F90 / Stg_enemy_hit_step / tail-bearing-member

Parent: actual-pair-member. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -6389,6 +6389,8 @@
  * high half and returns -1; else sound 0xA0 and 1. Returns 0 without a step. */
 /* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
+typedef struct { StgSub sub; s16 f350; u16 f352; StgPos position; s16 reserved35C[6]; u32 hit_word; u32 flags36C; SVECTOR bearing; } StgHitTail;
+STATIC_ASSERT(STG_OFF(StgHitTail, position) == 12, hit_tail_pos);
 s32 Stg_enemy_hit_step(StgRec *rec) {
-    StgPos *pair;
+    StgHitTail *tail;
     u32 hit_word;
     u32 damage;
@@ -6398,5 +6400,5 @@

     ret = 0;
-    pair = &rec->f354; /* PS1-layout: the tail of the record from +0x348 */
+    tail = (StgHitTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
     hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
     damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
@@ -6404,5 +6406,5 @@
     if (damage != 0 && (hit_word & 0x38000000)) {
         u32 life_left;
-        rec->f354.w = (u16)rec->f354.w + damage;
+        tail->position.w = (u16)tail->position.w + damage;
         rec->fB2 = rec->f6E;
         life_left = (u16)rec->f6E - damage;
@@ -6411,24 +6413,24 @@
             rec->f6E = 0;
         }
-        hit = func_80031F84(&rec->pos, (u8 *)&rec->f370, rec->f56, 0);
-        STG_SET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y, hit);
+        hit = func_80031F84(&rec->pos, (u8 *)&tail->bearing, rec->f56, 0);
+        STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
         rec->f15E = 0x7FFF;
-        if (limit < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
+        if (limit < (s32)(u16)tail->position.w || (ret = 1, rec->f6E == 0)) {
             ret = -1;
-            rec->f354.w = 0;
+            tail->position.w = 0;
             func_8001A050(0xA2, &rec->pos);
-            if (PS1_GET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y) & 0xFFFF0000) {
-                rec->sub.flags |= 0x10;
+            if (PS1_GET_HALF_PAIR_WORD(tail->position.x, tail->position.y) & 0xFFFF0000) {
+                tail->sub.flags |= 0x10;
             } else {
-                rec->sub.flags |= 8;
+                tail->sub.flags |= 8;
             }
         } else {
             func_8001A050(0xA0, &rec->pos);
         }
-        hit = PS1_GET_HALF_PAIR_WORD((*pair).x, (*pair).y);
+        hit = PS1_GET_HALF_PAIR_WORD(tail->position.x, tail->position.y);
         if (hit & 0xFFFF0000) {
-            STG_SET_HALF_PAIR_WORD((*pair).x, (*pair).y, hit + 0x800);
-        }
-        STG_SET_HALF_PAIR_WORD((*pair).x, (*pair).y, (u16)(*pair).x); /* the word keeps its low half: the high half is cleared */
+            STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit + 0x800);
+        }
+        STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, (u16)tail->position.x); /* the word keeps its low half: the high half is cleared */
     }
     return ret;
~~~

## st13/text_80104F90 / Stg_enemy_hit_step / same-record-vectors

Parent: tail-bearing-member. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4340,5 +4340,5 @@
 extern u32 D_80118490[];
 void Stg_actor_ground_follow(StgRec *arg0);
-s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
+s32 func_80031F84(SVECTOR *pos, SVECTOR *sub, s16 angle, s32 flag);

 /* The small groups the handler keeps registers on (PS1-layout, offsets from the record start in the comments). */
@@ -6391,5 +6391,8 @@
 typedef struct { StgSub sub; s16 f350; u16 f352; StgPos position; s16 reserved35C[6]; u32 hit_word; u32 flags36C; SVECTOR bearing; } StgHitTail;
 STATIC_ASSERT(STG_OFF(StgHitTail, position) == 12, hit_tail_pos);
+typedef struct { u8 prefix[0x14]; SVECTOR pos; u8 reserved1C[0x32C]; StgHitTail hit; } StgHitRecord;
+STATIC_ASSERT(STG_OFF(StgHitRecord, hit.bearing) == 0x370, hit_bearing_offset);
 s32 Stg_enemy_hit_step(StgRec *rec) {
+    StgHitRecord *actor = (StgHitRecord *)rec;
     StgHitTail *tail;
     u32 hit_word;
@@ -6400,5 +6403,5 @@

     ret = 0;
-    tail = (StgHitTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
+    tail = &actor->hit; /* PS1-layout: the tail of the record from +0x348 */
     hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
     damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
@@ -6413,5 +6416,5 @@
             rec->f6E = 0;
         }
-        hit = func_80031F84(&rec->pos, (u8 *)&tail->bearing, rec->f56, 0);
+        hit = func_80031F84(&actor->pos, &actor->hit.bearing, rec->f56, 0);
         STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
         rec->f15E = 0x7FFF;
~~~

## st13/text_80104F90 / Stg_enemy_hit_step / same-record-hit-word

Parent: same-record-vectors. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -6404,5 +6404,5 @@
     ret = 0;
     tail = &actor->hit; /* PS1-layout: the tail of the record from +0x348 */
-    hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
+    hit_word = actor->hit.hit_word;
     damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
     limit = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]; /* PS1-layout: limit byte at descriptor +9 */
~~~

## st0a/woods_boss / Stg_woods_boss_step_circle / in-place-working-vector

Parent: readonly-vector-arguments. Stg_woods_boss_step_circle 0/0, 1092/1092 B, Stg_woods_boss_choose_attack 0/0, 592/592 B, St0a_woods_boss_pick_next_attack 0/0, 108/108 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -2611,5 +2611,5 @@
     u16 f44;        /* 0x484 */
     u8 pad46[0x22];
-    StgPosArr pos68;   /* 0x4A8 */
+    union { StgPos point; s16 values[4]; SVECTOR vec; } pos68;   /* 0x4A8 */
     StgPos32Arr fix70; /* 0x4B0 */
     u8 pad80[0x72];
@@ -3043,10 +3043,10 @@
         r->fix70.point = ((StgMove *)rec)->fix; /* PS1-layout */
         Position_add_rotated_offset(r->pos68.values, r->fix70.values, (rec->f56 + r->f42) & 0xFFF, 0x800, 0, 0);
-        turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(r->pos68.point), rec->f56, 0x20);
+        turn = func_80031BEC((SVECTOR *)&rec->pos, &r->pos68.vec, rec->f56, 0x20);
         rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
         r->f42 = (u16)((r->f42 - turn) & 0xFFF);
         r->pos68.point = D_80116248[0];
         r->fix70.point = D_80116250[0];
-        ang = (u16)rec->f64 + Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(D_80116248[0]), PS1_STGPOS_VECTOR_ARG(rec->pos));
+        ang = (u16)rec->f64 + Bearing_between_svec((SVECTOR *)D_80116248, (SVECTOR *)&rec->pos);
         Position_add_rotated_offset(r->pos68.values, r->fix70.values, ang & 0xFFF, 0x5000, 0, 0);
         r->fF2 |= 1;
@@ -3083,5 +3083,5 @@
                 height = &((PL_WORK *)D_800B51B0)->pos.y;
                 if (ABS(*height - rec->pos.y) < 0x200) {
-                    t = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), (SVECTOR *)&pl->pos, rec->f56, 0x80);
+                    t = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x80);
                     if ((ABS(t) < 0x80) && ((u32)rec->f80 <= 0x1FFFFF)) {
                         rec->f0D = 2;
@@ -3092,5 +3092,5 @@
                     }
                 } else {
-                    t = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), (SVECTOR *)&pl->pos, rec->f56, 0x600);
+                    t = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x600);
                     if (ABS(t) < 0x600) {
                         rec->f0D = 1;
~~~

## st0a/woods_boss / Stg_woods_boss_step_circle / in-place-both-vectors

Parent: in-place-working-vector. Stg_woods_boss_step_circle 38/581, 1104/1092 B, Stg_woods_boss_choose_attack 2/10, 592/592 B, St0a_woods_boss_pick_next_attack 5/25, 108/108 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -3018,4 +3018,6 @@
 void Stg_woods_boss_step_circle(StgRec *rec) {
     StgCircle440 *r = (StgCircle440 *)((u8 *)rec + 0x440); /* PS1-layout */
+    struct CirclePosition { u8 prefix[0x14]; SVECTOR pos; };
+    struct CirclePosition *circle = (struct CirclePosition *)rec;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     s32 turn;
@@ -3043,10 +3045,10 @@
         r->fix70.point = ((StgMove *)rec)->fix; /* PS1-layout */
         Position_add_rotated_offset(r->pos68.values, r->fix70.values, (rec->f56 + r->f42) & 0xFFF, 0x800, 0, 0);
-        turn = func_80031BEC((SVECTOR *)&rec->pos, &r->pos68.vec, rec->f56, 0x20);
+        turn = func_80031BEC(&circle->pos, &r->pos68.vec, rec->f56, 0x20);
         rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
         r->f42 = (u16)((r->f42 - turn) & 0xFFF);
         r->pos68.point = D_80116248[0];
         r->fix70.point = D_80116250[0];
-        ang = (u16)rec->f64 + Bearing_between_svec((SVECTOR *)D_80116248, (SVECTOR *)&rec->pos);
+        ang = (u16)rec->f64 + Bearing_between_svec((SVECTOR *)D_80116248, &circle->pos);
         Position_add_rotated_offset(r->pos68.values, r->fix70.values, ang & 0xFFF, 0x5000, 0, 0);
         r->fF2 |= 1;
@@ -3083,5 +3085,5 @@
                 height = &((PL_WORK *)D_800B51B0)->pos.y;
                 if (ABS(*height - rec->pos.y) < 0x200) {
-                    t = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x80);
+                    t = func_80031BEC(&circle->pos, (SVECTOR *)&pl->pos, rec->f56, 0x80);
                     if ((ABS(t) < 0x80) && ((u32)rec->f80 <= 0x1FFFFF)) {
                         rec->f0D = 2;
@@ -3092,5 +3094,5 @@
                     }
                 } else {
-                    t = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x600);
+                    t = func_80031BEC(&circle->pos, (SVECTOR *)&pl->pos, rec->f56, 0x600);
                     if (ABS(t) < 0x600) {
                         rec->f0D = 1;
~~~

## st0a/woods_boss / Stg_woods_boss_step_circle / in-place-global-and-record

Parent: in-place-both-vectors. Stg_woods_boss_step_circle 38/581, 1104/1092 B, Stg_woods_boss_choose_attack 2/10, 592/592 B, St0a_woods_boss_pick_next_attack 5/25, 108/108 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -2618,5 +2618,6 @@
 PS1_LAYOUT(StgCircle440, 0xF4);

-extern StgPos D_80116248[1];
+typedef union { StgPos point; SVECTOR vec; } StgCirclePosition;
+extern StgCirclePosition D_80116248[1];
 extern StgPos32 D_80116250[1];

@@ -2631,5 +2632,5 @@
     s32 cnt;

-    r->pos68 = D_80116248[0]; /* both read again below; a cached local changes 34 lines and grows the function from 780 to 812 bytes */
+    r->pos68 = D_80116248[0].point; /* both read again below; a cached local changes 34 lines and grows the function from 780 to 812 bytes */
     r->fix70 = D_80116250[0];
     ang = (u16)rec->f64 + Bearing_between_svec((SVECTOR *)D_80116248, (SVECTOR *)&rec->pos);
@@ -3048,7 +3049,7 @@
         rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
         r->f42 = (u16)((r->f42 - turn) & 0xFFF);
-        r->pos68.point = D_80116248[0];
+        r->pos68.point = D_80116248[0].point;
         r->fix70.point = D_80116250[0];
-        ang = (u16)rec->f64 + Bearing_between_svec((SVECTOR *)D_80116248, &circle->pos);
+        ang = (u16)rec->f64 + Bearing_between_svec(&D_80116248[0].vec, &circle->pos);
         Position_add_rotated_offset(r->pos68.values, r->fix70.values, ang & 0xFFF, 0x5000, 0, 0);
         r->fF2 |= 1;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / role-specific-position

Parent: BASE. Stg_jump_toward_player_step 35/196, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1705,5 +1705,6 @@
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
     SVECTOR *plpos;
-    StgFx *mypos;
+    SVECTOR *selfpos;
+    StgFx *effect;
     u16 rot;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -1714,11 +1715,11 @@
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
         D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
         plpos = (SVECTOR *)&pl->pos;
+        selfpos = (SVECTOR *)&rec->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, selfpos);
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
@@ -1726,5 +1727,5 @@
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
+        rec->f56 = Bearing_between_svec(selfpos, plpos);
         rec->f44 = (pl->pos.x - rec->pos.x) / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
@@ -1750,11 +1751,11 @@
         rec->state = 2;
     case 2:
-        mypos = (StgFx *)func_80031618();
-        if (mypos != NULL) {
-            mypos->kind = 7;
-            mypos->f2 = 0x80;
-            mypos->f3 = 0;
+        effect = (StgFx *)func_80031618();
+        if (effect != NULL) {
+            effect->kind = 7;
+            effect->f2 = 0x80;
+            effect->f3 = 0;
             func_8002FEA4((u8 *)rec, 0x1000, 0, 0);
-            mypos->f38 = rec->pos;
+            effect->f38 = rec->pos;
         }
         rec->f00 &= 0xFD;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / position-at-bearing

Parent: role-specific-position. Stg_jump_toward_player_step 35/196, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1717,8 +1717,8 @@
         D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
         plpos = (SVECTOR *)&pl->pos;
-        selfpos = (SVECTOR *)&rec->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
+        selfpos = (SVECTOR *)&rec->pos;
         PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, selfpos);
         if (rec->f0E & 0x40) {
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / typed-position-at-bearing

Parent: position-at-bearing. Stg_jump_toward_player_step 35/196, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1716,9 +1716,9 @@
         D_8011E9A0 = pl->pos;
         D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        plpos = PS1_STGPOS_VECTOR_ARG(pl->pos);
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        selfpos = (SVECTOR *)&rec->pos;
+        selfpos = PS1_STGPOS_VECTOR_ARG(rec->pos);
         PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, selfpos);
         if (rec->f0E & 0x40) {
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / ordered-x-load

Parent: BASE. Stg_lake_trigger_row_reached 8/245, 316/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1039,5 +1039,10 @@
         goto test_z;
     }
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        s32 player_x = *playerX;
+        hit = player_x < row->x;
+    }
     if (!hit) goto done;
     if (row->direction == 3) goto below;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / ordered-z-load

Parent: BASE. Stg_lake_trigger_row_reached 9/175, 320/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1044,5 +1044,8 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    {
+        s32 player_z = D_800B51C8[0];
+        hit = player_z < row->z;
+    }
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / ordered-coordinate-loads

Parent: ordered-z-load. Stg_lake_trigger_row_reached 10/165, 320/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1039,5 +1039,10 @@
         goto test_z;
     }
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    if (row->kind == 0) {
+        hit = *playerX > row->x;
+    } else {
+        s32 player_x = *playerX;
+        hit = player_x < row->x;
+    }
     if (!hit) goto done;
     if (row->direction == 3) goto below;
~~~

## st08/walkers_and_painter / Stg_track_place_record / motion-position

Parent: BASE. Stg_track_place_record 32/1264, 400/396 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1633,4 +1633,5 @@
  * FUNCTIONAL; equivalence test: src/pc/functest/st05_Stg_track_place_record.c. The st05 copy's C, ported unchanged (same asm). */
 void Stg_track_place_record(StgRec *rec) {
+    StgMotionArr *motion = (StgMotionArr *)rec;
     s8 sign = 1;
     u32 cosv; /* unsigned steps preserve the MIPS low-word coordinate updates */
@@ -1643,20 +1644,20 @@
     cosv = rcos(rec->fDE) * 8192;
     sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536; /* PS1-layout */
-    rec->f24 = sub->f18 * 65536; /* PS1-layout */
+    motion->fix.point.x = sub->f16 * 65536; /* PS1-layout */
+    motion->fix.point.z = sub->f18 * 65536; /* PS1-layout */
     if (rec->fD8 == 0) {
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
+        motion->fix.point.z -= sinv;
+        motion->fix.point.x += sign * cosv;
     } else if (rec->fD8 == 1) {
-        rec->f1C -= sinv;
-        rec->f24 -= sign * cosv;
+        motion->fix.point.x -= sinv;
+        motion->fix.point.z -= sign * cosv;
     } else if (rec->fD8 == 2) {
-        rec->f24 += sinv;
-        rec->f1C -= sign * cosv;
+        motion->fix.point.z += sinv;
+        motion->fix.point.x -= sign * cosv;
     } else {
-        rec->f1C += sinv;
-        rec->f24 += sign * cosv;
-    }
-    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
+        motion->fix.point.x += sinv;
+        motion->fix.point.z += sign * cosv;
+    }
+    func_80030150(motion->fix.values, motion->pos.values);
     rec->f56 = (sub->dir << 10) + sign * (u16)sub->f12;
 }
~~~

## st08/walkers_and_painter / Stg_track_place_record / word-array-position

Parent: motion-position. Stg_track_place_record 32/1264, 400/396 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1644,18 +1644,18 @@
     cosv = rcos(rec->fDE) * 8192;
     sinv = rsin(rec->fDE) * 8192;
-    motion->fix.point.x = sub->f16 * 65536; /* PS1-layout */
-    motion->fix.point.z = sub->f18 * 65536; /* PS1-layout */
+    motion->fix.values[0] = sub->f16 * 65536; /* PS1-layout */
+    motion->fix.values[2] = sub->f18 * 65536; /* PS1-layout */
     if (rec->fD8 == 0) {
-        motion->fix.point.z -= sinv;
-        motion->fix.point.x += sign * cosv;
+        motion->fix.values[2] -= sinv;
+        motion->fix.values[0] += sign * cosv;
     } else if (rec->fD8 == 1) {
-        motion->fix.point.x -= sinv;
-        motion->fix.point.z -= sign * cosv;
+        motion->fix.values[0] -= sinv;
+        motion->fix.values[2] -= sign * cosv;
     } else if (rec->fD8 == 2) {
-        motion->fix.point.z += sinv;
-        motion->fix.point.x -= sign * cosv;
+        motion->fix.values[2] += sinv;
+        motion->fix.values[0] -= sign * cosv;
     } else {
-        motion->fix.point.x += sinv;
-        motion->fix.point.z += sign * cosv;
+        motion->fix.values[0] += sinv;
+        motion->fix.values[2] += sign * cosv;
     }
     func_80030150(motion->fix.values, motion->pos.values);
~~~

## st08/walkers_and_painter / Stg_track_place_record / cell-direction

Parent: word-array-position. Stg_track_place_record 32/1264, 400/396 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1644,18 +1644,18 @@
     cosv = rcos(rec->fDE) * 8192;
     sinv = rsin(rec->fDE) * 8192;
-    motion->fix.values[0] = sub->f16 * 65536; /* PS1-layout */
-    motion->fix.values[2] = sub->f18 * 65536; /* PS1-layout */
-    if (rec->fD8 == 0) {
-        motion->fix.values[2] -= sinv;
-        motion->fix.values[0] += sign * cosv;
-    } else if (rec->fD8 == 1) {
-        motion->fix.values[0] -= sinv;
-        motion->fix.values[2] -= sign * cosv;
-    } else if (rec->fD8 == 2) {
-        motion->fix.values[2] += sinv;
-        motion->fix.values[0] -= sign * cosv;
+    motion->fix.point.x = sub->f16 * 65536; /* PS1-layout */
+    motion->fix.point.z = sub->f18 * 65536; /* PS1-layout */
+    if (sub->dir == 0) {
+        motion->fix.point.z -= sinv;
+        motion->fix.point.x += sign * cosv;
+    } else if (sub->dir == 1) {
+        motion->fix.point.x -= sinv;
+        motion->fix.point.z -= sign * cosv;
+    } else if (sub->dir == 2) {
+        motion->fix.point.z += sinv;
+        motion->fix.point.x -= sign * cosv;
     } else {
-        motion->fix.values[0] += sinv;
-        motion->fix.values[2] += sign * cosv;
+        motion->fix.point.x += sinv;
+        motion->fix.point.z += sign * cosv;
     }
     func_80030150(motion->fix.values, motion->pos.values);
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / part-brightness

Parent: BASE. Stg_update_multi_part_actor 2/10, 2076/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2154,5 +2154,6 @@
     actor->rot2 = actor->rot;
     if (tail->flags & 0x4000) {
-        for (i = 8; i >= 0; --i) actor->parts[i].w = 0x4210;
+        u32 brightness = 0x4210;
+        for (i = 8; i >= 0; --i) actor->parts[i].w = brightness;
     } else actor->f15E = 0x4210;
     PS1_P(StgMultipartActor, tail->companion)->f15E = 0x4210;
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / shared-brightness

Parent: part-brightness. Stg_update_multi_part_actor 35/900, 2068/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2148,4 +2148,5 @@
     u32 phase;
     s16 y;
+    u32 brightness = 0x4210;
     /* PS1-layout: complete actor view, including the tail at +0x380. */
     actor->fAD = actor->fAC;
@@ -2154,8 +2155,7 @@
     actor->rot2 = actor->rot;
     if (tail->flags & 0x4000) {
-        u32 brightness = 0x4210;
         for (i = 8; i >= 0; --i) actor->parts[i].w = brightness;
-    } else actor->f15E = 0x4210;
-    PS1_P(StgMultipartActor, tail->companion)->f15E = 0x4210;
+    } else actor->f15E = brightness;
+    PS1_P(StgMultipartActor, tail->companion)->f15E = brightness;
     tail->random = rand();
     Hud_life_gauge_blink_once();
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / next-state

Parent: BASE. Stg_update_multi_part_actor 19/835, 2064/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2184,6 +2184,7 @@
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        if (actor->f09 == 0) actor->f09 = 2;
-        else actor->f09 = 0;
+        u32 next_state = 2;
+        if (actor->f09 != 0) next_state = 0;
+        actor->f09 = next_state;
         *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
         tail->flags &= ~1;
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / part-brightness-next-state

Parent: next-state. Stg_update_multi_part_actor 17/815, 2064/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2154,5 +2154,6 @@
     actor->rot2 = actor->rot;
     if (tail->flags & 0x4000) {
-        for (i = 8; i >= 0; --i) actor->parts[i].w = 0x4210;
+        u32 brightness = 0x4210;
+        for (i = 8; i >= 0; --i) actor->parts[i].w = brightness;
     } else actor->f15E = 0x4210;
     PS1_P(StgMultipartActor, tail->companion)->f15E = 0x4210;
~~~

## st0b/effects_and_shots / Stg_aim_state_start / first-allocation-inputs

Parent: BASE. Stg_aim_state_start 18/553, 364/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4157,7 +4157,11 @@
         fx->f2 = 0x15;
         fx->f3 = 0;
-        fx->f0D = 0;
-        fx->f0C = rec->f01;
-        fx->f06 |= 0x20;
+        {
+            u8 owner = rec->f01;
+            u8 flags = fx->f06;
+            fx->f0D = 0;
+            fx->f0C = owner;
+            fx->f06 = flags | 0x20;
+        }
     }
     fx = (StgFx *)func_80031618();
~~~

## st0b/effects_and_shots / Stg_aim_state_start / second-allocation-inputs

Parent: BASE. Stg_aim_state_start 22/548, 364/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4163,9 +4163,11 @@
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
+        u8 flags;
         fx->f2 = 0x15;
+        flags = fx->f06;
         fx->kind = 1;
         fx->f3 = 1;
         fx->f0C = rec->f01;
-        fx->f06 |= 0x20;
+        fx->f06 = flags | 0x20;
     }
     aim->f28 = PS1_A(Stg_rowtab_create(rec, 2, PS1_A(&rec->pos)));
~~~

## st0b/effects_and_shots / Stg_aim_state_start / both-allocation-inputs

Parent: second-allocation-inputs. Stg_aim_state_start 18/553, 364/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4157,7 +4157,11 @@
         fx->f2 = 0x15;
         fx->f3 = 0;
-        fx->f0D = 0;
-        fx->f0C = rec->f01;
-        fx->f06 |= 0x20;
+        {
+            u8 owner = rec->f01;
+            u8 flags = fx->f06;
+            fx->f0D = 0;
+            fx->f0C = owner;
+            fx->f06 = flags | 0x20;
+        }
     }
     fx = (StgFx *)func_80031618();
~~~

## st0d/text / Stg_aim_state_start / first-allocation-inputs

Parent: BASE. Stg_aim_state_start 18/553, 364/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2416,7 +2416,11 @@
         fx->f2 = 0x15;
         fx->f3 = 0;
-        fx->f0D = 0;
-        fx->f0C = rec->f01;
-        fx->f06 |= 0x20;
+        {
+            u8 owner = rec->f01;
+            u8 flags = fx->f06;
+            fx->f0D = 0;
+            fx->f0C = owner;
+            fx->f06 = flags | 0x20;
+        }
     }
     fx = (StgFx *)func_80031618();
~~~

## st0d/text / Stg_aim_state_start / second-allocation-inputs

Parent: BASE. Stg_aim_state_start 22/548, 364/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2422,9 +2422,11 @@
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
+        u8 flags;
         fx->f2 = 0x15;
+        flags = fx->f06;
         fx->kind = 1;
         fx->f3 = 1;
         fx->f0C = rec->f01;
-        fx->f06 |= 0x20;
+        fx->f06 = flags | 0x20;
     }
     aim->f28 = PS1_A(Stg_rowtab_create(rec, 2, PS1_A(&rec->pos)));
~~~

## st0d/text / Stg_aim_state_start / both-allocation-inputs

Parent: second-allocation-inputs. Stg_aim_state_start 18/553, 364/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2416,7 +2416,11 @@
         fx->f2 = 0x15;
         fx->f3 = 0;
-        fx->f0D = 0;
-        fx->f0C = rec->f01;
-        fx->f06 |= 0x20;
+        {
+            u8 owner = rec->f01;
+            u8 flags = fx->f06;
+            fx->f0D = 0;
+            fx->f0C = owner;
+            fx->f06 = flags | 0x20;
+        }
     }
     fx = (StgFx *)func_80031618();
~~~

## st0b/scene_and_near_actors / St0b_step_turret_sweep_fire / cooldown-on-success

Parent: BASE. St0b_step_turret_sweep_fire 31/1849, 744/748 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2756,4 +2756,5 @@
                     shot = (StgMove *)func_80031518();
                     if (shot != NULL) {
+                        entry->cooldown = 0x14;
                         ((StgRec *)shot)->f00 = 3;
                         ((StgRec *)shot)->f02 = 6;
@@ -2764,5 +2765,4 @@
                         shot->fix.z = (u32)(s32)shot->pos.z << 16;
                         ((StgRec *)shot)->f64 = (rec->f56 + entry->angle + 0x800) & 0xFFF;
-                        entry->cooldown = 0x14;
                         Position_add_rotated_offset((s16 *)&shot->pos, (s32 *)&shot->fix, ((StgRec *)shot)->f64, D_8011ABCC * 16, D_8011ABCE * 16, D_8011ABD0 * 16);
                         ((StgRec *)shot)->f9C = Math_horizontal_distance((s16 *)&pl->pos, (s16 *)&rec->pos) / 24;
~~~

## st0b/scene_and_near_actors / St0b_step_turret_sweep_fire / signed-heading

Parent: BASE. St0b_step_turret_sweep_fire 29/1225, 752/748 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2752,5 +2752,6 @@
             if (((entry->angle + entry->turn + 0x190) & 0xFFF) < 0x320) {
                 entry->angle = (entry->angle + entry->turn) & 0xFFF;
-                aim = func_80031BEC(PS1_P(SVECTOR, PS1_A(rec->f180) + (8 - blk->index) * 8) /* PS1-layout */, (SVECTOR *)&pl->pos, (rec->f56 + entry->angle + 0x800) & 0xFFF, 0x800);
+                aim = (s16)rec->f56 + entry->angle;
+                aim = func_80031BEC(PS1_P(SVECTOR, PS1_A(rec->f180) + (8 - blk->index) * 8) /* PS1-layout */, (SVECTOR *)&pl->pos, (aim + 0x800) & 0xFFF, 0x800);
                 if (entry->cooldown == 0 && (u16)((u32)aim + 0x9F) < 0x7F) {
                     shot = (StgMove *)func_80031518();
~~~

## st0b/scene_and_near_actors / St0b_step_turret_sweep_fire / cooldown-and-signed-heading

Parent: signed-heading. St0b_step_turret_sweep_fire 37/2264, 744/748 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2757,4 +2757,5 @@
                     shot = (StgMove *)func_80031518();
                     if (shot != NULL) {
+                        entry->cooldown = 0x14;
                         ((StgRec *)shot)->f00 = 3;
                         ((StgRec *)shot)->f02 = 6;
@@ -2765,5 +2766,4 @@
                         shot->fix.z = (u32)(s32)shot->pos.z << 16;
                         ((StgRec *)shot)->f64 = (rec->f56 + entry->angle + 0x800) & 0xFFF;
-                        entry->cooldown = 0x14;
                         Position_add_rotated_offset((s16 *)&shot->pos, (s32 *)&shot->fix, ((StgRec *)shot)->f64, D_8011ABCC * 16, D_8011ABCE * 16, D_8011ABD0 * 16);
                         ((StgRec *)shot)->f9C = Math_horizontal_distance((s16 *)&pl->pos, (s16 *)&rec->pos) / 24;
~~~

## st0b/scene_and_near_actors / Stg_waypoint_component_step / per-axis-arrival

Parent: BASE. Stg_waypoint_component_step 42/1055, 1260/1252 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2632,9 +2632,6 @@
         func_8002FEA4((u8 *)actor, actor->speed, 0, 0);
         target = PS1_P(StgPos, tail->end.waypoint);
-        px = actor->pos.x + 0x200;
-        pz = actor->pos.z + 0x200;
-        dx = px - target->x;
-        pz -= target->z;
-        if ((u32)dx < 0x400 && (u32)pz < 0x400) {
+        if ((u32)(actor->pos.x + 0x200 - target->x) < 0x400 &&
+            (u32)(actor->pos.z + 0x200 - target->z) < 0x400) {
             tail->f384++;
             if (*(s16 *)((u8 *)PS1_P(u8, tail->end.waypoint) + 0xE) < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
~~~

## st0b/scene_and_near_actors / Stg_waypoint_component_step / per-arm-speed-store

Parent: BASE. Stg_waypoint_component_step 39/2160, 1244/1252 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2619,13 +2619,10 @@
             speed = actor->speed;
             if (speed != 0) {
-                speed -= 0x40;
-                goto store_speed1;
+                actor->speed = speed - 0x40;
             }
         } else {
             speed = actor->speed;
             if (speed < 0x300) {
-                speed += 0x20;
-store_speed1:
-                actor->speed = speed;
+                actor->speed = speed + 0x20;
             }
         }
@@ -2656,13 +2653,10 @@
             speed = actor->speed;
             if (speed != 0) {
-                speed -= 0x40;
-                goto store_speed2;
+                actor->speed = speed - 0x40;
             }
         } else {
             speed = actor->speed;
             if (speed < 0x300) {
-                speed += 0x20;
-store_speed2:
-                actor->speed = speed;
+                actor->speed = speed + 0x20;
             }
             speed = actor->speed;
~~~

## st0b/scene_and_near_actors / Stg_waypoint_component_step / both-per-arm

Parent: per-arm-speed-store. Stg_waypoint_component_step 36/2215, 1252/1252 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2629,9 +2629,6 @@
         func_8002FEA4((u8 *)actor, actor->speed, 0, 0);
         target = PS1_P(StgPos, tail->end.waypoint);
-        px = actor->pos.x + 0x200;
-        pz = actor->pos.z + 0x200;
-        dx = px - target->x;
-        pz -= target->z;
-        if ((u32)dx < 0x400 && (u32)pz < 0x400) {
+        if ((u32)(actor->pos.x + 0x200 - target->x) < 0x400 &&
+            (u32)(actor->pos.z + 0x200 - target->z) < 0x400) {
             tail->f384++;
             if (*(s16 *)((u8 *)PS1_P(u8, tail->end.waypoint) + 0xE) < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
~~~

## st13/text_80104F90 / Stg_actor_variant_step / normal-control

Parent: BASE. Stg_actor_variant_step 0/0, 2324/2324 B.

Identical C to the parent.

## st13/text_80104F90 / Stg_actor_variant_step / declared-hit-and-state-words

Parent: BASE. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4387,5 +4387,5 @@
         rec->f1D8--;
     }
-    dmg = *(u32 *)((u8 *)rec + 0x350) & PSX_TAG_ADDR_MASK; /* PS1-layout: word over f350 and f352 */
+    dmg = PS1_GET_HALF_PAIR_WORD(rec->f350, rec->f352) & PSX_TAG_ADDR_MASK; /* PS1-layout: word over f350 and f352 */
     if (dmg != 0) {
         if (rec->f09 == 1) {
@@ -4400,5 +4400,5 @@
         } else {
             rec->f15E = 0x7FFF;
-            if ((!(rec->fCA & 0x10) && (u16)rec->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) || (*(u32 *)((u8 *)rec + 0x350) /* PS1-layout */ & 0x20000000)) { /* PS1-layout: per-kind descriptor byte +9 */
+            if ((!(rec->fCA & 0x10) && (u16)rec->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) || (PS1_GET_HALF_PAIR_WORD(rec->f350, rec->f352) /* PS1-layout */ & 0x20000000)) { /* PS1-layout: per-kind descriptor byte +9 */
                 if (rec->f09 != 5) {
                     func_8001A050(0xA2, &rec->pos);
@@ -4509,5 +4509,5 @@
                 }
             }
-            if ((*(u32 *)((u8 *)rec + 8) /* PS1-layout: word over f08..f0B */ & 0xFFFF00) == 0x60000 && (u8)rec->fAC != 1) {
+            if ((PS1_GET_BYTE_QUAD_WORD(rec->f08, rec->f09, rec->state, rec->f0B) /* PS1-layout: word over f08..f0B */ & 0xFFFF00) == 0x60000 && (u8)rec->fAC != 1) {
                 rec->fAC = 1;
                 func_800322A8((u8 *)rec, 1, 0);
~~~

## st13/text_80104F90 / Stg_actor_variant_step / ground-follow-state

Parent: BASE. Stg_actor_variant_step 3/110, 2320/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4376,4 +4376,5 @@
     s32 r;
     u32 flags;
+    u32 mode;

     rec->fCA &= 0xF7;
@@ -4532,5 +4533,6 @@
         func_8001A050(0x15A, &rec->pos);
     }
-    if (!(rec->f09 >= 5 && rec->f09 < 7) && rec->f09 != 7) {
+    mode = rec->f09;
+    if (!(mode >= 5 && mode < 7) && mode != 7) {
         Stg_actor_ground_follow(rec);
     }
~~~

## st13/text_80104F90 / Stg_actor_variant_step / hit-and-ground-follow

Parent: ground-follow-state. Stg_actor_variant_step 3/110, 2320/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4388,5 +4388,5 @@
         rec->f1D8--;
     }
-    dmg = *(u32 *)((u8 *)rec + 0x350) & PSX_TAG_ADDR_MASK; /* PS1-layout: word over f350 and f352 */
+    dmg = PS1_GET_HALF_PAIR_WORD(rec->f350, rec->f352) & PSX_TAG_ADDR_MASK; /* PS1-layout: word over f350 and f352 */
     if (dmg != 0) {
         if (rec->f09 == 1) {
@@ -4401,5 +4401,5 @@
         } else {
             rec->f15E = 0x7FFF;
-            if ((!(rec->fCA & 0x10) && (u16)rec->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) || (*(u32 *)((u8 *)rec + 0x350) /* PS1-layout */ & 0x20000000)) { /* PS1-layout: per-kind descriptor byte +9 */
+            if ((!(rec->fCA & 0x10) && (u16)rec->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) || (PS1_GET_HALF_PAIR_WORD(rec->f350, rec->f352) /* PS1-layout */ & 0x20000000)) { /* PS1-layout: per-kind descriptor byte +9 */
                 if (rec->f09 != 5) {
                     func_8001A050(0xA2, &rec->pos);
@@ -4510,5 +4510,5 @@
                 }
             }
-            if ((*(u32 *)((u8 *)rec + 8) /* PS1-layout: word over f08..f0B */ & 0xFFFF00) == 0x60000 && (u8)rec->fAC != 1) {
+            if ((PS1_GET_BYTE_QUAD_WORD(rec->f08, rec->f09, rec->state, rec->f0B) /* PS1-layout: word over f08..f0B */ & 0xFFFF00) == 0x60000 && (u8)rec->fAC != 1) {
                 rec->fAC = 1;
                 func_800322A8((u8 *)rec, 1, 0);
~~~

## st13/text_80104F90 / Stg_spawn_pass / decode-list-at-cell

Parent: BASE. Stg_spawn_pass 145/6532, 892/932 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -2216,5 +2216,5 @@
     s32 count;
     s32 key;
-    StgSpawnRow *rows;
+    u32 rows;
     StgSpawnRow *row;
     s32 mi;
@@ -2232,5 +2232,5 @@
         if (Game_stage[0] == D_80117B44[mi].stage && D_800C1B61[0] == D_80117B44[mi].entry) {
             found = 1;
-            rows = PS1_P(StgSpawnRow, D_80117B44[mi].rows);
+            rows = D_80117B44[mi].rows;
             break;
         }
@@ -2248,5 +2248,5 @@
                     off = cell * 12;
                     key = *PS1_P(u32, IDX_TILE_NODE(off));
-                    row = rows;
+                    row = PS1_P(StgSpawnRow, rows);
                     do {
                         if (row->key == key) {
~~~

## st13/text_80104F90 / Stg_spawn_pass / index-per-map-cell

Parent: BASE. Stg_spawn_pass 142/6221, 856/932 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -2225,4 +2225,5 @@
     s32 cell;
     s32 off;
+    s32 which;
     s32 i;

@@ -2248,6 +2249,7 @@
                     off = cell * 12;
                     key = *PS1_P(u32, IDX_TILE_NODE(off));
-                    row = rows;
+                    which = 0;
                     do {
+                        row = &rows[which];
                         if (row->key == key) {
                             for (i = 0; i < 2; i++) {
@@ -2278,6 +2280,6 @@
                             D_800C1B8E[0]++;
                         }
-                        row++;
-                    } while (row->head != 0);
+                        which++;
+                    } while (rows[which].head != 0);
                 }
             }
~~~

## st13/text_80104F90 / Stg_spawn_pass / index-and-decode-at-cell

Parent: index-per-map-cell. Stg_spawn_pass 142/6221, 856/932 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -2216,5 +2216,5 @@
     s32 count;
     s32 key;
-    StgSpawnRow *rows;
+    u32 rows;
     StgSpawnRow *row;
     s32 mi;
@@ -2233,5 +2233,5 @@
         if (Game_stage[0] == D_80117B44[mi].stage && D_800C1B61[0] == D_80117B44[mi].entry) {
             found = 1;
-            rows = PS1_P(StgSpawnRow, D_80117B44[mi].rows);
+            rows = D_80117B44[mi].rows;
             break;
         }
@@ -2251,5 +2251,5 @@
                     which = 0;
                     do {
-                        row = &rows[which];
+                        row = &PS1_P(StgSpawnRow, rows)[which];
                         if (row->key == key) {
                             for (i = 0; i < 2; i++) {
@@ -2281,5 +2281,5 @@
                         }
                         which++;
-                    } while (rows[which].head != 0);
+                    } while (PS1_P(StgSpawnRow, rows)[which].head != 0);
                 }
             }
~~~

## st13/text_80104F90 / Stg_actor_variant_step / named-scalar-fields

Parent: hit-and-ground-follow. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4376,5 +4376,4 @@
     s32 r;
     u32 flags;
-    u32 mode;

     rec->fCA &= 0xF7;
@@ -4448,6 +4447,6 @@
         }
     } else if (!(rec->f09 >= 2 && rec->f09 < 4) && !(rec->f09 >= 4 && rec->f09 < 6) && !(rec->fCA & 0x10) && rec->f09 != 8) {
-        if (*(s8 *)((u8 *)rec + 0x386) != 0) { /* PS1-layout */
-            *(s8 *)((u8 *)rec + 0x386) -= 1; /* PS1-layout */
+        if (rec->f386 != 0) { /* PS1-layout */
+            rec->f386 -= 1; /* PS1-layout */
         }
         if (rec->fCA & 8) {
@@ -4457,5 +4456,5 @@
                         rec->f09 = 1;
                         rec->state = 0;
-                    } else if ((u32)rec->f80 <= 0x1E847 && *(s8 *)((u8 *)rec + 0x386) == 0) { /* PS1-layout */
+                    } else if ((u32)rec->f80 <= 0x1E847 && rec->f386 == 0) { /* PS1-layout */
                         if (rec->f03 != 2) {
                             rec->f09 = 3;
@@ -4488,10 +4487,10 @@
                     rec->state = 6;
                     if (!(rec->fCA & 0x80)) {
-                        *((u8 *)rec + 0xCB) = 0; /* PS1-layout */
+                        rec->fCB = 0; /* PS1-layout */
                         rec->fCA |= 0x80;
                     }
                     rec->f382 = 0x10;
                     if ((u32)rec->f80 <= 0x1E847) {
-                        if (*(s8 *)((u8 *)rec + 0x386) == 0) { /* PS1-layout */
+                        if (rec->f386 == 0) { /* PS1-layout */
                             if (rec->f03 != 2) {
                                 rec->f09 = 3;
@@ -4520,5 +4519,5 @@
                 rec->f0F = 0;
                 rec->f385 = 0x78;
-                *((u8 *)rec + 0x384) = 0; /* PS1-layout */
+                rec->f384 = 0; /* PS1-layout */
                 rec->fCA &= 0x7E;
             }
@@ -4533,6 +4532,5 @@
         func_8001A050(0x15A, &rec->pos);
     }
-    mode = rec->f09;
-    if (!(mode >= 5 && mode < 7) && mode != 7) {
+    if (!(rec->f09 >= 5 && rec->f09 < 7) && rec->f09 != 7) {
         Stg_actor_ground_follow(rec);
     }
@@ -4544,12 +4542,12 @@
             /* matching: the copy and the call are written in each arm (the last arg is 0x80 here, 0 in the others); a shared call takes another form */
             *(StgPos *)s = *(StgPos *)&rec->f180[0];
-            func_800341BC((u8 *)s, 0x50, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0x80);
+            func_800341BC((u8 *)s, 0x50, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, (s8)rec->f73 /* PS1-layout */ | 0x04080000, 0x800000, 0x80);
         } else {
             *(StgPos *)s = *(StgPos *)&rec->f180[0];
-            func_800341BC((u8 *)s, 0x50, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0);
+            func_800341BC((u8 *)s, 0x50, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, (s8)rec->f73 /* PS1-layout */ | 0x04080000, 0x800000, 0);
         }
     } else {
         *(StgPos *)s = *(StgPos *)&rec->f180[0];
-        func_800341BC((u8 *)s, 0x50, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0);
+        func_800341BC((u8 *)s, 0x50, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, (s8)rec->f73 /* PS1-layout */ | 0x04080000, 0x800000, 0);
     }
     if (c4->f6 & 2) {
~~~

## st13/text_80104F90 / Stg_actor_variant_step / effect-vector-member

Parent: BASE. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4365,8 +4365,18 @@
  * instead, the code names the record's field.
  * Slot 1 of the actor variant's state table (D_80118480), after Stg_actor_variant_init: the per-frame step. */
+
+typedef struct {
+    SVECTOR effect;
+    u8 hit[8];
+    u8 bearing[8];
+    u8 second[0x22];
+    s16 f382;
+} St13VariantEffect;
+PS1_LAYOUT(St13VariantEffect, 0x3C);
+
 void Stg_actor_variant_step(StgRec *rec) {
     SVECTOR ofs;
     VECTOR rot;
-    StgTail348 *s = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
+    St13VariantEffect *s = (St13VariantEffect *)((u8 *)rec + 0x348); /* PS1-layout */
     St13GrpC4 *c4 = (St13GrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
     St13Grp1D8 *cnt = (St13Grp1D8 *)((u8 *)rec + 0x1D8); /* PS1-layout */
@@ -4467,5 +4477,5 @@
                             ((u8 *)rec)[0x64] = 0; /* PS1-layout */
                         }
-                        s->u38.h.f382 = 0x80;
+                        s->f382 = 0x80;
                     } else {
                         rec->f09 = 0;
@@ -4475,5 +4485,5 @@
                             c4->f6 |= 0x80;
                         }
-                        s->u38.h.f382 = 0x10;
+                        s->f382 = 0x10;
                         if (rec->f03 != 2 && !(c4->f6 & 1)) {
                             rec->f09 = 4;
@@ -4504,5 +4514,5 @@
                             }
                             c4->f6 &= 0x7F;
-                            s->u38.h.f382 = 0x80;
+                            s->f382 = 0x80;
                         }
                     }
@@ -4541,12 +4551,12 @@
         if (!(rec->f00 & 2)) {
             /* matching: the copy and the call are written in each arm (the last arg is 0x80 here, 0 in the others); a shared call takes another form */
-            *(StgPos *)s = *(StgPos *)&rec->f180[0];
+            s->effect = rec->f180[0];
             func_800341BC((u8 *)s, 0x50, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0x80);
         } else {
-            *(StgPos *)s = *(StgPos *)&rec->f180[0];
+            s->effect = rec->f180[0];
             func_800341BC((u8 *)s, 0x50, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0);
         }
     } else {
-        *(StgPos *)s = *(StgPos *)&rec->f180[0];
+        s->effect = rec->f180[0];
         func_800341BC((u8 *)s, 0x50, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0);
     }
@@ -4556,12 +4566,12 @@
         ofs.vz = -0x20;
         ApplyMatrix((MATRIX *)((u8 *)rec + 0x228) /* PS1-layout */, &ofs, &rot);
-        ((StgPos *)s)->x = rec->f180[2].vx + rot.vx;
-        ((StgPos *)s)->y = rec->f180[2].vy + rot.vy;
-        ((StgPos *)s)->z = rec->f180[2].vz + rot.vz;
+        s->effect.vx = rec->f180[2].vx + rot.vx;
+        s->effect.vy = rec->f180[2].vy + rot.vy;
+        s->effect.vz = rec->f180[2].vz + rot.vz;
         func_800341BC((u8 *)s, 0x28, 0, 0x8000, rec->f01, (u8 *)s + 0x18 /* PS1-layout */, c4->f4 | 0x05080000, 0, 0x80);
         ApplyMatrix((MATRIX *)((u8 *)rec + 0x268) /* PS1-layout */, &ofs, &rot);
-        ((StgPos *)s)->x = rec->f180[4].vx + rot.vx;
-        ((StgPos *)s)->y = rec->f180[4].vy + rot.vy;
-        ((StgPos *)s)->z = rec->f180[4].vz + rot.vz;
+        s->effect.vx = rec->f180[4].vx + rot.vx;
+        s->effect.vy = rec->f180[4].vy + rot.vy;
+        s->effect.vz = rec->f180[4].vz + rot.vz;
         func_800341BC((u8 *)s, 0x28, 0, 0x8000, rec->f01, (u8 *)s + 0x18 /* PS1-layout */, c4->f4 | 0x05080000, 0, 0x80);
     }
~~~

## st13/text_80104F90 / Stg_actor_variant_step / typed-effect-arguments

Parent: effect-vector-member. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4418,5 +4418,5 @@
                     cnt->f5 = 0x1E;
                     rec->f09 = 6;
-                    r = func_80031F84(&rec->pos, (u8 *)s + 0x10 /* PS1-layout */, rec->f56, 0);
+                    r = func_80031F84(&rec->pos, s->bearing, rec->f56, 0);
                     rec->f44 = 0xC0;
                     rec->f46 = -0xC0;
@@ -4552,12 +4552,12 @@
             /* matching: the copy and the call are written in each arm (the last arg is 0x80 here, 0 in the others); a shared call takes another form */
             s->effect = rec->f180[0];
-            func_800341BC((u8 *)s, 0x50, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0x80);
+            func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, s->hit, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0x80);
         } else {
             s->effect = rec->f180[0];
-            func_800341BC((u8 *)s, 0x50, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0);
+            func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, s->hit, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0);
         }
     } else {
         s->effect = rec->f180[0];
-        func_800341BC((u8 *)s, 0x50, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0);
+        func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, s->hit, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0);
     }
     if (c4->f6 & 2) {
@@ -4569,10 +4569,10 @@
         s->effect.vy = rec->f180[2].vy + rot.vy;
         s->effect.vz = rec->f180[2].vz + rot.vz;
-        func_800341BC((u8 *)s, 0x28, 0, 0x8000, rec->f01, (u8 *)s + 0x18 /* PS1-layout */, c4->f4 | 0x05080000, 0, 0x80);
+        func_800341BC((u8 *)&s->effect, 0x28, 0, 0x8000, rec->f01, s->second, c4->f4 | 0x05080000, 0, 0x80);
         ApplyMatrix((MATRIX *)((u8 *)rec + 0x268) /* PS1-layout */, &ofs, &rot);
         s->effect.vx = rec->f180[4].vx + rot.vx;
         s->effect.vy = rec->f180[4].vy + rot.vy;
         s->effect.vz = rec->f180[4].vz + rot.vz;
-        func_800341BC((u8 *)s, 0x28, 0, 0x8000, rec->f01, (u8 *)s + 0x18 /* PS1-layout */, c4->f4 | 0x05080000, 0, 0x80);
+        func_800341BC((u8 *)&s->effect, 0x28, 0, 0x8000, rec->f01, s->second, c4->f4 | 0x05080000, 0, 0x80);
     }
     if (rec->f03 != 2 && (rec->f00 & 2)) {
~~~

## st13/text_80104F90 / Stg_actor_variant_step / effect-and-named-fields

Parent: typed-effect-arguments. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4397,5 +4397,5 @@
         rec->f1D8--;
     }
-    dmg = *(u32 *)((u8 *)rec + 0x350) & PSX_TAG_ADDR_MASK; /* PS1-layout: word over f350 and f352 */
+    dmg = PS1_GET_HALF_PAIR_WORD(rec->f350, rec->f352) & PSX_TAG_ADDR_MASK; /* PS1-layout: word over f350 and f352 */
     if (dmg != 0) {
         if (rec->f09 == 1) {
@@ -4410,5 +4410,5 @@
         } else {
             rec->f15E = 0x7FFF;
-            if ((!(rec->fCA & 0x10) && (u16)rec->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) || (*(u32 *)((u8 *)rec + 0x350) /* PS1-layout */ & 0x20000000)) { /* PS1-layout: per-kind descriptor byte +9 */
+            if ((!(rec->fCA & 0x10) && (u16)rec->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) || (PS1_GET_HALF_PAIR_WORD(rec->f350, rec->f352) /* PS1-layout */ & 0x20000000)) { /* PS1-layout: per-kind descriptor byte +9 */
                 if (rec->f09 != 5) {
                     func_8001A050(0xA2, &rec->pos);
@@ -4457,6 +4457,6 @@
         }
     } else if (!(rec->f09 >= 2 && rec->f09 < 4) && !(rec->f09 >= 4 && rec->f09 < 6) && !(rec->fCA & 0x10) && rec->f09 != 8) {
-        if (*(s8 *)((u8 *)rec + 0x386) != 0) { /* PS1-layout */
-            *(s8 *)((u8 *)rec + 0x386) -= 1; /* PS1-layout */
+        if (rec->f386 != 0) { /* PS1-layout */
+            rec->f386 -= 1; /* PS1-layout */
         }
         if (rec->fCA & 8) {
@@ -4466,5 +4466,5 @@
                         rec->f09 = 1;
                         rec->state = 0;
-                    } else if ((u32)rec->f80 <= 0x1E847 && *(s8 *)((u8 *)rec + 0x386) == 0) { /* PS1-layout */
+                    } else if ((u32)rec->f80 <= 0x1E847 && rec->f386 == 0) { /* PS1-layout */
                         if (rec->f03 != 2) {
                             rec->f09 = 3;
@@ -4497,10 +4497,10 @@
                     rec->state = 6;
                     if (!(rec->fCA & 0x80)) {
-                        *((u8 *)rec + 0xCB) = 0; /* PS1-layout */
+                        rec->fCB = 0; /* PS1-layout */
                         rec->fCA |= 0x80;
                     }
                     rec->f382 = 0x10;
                     if ((u32)rec->f80 <= 0x1E847) {
-                        if (*(s8 *)((u8 *)rec + 0x386) == 0) { /* PS1-layout */
+                        if (rec->f386 == 0) { /* PS1-layout */
                             if (rec->f03 != 2) {
                                 rec->f09 = 3;
@@ -4519,5 +4519,5 @@
                 }
             }
-            if ((*(u32 *)((u8 *)rec + 8) /* PS1-layout: word over f08..f0B */ & 0xFFFF00) == 0x60000 && (u8)rec->fAC != 1) {
+            if ((PS1_GET_BYTE_QUAD_WORD(rec->f08, rec->f09, rec->state, rec->f0B) /* PS1-layout: word over f08..f0B */ & 0xFFFF00) == 0x60000 && (u8)rec->fAC != 1) {
                 rec->fAC = 1;
                 func_800322A8((u8 *)rec, 1, 0);
@@ -4529,5 +4529,5 @@
                 rec->f0F = 0;
                 rec->f385 = 0x78;
-                *((u8 *)rec + 0x384) = 0; /* PS1-layout */
+                rec->f384 = 0; /* PS1-layout */
                 rec->fCA &= 0x7E;
             }
@@ -4552,12 +4552,12 @@
             /* matching: the copy and the call are written in each arm (the last arg is 0x80 here, 0 in the others); a shared call takes another form */
             s->effect = rec->f180[0];
-            func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, s->hit, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0x80);
+            func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, s->hit, (s8)rec->f73 /* PS1-layout */ | 0x04080000, 0x800000, 0x80);
         } else {
             s->effect = rec->f180[0];
-            func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, s->hit, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0);
+            func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, s->hit, (s8)rec->f73 /* PS1-layout */ | 0x04080000, 0x800000, 0);
         }
     } else {
         s->effect = rec->f180[0];
-        func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, s->hit, *(s8 *)((u8 *)rec + 0x73) /* PS1-layout */ | 0x04080000, 0x800000, 0);
+        func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, s->hit, (s8)rec->f73 /* PS1-layout */ | 0x04080000, 0x800000, 0);
     }
     if (c4->f6 & 2) {
~~~

## st09/tile_triggers_and_shootables / Stg_watch_update / typed-event-target

Parent: BASE. Stg_watch_update 105/3746, 1216/1216 B.

~~~diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -233,4 +233,6 @@
  *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
  * At the end the four pad words are copied to their copies. */
+typedef struct { u8 prefix[0x14]; u32 event; } WatchTarget;
+PS1_LAYOUT(WatchTarget, 0x18);
 void Stg_watch_update(StgRec *rec) {
     /* PS1-layout: the words at 0x14 and 0x18 and the byte 0x1C of the record */
@@ -285,5 +287,5 @@
                                 notify:
                                     code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                    func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].event);
                                     break;
                                 }
@@ -329,5 +331,5 @@
                     }
                     if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].event);
                     }
                     code += 2;
~~~

## st09/tile_triggers_and_shootables / Stg_watch_update / one-pair-cursor

Parent: BASE. Stg_watch_update 108/3091, 1220/1216 B.

~~~diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -238,5 +238,5 @@
     u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
     StgWatch *ent = PS1_P(StgWatch, entry_addr);
-    u8 *code, *slot;
+    u8 *slot;

     if (ent->end != -1) {
@@ -248,41 +248,41 @@
                 if (dx < ent->w && dz < ent->h) {
                     if ((s8)((u8 *)watch_fields)[8] != -1 && (slot = D_8011E9E0, D_8011E9E1 != 0xFF)) { /* PS1-layout */
-                        code = slot + 1;
+
                         do {
                             ObjHdr *object;

-                            switch (Pool_class_of_id(code[0])) {
+                            switch (Pool_class_of_id(slot[1])) {
                             case 0x20:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_8011E9D4, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot[1]);
+                                if (STG_EDGE(D_800987E8, D_8011E9D4, slot[1]) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[object->kind])[object->sub])(object);
-                                code += 2;
+
                                 break;
                             case 0x40:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_8011E9D0, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot[1]);
+                                if (STG_EDGE(D_80098B20[0], D_8011E9D0, slot[1]) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[object->kind])[object->sub])(object);
-                                code += 2;
+
                                 break;
                             case 0x60:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_8011E9D8, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot[1]);
+                                if (STG_EDGE(D_800987CC, D_8011E9D8, slot[1]) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[object->kind])(object);
-                                code += 2;
+
                                 break;
                             case 0xE0:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_8011E9DC, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot[1]);
+                                if (STG_EDGE(D_800989CC, D_8011E9DC, slot[1]) != 0) {
                                 notify:
-                                    code += 2;
+
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                                     break;
@@ -290,12 +290,12 @@
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[object->kind])(object);
-                                code += 2;
+
                                 break;
                             default:
-                                code += 2;
+
                                 break;
                             }
                             slot += 2;
-                        } while (code[0] != 0xFF);
+                        } while (slot[1] != 0xFF);
                     }
                     watch_fields[1] = entry_addr;
@@ -303,9 +303,9 @@
                 }
             } else if (slot = D_8011E9E0, D_8011E9E1 != 0xFF) {
-                code = slot + 1;
+
                 do {
                     u32 cur, prev;

-                    switch (Pool_class_of_id(code[0])) {
+                    switch (Pool_class_of_id(slot[1])) {
                     case 0x20:
                         cur = D_800987E8;
@@ -325,14 +325,14 @@
                         break;
                     default:
-                        code += 2;
+
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if (STG_EDGE(cur, prev, slot[1]) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                     }
-                    code += 2;
+
                 next:
                     slot += 2;
-                } while (code[0] != 0xFF);
+                } while (slot[1] != 0xFF);
             }
             entry_addr += 0xC;
~~~

## st09/tile_triggers_and_shootables / Stg_watch_update / typed-target-and-pair

Parent: one-pair-cursor. Stg_watch_update 108/3091, 1220/1216 B.

~~~diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -233,4 +233,6 @@
  *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
  * At the end the four pad words are copied to their copies. */
+typedef struct { u8 prefix[0x14]; u32 event; } WatchTarget;
+PS1_LAYOUT(WatchTarget, 0x18);
 void Stg_watch_update(StgRec *rec) {
     /* PS1-layout: the words at 0x14 and 0x18 and the byte 0x1C of the record */
@@ -285,5 +287,5 @@
                                 notify:

-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                    func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].event);
                                     break;
                                 }
@@ -329,5 +331,5 @@
                     }
                     if (STG_EDGE(cur, prev, slot[1]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].event);
                     }
~~~

## st0e/switches_and_objects / Stg_watch_update / typed-event-target

Parent: BASE. Stg_watch_update 82/3090, 1216/1216 B.

~~~diff
--- src/ovl/st0e/switches_and_objects.c
+++ src/ovl/st0e/switches_and_objects.c
@@ -92,4 +92,6 @@
  *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
  * At the end the four pad words are copied to their copies. */
+typedef struct { u8 prefix[0x14]; u32 event; } WatchTarget;
+PS1_LAYOUT(WatchTarget, 0x18);
 void Stg_watch_update(StgRec *rec) {
     /* PS1-layout: the words at 0x14 and 0x18 and the byte 0x1C of the record */
@@ -143,5 +145,5 @@
                                 notify:
                                     code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
+                                    func_8001DA8C(PS1_P(WatchTarget, PS1_P(StgWatch, entry_addr)->targets)[(s8)slot[0]].event); /* PS1-layout */
                                     break;
                                 }
@@ -187,5 +189,5 @@
                     }
                     if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
+                        func_8001DA8C(PS1_P(WatchTarget, PS1_P(StgWatch, entry_addr)->targets)[(s8)slot[0]].event); /* PS1-layout */
                     }
                     code += 2;
~~~

## st0e/switches_and_objects / Stg_watch_update / one-pair-cursor

Parent: BASE. Stg_watch_update 89/2435, 1220/1216 B.

~~~diff
--- src/ovl/st0e/switches_and_objects.c
+++ src/ovl/st0e/switches_and_objects.c
@@ -96,5 +96,5 @@
     u32 *watch_fields = (u32 *)((u8 *)rec + 0x14);
     u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
-    u8 *code, *slot;
+    u8 *slot;

     if (PS1_P(StgWatch, entry_addr)->end != -1) {
@@ -106,41 +106,41 @@
                 if (dx < PS1_P(StgWatch, entry_addr)->w && dz < PS1_P(StgWatch, entry_addr)->h) {
                     if ((s8)((u8 *)watch_fields)[8] != -1 && (slot = D_80110CD8, D_80110CD9 != 0xFF)) { /* PS1-layout */
-                        code = slot + 1;
+
                         do {
                             ObjHdr *object;

-                            switch (Pool_class_of_id(code[0])) {
+                            switch (Pool_class_of_id(slot[1])) {
                             case 0x20:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_80110CCC, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot[1]);
+                                if (STG_EDGE(D_800987E8, D_80110CCC, slot[1]) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[object->kind])[object->sub])(object);
-                                code += 2;
+
                                 break;
                             case 0x40:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_80110CC8, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot[1]);
+                                if (STG_EDGE(D_80098B20[0], D_80110CC8, slot[1]) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[object->kind])[object->sub])(object);
-                                code += 2;
+
                                 break;
                             case 0x60:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_80110CD0, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot[1]);
+                                if (STG_EDGE(D_800987CC, D_80110CD0, slot[1]) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[object->kind])(object);
-                                code += 2;
+
                                 break;
                             case 0xE0:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_80110CD4, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot[1]);
+                                if (STG_EDGE(D_800989CC, D_80110CD4, slot[1]) != 0) {
                                 notify:
-                                    code += 2;
+
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
                                     break;
@@ -148,12 +148,12 @@
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[object->kind])(object);
-                                code += 2;
+
                                 break;
                             default:
-                                code += 2;
+
                                 break;
                             }
                             slot += 2;
-                        } while (code[0] != 0xFF);
+                        } while (slot[1] != 0xFF);
                     }
                     watch_fields[1] = entry_addr;
@@ -161,9 +161,9 @@
                 }
             } else if (slot = D_80110CD8, D_80110CD9 != 0xFF) {
-                code = slot + 1;
+
                 do {
                     u32 cur, prev;

-                    switch (Pool_class_of_id(code[0])) {
+                    switch (Pool_class_of_id(slot[1])) {
                     case 0x20:
                         cur = D_800987E8;
@@ -183,14 +183,14 @@
                         break;
                     default:
-                        code += 2;
+
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if (STG_EDGE(cur, prev, slot[1]) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
                     }
-                    code += 2;
+
                 next:
                     slot += 2;
-                } while (code[0] != 0xFF);
+                } while (slot[1] != 0xFF);
             }
             entry_addr += 0xC;
~~~

## st0e/switches_and_objects / Stg_watch_update / typed-target-and-pair

Parent: one-pair-cursor. Stg_watch_update 89/2435, 1220/1216 B.

~~~diff
--- src/ovl/st0e/switches_and_objects.c
+++ src/ovl/st0e/switches_and_objects.c
@@ -92,4 +92,6 @@
  *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
  * At the end the four pad words are copied to their copies. */
+typedef struct { u8 prefix[0x14]; u32 event; } WatchTarget;
+PS1_LAYOUT(WatchTarget, 0x18);
 void Stg_watch_update(StgRec *rec) {
     /* PS1-layout: the words at 0x14 and 0x18 and the byte 0x1C of the record */
@@ -143,5 +145,5 @@
                                 notify:

-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
+                                    func_8001DA8C(PS1_P(WatchTarget, PS1_P(StgWatch, entry_addr)->targets)[(s8)slot[0]].event); /* PS1-layout */
                                     break;
                                 }
@@ -187,5 +189,5 @@
                     }
                     if (STG_EDGE(cur, prev, slot[1]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
+                        func_8001DA8C(PS1_P(WatchTarget, PS1_P(StgWatch, entry_addr)->targets)[(s8)slot[0]].event); /* PS1-layout */
                     }
~~~

## st13/text_80104F90 / Stg_watch_update / typed-event-target

Parent: BASE. Stg_watch_update 105/3746, 1216/1216 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -172,4 +172,6 @@
  *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
  * At the end the four pad words are copied to their copies. */
+typedef struct { u8 prefix[0x14]; u32 event; } WatchTarget;
+PS1_LAYOUT(WatchTarget, 0x18);
 void Stg_watch_update(StgRec *rec) {
     /* PS1-layout: the words at 0x14 and 0x18 and the byte 0x1C of the record */
@@ -224,5 +226,5 @@
                                 notify:
                                     code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                    func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].event);
                                     break;
                                 }
@@ -268,5 +270,5 @@
                     }
                     if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].event);
                     }
                     code += 2;
~~~

## st13/text_80104F90 / Stg_watch_update / one-pair-cursor

Parent: BASE. Stg_watch_update 108/3091, 1220/1216 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -177,5 +177,5 @@
     u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
     StgWatch *ent = PS1_P(StgWatch, entry_addr);
-    u8 *code, *slot;
+    u8 *slot;

     if (ent->end != -1) {
@@ -187,41 +187,41 @@
                 if (dx < ent->w && dz < ent->h) {
                     if ((s8)((u8 *)watch_fields)[8] != -1 && (slot = D_80118C9C, D_80118C9D != 0xFF)) { /* PS1-layout */
-                        code = slot + 1;
+
                         do {
                             ObjHdr *object;

-                            switch (Pool_class_of_id(code[0])) {
+                            switch (Pool_class_of_id(slot[1])) {
                             case 0x20:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987E8, D_80118C90, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot[1]);
+                                if (STG_EDGE(D_800987E8, D_80118C90, slot[1]) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[object->kind])[object->sub])(object);
-                                code += 2;
+
                                 break;
                             case 0x40:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_80098B20[0], D_80118C8C, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot[1]);
+                                if (STG_EDGE(D_80098B20[0], D_80118C8C, slot[1]) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[object->kind])[object->sub])(object);
-                                code += 2;
+
                                 break;
                             case 0x60:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800987CC, D_80118C94, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot[1]);
+                                if (STG_EDGE(D_800987CC, D_80118C94, slot[1]) != 0) {
                                     goto notify;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[object->kind])(object);
-                                code += 2;
+
                                 break;
                             case 0xE0:
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(D_800989CC, D_80118C98, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot[1]);
+                                if (STG_EDGE(D_800989CC, D_80118C98, slot[1]) != 0) {
                                 notify:
-                                    code += 2;
+
                                     func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                                     break;
@@ -229,12 +229,12 @@
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[object->kind])(object);
-                                code += 2;
+
                                 break;
                             default:
-                                code += 2;
+
                                 break;
                             }
                             slot += 2;
-                        } while (code[0] != 0xFF);
+                        } while (slot[1] != 0xFF);
                     }
                     watch_fields[1] = entry_addr;
@@ -242,9 +242,9 @@
                 }
             } else if (slot = D_80118C9C, D_80118C9D != 0xFF) {
-                code = slot + 1;
+
                 do {
                     u32 cur, prev;

-                    switch (Pool_class_of_id(code[0])) {
+                    switch (Pool_class_of_id(slot[1])) {
                     case 0x20:
                         cur = D_800987E8;
@@ -264,14 +264,14 @@
                         break;
                     default:
-                        code += 2;
+
                         goto next;
                     }
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
+                    if (STG_EDGE(cur, prev, slot[1]) != 0) {
                         func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                     }
-                    code += 2;
+
                 next:
                     slot += 2;
-                } while (code[0] != 0xFF);
+                } while (slot[1] != 0xFF);
             }
             entry_addr += 0xC;
~~~

## st13/text_80104F90 / Stg_watch_update / typed-target-and-pair

Parent: one-pair-cursor. Stg_watch_update 108/3091, 1220/1216 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -172,4 +172,6 @@
  *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
  * At the end the four pad words are copied to their copies. */
+typedef struct { u8 prefix[0x14]; u32 event; } WatchTarget;
+PS1_LAYOUT(WatchTarget, 0x18);
 void Stg_watch_update(StgRec *rec) {
     /* PS1-layout: the words at 0x14 and 0x18 and the byte 0x1C of the record */
@@ -224,5 +226,5 @@
                                 notify:

-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                    func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].event);
                                     break;
                                 }
@@ -268,5 +270,5 @@
                     }
                     if (STG_EDGE(cur, prev, slot[1]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].event);
                     }
~~~

## st0b/effects_and_shots / Stg_fx_spawn_radial_burst / real-row-prefix

Parent: BASE. Stg_fx_spawn_radial_burst 94/2001, 508/520 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -5754,4 +5754,9 @@
     u16 f6;
     u32 f8;
+} StgSparkHead;
+PS1_LAYOUT(StgSparkHead, 0x0C);
+
+typedef struct {
+    StgSparkHead head;
     u8 fC;
     u8 fD;
@@ -5761,9 +5766,5 @@

 typedef struct {
-    s16 speed;
-    u16 f2;
-    u16 f4;
-    u16 f6;
-    u32 f8;
+    StgSparkHead head;
     u32 fC;
     u32 f10;
@@ -5772,12 +5773,5 @@

 /* The twelve bytes both spark rows begin with: the radial speed (scaled by rsin / rcos of the spark's angle), three halfwords the spark keeps as they are, and the word f8. */
-typedef struct {
-    s16 speed;
-    u16 f2;
-    u16 f4;
-    u16 f6;
-    u32 f8;
-} StgSparkHead;
-PS1_LAYOUT(StgSparkHead, 0x0C);
+

 typedef union {
@@ -5797,9 +5791,13 @@
     s16 *origin = (s16 *)pos;
     s32 angle = rand() & 0xFFF;
-    s32 step = 0x1000 / count;
+    s32 step;
     s32 i;
     StgFx *fx;
-    s16 *speed_row;
-
+    const StgSparkHead *row;
+
+    if (count == 0) {
+        PC_HOOK(break_trap, 0, 7);
+    }
+    step = 0x1000 / count;
     for (i = 0; i < count; i++) {
         fx = (StgFx *)func_80031618();
@@ -5815,22 +5813,20 @@
             if (kind != 0) {
                 StgSparkRowB *b = &D_8011BE0C[idx];
-
-                fx->f34 = b->f8;
-                *(u32 *)((u8 *)fx + 0x38) /* PS1-layout */ = b->fC;
-                *(u32 *)((u8 *)fx + 0x3C) /* PS1-layout */ = b->f10;
-                speed_row = (s16 *)b;
+                row = &b->head;
+                fx->f34 = b->head.f8;
+                STG_SET_HALF_PAIR_WORD(fx->f38.x, fx->f38.y, b->fC);
+                STG_SET_HALF_PAIR_WORD(fx->f38.z, fx->f38.w, b->f10);
             } else {
                 StgSparkRowA *a = &D_8011BD6C[idx];
-
-                fx->f14 = a->f8;
+                row = &a->head;
+                fx->f14 = a->head.f8;
                 fx->f22 = a->fC;
                 fx->f23 = a->fD;
-                speed_row = (s16 *)a;
             }
-            *(s16 *)((u8 *)fx + 0x28) /* PS1-layout */ = (rsin(angle) * speed_row[0]) >> 12;
-            *(s16 *)((u8 *)fx + 0x2C) /* PS1-layout */ = (rcos(angle) * speed_row[0]) >> 12;
-            *(u16 *)((u8 *)fx + 0x2A) /* PS1-layout */ = speed_row[1];
-            *(u16 *)((u8 *)fx + 0x2E) /* PS1-layout */ = speed_row[2];
-            fx->f24 = speed_row[3];
+            PS1_SET_WORD_HALF(fx->f28, 0, (rsin(angle) * row->speed) >> 12);
+            PS1_SET_WORD_HALF(fx->f2C, 0, (rcos(angle) * row->speed) >> 12);
+            PS1_SET_WORD_HALF(fx->f28, 1, row->f2);
+            PS1_SET_WORD_HALF(fx->f2C, 1, row->f4);
+            fx->f24 = row->f6;
         }
         angle += step + (rand() & 0x3F);
@@ -5862,10 +5858,10 @@
             if (kind != 0) {
                 row = (StgSparkRow *)&D_8011BE0C[idx];
-                fx->f34 = row->b.f8;
+                fx->f34 = row->b.head.f8;
                 STG_SET_HALF_PAIR_WORD(fx->f38.x, fx->f38.y, row->b.fC);
                 STG_SET_HALF_PAIR_WORD(fx->f38.z, fx->f38.w, row->b.f10);
             } else {
                 row = (StgSparkRow *)&D_8011BD6C[idx];
-                fx->f14 = row->a.f8;
+                fx->f14 = row->a.head.f8;
                 fx->f22 = row->a.fC;
                 fx->f23 = row->a.fD;
~~~

## st0b/effects_and_shots / Stg_fx_spawn_radial_burst / prefix-index-from-actor

Parent: real-row-prefix. Stg_fx_spawn_radial_burst 82/3661, 504/520 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -5812,5 +5812,5 @@
             fx->f20 = origin[2];
             if (kind != 0) {
-                StgSparkRowB *b = &D_8011BE0C[idx];
+                StgSparkRowB *b = &D_8011BE0C[fx->f0C];
                 row = &b->head;
                 fx->f34 = b->head.f8;
@@ -5818,5 +5818,5 @@
                 STG_SET_HALF_PAIR_WORD(fx->f38.z, fx->f38.w, b->f10);
             } else {
-                StgSparkRowA *a = &D_8011BD6C[idx];
+                StgSparkRowA *a = &D_8011BD6C[fx->f0C];
                 row = &a->head;
                 fx->f14 = a->head.f8;
~~~

## st0b/effects_and_shots / Stg_fx_spawn_radial_burst / prefix-index-from-actor-a

Parent: prefix-index-from-actor. Stg_fx_spawn_radial_burst 84/2241, 512/520 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -5812,5 +5812,5 @@
             fx->f20 = origin[2];
             if (kind != 0) {
-                StgSparkRowB *b = &D_8011BE0C[fx->f0C];
+                StgSparkRowB *b = &D_8011BE0C[idx];
                 row = &b->head;
                 fx->f34 = b->head.f8;
~~~

## st0e/switches_and_objects / Stg_fx_spawn_radial_burst / real-row-prefix

Parent: BASE. Stg_fx_spawn_radial_burst 94/2001, 508/520 B.

~~~diff
--- src/ovl/st0e/switches_and_objects.c
+++ src/ovl/st0e/switches_and_objects.c
@@ -2420,4 +2420,9 @@
     u16 f6;
     u32 f8;
+} StgSparkHead;
+PS1_LAYOUT(StgSparkHead, 0x0C);
+
+typedef struct {
+    StgSparkHead head;
     u8 fC;
     u8 fD;
@@ -2427,9 +2432,5 @@

 typedef struct {
-    s16 speed;
-    u16 f2;
-    u16 f4;
-    u16 f6;
-    u32 f8;
+    StgSparkHead head;
     u32 fC;
     u32 f10;
@@ -2438,12 +2439,5 @@

 /* The twelve bytes both spark rows begin with: the radial speed (scaled by rsin / rcos of the spark's angle), three halfwords the spark keeps as they are, and the word f8. */
-typedef struct {
-    s16 speed;
-    u16 f2;
-    u16 f4;
-    u16 f6;
-    u32 f8;
-} StgSparkHead;
-PS1_LAYOUT(StgSparkHead, 0x0C);
+

 typedef union {
@@ -2461,13 +2455,11 @@
  * row from one table (D_80110B3C), any other kind from a second one (D_80110BDC). */
 void Stg_fx_spawn_radial_burst(s32 kind, s32 idx, s32 count, void *pos) {
-    s16 *origin = pos;
+    s16 *origin = (s16 *)pos;
     s32 angle = rand() & 0xFFF;
     s32 step;
     s32 i;
     StgFx *fx;
-    StgSparkHead head; /* the row's common prefix, copied from the row's own type */
-    s16 speed_sin, speed_cos;
-
-    /* count 0: the asm's `div` traps (`break 7`) after the first draw; the PC build stops there (ps1_fatal), never dividing by zero */
+    const StgSparkHead *row;
+
     if (count == 0) {
         PC_HOOK(break_trap, 0, 7);
@@ -2486,36 +2478,21 @@
             fx->f20 = origin[2];
             if (kind != 0) {
-                const StgSparkRowB *b = &D_80110BDC[idx];
-
-                head.speed = b->speed;
-                head.f2 = b->f2;
-                head.f4 = b->f4;
-                head.f6 = b->f6;
-                fx->f34 = b->f8;
-                /* the row words +0xC / +0x10 over the four halfwords of f38, low half first */
-                fx->f38.x = (u16)b->fC;
-                fx->f38.y = (u16)(b->fC >> 16);
-                fx->f38.z = (u16)b->f10;
-                fx->f38.w = (u16)(b->f10 >> 16);
+                StgSparkRowB *b = &D_80110BDC[idx];
+                row = &b->head;
+                fx->f34 = b->head.f8;
+                STG_SET_HALF_PAIR_WORD(fx->f38.x, fx->f38.y, b->fC);
+                STG_SET_HALF_PAIR_WORD(fx->f38.z, fx->f38.w, b->f10);
             } else {
-                const StgSparkRowA *a = &D_80110B3C[idx];
-
-                head.speed = a->speed;
-                head.f2 = a->f2;
-                head.f4 = a->f4;
-                head.f6 = a->f6;
-                fx->f14 = a->f8;
+                StgSparkRowA *a = &D_80110B3C[idx];
+                row = &a->head;
+                fx->f14 = a->head.f8;
                 fx->f22 = a->fC;
                 fx->f23 = a->fD;
             }
-            /* the asm's halfword stores into the halves of the StgFx words f28 / f2C (+0x28, +0x2C, +0x2A, +0x2E, in its order), each as a masked
-             * store of the named word that keeps the other half (low half at the lower address, as on the PS1) */
-            speed_sin = (rsin(angle) * head.speed) >> 12;
-            fx->f28 = (fx->f28 & ~0xFFFF) | (u16)speed_sin;
-            speed_cos = (rcos(angle) * head.speed) >> 12;
-            fx->f2C = (fx->f2C & ~0xFFFFu) | (u16)speed_cos;
-            fx->f28 = (fx->f28 & 0xFFFF) | (s32)((u32)head.f2 << 16);
-            fx->f2C = (fx->f2C & 0xFFFFu) | ((u32)head.f4 << 16);
-            fx->f24 = head.f6;
+            PS1_SET_WORD_HALF(fx->f28, 0, (rsin(angle) * row->speed) >> 12);
+            PS1_SET_WORD_HALF(fx->f2C, 0, (rcos(angle) * row->speed) >> 12);
+            PS1_SET_WORD_HALF(fx->f28, 1, row->f2);
+            PS1_SET_WORD_HALF(fx->f2C, 1, row->f4);
+            fx->f24 = row->f6;
         }
         angle += step + (rand() & 0x3F);
@@ -2547,10 +2524,10 @@
             if (kind != 0) {
                 row = (StgSparkRow *)&D_80110BDC[idx];
-                fx->f34 = row->b.f8;
+                fx->f34 = row->b.head.f8;
                 STG_SET_HALF_PAIR_WORD(fx->f38.x, fx->f38.y, row->b.fC);
                 STG_SET_HALF_PAIR_WORD(fx->f38.z, fx->f38.w, row->b.f10);
             } else {
                 row = (StgSparkRow *)&D_80110B3C[idx];
-                fx->f14 = row->a.f8;
+                fx->f14 = row->a.head.f8;
                 fx->f22 = row->a.fC;
                 fx->f23 = row->a.fD;
~~~

## st0e/switches_and_objects / Stg_fx_spawn_radial_burst / prefix-index-from-actor

Parent: real-row-prefix. Stg_fx_spawn_radial_burst 82/3661, 504/520 B.

~~~diff
--- src/ovl/st0e/switches_and_objects.c
+++ src/ovl/st0e/switches_and_objects.c
@@ -2478,5 +2478,5 @@
             fx->f20 = origin[2];
             if (kind != 0) {
-                StgSparkRowB *b = &D_80110BDC[idx];
+                StgSparkRowB *b = &D_80110BDC[fx->f0C];
                 row = &b->head;
                 fx->f34 = b->head.f8;
@@ -2484,5 +2484,5 @@
                 STG_SET_HALF_PAIR_WORD(fx->f38.z, fx->f38.w, b->f10);
             } else {
-                StgSparkRowA *a = &D_80110B3C[idx];
+                StgSparkRowA *a = &D_80110B3C[fx->f0C];
                 row = &a->head;
                 fx->f14 = a->head.f8;
~~~

## st0e/switches_and_objects / Stg_fx_spawn_radial_burst / prefix-index-from-actor-a

Parent: prefix-index-from-actor. Stg_fx_spawn_radial_burst 84/2241, 512/520 B.

~~~diff
--- src/ovl/st0e/switches_and_objects.c
+++ src/ovl/st0e/switches_and_objects.c
@@ -2478,5 +2478,5 @@
             fx->f20 = origin[2];
             if (kind != 0) {
-                StgSparkRowB *b = &D_80110BDC[fx->f0C];
+                StgSparkRowB *b = &D_80110BDC[idx];
                 row = &b->head;
                 fx->f34 = b->head.f8;
~~~

## st09/tile_triggers_and_shootables / Stg_tile_trigger_wait / vertex-object

Parent: BASE. Stg_tile_trigger_wait 32/1294, 376/372 B.

~~~diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -662,5 +662,5 @@
 void Stg_tile_trigger_wait(StgRec *rec) {
     /* PS1-layout: the word at 0x44 of the record */
-    s16 v[0x1C];
+    SVECTOR vertices;
     Fx28 *p;
     u8 t;
@@ -688,9 +688,9 @@
         rec->f09 = (t + 1) & 0xF;
         p->w4 = x | 0x2E000000;
-        v[0] = 0x4F80;
-        v[1] = -0x216;
-        v[2] = 0x2BF0;
-        v[3] = 0;
-        p->w8 = *(u32 *)&v[0];
+        vertices.vx = 0x4F80;
+        vertices.vy = -0x216;
+        vertices.vz = 0x2BF0;
+        vertices.pad = 0;
+        p->w8 = PS1_GET_HALF_PAIR_WORD(vertices.vx, vertices.vy);
         p->w1C = 0xFFE0;
         p->w24 = 0xFFFF;
@@ -699,5 +699,5 @@
         p->w18 = 0x20;
         p->w20 = 0;
-        p->w10 = *(u32 *)&v[2];
+        p->w10 = PS1_GET_HALF_PAIR_WORD(vertices.vz, vertices.pad);
     }
 }
~~~

## st09/tile_triggers_and_shootables / Stg_tile_trigger_wait / first-pair-before-z

Parent: vertex-object. Stg_tile_trigger_wait 22/1182, 376/372 B.

~~~diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -690,7 +690,7 @@
         vertices.vx = 0x4F80;
         vertices.vy = -0x216;
+        p->w8 = PS1_GET_HALF_PAIR_WORD(vertices.vx, vertices.vy);
         vertices.vz = 0x2BF0;
         vertices.pad = 0;
-        p->w8 = PS1_GET_HALF_PAIR_WORD(vertices.vx, vertices.vy);
         p->w1C = 0xFFE0;
         p->w24 = 0xFFFF;
~~~

## st09/tile_triggers_and_shootables / Stg_tile_trigger_wait / capture-second-at-pad

Parent: first-pair-before-z. Stg_tile_trigger_wait 22/1182, 376/372 B.

~~~diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -663,4 +663,5 @@
     /* PS1-layout: the word at 0x44 of the record */
     SVECTOR vertices;
+    u32 second;
     Fx28 *p;
     u8 t;
@@ -693,4 +694,5 @@
         vertices.vz = 0x2BF0;
         vertices.pad = 0;
+        second = PS1_GET_HALF_PAIR_WORD(vertices.vz, vertices.pad);
         p->w1C = 0xFFE0;
         p->w24 = 0xFFFF;
@@ -699,5 +701,5 @@
         p->w18 = 0x20;
         p->w20 = 0;
-        p->w10 = PS1_GET_HALF_PAIR_WORD(vertices.vz, vertices.pad);
+        p->w10 = second;
     }
 }
~~~

## st09/ground_objects / Stg_actor_init / life-before-clear

Parent: BASE. Stg_actor_init 10/250, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1840,8 +1840,11 @@
 void Stg_actor_init(StgRec *actor) {
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
@@ -1856,7 +1859,8 @@
     Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_8011E0A8);
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
     actor->fB2 = 0;
     *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
~~~

## st09/ground_objects / Stg_actor_init / second-table-after-clear

Parent: life-before-clear. Stg_actor_init 11/640, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1841,4 +1841,5 @@
     u32 type_flags;
     s32 life;
+    u32 *descriptors;
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);

@@ -1861,4 +1862,5 @@
     life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
     actor->f74 = 0;
+    descriptors = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
@@ -1868,5 +1870,5 @@
     *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
     *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    type_flags = PS1_P(u8, descriptors[actor->f02])[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
~~~

## st09/ground_objects / Stg_actor_init / second-kind-before-tail

Parent: second-table-after-clear. Stg_actor_init 10/250, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1841,5 +1841,5 @@
     u32 type_flags;
     s32 life;
-    u32 *descriptors;
+    u32 kind;
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);

@@ -1862,7 +1862,7 @@
     life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
     actor->f74 = 0;
-    descriptors = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
+    kind = actor->f02;
     actor->fB2 = 0;
     *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
@@ -1870,5 +1870,5 @@
     *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
     *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, descriptors[actor->f02])[0xB] | 0x01000000;
+    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[kind])[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
~~~

## st09/ground_objects / Stg_actor_init / capture-table-and-kind

Parent: second-kind-before-tail. Stg_actor_init 11/640, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1841,4 +1841,5 @@
     u32 type_flags;
     s32 life;
+    u32 *descriptors;
     u32 kind;
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
@@ -1862,4 +1863,5 @@
     life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
     actor->f74 = 0;
+    descriptors = PS1_P(u32, D_80098844);
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
@@ -1870,5 +1872,5 @@
     *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
     *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[kind])[0xB] | 0x01000000;
+    type_flags = PS1_P(u8, descriptors[kind])[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
~~~

## st08/text / Stg_update_score_scene / reuse-player-at-calls

Parent: BASE. Stg_update_score_scene 143/5961, 1688/1720 B.

~~~diff
--- src/ovl/st08/text.c
+++ src/ovl/st08/text.c
@@ -896,5 +896,5 @@
     switch (controller->f04) {
     case 0:
-        if (func_80042238(D_800B51B0)) {
+        if (func_80042238((u8 *)player)) {
             Sound_request_mix_fade(0x10); Stg_spawn_score_scene_objects();
             D_800C1B93 = 2; Actor_pad_masks_load((CornerRec *)player, 0);
@@ -935,5 +935,5 @@
             func_8001A050(0x163, &player->pos); D_800AD146 = 0x1E;
             Cd_enqueue_4_id(0x2001000F); D_800C4C52[0] = 0;
-            D_800C4C58 = 0; D_800C4C54[0] = 0; func_80042314(D_800B51B0);
+            D_800C4C58 = 0; D_800C4C54[0] = 0; func_80042314((u8 *)player);
             func_80053A08(2, 0x1A); func_80053A08(1, 0x23);
             func_80053A08(3, (u32)D_800C1C30 + 0x2D); controller->f04 = 5;
@@ -942,5 +942,5 @@
     case 5: Stg_step_score_round(controller); break;
     case 6:
-        if (func_80042238(D_800B51B0)) {
+        if (func_80042238((u8 *)player)) {
             func_8001A050(0x163, &player->pos); Sound_request_mix_fade(0x40);
             Moji_stop_slot(2); Moji_stop_slot(3); Moji_stop_slot(1);
@@ -996,5 +996,5 @@
         if (D_800C356C == 2) {
             Sound_request_mix_fade(0xA0); D_800C1B93 = 0; D_800C356C = (u8)D_800C356C + 1;
-            func_80042314(D_800B51B0); D_800A395C = 1; D_800B55FB = 0;
+            func_80042314((u8 *)player); D_800A395C = 1; D_800B55FB = 0;
             Camera_reset_to_player(); D_800AD146 = 0x7F; Actor_pad_masks_load((CornerRec *)player, D_800C1B64[0]);
             controller->f00 = 0;
~~~

## st08/text / Stg_update_score_scene / arm-player-lifetime

Parent: reuse-player-at-calls. Stg_update_score_scene 112/5460, 1720/1720 B.

~~~diff
--- src/ovl/st08/text.c
+++ src/ovl/st08/text.c
@@ -892,8 +892,9 @@
     StgRec *controller = (StgRec *)record;
     St08SceneMotion *motion = (St08SceneMotion *)D_800BC730;
-    PL_WORK *player = (PL_WORK *)D_800B51B0;
+    PL_WORK *player;
     int message, flag;
     switch (controller->f04) {
     case 0:
+        player = (PL_WORK *)D_800B51B0;
         if (func_80042238((u8 *)player)) {
             Sound_request_mix_fade(0x10); Stg_spawn_score_scene_objects();
@@ -932,4 +933,5 @@
         break;
     case 4:
+        player = (PL_WORK *)D_800B51B0;
         if (!(D_80098A58 & 0x08000000) && D_80098788 == 0) {
             func_8001A050(0x163, &player->pos); D_800AD146 = 0x1E;
@@ -942,4 +944,5 @@
     case 5: Stg_step_score_round(controller); break;
     case 6:
+        player = (PL_WORK *)D_800B51B0;
         if (func_80042238((u8 *)player)) {
             func_8001A050(0x163, &player->pos); Sound_request_mix_fade(0x40);
@@ -949,4 +952,5 @@
         break;
     case 7:
+        player = (PL_WORK *)D_800B51B0;
         if (!(D_80098A58 & 0x08000000) && D_80098788 == 0) {
             if (D_800C4C52[0] < D_8011320C[D_800C1C30 * 8]) {
@@ -994,4 +998,5 @@
         break;
     case 14:
+        player = (PL_WORK *)D_800B51B0;
         if (D_800C356C == 2) {
             Sound_request_mix_fade(0xA0); D_800C1B93 = 0; D_800C356C = (u8)D_800C356C + 1;
~~~

## st08/text / Stg_update_score_scene / arm-player-after-state-load

Parent: arm-player-lifetime. Stg_update_score_scene 112/5460, 1720/1720 B.

~~~diff
--- src/ovl/st08/text.c
+++ src/ovl/st08/text.c
@@ -891,8 +891,10 @@
 void Stg_update_score_scene(void *record) {
     StgRec *controller = (StgRec *)record;
-    St08SceneMotion *motion = (St08SceneMotion *)D_800BC730;
+    St08SceneMotion *motion;
+    u32 state = controller->f04;
     PL_WORK *player;
     int message, flag;
-    switch (controller->f04) {
+    motion = (St08SceneMotion *)D_800BC730;
+    switch (state) {
     case 0:
         player = (PL_WORK *)D_800B51B0;
~~~

## st0b/effects_and_shots / Stg_draw_slot_pair_spiral / direct-scalar-packet

Parent: BASE. Stg_draw_slot_pair_spiral 129/10650, 544/620 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -6031,5 +6031,13 @@
     }
     packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
-    Stg115780_fill(packet, x, y, z, D_8011BE38[rec->f0D] - step * 2);
+    packet[1] = 0x2EF0A0A0;
+    packet[3] = 0x3D484080;
+    packet[5] = 0x000E409F;
+    packet[7] = 0x5F80;
+    packet[9] = 0x5F9F;
+    packet[2] = x | ((u32)y << 16);
+    packet[4] = z;
+    packet[8] = 0;
+    packet[6] = D_8011BE38[rec->f0D] - step * 2;

     b = (a - 0x800 - step * 32) & 0xFFF;
@@ -6038,5 +6046,13 @@
     z = *(u16 *)((u8 *)rec + 0x20) + ((rcos(b) * k) >> 12); /* PS1-layout */
     packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
-    Stg115780_fill(packet, x, y, z, D_8011BE38[rec->f0D] - step * 2);
+    packet[1] = 0x2EF0A0A0;
+    packet[3] = 0x3D484080;
+    packet[5] = 0x000E409F;
+    packet[7] = 0x5F80;
+    packet[9] = 0x5F9F;
+    packet[2] = x | ((u32)y << 16);
+    packet[4] = z;
+    packet[8] = 0;
+    packet[6] = D_8011BE38[rec->f0D] - step * 2;
 }
~~~

## st0b/effects_and_shots / Stg_draw_slot_pair_spiral / direct-defined-vector

Parent: direct-scalar-packet. Stg_draw_slot_pair_spiral 122/8099, 540/620 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -6021,13 +6021,14 @@
     s32 a = (angle + step * 16 + 0x400) & 0xFFF;
     s32 b;
-    u16 x, y, z;
+    SVECTOR position;
     u32 *packet;

-    x = *(u16 *)((u8 *)rec + 0x1C) + ((rsin(a) * k) >> 12); /* PS1-layout */
-    z = *(u16 *)((u8 *)rec + 0x20) + ((rcos(a) * k) >> 12); /* PS1-layout */
-    y = *(u16 *)((u8 *)rec + 0x1E); /* PS1-layout */
+    position.vx = *(u16 *)((u8 *)rec + 0x1C) + ((rsin(a) * k) >> 12); /* PS1-layout */
+    position.vz = *(u16 *)((u8 *)rec + 0x20) + ((rcos(a) * k) >> 12); /* PS1-layout */
+    position.vy = *(u16 *)((u8 *)rec + 0x1E); /* PS1-layout */
     if (step < 0x11) {
-        y -= (rsin(((u32)step << 7) & 0xFFF) * 40) >> 12;
-    }
+        position.vy -= (rsin(((u32)step << 7) & 0xFFF) * 40) >> 12;
+    }
+    position.pad = 0;
     packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
     packet[1] = 0x2EF0A0A0;
@@ -6036,6 +6037,6 @@
     packet[7] = 0x5F80;
     packet[9] = 0x5F9F;
-    packet[2] = x | ((u32)y << 16);
-    packet[4] = z;
+    packet[2] = PS1_GET_HALF_PAIR_WORD(position.vx, position.vy);
+    packet[4] = PS1_GET_HALF_PAIR_WORD(position.vz, position.pad);
     packet[8] = 0;
     packet[6] = D_8011BE38[rec->f0D] - step * 2;
@@ -6043,6 +6044,6 @@
     b = (a - 0x800 - step * 32) & 0xFFF;
     k = (s16)k;
-    x = *(u16 *)((u8 *)rec + 0x1C) + ((rsin(b) * k) >> 12); /* PS1-layout */
-    z = *(u16 *)((u8 *)rec + 0x20) + ((rcos(b) * k) >> 12); /* PS1-layout */
+    position.vx = *(u16 *)((u8 *)rec + 0x1C) + ((rsin(b) * k) >> 12); /* PS1-layout */
+    position.vz = *(u16 *)((u8 *)rec + 0x20) + ((rcos(b) * k) >> 12); /* PS1-layout */
     packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
     packet[1] = 0x2EF0A0A0;
@@ -6051,6 +6052,6 @@
     packet[7] = 0x5F80;
     packet[9] = 0x5F9F;
-    packet[2] = x | ((u32)y << 16);
-    packet[4] = z;
+    packet[2] = PS1_GET_HALF_PAIR_WORD(position.vx, position.vy);
+    packet[4] = PS1_GET_HALF_PAIR_WORD(position.vz, position.pad);
     packet[8] = 0;
     packet[6] = D_8011BE38[rec->f0D] - step * 2;
~~~

## st0d/near_actors_and_awards / Stg_draw_slot_pair_spiral / direct-scalar-packet

Parent: BASE. Stg_draw_slot_pair_spiral 119/9433, 568/620 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -3708,5 +3708,13 @@
     }
     packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
-    Stg_famport_vector_packet(packet, &position, Stg_packet_table_value(rec->f0D) - (u32)(step * 2));
+    packet[1] = 0x2EF0A0A0;
+    packet[3] = 0x3D484080;
+    packet[5] = 0x000E409F;
+    packet[7] = 0x5F80;
+    packet[9] = 0x5F9F;
+    packet[2] = (u16)position.vx | ((u32)(u16)position.vy << 16);
+    packet[4] = (u16)position.vz;
+    packet[8] = 0;
+    packet[6] = Stg_packet_table_value(rec->f0D) - (u32)(step * 2);

     b = (a - 0x800 - step * 32) & 0xFFF;
@@ -3715,5 +3723,13 @@
     position.vz = (u16)rec->f20 + ((rcos(b) * k) >> 12); /* PS1-layout */
     packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
-    Stg_famport_vector_packet(packet, &position, Stg_packet_table_value(rec->f0D) - (u32)(step * 2));
+    packet[1] = 0x2EF0A0A0;
+    packet[3] = 0x3D484080;
+    packet[5] = 0x000E409F;
+    packet[7] = 0x5F80;
+    packet[9] = 0x5F9F;
+    packet[2] = (u16)position.vx | ((u32)(u16)position.vy << 16);
+    packet[4] = (u16)position.vz;
+    packet[8] = 0;
+    packet[6] = Stg_packet_table_value(rec->f0D) - (u32)(step * 2);
 }
~~~

## st0d/near_actors_and_awards / Stg_draw_slot_pair_spiral / direct-defined-vector

Parent: direct-scalar-packet. Stg_draw_slot_pair_spiral 109/8231, 548/620 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -3707,4 +3707,5 @@
         position.vy -= (rsin(((u32)step << 7) & 0xFFF) * 40) >> 12;
     }
+    position.pad = 0;
     packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
     packet[1] = 0x2EF0A0A0;
@@ -3713,6 +3714,6 @@
     packet[7] = 0x5F80;
     packet[9] = 0x5F9F;
-    packet[2] = (u16)position.vx | ((u32)(u16)position.vy << 16);
-    packet[4] = (u16)position.vz;
+    packet[2] = PS1_GET_HALF_PAIR_WORD(position.vx, position.vy);
+    packet[4] = PS1_GET_HALF_PAIR_WORD(position.vz, position.pad);
     packet[8] = 0;
     packet[6] = Stg_packet_table_value(rec->f0D) - (u32)(step * 2);
@@ -3728,6 +3729,6 @@
     packet[7] = 0x5F80;
     packet[9] = 0x5F9F;
-    packet[2] = (u16)position.vx | ((u32)(u16)position.vy << 16);
-    packet[4] = (u16)position.vz;
+    packet[2] = PS1_GET_HALF_PAIR_WORD(position.vx, position.vy);
+    packet[4] = PS1_GET_HALF_PAIR_WORD(position.vz, position.pad);
     packet[8] = 0;
     packet[6] = Stg_packet_table_value(rec->f0D) - (u32)(step * 2);
~~~

## st0b/lake_encounter / Stg_scroll_vram_strips / branch-local-counter

Parent: BASE. Stg_scroll_vram_strips 116/4733, 1172/1228 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1216,6 +1216,8 @@
         ot = &PS1_P(StgDB88, D_80098934)->ot;
         addPrim(ot, dm2);
-    }
-    if (scroll == 0) obj->state = 0x3E; else obj->state = obj->state - 2;
+        obj->state -= 2;
+    } else {
+        obj->state = 0x3E;
+    }
     }

@@ -1242,6 +1244,8 @@
         ot = &PS1_P(StgDB88, D_80098934)->ot;
         addPrim(ot, dm2);
-    }
-    if (scroll == 0) obj->f0B = 0x1F; else obj->f0B = obj->f0B - 1;
+        obj->f0B -= 1;
+    } else {
+        obj->f0B = 0x1F;
+    }
     }

@@ -1268,6 +1272,8 @@
         ot = &PS1_P(StgDB88, D_80098934)->ot;
         addPrim(ot, dm2);
-    }
-    if (scroll == 0) obj->f0C = 0x3E; else obj->f0C = obj->f0C - 2;
+        obj->f0C -= 2;
+    } else {
+        obj->f0C = 0x3E;
+    }
     }

@@ -1294,6 +1300,8 @@
         ot = &PS1_P(StgDB88, D_80098934)->ot;
         addPrim(ot, dm2);
-    }
-    if (scroll == 0) obj->f0D = 0x1F; else obj->f0D = obj->f0D - 1;
+        obj->f0D -= 1;
+    } else {
+        obj->f0D = 0x1F;
+    }
     }
 }
~~~

## st0b/lake_encounter / Stg_scroll_vram_strips / capture-packet-word

Parent: BASE. Stg_scroll_vram_strips 92/3213, 1204/1228 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1198,9 +1198,11 @@
     DR_MOVE *dm;
     u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
+    u32 packet_addr;
     u32 *ot;
     rc.x = 0x2D0;
-    dm = PS1_P(DR_MOVE, *prim_ptr);
+    packet_addr = *prim_ptr;
+    dm = PS1_P(DR_MOVE, packet_addr);
     rc.w = 0x10;
-    *prim_ptr = PS1_A(dm) + sizeof(*dm);
+    *prim_ptr = packet_addr + sizeof(*dm);
     rc.y = scroll + 0x140;
     rc.h = 0x40 - scroll;
@@ -1209,8 +1211,10 @@
     addPrim(ot, dm);
     if (scroll != 0) {
-        DR_MOVE *dm2 = PS1_P(DR_MOVE, *prim_ptr);
+        DR_MOVE *dm2;
+        packet_addr = *prim_ptr;
+        dm2 = PS1_P(DR_MOVE, packet_addr);
         rc.y = 0x140;
         rc.h = scroll;
-        *prim_ptr = PS1_A(dm2) + sizeof(*dm2);
+        *prim_ptr = packet_addr + sizeof(*dm2);
         SetDrawMove(dm2, &rc, 0x2D0, 0x140 - scroll);
         ot = &PS1_P(StgDB88, D_80098934)->ot;
@@ -1224,9 +1228,11 @@
     DR_MOVE *dm;
     u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
+    u32 packet_addr;
     u32 *ot;
     rc.x = 0x2C8;
-    dm = PS1_P(DR_MOVE, *prim_ptr);
+    packet_addr = *prim_ptr;
+    dm = PS1_P(DR_MOVE, packet_addr);
     rc.w = 0x8;
-    *prim_ptr = PS1_A(dm) + sizeof(*dm);
+    *prim_ptr = packet_addr + sizeof(*dm);
     rc.y = scroll + 0x120;
     rc.h = 0x20 - scroll;
@@ -1235,8 +1241,10 @@
     addPrim(ot, dm);
     if (scroll != 0) {
-        DR_MOVE *dm2 = PS1_P(DR_MOVE, *prim_ptr);
+        DR_MOVE *dm2;
+        packet_addr = *prim_ptr;
+        dm2 = PS1_P(DR_MOVE, packet_addr);
         rc.y = 0x120;
         rc.h = scroll;
-        *prim_ptr = PS1_A(dm2) + sizeof(*dm2);
+        *prim_ptr = packet_addr + sizeof(*dm2);
         SetDrawMove(dm2, &rc, 0x2C8, 0x120 - scroll);
         ot = &PS1_P(StgDB88, D_80098934)->ot;
@@ -1250,9 +1258,11 @@
     DR_MOVE *dm;
     u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
+    u32 packet_addr;
     u32 *ot;
     rc.x = 0x370;
-    dm = PS1_P(DR_MOVE, *prim_ptr);
+    packet_addr = *prim_ptr;
+    dm = PS1_P(DR_MOVE, packet_addr);
     rc.w = 0x10;
-    *prim_ptr = PS1_A(dm) + sizeof(*dm);
+    *prim_ptr = packet_addr + sizeof(*dm);
     rc.y = scroll + 0x140;
     rc.h = 0x40 - scroll;
@@ -1261,8 +1271,10 @@
     addPrim(ot, dm);
     if (scroll != 0) {
-        DR_MOVE *dm2 = PS1_P(DR_MOVE, *prim_ptr);
+        DR_MOVE *dm2;
+        packet_addr = *prim_ptr;
+        dm2 = PS1_P(DR_MOVE, packet_addr);
         rc.y = 0x140;
         rc.h = scroll;
-        *prim_ptr = PS1_A(dm2) + sizeof(*dm2);
+        *prim_ptr = packet_addr + sizeof(*dm2);
         SetDrawMove(dm2, &rc, 0x370, 0x140 - scroll);
         ot = &PS1_P(StgDB88, D_80098934)->ot;
@@ -1276,9 +1288,11 @@
     DR_MOVE *dm;
     u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
+    u32 packet_addr;
     u32 *ot;
     rc.x = 0x368;
-    dm = PS1_P(DR_MOVE, *prim_ptr);
+    packet_addr = *prim_ptr;
+    dm = PS1_P(DR_MOVE, packet_addr);
     rc.w = 0x8;
-    *prim_ptr = PS1_A(dm) + sizeof(*dm);
+    *prim_ptr = packet_addr + sizeof(*dm);
     rc.y = scroll + 0x160;
     rc.h = 0x20 - scroll;
@@ -1287,8 +1301,10 @@
     addPrim(ot, dm);
     if (scroll != 0) {
-        DR_MOVE *dm2 = PS1_P(DR_MOVE, *prim_ptr);
+        DR_MOVE *dm2;
+        packet_addr = *prim_ptr;
+        dm2 = PS1_P(DR_MOVE, packet_addr);
         rc.y = 0x160;
         rc.h = scroll;
-        *prim_ptr = PS1_A(dm2) + sizeof(*dm2);
+        *prim_ptr = packet_addr + sizeof(*dm2);
         SetDrawMove(dm2, &rc, 0x368, 0x160 - scroll);
         ot = &PS1_P(StgDB88, D_80098934)->ot;
~~~

## st0b/lake_encounter / Stg_scroll_vram_strips / branch-and-packet-word

Parent: capture-packet-word. Stg_scroll_vram_strips 108/4893, 1172/1228 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1220,6 +1220,8 @@
         ot = &PS1_P(StgDB88, D_80098934)->ot;
         addPrim(ot, dm2);
-    }
-    if (scroll == 0) obj->state = 0x3E; else obj->state = obj->state - 2;
+        obj->state -= 2;
+    } else {
+        obj->state = 0x3E;
+    }
     }

@@ -1250,6 +1252,8 @@
         ot = &PS1_P(StgDB88, D_80098934)->ot;
         addPrim(ot, dm2);
-    }
-    if (scroll == 0) obj->f0B = 0x1F; else obj->f0B = obj->f0B - 1;
+        obj->f0B -= 1;
+    } else {
+        obj->f0B = 0x1F;
+    }
     }

@@ -1280,6 +1284,8 @@
         ot = &PS1_P(StgDB88, D_80098934)->ot;
         addPrim(ot, dm2);
-    }
-    if (scroll == 0) obj->f0C = 0x3E; else obj->f0C = obj->f0C - 2;
+        obj->f0C -= 2;
+    } else {
+        obj->f0C = 0x3E;
+    }
     }

@@ -1310,6 +1316,8 @@
         ot = &PS1_P(StgDB88, D_80098934)->ot;
         addPrim(ot, dm2);
-    }
-    if (scroll == 0) obj->f0D = 0x1F; else obj->f0D = obj->f0D - 1;
+        obj->f0D -= 1;
+    } else {
+        obj->f0D = 0x1F;
+    }
     }
 }
~~~

## st0e/switches_and_objects / Stg_fx_sparks_update / delay-yaw-scale

Parent: BASE. Stg_fx_sparks_update 100/5483, 904/864 B.

~~~diff
--- src/ovl/st0e/switches_and_objects.c
+++ src/ovl/st0e/switches_and_objects.c
@@ -2622,9 +2622,10 @@
         if (ents[i].f2 == 0) {
             s32 angle = (s16)((u32)ents[i].f1 << 8);
-            s32 yaw = ents[i].f0 << 7;
+            s32 yaw = ents[i].f0;
             s32 radial, height, brightness;
             SVECTOR p0, p1;
             radial = (rsin(angle) * ents[i].f6) >> 12;
             height = (rcos(angle) * ents[i].f6) >> 12;
+            yaw <<= 7;
             p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
             p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
~~~

## st0e/switches_and_objects / Stg_fx_sparks_update / pack-completed-endpoint

Parent: BASE. Stg_fx_sparks_update 106/4990, 844/864 B.

~~~diff
--- src/ovl/st0e/switches_and_objects.c
+++ src/ovl/st0e/switches_and_objects.c
@@ -2625,4 +2625,5 @@
             s32 radial, height, brightness;
             SVECTOR p0, p1;
+            StgSparkPt end, start;
             radial = (rsin(angle) * ents[i].f6) >> 12;
             height = (rcos(angle) * ents[i].f6) >> 12;
@@ -2630,4 +2631,7 @@
             p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
             p0.vy = owner->f38.y + height;
+            end.xy = PS1_GET_HALF_PAIR_WORD(p0.vx, p0.vy);
+            end.z = p0.vz;
+            end.pad = 0;
             radial = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
             height = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
@@ -2635,10 +2639,11 @@
             p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
             p1.vy = owner->f38.y + height;
+            start.xy = PS1_GET_HALF_PAIR_WORD(p1.vx, p1.vy);
+            start.z = p1.vz;
+            start.pad = 0;
             brightness = ents[i].f6 >= 24 ? 16 : ents[i].f6 - 8;
             {
                 /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
                  * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
-                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
-                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
                 Stg_fx_spark_line(end, start, brightness);
             }
~~~

## st0e/switches_and_objects / Stg_fx_sparks_update / delay-and-pack

Parent: pack-completed-endpoint. Stg_fx_sparks_update 103/4870, 844/864 B.

~~~diff
--- src/ovl/st0e/switches_and_objects.c
+++ src/ovl/st0e/switches_and_objects.c
@@ -2622,5 +2622,5 @@
         if (ents[i].f2 == 0) {
             s32 angle = (s16)((u32)ents[i].f1 << 8);
-            s32 yaw = ents[i].f0 << 7;
+            s32 yaw = ents[i].f0;
             s32 radial, height, brightness;
             SVECTOR p0, p1;
@@ -2628,4 +2628,5 @@
             radial = (rsin(angle) * ents[i].f6) >> 12;
             height = (rcos(angle) * ents[i].f6) >> 12;
+            yaw <<= 7;
             p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
             p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
~~~

## st09/tile_triggers_and_shootables / Stg_spawn_pass_class21 / indexed-map

Parent: BASE. Stg_spawn_pass_class21 162/7333, 904/924 B.

~~~diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -1209,5 +1209,5 @@
  * and the running count goes into each object's f0D. */
 void Stg_spawn_pass_class21(void) {
-    StgSpawnMap *m;
+    s32 index;
     StgSpawnRow *row;
     StgRec *o;
@@ -1217,7 +1217,7 @@
     s32 x, y, x0, y0, x1, y1, k, cnt, cell, off, nodekey;

-    for (m = D_8011E55C; m->stage != 0xFF; m++) {
-        if (Game_stage[0] == m->stage && D_800C1B61[0] == m->entry) {
-            rows = m->rows;
+    for (index = 0; D_8011E55C[index].stage != 0xFF; index++) {
+        if (Game_stage[0] == D_8011E55C[index].stage && D_800C1B61[0] == D_8011E55C[index].entry) {
+            rows = D_8011E55C[index].rows;
             found = 1;
             break;
~~~

## st09/tile_triggers_and_shootables / Stg_spawn_pass_class21 / decode-before-grid

Parent: BASE. Stg_spawn_pass_class21 189/10063, 884/924 B.

~~~diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -1211,4 +1211,5 @@
     StgSpawnMap *m;
     StgSpawnRow *row;
+    StgSpawnRow *first;
     StgRec *o;
     s16 *tiles;
@@ -1225,4 +1226,5 @@
     }
     if (found) {
+        first = PS1_P(StgSpawnRow, rows);
         cnt = D_800C1B8E[0];
         y0 = TILEWIN_Y0;
@@ -1238,5 +1240,5 @@
                 off = cell * 12;
                 nodekey = *PS1_P(s32, IDX_TILE_NODE(off));
-                row = PS1_P(StgSpawnRow, rows);
+                row = first;
                 do {
                     if (row->key == (u32)nodekey) {
~~~

## st09/tile_triggers_and_shootables / Stg_spawn_pass_class21 / indexed-map-and-decode

Parent: decode-before-grid. Stg_spawn_pass_class21 162/8095, 908/924 B.

~~~diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -1209,5 +1209,5 @@
  * and the running count goes into each object's f0D. */
 void Stg_spawn_pass_class21(void) {
-    StgSpawnMap *m;
+    s32 index;
     StgSpawnRow *row;
     StgSpawnRow *first;
@@ -1218,7 +1218,7 @@
     s32 x, y, x0, y0, x1, y1, k, cnt, cell, off, nodekey;

-    for (m = D_8011E55C; m->stage != 0xFF; m++) {
-        if (Game_stage[0] == m->stage && D_800C1B61[0] == m->entry) {
-            rows = m->rows;
+    for (index = 0; D_8011E55C[index].stage != 0xFF; index++) {
+        if (Game_stage[0] == D_8011E55C[index].stage && D_800C1B61[0] == D_8011E55C[index].entry) {
+            rows = D_8011E55C[index].rows;
             found = 1;
             break;
~~~

## st09/ground_attacker / St09_init_ground_offset_actor / effect-words

Parent: BASE. St09_init_ground_offset_actor 0/0, 356/356 B.

~~~diff
--- src/ovl/st09/ground_attacker.c
+++ src/ovl/st09/ground_attacker.c
@@ -925,4 +925,7 @@
 /* FUNCTIONAL: The scratchpad-driven slot writes use signed indices through split table symbols. */
 void St09_init_ground_offset_actor(StgRec *actor) {
+    struct EffectWords { u32 w0, w4; };
+    struct EffectOwner { u8 prefix[0x35C]; struct EffectWords effect; };
+    struct EffectOwner *owner = (struct EffectOwner *)actor;
     s32 hit_points;

@@ -941,6 +944,6 @@
     STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
     STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
-    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_PAIR(actor->f360, actor->f362, 0, 0);
+    owner->effect.w0 = 0;
+    owner->effect.w4 = 0;
     actor->sub.flags = 0xEE;
     Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
~~~

## st09/ground_attacker / St09_init_ground_offset_actor / effect-and-descriptor

Parent: effect-words. St09_init_ground_offset_actor 0/0, 356/356 B.

~~~diff
--- src/ovl/st09/ground_attacker.c
+++ src/ovl/st09/ground_attacker.c
@@ -928,4 +928,5 @@
     struct EffectOwner { u8 prefix[0x35C]; struct EffectWords effect; };
     struct EffectOwner *owner = (struct EffectOwner *)actor;
+    struct Descriptor { u8 first[8], hp, middle[6], effect; };
     s32 hit_points;

@@ -947,7 +948,7 @@
     owner->effect.w4 = 0;
     actor->sub.flags = 0xEE;
-    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
+    Chase_init((u8 *)actor + 0x36C, PS1_P(struct Descriptor, PS1_P(u32, D_80098844)[actor->f02])->effect, -0x60); /* PS1-layout */
     /* the type pointer is read again through f02: cached in a local, 28 differing lines (356 -> 360 B) */
-    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
+    hit_points = PS1_P(struct Descriptor, PS1_P(u32, D_80098844)[actor->f02])->hp;
     actor->f78 = PS1_A(D_8011DEE4);
     actor->f10 = 0;
~~~

## st09/ground_attacker / St09_init_ground_offset_actor / effect-and-kind-rows

Parent: effect-and-descriptor. St09_init_ground_offset_actor 0/0, 356/356 B.

~~~diff
--- src/ovl/st09/ground_attacker.c
+++ src/ovl/st09/ground_attacker.c
@@ -929,4 +929,5 @@
     struct EffectOwner *owner = (struct EffectOwner *)actor;
     struct Descriptor { u8 first[8], hp, middle[6], effect; };
+    u32 *kind_rows;
     s32 hit_points;

@@ -945,8 +946,9 @@
     STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
     STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
+    kind_rows = PS1_P(u32, D_80098844);
     owner->effect.w0 = 0;
     owner->effect.w4 = 0;
     actor->sub.flags = 0xEE;
-    Chase_init((u8 *)actor + 0x36C, PS1_P(struct Descriptor, PS1_P(u32, D_80098844)[actor->f02])->effect, -0x60); /* PS1-layout */
+    Chase_init((u8 *)actor + 0x36C, PS1_P(struct Descriptor, kind_rows[actor->f02])->effect, -0x60); /* PS1-layout */
     /* the type pointer is read again through f02: cached in a local, 28 differing lines (356 -> 360 B) */
     hit_points = PS1_P(struct Descriptor, PS1_P(u32, D_80098844)[actor->f02])->hp;
~~~

## st09/ground_attacker / St09_init_ground_offset_actor / ram-signed-slot

Parent: BASE. St09_init_ground_offset_actor 6/130, 356/356 B.

~~~diff
--- src/ovl/st09/ground_attacker.c
+++ src/ovl/st09/ground_attacker.c
@@ -931,6 +931,6 @@
     STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
     actor->f00 |= 2;
-    D_8011E948[(s8)actor->f0D * 2] = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0));
-    D_8011E949[(s8)actor->f0D * 2] = 0; /* f0D read again: cached in a local, 13 differing lines (356 -> 344 B) */
+    *PS1_P(u8, PS1_A(D_8011E948) + (s32)(s8)actor->f0D * 2) = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0));
+    *PS1_P(u8, PS1_A(D_8011E949) + (s32)(s8)actor->f0D * 2) = 0; /* f0D read again: cached in a local, 13 differing lines (356 -> 344 B) */
     func_8002F9C4((u8 *)actor, NULL);
     actor->f158 = 0x02000200;
~~~

## st09/ground_attacker / St09_init_ground_offset_actor / ram-slot-effect-words

Parent: ram-signed-slot. St09_init_ground_offset_actor 0/0, 356/356 B.

~~~diff
--- src/ovl/st09/ground_attacker.c
+++ src/ovl/st09/ground_attacker.c
@@ -925,4 +925,5 @@
 /* FUNCTIONAL: The scratchpad-driven slot writes use signed indices through split table symbols. */
 void St09_init_ground_offset_actor(StgRec *actor) {
+    StgWords35C *effect = (StgWords35C *)((u8 *)actor + 0x35C); /* PS1-layout */
     s32 hit_points;

@@ -941,6 +942,6 @@
     STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
     STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
-    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_PAIR(actor->f360, actor->f362, 0, 0);
+    effect->w0 = 0;
+    effect->w4 = 0;
     actor->sub.flags = 0xEE;
     Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
~~~

## st09/ground_attacker / St09_init_ground_offset_actor / ram-slot-one-base

Parent: ram-slot-effect-words. St09_init_ground_offset_actor 6/42, 356/356 B.

~~~diff
--- src/ovl/st09/ground_attacker.c
+++ src/ovl/st09/ground_attacker.c
@@ -933,5 +933,5 @@
     actor->f00 |= 2;
     *PS1_P(u8, PS1_A(D_8011E948) + (s32)(s8)actor->f0D * 2) = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0));
-    *PS1_P(u8, PS1_A(D_8011E949) + (s32)(s8)actor->f0D * 2) = 0; /* f0D read again: cached in a local, 13 differing lines (356 -> 344 B) */
+    *PS1_P(u8, PS1_A(D_8011E948) + (s32)(s8)actor->f0D * 2 + 1) = 0; /* f0D read again: cached in a local, 13 differing lines (356 -> 344 B) */
     func_8002F9C4((u8 *)actor, NULL);
     actor->f158 = 0x02000200;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / five-scene-words

Parent: BASE. Stg_camera_scene_step 172/8231, 940/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1926,14 +1926,6 @@
 INCLUDE_RODATA("asm/us/ovl/st0d/nonmatchings/near_actors_and_awards", D_80100118);

-/* The scene arguments overlap several record fields; copy their object bytes. */
-static u32 St0d_scene_arg(void *args, u32 index) {
-    u32 word;
-    memcpy(&word, (u8 *)args + index * sizeof(word), sizeof(word)); /* PS1-layout */
-    return word;
-}
-/* Stores value as the fourth word of the scene arguments. */
-static void St0d_scene_set_latch(void *args, u32 value) {
-    memcpy((u8 *)args + 12, &value, sizeof(value)); /* PS1-layout: fourth argument word */
-}
+typedef struct { u32 message, on_release, condition, latch, camera; } St0dSceneArgs;
+PS1_LAYOUT(St0dSceneArgs, 20);
 /* Returns how far rec should turn toward the player (func_80031BEC, capped at limit), measured on
  * copies of both positions. */
@@ -1956,4 +1948,5 @@
     StgRec *rec = (StgRec *)object;
     PL_WORK *player = (PL_WORK *)D_800B51B0;
+    St0dSceneArgs *scene = args;
     s32 turn;
     switch (rec->f09) {
@@ -1986,5 +1979,5 @@
         rec->f56 = ((u32)rec->f56 + (u32)turn) & 0xfff;
         if ((s16)turn == 0 && func_8003A13C() == 0) {
-            u32 message = St0d_scene_arg(args, 0);
+            u32 message = scene->message;
             if (message != 0x7fffffff) {
                 func_80053A08(0, message);
@@ -1995,5 +1988,5 @@
         break;
     case 2:
-        if (St0d_scene_arg(args, 0) != 0x7fffffff && (D_80098A58 & 0x08000000)) break;
+        if (scene->message != 0x7fffffff && (D_80098A58 & 0x08000000)) break;
         switch ((s8)rec->f0E) {
         case 0:
@@ -2004,5 +1997,5 @@
             break;
         case 2: {
-            u32 flag = St0d_scene_arg(args, 2);
+            u32 flag = scene->condition;
             if (flag == 0x7fffffff) {
                 Camera_move_end_scene_restore(); rec->f09 = 4;
@@ -2010,5 +2003,5 @@
                 Fade_start_task(0xa); rec->f09 = 3;
             } else {
-                St0d_scene_set_latch(args, 0);
+                scene->latch = 0;
                 Camera_move_end_scene_restore(); rec->f09 = 4;
             }
@@ -2030,11 +2023,11 @@
         break;
     case 5: {
-        u32 set_flag = St0d_scene_arg(args, 1);
+        u32 set_flag = scene->on_release;
         if (set_flag != 0x7fffffff) {
-            u32 flag = St0d_scene_arg(args, 2);
+            u32 flag = scene->condition;
             if (flag == 0x7fffffff || Sce_flag_test(flag)) func_8001DA8C(set_flag);
         }
-        if (St0d_scene_arg(args, 3) == 1) {
-            u32 address = St0d_scene_arg(args, 4);
+        if (scene->latch == 1) {
+            u32 address = scene->camera;
             if (address != 0x7fffffff) {
                 St0dCamEnt *entry = PS1_P(St0dCamEnt, address);
@@ -2054,5 +2047,5 @@
             func_80031824((u8 *)rec);
         } else {
-            St0d_scene_set_latch(args, 1);
+            scene->latch = 1;
             rec->f09 = 0;
         }
~~~

## st0b/scene_and_near_actors / St0b_step_cued_jitter / shared-cue-reset-local

Parent: BASE. St0b_step_cued_jitter 27/1810, 164/200 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -309,20 +309,16 @@
     StgRec *e;

-    switch (rec->f10) {
-    case 0:
+    s32 cue = rec->f10;
+    if (cue == 0 || cue == 0xFA) {
         rec->f06 = 0;
         D_800BC7D4 = 0;
-        e = PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x24)); /* PS1-layout: the plain rec->f24 lets the scheduler hoist this load above the two stores (14 lines differ, 196 B not 200 B) */
+        if (cue == 0) {
+        e = PS1_P(StgRec, rec->f24);
         e->f09 = 2;
         e->state = 0;
         e->f0D = 0;
-        break;
-    case 0xB4:
+        }
+    } else if (cue == 0xB4) {
         rec->f06++;
-        break;
-    case 0xFA:
-        rec->f06 = 0;
-        D_800BC7D4 = 0;
-        break;
     }
     if (rec->f06) {
~~~

## st0b/scene_and_near_actors / St0b_step_cued_jitter / middle-cue-first-local

Parent: shared-cue-reset-local. St0b_step_cued_jitter 26/1905, 172/200 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -310,15 +310,16 @@

     s32 cue = rec->f10;
-    if (cue == 0 || cue == 0xFA) {
+    if (cue == 0xB4) {
+        rec->f06++;
+    } else if (cue == 0) {
         rec->f06 = 0;
         D_800BC7D4 = 0;
-        if (cue == 0) {
         e = PS1_P(StgRec, rec->f24);
         e->f09 = 2;
         e->state = 0;
         e->f0D = 0;
-        }
-    } else if (cue == 0xB4) {
-        rec->f06++;
+    } else if (cue == 0xFA) {
+        rec->f06 = 0;
+        D_800BC7D4 = 0;
     }
     if (rec->f06) {
~~~

## st0b/scene_and_near_actors / St0b_step_cued_jitter / middle-cue-first-member

Parent: middle-cue-first-local. St0b_step_cued_jitter 26/1905, 172/200 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -309,8 +309,7 @@
     StgRec *e;

-    s32 cue = rec->f10;
-    if (cue == 0xB4) {
+    if (rec->f10 == 0xB4) {
         rec->f06++;
-    } else if (cue == 0) {
+    } else if (rec->f10 == 0) {
         rec->f06 = 0;
         D_800BC7D4 = 0;
@@ -319,5 +318,5 @@
         e->state = 0;
         e->f0D = 0;
-    } else if (cue == 0xFA) {
+    } else if (rec->f10 == 0xFA) {
         rec->f06 = 0;
         D_800BC7D4 = 0;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / axis-before-coordinates

Parent: BASE. Stg_route_check_entry 41/1150, 444/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1606,18 +1606,19 @@
             sub->f12 = 0x200 - cell_offset_sum;
         }
+        direction = sub->dir;
         sub->f16 = cell_x - 0x40;
         sub->f18 = cell_z - 0x40;
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
+        if (direction & 1) {
+            step = ((turn_bit + ((direction >> 1) & 1) + 1) & 1) * 2;
             sub->f18 = sub->f18 + (step - 1);
         } else {
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((turn_bit + ((direction >> 1) & 1)) & 1) * 2) - 1;
         }
         sub->f16 = (u32)(s32)sub->f16 << 9;
         sub->f18 = (u32)(s32)sub->f18 << 9;
         if (turn_bit) {
-            sub->turn = (sub->dir + 3) & 3;
+            sub->turn = (direction + 3) & 3;
         } else {
-            sub->turn = (sub->dir + 1) & 3;
+            sub->turn = (direction + 1) & 3;
         }
         at_corner = 1;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / combined-edge-parity

Parent: BASE. Stg_route_check_entry 55/3065, 440/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1608,9 +1608,9 @@
         sub->f16 = cell_x - 0x40;
         sub->f18 = cell_z - 0x40;
+        step = ((turn_bit ^ (sub->dir >> 1) ^ sub->dir) & 1) * 2 - 1;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 += step;
         } else {
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += step;
         }
         sub->f16 = (u32)(s32)sub->f16 << 9;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / axis-and-parity

Parent: combined-edge-parity. Stg_route_check_entry 63/3565, 428/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1606,8 +1606,9 @@
             sub->f12 = 0x200 - cell_offset_sum;
         }
+        direction = sub->dir;
         sub->f16 = cell_x - 0x40;
         sub->f18 = cell_z - 0x40;
-        step = ((turn_bit ^ (sub->dir >> 1) ^ sub->dir) & 1) * 2 - 1;
-        if (sub->dir & 1) {
+        step = ((turn_bit ^ (direction >> 1) ^ direction) & 1) * 2 - 1;
+        if (direction & 1) {
             sub->f18 += step;
         } else {
@@ -1617,7 +1618,7 @@
         sub->f18 = (u32)(s32)sub->f18 << 9;
         if (turn_bit) {
-            sub->turn = (sub->dir + 3) & 3;
+            sub->turn = (direction + 3) & 3;
         } else {
-            sub->turn = (sub->dir + 1) & 3;
+            sub->turn = (direction + 1) & 3;
         }
         at_corner = 1;
~~~

## st0a/woods_boss / Stg_launch_from_third_point / point-value-before-copy

Parent: BASE. Stg_launch_from_third_point 29/1647, 292/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1650,4 +1650,5 @@
     }
     if (rec->f03 == 0) {
+        SVECTOR launch = rec->f180[2];
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1656,8 +1657,8 @@
         *(u32 *)((u8 *)rec + 0x8) = 0; /* PS1-layout */
         *(u32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */
-        rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
+        rec->pos = *(StgPos *)&launch; /* PS1-layout */
+        rec->f1C = (u32)(s32)launch.vx << 0x10;
+        rec->f20 = (u32)(s32)launch.vy << 0x10;
+        rec->f24 = (u32)(s32)launch.vz << 0x10;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0a/woods_boss / Stg_launch_from_third_point / components-before-copy

Parent: BASE. Stg_launch_from_third_point 24/895, 260/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1650,4 +1650,7 @@
     }
     if (rec->f03 == 0) {
+        s16 x = rec->f180[2].vx;
+        s16 y = rec->f180[2].vy;
+        s16 z = rec->f180[2].vz;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1657,7 +1660,7 @@
         *(u32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */
         rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
+        rec->f1C = (u32)(s32)x << 0x10;
+        rec->f20 = (u32)(s32)y << 0x10;
+        rec->f24 = (u32)(s32)z << 0x10;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0a/woods_boss / Stg_launch_from_third_point / components-after-copy

Parent: components-before-copy. Stg_launch_from_third_point 6/420, 260/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1650,7 +1650,5 @@
     }
     if (rec->f03 == 0) {
-        s16 x = rec->f180[2].vx;
-        s16 y = rec->f180[2].vy;
-        s16 z = rec->f180[2].vz;
+        s16 x, y, z;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1660,4 +1658,7 @@
         *(u32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */
         rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
+        x = rec->f180[2].vx;
+        y = rec->f180[2].vy;
+        z = rec->f180[2].vz;
         rec->f1C = (u32)(s32)x << 0x10;
         rec->f20 = (u32)(s32)y << 0x10;
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / point-value-before-copy

Parent: BASE. Stg_launch_from_third_point 30/1652, 292/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1444,4 +1444,5 @@
     }
     if (rec->f03 == 0) {
+        SVECTOR launch = rec->f180[2];
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1450,8 +1451,8 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        Stg_copy_position(&rec->pos, &launch);
+        rec->f1C = (u32)(s32)launch.vx << 16;
+        rec->f20 = (u32)(s32)launch.vy << 16;
+        rec->f24 = (u32)(s32)launch.vz << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / components-before-copy

Parent: BASE. Stg_launch_from_third_point 25/900, 260/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1444,4 +1444,8 @@
     }
     if (rec->f03 == 0) {
+        s16 x, y, z;
+        x = rec->f180[2].vx;
+        y = rec->f180[2].vy;
+        z = rec->f180[2].vz;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1451,7 +1455,7 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        rec->f1C = (u32)(s32)x << 16;
+        rec->f20 = (u32)(s32)y << 16;
+        rec->f24 = (u32)(s32)z << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / components-after-copy

Parent: components-before-copy. Stg_launch_from_third_point 7/425, 260/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1445,7 +1445,4 @@
     if (rec->f03 == 0) {
         s16 x, y, z;
-        x = rec->f180[2].vx;
-        y = rec->f180[2].vy;
-        z = rec->f180[2].vz;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1455,4 +1452,7 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         Stg_copy_position(&rec->pos, &rec->f180[2]);
+        x = rec->f180[2].vx;
+        y = rec->f180[2].vy;
+        z = rec->f180[2].vz;
         rec->f1C = (u32)(s32)x << 16;
         rec->f20 = (u32)(s32)y << 16;
~~~

## st10/text_8010558C / Stg_launch_from_third_point / point-value-before-copy

Parent: BASE. Stg_launch_from_third_point 30/1652, 292/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1599,4 +1599,5 @@
     }
     if (rec->f03 == 0) {
+        SVECTOR launch = rec->f180[2];
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1605,8 +1606,8 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        Stg_copy_position(&rec->pos, &launch);
+        rec->f1C = (u32)(s32)launch.vx << 16;
+        rec->f20 = (u32)(s32)launch.vy << 16;
+        rec->f24 = (u32)(s32)launch.vz << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st10/text_8010558C / Stg_launch_from_third_point / components-before-copy

Parent: BASE. Stg_launch_from_third_point 25/900, 260/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1599,4 +1599,8 @@
     }
     if (rec->f03 == 0) {
+        s16 x, y, z;
+        x = rec->f180[2].vx;
+        y = rec->f180[2].vy;
+        z = rec->f180[2].vz;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1606,7 +1610,7 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        rec->f1C = (u32)(s32)x << 16;
+        rec->f20 = (u32)(s32)y << 16;
+        rec->f24 = (u32)(s32)z << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st10/text_8010558C / Stg_launch_from_third_point / components-after-copy

Parent: components-before-copy. Stg_launch_from_third_point 7/425, 260/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1600,7 +1600,4 @@
     if (rec->f03 == 0) {
         s16 x, y, z;
-        x = rec->f180[2].vx;
-        y = rec->f180[2].vy;
-        z = rec->f180[2].vz;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1610,4 +1607,7 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         Stg_copy_position(&rec->pos, &rec->f180[2]);
+        x = rec->f180[2].vx;
+        y = rec->f180[2].vy;
+        z = rec->f180[2].vz;
         rec->f1C = (u32)(s32)x << 16;
         rec->f20 = (u32)(s32)y << 16;
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / point-value-before-copy

Parent: BASE. Stg_launch_from_third_point 29/1647, 292/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1559,4 +1559,5 @@
     }
     if (rec->f03 == 0) {
+        SVECTOR launch = rec->f180[2];
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1565,8 +1566,8 @@
         *(u32 *)((u8 *)rec + 0x08) = 0; /* PS1-layout: clear the words at 0x08 and 0x0C */
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        Stg_copy_position(&rec->pos, &launch);
+        rec->f1C = (u32)(s32)launch.vx << 16;
+        rec->f20 = (u32)(s32)launch.vy << 16;
+        rec->f24 = (u32)(s32)launch.vz << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / components-before-copy

Parent: BASE. Stg_launch_from_third_point 24/895, 260/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1559,4 +1559,8 @@
     }
     if (rec->f03 == 0) {
+        s16 x, y, z;
+        x = rec->f180[2].vx;
+        y = rec->f180[2].vy;
+        z = rec->f180[2].vz;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1566,7 +1570,7 @@
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
         Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        rec->f1C = (u32)(s32)x << 16;
+        rec->f20 = (u32)(s32)y << 16;
+        rec->f24 = (u32)(s32)z << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / components-after-copy

Parent: components-before-copy. Stg_launch_from_third_point 6/420, 260/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1560,7 +1560,4 @@
     if (rec->f03 == 0) {
         s16 x, y, z;
-        x = rec->f180[2].vx;
-        y = rec->f180[2].vy;
-        z = rec->f180[2].vz;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1570,4 +1567,7 @@
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
         Stg_copy_position(&rec->pos, &rec->f180[2]);
+        x = rec->f180[2].vx;
+        y = rec->f180[2].vy;
+        z = rec->f180[2].vz;
         rec->f1C = (u32)(s32)x << 16;
         rec->f20 = (u32)(s32)y << 16;
~~~

## st09/tile_triggers_and_shootables / Stg_watch_update / indexed-watch-target

Parent: BASE. Stg_watch_update 105/3746, 1216/1216 B.

~~~diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -238,4 +238,5 @@
     u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
     StgWatch *ent = PS1_P(StgWatch, entry_addr);
+    typedef struct { u32 prefix[5]; u32 flag; } WatchTarget;
     u8 *code, *slot;

@@ -285,5 +286,5 @@
                                 notify:
                                     code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                    func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].flag);
                                     break;
                                 }
@@ -329,5 +330,5 @@
                     }
                     if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].flag);
                     }
                     code += 2;
~~~

## st09/tile_triggers_and_shootables / Stg_watch_update / advance-after-dispatch

Parent: BASE. Stg_watch_update 108/3091, 1220/1216 B.

~~~diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -260,5 +260,4 @@
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[object->kind])[object->sub])(object);
-                                code += 2;
                                 break;
                             case 0x40:
@@ -269,5 +268,4 @@
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[object->kind])[object->sub])(object);
-                                code += 2;
                                 break;
                             case 0x60:
@@ -278,5 +276,4 @@
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[object->kind])(object);
-                                code += 2;
                                 break;
                             case 0xE0:
@@ -284,16 +281,14 @@
                                 if (STG_EDGE(D_800989CC, D_8011E9DC, code[0]) != 0) {
                                 notify:
-                                    code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                                     break;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[object->kind])(object);
-                                code += 2;
                                 break;
                             default:
-                                code += 2;
                                 break;
                             }
+                            code += 2;
                             slot += 2;
                         } while (code[0] != 0xFF);
~~~

## st09/tile_triggers_and_shootables / Stg_watch_update / indexed-target-and-advance

Parent: advance-after-dispatch. Stg_watch_update 108/3091, 1220/1216 B.

~~~diff
--- src/ovl/st09/tile_triggers_and_shootables.c
+++ src/ovl/st09/tile_triggers_and_shootables.c
@@ -238,4 +238,5 @@
     u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
     StgWatch *ent = PS1_P(StgWatch, entry_addr);
+    typedef struct { u32 prefix[5]; u32 flag; } WatchTarget;
     u8 *code, *slot;

@@ -281,5 +282,5 @@
                                 if (STG_EDGE(D_800989CC, D_8011E9DC, code[0]) != 0) {
                                 notify:
-                                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                        func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].flag);
                                     break;
                                 }
@@ -324,5 +325,5 @@
                     }
                     if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].flag);
                     }
                     code += 2;
~~~

## st0e/switches_and_objects / Stg_watch_update / indexed-watch-target

Parent: BASE. Stg_watch_update 82/3090, 1216/1216 B.

~~~diff
--- src/ovl/st0e/switches_and_objects.c
+++ src/ovl/st0e/switches_and_objects.c
@@ -96,4 +96,5 @@
     u32 *watch_fields = (u32 *)((u8 *)rec + 0x14);
     u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
+    typedef struct { u32 prefix[5]; u32 flag; } WatchTarget;
     u8 *code, *slot;

@@ -143,5 +144,5 @@
                                 notify:
                                     code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
+                                    func_8001DA8C(PS1_P(WatchTarget, PS1_P(StgWatch, entry_addr)->targets)[(s8)slot[0]].flag); /* PS1-layout */
                                     break;
                                 }
@@ -187,5 +188,5 @@
                     }
                     if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
+                        func_8001DA8C(PS1_P(WatchTarget, PS1_P(StgWatch, entry_addr)->targets)[(s8)slot[0]].flag); /* PS1-layout */
                     }
                     code += 2;
~~~

## st0e/switches_and_objects / Stg_watch_update / advance-after-dispatch

Parent: BASE. Stg_watch_update 89/2435, 1220/1216 B.

~~~diff
--- src/ovl/st0e/switches_and_objects.c
+++ src/ovl/st0e/switches_and_objects.c
@@ -118,5 +118,4 @@
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[object->kind])[object->sub])(object);
-                                code += 2;
                                 break;
                             case 0x40:
@@ -127,5 +126,4 @@
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[object->kind])[object->sub])(object);
-                                code += 2;
                                 break;
                             case 0x60:
@@ -136,5 +134,4 @@
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[object->kind])(object);
-                                code += 2;
                                 break;
                             case 0xE0:
@@ -142,16 +139,14 @@
                                 if (STG_EDGE(D_800989CC, D_80110CD4, code[0]) != 0) {
                                 notify:
-                                    code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
+                                        func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
                                     break;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[object->kind])(object);
-                                code += 2;
                                 break;
                             default:
-                                code += 2;
                                 break;
                             }
+                            code += 2;
                             slot += 2;
                         } while (code[0] != 0xFF);
~~~

## st0e/switches_and_objects / Stg_watch_update / indexed-target-and-advance

Parent: advance-after-dispatch. Stg_watch_update 89/2435, 1220/1216 B.

~~~diff
--- src/ovl/st0e/switches_and_objects.c
+++ src/ovl/st0e/switches_and_objects.c
@@ -96,4 +96,5 @@
     u32 *watch_fields = (u32 *)((u8 *)rec + 0x14);
     u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
+    typedef struct { u32 prefix[5]; u32 flag; } WatchTarget;
     u8 *code, *slot;

@@ -139,5 +140,5 @@
                                 if (STG_EDGE(D_800989CC, D_80110CD4, code[0]) != 0) {
                                 notify:
-                                        func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
+                                        func_8001DA8C(PS1_P(WatchTarget, PS1_P(StgWatch, entry_addr)->targets)[(s8)slot[0]].flag); /* PS1-layout */
                                     break;
                                 }
@@ -182,5 +183,5 @@
                     }
                     if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, PS1_P(StgWatch, entry_addr)->targets) + (s8)slot[0] * 24 + 0x14)); /* PS1-layout */
+                        func_8001DA8C(PS1_P(WatchTarget, PS1_P(StgWatch, entry_addr)->targets)[(s8)slot[0]].flag); /* PS1-layout */
                     }
                     code += 2;
~~~

## st13/text_80104F90 / Stg_watch_update / indexed-watch-target

Parent: BASE. Stg_watch_update 105/3746, 1216/1216 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -177,4 +177,5 @@
     u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
     StgWatch *ent = PS1_P(StgWatch, entry_addr);
+    typedef struct { u32 prefix[5]; u32 flag; } WatchTarget;
     u8 *code, *slot;

@@ -224,5 +225,5 @@
                                 notify:
                                     code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                    func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].flag);
                                     break;
                                 }
@@ -268,5 +269,5 @@
                     }
                     if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].flag);
                     }
                     code += 2;
~~~

## st13/text_80104F90 / Stg_watch_update / advance-after-dispatch

Parent: BASE. Stg_watch_update 108/3091, 1220/1216 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -199,5 +199,4 @@
                                 ((u8 *)object)[8] = 2; /* PS1-layout: the state byte of the object */
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[object->kind])[object->sub])(object);
-                                code += 2;
                                 break;
                             case 0x40:
@@ -208,5 +207,4 @@
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[object->kind])[object->sub])(object);
-                                code += 2;
                                 break;
                             case 0x60:
@@ -217,5 +215,4 @@
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[object->kind])(object);
-                                code += 2;
                                 break;
                             case 0xE0:
@@ -223,16 +220,14 @@
                                 if (STG_EDGE(D_800989CC, D_80118C98, code[0]) != 0) {
                                 notify:
-                                    code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
                                     break;
                                 }
                                 ((u8 *)object)[8] = 2; /* PS1-layout */
                                 PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[object->kind])(object);
-                                code += 2;
                                 break;
                             default:
-                                code += 2;
                                 break;
                             }
+                            code += 2;
                             slot += 2;
                         } while (code[0] != 0xFF);
~~~

## st13/text_80104F90 / Stg_watch_update / indexed-target-and-advance

Parent: advance-after-dispatch. Stg_watch_update 108/3091, 1220/1216 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -177,4 +177,5 @@
     u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
     StgWatch *ent = PS1_P(StgWatch, entry_addr);
+    typedef struct { u32 prefix[5]; u32 flag; } WatchTarget;
     u8 *code, *slot;

@@ -220,5 +221,5 @@
                                 if (STG_EDGE(D_800989CC, D_80118C98, code[0]) != 0) {
                                 notify:
-                                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                        func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].flag);
                                     break;
                                 }
@@ -263,5 +264,5 @@
                     }
                     if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(PS1_P(WatchTarget, ent->targets)[(s8)slot[0]].flag);
                     }
                     code += 2;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / signed-x-delta

Parent: BASE. Stg_lake_trigger_row_reached 12/550, 320/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1039,5 +1039,5 @@
         goto test_z;
     }
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    hit = row->kind == 0 ? *playerX > row->x : (*playerX - row->x) < 0;
     if (!hit) goto done;
     if (row->direction == 3) goto below;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / signed-z-delta

Parent: BASE. Stg_lake_trigger_row_reached 10/465, 324/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1044,5 +1044,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    hit = (D_800B51C8[0] - row->z) < 0;
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / signed-xz-deltas

Parent: signed-z-delta. Stg_lake_trigger_row_reached 13/755, 328/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1039,5 +1039,5 @@
         goto test_z;
     }
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
+    hit = row->kind == 0 ? *playerX > row->x : (*playerX - row->x) < 0;
     if (!hit) goto done;
     if (row->direction == 3) goto below;
~~~

## st13/text_80104F90 / Stg_spawn_pass / shared-stage-entry

Parent: BASE. Stg_spawn_pass 141/6207, 888/932 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -2230,5 +2230,5 @@
     found = 0;
     for (mi = 0; D_80117B44[mi].stage != 0xFF; mi++) {
-        if (Game_stage[0] == D_80117B44[mi].stage && D_800C1B61[0] == D_80117B44[mi].entry) {
+        if (Game_stage[0] == D_80117B44[mi].stage && Game_stage[1] == D_80117B44[mi].entry) {
             found = 1;
             rows = PS1_P(StgSpawnRow, D_80117B44[mi].rows);
~~~

## st13/text_80104F90 / Stg_spawn_pass / entry-cursor

Parent: BASE. Stg_spawn_pass 177/8363, 868/932 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -2218,5 +2218,5 @@
     StgSpawnRow *rows;
     StgSpawnRow *row;
-    s32 mi;
+    StgSpawnMap *entry;
     StgRec *o;
     u8 *rec;
@@ -2229,8 +2229,8 @@
     rows = 0;
     found = 0;
-    for (mi = 0; D_80117B44[mi].stage != 0xFF; mi++) {
-        if (Game_stage[0] == D_80117B44[mi].stage && D_800C1B61[0] == D_80117B44[mi].entry) {
+    for (entry = D_80117B44; entry->stage != 0xFF; entry++) {
+        if (Game_stage[0] == entry->stage && D_800C1B61[0] == entry->entry) {
             found = 1;
-            rows = PS1_P(StgSpawnRow, D_80117B44[mi].rows);
+            rows = PS1_P(StgSpawnRow, entry->rows);
             break;
         }
~~~

## st13/text_80104F90 / Stg_spawn_pass / stage-entry-and-cursor

Parent: entry-cursor. Stg_spawn_pass 179/8223, 864/932 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -2230,5 +2230,5 @@
     found = 0;
     for (entry = D_80117B44; entry->stage != 0xFF; entry++) {
-        if (Game_stage[0] == entry->stage && D_800C1B61[0] == entry->entry) {
+        if (Game_stage[0] == entry->stage && Game_stage[1] == entry->entry) {
             found = 1;
             rows = PS1_P(StgSpawnRow, entry->rows);
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / phase-register

Parent: part-brightness-next-state. Stg_update_multi_part_actor 2/10, 2076/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2185,7 +2185,7 @@
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        u32 next_state = 2;
-        if (actor->f09 != 0) next_state = 0;
-        actor->f09 = next_state;
+        u32 state = actor->f09;
+        if (state == 0) actor->f09 = 2;
+        else actor->f09 = 0;
         *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
         tail->flags &= ~1;
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / increment-idle-state

Parent: phase-register. Stg_update_multi_part_actor 2/10, 2076/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2186,5 +2186,5 @@
     if (tail->flags & 1) {
         u32 state = actor->f09;
-        if (state == 0) actor->f09 = 2;
+        if (state == 0) actor->f09 = state + 2;
         else actor->f09 = 0;
         *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / assign-active-first

Parent: increment-idle-state. Stg_update_multi_part_actor 4/215, 2076/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2185,7 +2185,6 @@
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        u32 state = actor->f09;
-        if (state == 0) actor->f09 = state + 2;
-        else actor->f09 = 0;
+        if (actor->f09 != 0) actor->f09 = 0;
+        else actor->f09 = 2;
         *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
         tail->flags &= ~1;
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / constant-and-state

Parent: assign-active-first. Stg_update_multi_part_actor 4/20, 2076/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2185,6 +2185,8 @@
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        if (actor->f09 != 0) actor->f09 = 0;
-        else actor->f09 = 2;
+        u32 active = 2;
+        u32 state = actor->f09;
+        if (state == 0) actor->f09 = active;
+        else actor->f09 = 0;
         *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
         tail->flags &= ~1;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / player-fix-snapshot

Parent: BASE. Stg_jump_toward_player_step 3/65, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1715,5 +1715,5 @@
         D_8011E9A0 = pl->pos;
         mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
         plpos = (SVECTOR *)&pl->pos;
         rot = pl->rot.y;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / actor-after-snapshots

Parent: BASE. Stg_jump_toward_player_step 3/210, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1714,7 +1714,7 @@
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
         D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
         plpos = (SVECTOR *)&pl->pos;
+        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
         rot = pl->rot.y;
         rec->f54 = 0;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / member-and-late-actor

Parent: actor-after-snapshots. Stg_jump_toward_player_step 3/210, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1714,5 +1714,5 @@
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
         plpos = (SVECTOR *)&pl->pos;
         mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
~~~

## st08/near_actors / Stg_update_bouncing_actor / hit-before-bound

Parent: embedded-hit-record. Stg_update_bouncing_actor 24/1495, 408/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2081,10 +2081,10 @@
 void Stg_update_bouncing_actor(StgRec *rec) {
     StgMove *motion = (StgMove *)rec;
-    struct BounceHitRecord { u8 prefix[0x348]; StgSubHit hit; };
-    struct BounceHitRecord *owner = (struct BounceHitRecord *)rec;
-    StgSubHit *hit = &owner->hit; /* PS1-layout */
+    StgSubHit *hit;
+    u32 collision;
     motion->pos2 = motion->pos;
     motion->fix2 = motion->fix;
     motion->rot2 = motion->rot;
+    hit = (StgSubHit *)((u8 *)rec + 0x348); /* PS1-layout */
     rec->pos.x = rec->pos.x + rec->f44;
     rec->pos.y = rec->pos.y + rec->f46;
@@ -2093,6 +2093,7 @@
     motion->fix.y = (u32)(s32)rec->pos.y << 16;
     motion->fix.z = (u32)(s32)rec->pos.z << 16;
-    if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) { /* PS1-layout */
-        func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
+    collision = hit->hits & 0x04000000;
+    if (rec->pos.z >= 0x400 || collision) { /* PS1-layout */
+        func_8001A050(collision ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
         if (rec->f44 < 0) {
             rec->f44 = -0x50;
~~~

## st08/near_actors / Stg_update_bouncing_actor / inside-bound-first

Parent: hit-before-bound. Stg_update_bouncing_actor 13/895, 416/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2082,5 +2082,4 @@
     StgMove *motion = (StgMove *)rec;
     StgSubHit *hit;
-    u32 collision;
     motion->pos2 = motion->pos;
     motion->fix2 = motion->fix;
@@ -2093,7 +2092,8 @@
     motion->fix.y = (u32)(s32)rec->pos.y << 16;
     motion->fix.z = (u32)(s32)rec->pos.z << 16;
-    collision = hit->hits & 0x04000000;
-    if (rec->pos.z >= 0x400 || collision) { /* PS1-layout */
-        func_8001A050(collision ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
+    if (rec->pos.z < 0x400 && !(hit->hits & 0x04000000)) {
+        St08_add_actor_near_entry_raised(rec, hit); /* PS1-layout */
+    } else {
+        func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
         if (rec->f44 < 0) {
             rec->f44 = -0x50;
@@ -2104,6 +2104,4 @@
         rec->f46 = -0x3C;
         rec->f09 += 1;
-    } else {
-        St08_add_actor_near_entry_raised(rec, hit); /* PS1-layout */
     }
     rec->f58 = rec->f58 + 0x400;
~~~

## st08/near_actors / Stg_update_bouncing_actor / inside-bound-captured-hit

Parent: inside-bound-first. Stg_update_bouncing_actor 26/2185, 408/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2082,4 +2082,5 @@
     StgMove *motion = (StgMove *)rec;
     StgSubHit *hit;
+    u32 collision;
     motion->pos2 = motion->pos;
     motion->fix2 = motion->fix;
@@ -2092,8 +2093,9 @@
     motion->fix.y = (u32)(s32)rec->pos.y << 16;
     motion->fix.z = (u32)(s32)rec->pos.z << 16;
-    if (rec->pos.z < 0x400 && !(hit->hits & 0x04000000)) {
+    collision = hit->hits & 0x04000000;
+    if (rec->pos.z < 0x400 && !collision) {
         St08_add_actor_near_entry_raised(rec, hit); /* PS1-layout */
     } else {
-        func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
+        func_8001A050(collision ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
         if (rec->f44 < 0) {
             rec->f44 = -0x50;
~~~

## st0a/woods_boss / Stg_track_player_pitch / persistent-angle-roles

Parent: BASE. Stg_track_player_pitch 20/120, 456/456 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1680,45 +1680,45 @@
 void Stg_track_player_pitch(StgRec *r) {
     u8 *sub = (u8 *)r + 0x308; /* PS1-layout */
-    /* first and second are the first and second angle arguments of the step calls: target then current in the
-     * first arm, current then the new target in the second (each arm sets both before use) */
-    u16 first, second;
+    /* goal and current are the goal and current angle arguments of the step calls: target then current in the
+     * goal arm, current then the new target in the current (each arm sets both before use) */
+    u16 goal, current;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
         if ((s16)r->f368 != (s16)r->f328) {
-            first = r->f368 & 0xfff;
-            second = r->f328 & 0xfff;
-            if (first < 0x800) {
-                if (second >= 0x800 && second < 0xfff) {
-                    Stg_step_angle_away(r, first, second);
+            goal = r->f368 & 0xfff;
+            current = r->f328 & 0xfff;
+            if (goal < 0x800) {
+                if (current >= 0x800 && current < 0xfff) {
+                    Stg_step_angle_away(r, goal, current);
                 } else {
-                    Stg_step_angle_toward(r, first, second);
+                    Stg_step_angle_toward(r, goal, current);
                 }
             }
-            if (first >= 0x800 && first < 0xfff) {
-                if (second < 0x800) {
-                    Stg_step_angle_away(r, first, second);
+            if (goal >= 0x800 && goal < 0xfff) {
+                if (current < 0x800) {
+                    Stg_step_angle_away(r, goal, current);
                 } else {
-                    Stg_step_angle_toward(r, first, second);
+                    Stg_step_angle_toward(r, goal, current);
                 }
             }
         }
     } else {
-        first = r->f328 & 0xfff;
+        current = r->f328 & 0xfff;
         pl->fC4 = pl->pos;
-        second = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
-        r->f328 = second;
-        if (first < 0x800) {
-            if (second >= 0x800 && second < 0xfff) {
-                Stg_retarget_angle_away(r, first, second);
+        goal = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
+        r->f328 = goal;
+        if (current < 0x800) {
+            if (goal >= 0x800 && goal < 0xfff) {
+                Stg_retarget_angle_away(r, current, goal);
             } else {
-                Stg_retarget_angle_toward(r, first, second);
-            }
-        }
-        if (first >= 0x800 && first < 0xfff) {
-            if (second < 0x800) {
-                Stg_retarget_angle_away(r, first, second);
+                Stg_retarget_angle_toward(r, current, goal);
+            }
+        }
+        if (current >= 0x800 && current < 0xfff) {
+            if (goal < 0x800) {
+                Stg_retarget_angle_away(r, current, goal);
             } else {
-                Stg_retarget_angle_toward(r, first, second);
+                Stg_retarget_angle_toward(r, current, goal);
             }
         }
~~~

## st0a/woods_boss / Stg_track_player_pitch / wide-angle-roles

Parent: persistent-angle-roles. Stg_track_player_pitch 59/2211, 444/456 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1682,5 +1682,5 @@
     /* goal and current are the goal and current angle arguments of the step calls: target then current in the
      * goal arm, current then the new target in the current (each arm sets both before use) */
-    u16 goal, current;
+    u32 goal, current;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
~~~

## st0a/woods_boss / Stg_track_player_pitch / sample-raw-pair

Parent: wide-angle-roles. Stg_track_player_pitch 65/3487, 484/456 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1682,11 +1682,13 @@
     /* goal and current are the goal and current angle arguments of the step calls: target then current in the
      * goal arm, current then the new target in the current (each arm sets both before use) */
-    u32 goal, current;
+    u16 goal, current;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
-        if ((s16)r->f368 != (s16)r->f328) {
-            goal = r->f368 & 0xfff;
-            current = r->f328 & 0xfff;
+        goal = r->f368;
+        current = r->f328;
+        if (goal != current) {
+            goal = goal & 0xfff;
+            current = current & 0xfff;
             if (goal < 0x800) {
                 if (current >= 0x800 && current < 0xfff) {
~~~

## st0c/turning_and_leashed_actors / Stg_track_player_pitch / persistent-angle-roles

Parent: BASE. Stg_track_player_pitch 20/120, 456/456 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1474,45 +1474,45 @@
 void Stg_track_player_pitch(StgRec *r) {
     u8 *sub = (u8 *)r + 0x308; /* PS1-layout */
-    /* first and second are the first and second angle arguments of the step calls: target then current in the
-     * first arm, current then the new target in the second (each arm sets both before use) */
-    u16 first, second;
+    /* goal and current are the goal and current angle arguments of the step calls: target then current in the
+     * goal arm, current then the new target in the current (each arm sets both before use) */
+    u16 goal, current;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
         if ((s16)r->f368 != (s16)r->f328) {
-            first = r->f368 & 0xfff;
-            second = r->f328 & 0xfff;
-            if (first < 0x800) {
-                if (second >= 0x800 && second < 0xfff) {
-                    Stg_step_angle_away(r, first, second);
+            goal = r->f368 & 0xfff;
+            current = r->f328 & 0xfff;
+            if (goal < 0x800) {
+                if (current >= 0x800 && current < 0xfff) {
+                    Stg_step_angle_away(r, goal, current);
                 } else {
-                    Stg_step_angle_toward(r, first, second);
+                    Stg_step_angle_toward(r, goal, current);
                 }
             }
-            if (first >= 0x800 && first < 0xfff) {
-                if (second < 0x800) {
-                    Stg_step_angle_away(r, first, second);
+            if (goal >= 0x800 && goal < 0xfff) {
+                if (current < 0x800) {
+                    Stg_step_angle_away(r, goal, current);
                 } else {
-                    Stg_step_angle_toward(r, first, second);
+                    Stg_step_angle_toward(r, goal, current);
                 }
             }
         }
     } else {
-        first = r->f328 & 0xfff;
+        current = r->f328 & 0xfff;
         pl->fC4 = pl->pos;
-        second = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
-        r->f328 = second;
-        if (first < 0x800) {
-            if (second >= 0x800 && second < 0xfff) {
-                Stg_retarget_angle_away(r, first, second);
+        goal = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
+        r->f328 = goal;
+        if (current < 0x800) {
+            if (goal >= 0x800 && goal < 0xfff) {
+                Stg_retarget_angle_away(r, current, goal);
             } else {
-                Stg_retarget_angle_toward(r, first, second);
-            }
-        }
-        if (first >= 0x800 && first < 0xfff) {
-            if (second < 0x800) {
-                Stg_retarget_angle_away(r, first, second);
+                Stg_retarget_angle_toward(r, current, goal);
+            }
+        }
+        if (current >= 0x800 && current < 0xfff) {
+            if (goal < 0x800) {
+                Stg_retarget_angle_away(r, current, goal);
             } else {
-                Stg_retarget_angle_toward(r, first, second);
+                Stg_retarget_angle_toward(r, current, goal);
             }
         }
~~~

## st0c/turning_and_leashed_actors / Stg_track_player_pitch / wide-angle-roles

Parent: persistent-angle-roles. Stg_track_player_pitch 59/2211, 444/456 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1476,5 +1476,5 @@
     /* goal and current are the goal and current angle arguments of the step calls: target then current in the
      * goal arm, current then the new target in the current (each arm sets both before use) */
-    u16 goal, current;
+    u32 goal, current;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
~~~

## st0c/turning_and_leashed_actors / Stg_track_player_pitch / sample-raw-pair

Parent: wide-angle-roles. Stg_track_player_pitch 65/3487, 484/456 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1476,11 +1476,13 @@
     /* goal and current are the goal and current angle arguments of the step calls: target then current in the
      * goal arm, current then the new target in the current (each arm sets both before use) */
-    u32 goal, current;
+    u16 goal, current;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
-        if ((s16)r->f368 != (s16)r->f328) {
-            goal = r->f368 & 0xfff;
-            current = r->f328 & 0xfff;
+        goal = r->f368;
+        current = r->f328;
+        if (goal != current) {
+            goal = goal & 0xfff;
+            current = current & 0xfff;
             if (goal < 0x800) {
                 if (current >= 0x800 && current < 0xfff) {
~~~

## st10/text_8010558C / Stg_track_player_pitch / persistent-angle-roles

Parent: BASE. Stg_track_player_pitch 20/120, 456/456 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1629,45 +1629,45 @@
 void Stg_track_player_pitch(StgRec *r) {
     u8 *sub = (u8 *)r + 0x308; /* PS1-layout */
-    /* first and second are the first and second angle arguments of the step calls: target then current in the
-     * first arm, current then the new target in the second (each arm sets both before use) */
-    u16 first, second;
+    /* goal and current are the goal and current angle arguments of the step calls: target then current in the
+     * goal arm, current then the new target in the current (each arm sets both before use) */
+    u16 goal, current;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
         if ((s16)r->f368 != (s16)r->f328) {
-            first = r->f368 & 0xfff;
-            second = r->f328 & 0xfff;
-            if (first < 0x800) {
-                if (second >= 0x800 && second < 0xfff) {
-                    Stg_step_angle_away(r, first, second);
+            goal = r->f368 & 0xfff;
+            current = r->f328 & 0xfff;
+            if (goal < 0x800) {
+                if (current >= 0x800 && current < 0xfff) {
+                    Stg_step_angle_away(r, goal, current);
                 } else {
-                    Stg_step_angle_toward(r, first, second);
+                    Stg_step_angle_toward(r, goal, current);
                 }
             }
-            if (first >= 0x800 && first < 0xfff) {
-                if (second < 0x800) {
-                    Stg_step_angle_away(r, first, second);
+            if (goal >= 0x800 && goal < 0xfff) {
+                if (current < 0x800) {
+                    Stg_step_angle_away(r, goal, current);
                 } else {
-                    Stg_step_angle_toward(r, first, second);
+                    Stg_step_angle_toward(r, goal, current);
                 }
             }
         }
     } else {
-        first = r->f328 & 0xfff;
+        current = r->f328 & 0xfff;
         pl->fC4 = pl->pos;
-        second = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
-        r->f328 = second;
-        if (first < 0x800) {
-            if (second >= 0x800 && second < 0xfff) {
-                Stg_retarget_angle_away(r, first, second);
+        goal = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
+        r->f328 = goal;
+        if (current < 0x800) {
+            if (goal >= 0x800 && goal < 0xfff) {
+                Stg_retarget_angle_away(r, current, goal);
             } else {
-                Stg_retarget_angle_toward(r, first, second);
-            }
-        }
-        if (first >= 0x800 && first < 0xfff) {
-            if (second < 0x800) {
-                Stg_retarget_angle_away(r, first, second);
+                Stg_retarget_angle_toward(r, current, goal);
+            }
+        }
+        if (current >= 0x800 && current < 0xfff) {
+            if (goal < 0x800) {
+                Stg_retarget_angle_away(r, current, goal);
             } else {
-                Stg_retarget_angle_toward(r, first, second);
+                Stg_retarget_angle_toward(r, current, goal);
             }
         }
~~~

## st10/text_8010558C / Stg_track_player_pitch / wide-angle-roles

Parent: persistent-angle-roles. Stg_track_player_pitch 59/2211, 444/456 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1631,5 +1631,5 @@
     /* goal and current are the goal and current angle arguments of the step calls: target then current in the
      * goal arm, current then the new target in the current (each arm sets both before use) */
-    u16 goal, current;
+    u32 goal, current;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
~~~

## st10/text_8010558C / Stg_track_player_pitch / sample-raw-pair

Parent: wide-angle-roles. Stg_track_player_pitch 65/3487, 484/456 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1631,11 +1631,13 @@
     /* goal and current are the goal and current angle arguments of the step calls: target then current in the
      * goal arm, current then the new target in the current (each arm sets both before use) */
-    u32 goal, current;
+    u16 goal, current;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
-        if ((s16)r->f368 != (s16)r->f328) {
-            goal = r->f368 & 0xfff;
-            current = r->f328 & 0xfff;
+        goal = r->f368;
+        current = r->f328;
+        if (goal != current) {
+            goal = goal & 0xfff;
+            current = current & 0xfff;
             if (goal < 0x800) {
                 if (current >= 0x800 && current < 0xfff) {
~~~

## st11/text_801041A4 / Stg_track_player_pitch / persistent-angle-roles

Parent: BASE. Stg_track_player_pitch 20/120, 456/456 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1589,23 +1589,25 @@
 void Stg_track_player_pitch(StgRec *r) {
     u8 *sub = (u8 *)r + 0x308; /* PS1-layout */
-    u16 target, current;
+    /* goal and current are the goal and current angle arguments of the step calls: target then current in the
+     * goal arm, current then the new target in the current (each arm sets both before use) */
+    u16 goal, current;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
         if ((s16)r->f368 != (s16)r->f328) {
-            target = r->f368 & 0xfff;
+            goal = r->f368 & 0xfff;
             current = r->f328 & 0xfff;
-            if (target < 0x800) {
+            if (goal < 0x800) {
                 if (current >= 0x800 && current < 0xfff) {
-                    Stg_step_angle_away(r, target, current);
+                    Stg_step_angle_away(r, goal, current);
                 } else {
-                    Stg_step_angle_toward(r, target, current);
+                    Stg_step_angle_toward(r, goal, current);
                 }
             }
-            if (target >= 0x800 && target < 0xfff) {
+            if (goal >= 0x800 && goal < 0xfff) {
                 if (current < 0x800) {
-                    Stg_step_angle_away(r, target, current);
+                    Stg_step_angle_away(r, goal, current);
                 } else {
-                    Stg_step_angle_toward(r, target, current);
+                    Stg_step_angle_toward(r, goal, current);
                 }
             }
@@ -1614,19 +1616,18 @@
         current = r->f328 & 0xfff;
         pl->fC4 = pl->pos;
-        target = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
-        r->f368 = target;
-        r->f328 = target;
+        goal = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->f198.values, ((PlWorkPosArr *)pl)->fC4.values, r->f366, 0, 0xac) & 0xfff;
+        r->f328 = goal;
         if (current < 0x800) {
-            if (target >= 0x800 && target < 0xfff) {
-                Stg_retarget_angle_away(r, current, target);
+            if (goal >= 0x800 && goal < 0xfff) {
+                Stg_retarget_angle_away(r, current, goal);
             } else {
-                Stg_retarget_angle_toward(r, current, target);
+                Stg_retarget_angle_toward(r, current, goal);
             }
         }
         if (current >= 0x800 && current < 0xfff) {
-            if (target < 0x800) {
-                Stg_retarget_angle_away(r, current, target);
+            if (goal < 0x800) {
+                Stg_retarget_angle_away(r, current, goal);
             } else {
-                Stg_retarget_angle_toward(r, current, target);
+                Stg_retarget_angle_toward(r, current, goal);
             }
         }
~~~

## st11/text_801041A4 / Stg_track_player_pitch / wide-angle-roles

Parent: persistent-angle-roles. Stg_track_player_pitch 59/2211, 444/456 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1591,5 +1591,5 @@
     /* goal and current are the goal and current angle arguments of the step calls: target then current in the
      * goal arm, current then the new target in the current (each arm sets both before use) */
-    u16 goal, current;
+    u32 goal, current;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
~~~

## st11/text_801041A4 / Stg_track_player_pitch / sample-raw-pair

Parent: wide-angle-roles. Stg_track_player_pitch 65/3487, 484/456 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1591,11 +1591,13 @@
     /* goal and current are the goal and current angle arguments of the step calls: target then current in the
      * goal arm, current then the new target in the current (each arm sets both before use) */
-    u32 goal, current;
+    u16 goal, current;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;

     if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
-        if ((s16)r->f368 != (s16)r->f328) {
-            goal = r->f368 & 0xfff;
-            current = r->f328 & 0xfff;
+        goal = r->f368;
+        current = r->f328;
+        if (goal != current) {
+            goal = goal & 0xfff;
+            current = current & 0xfff;
             if (goal < 0x800) {
                 if (current >= 0x800 && current < 0xfff) {
~~~

## st09/ground_attacker / St09_init_ground_offset_actor / descriptor-slot-before-clears

Parent: BASE. St09_init_ground_offset_actor 23/1275, 356/356 B.

~~~diff
--- src/ovl/st09/ground_attacker.c
+++ src/ovl/st09/ground_attacker.c
@@ -926,4 +926,5 @@
 void St09_init_ground_offset_actor(StgRec *actor) {
     s32 hit_points;
+    u32 *slot;

     actor->f54 = 0;
@@ -941,8 +942,9 @@
     STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
     STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
+    slot = &PS1_P(u32, D_80098844)[actor->f02];
     STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
     STG_SET_HALF_PAIR(actor->f360, actor->f362, 0, 0);
     actor->sub.flags = 0xEE;
-    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
+    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, *slot)[0xF], -0x60); /* PS1-layout */
     /* the type pointer is read again through f02: cached in a local, 28 differing lines (356 -> 360 B) */
     hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
~~~

## st09/ground_attacker / St09_init_ground_offset_actor / descriptor-address-before-clears

Parent: BASE. St09_init_ground_offset_actor 15/675, 356/356 B.

~~~diff
--- src/ovl/st09/ground_attacker.c
+++ src/ovl/st09/ground_attacker.c
@@ -926,4 +926,5 @@
 void St09_init_ground_offset_actor(StgRec *actor) {
     s32 hit_points;
+    u32 descriptor;

     actor->f54 = 0;
@@ -941,8 +942,9 @@
     STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
     STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
+    descriptor = PS1_P(u32, D_80098844)[actor->f02];
     STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
     STG_SET_HALF_PAIR(actor->f360, actor->f362, 0, 0);
     actor->sub.flags = 0xEE;
-    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
+    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, descriptor)[0xF], -0x60); /* PS1-layout */
     /* the type pointer is read again through f02: cached in a local, 28 differing lines (356 -> 360 B) */
     hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
~~~

## st09/ground_attacker / St09_init_ground_offset_actor / decoded-descriptor-before-clears

Parent: BASE. St09_init_ground_offset_actor 15/675, 356/356 B.

~~~diff
--- src/ovl/st09/ground_attacker.c
+++ src/ovl/st09/ground_attacker.c
@@ -926,4 +926,5 @@
 void St09_init_ground_offset_actor(StgRec *actor) {
     s32 hit_points;
+    u8 *descriptor;

     actor->f54 = 0;
@@ -941,8 +942,9 @@
     STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
     STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
+    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
     STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
     STG_SET_HALF_PAIR(actor->f360, actor->f362, 0, 0);
     actor->sub.flags = 0xEE;
-    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
+    Chase_init((u8 *)actor + 0x36C, descriptor[0xF], -0x60); /* PS1-layout */
     /* the type pointer is read again through f02: cached in a local, 28 differing lines (356 -> 360 B) */
     hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
~~~

## st08/walkers_and_painter / Stg_track_place_record / center-pair-before-stores

Parent: BASE. Stg_track_place_record 23/910, 388/396 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1636,4 +1636,6 @@
     u32 cosv; /* unsigned steps preserve the MIPS low-word coordinate updates */
     u32 sinv;
+    s32 z;
+    s32 x;
     StgSubCCCell *sub = (StgSubCCCell *)((u8 *)rec + 0xCC); /* PS1-layout: centre, direction and heading cell */

@@ -1643,6 +1645,8 @@
     cosv = rcos(rec->fDE) * 8192;
     sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536; /* PS1-layout */
-    rec->f24 = sub->f18 * 65536; /* PS1-layout */
+    x = sub->f16;
+    z = sub->f18;
+    rec->f1C = x * 65536; /* PS1-layout */
+    rec->f24 = z * 65536; /* PS1-layout */
     if (rec->fD8 == 0) {
         rec->f24 -= sinv;
~~~

## st08/walkers_and_painter / Stg_track_place_record / direction-between-centers

Parent: BASE. Stg_track_place_record 20/665, 392/396 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1636,4 +1636,5 @@
     u32 cosv; /* unsigned steps preserve the MIPS low-word coordinate updates */
     u32 sinv;
+    u8 direction;
     StgSubCCCell *sub = (StgSubCCCell *)((u8 *)rec + 0xCC); /* PS1-layout: centre, direction and heading cell */

@@ -1644,12 +1645,13 @@
     sinv = rsin(rec->fDE) * 8192;
     rec->f1C = sub->f16 * 65536; /* PS1-layout */
+    direction = sub->dir;
     rec->f24 = sub->f18 * 65536; /* PS1-layout */
-    if (rec->fD8 == 0) {
+    if (direction == 0) {
         rec->f24 -= sinv;
         rec->f1C += sign * cosv;
-    } else if (rec->fD8 == 1) {
+    } else if (direction == 1) {
         rec->f1C -= sinv;
         rec->f24 -= sign * cosv;
-    } else if (rec->fD8 == 2) {
+    } else if (direction == 2) {
         rec->f24 += sinv;
         rec->f1C -= sign * cosv;
~~~

## st08/walkers_and_painter / Stg_track_place_record / switch-after-centers

Parent: BASE. Stg_track_place_record 38/2095, 412/396 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1645,14 +1645,18 @@
     rec->f1C = sub->f16 * 65536; /* PS1-layout */
     rec->f24 = sub->f18 * 65536; /* PS1-layout */
-    if (rec->fD8 == 0) {
+    switch (sub->dir) {
+    case 0:
         rec->f24 -= sinv;
         rec->f1C += sign * cosv;
-    } else if (rec->fD8 == 1) {
+        break;
+    case 1:
         rec->f1C -= sinv;
         rec->f24 -= sign * cosv;
-    } else if (rec->fD8 == 2) {
+        break;
+    case 2:
         rec->f24 += sinv;
         rec->f1C -= sign * cosv;
-    } else {
+        break;
+    default:
         rec->f1C += sinv;
         rec->f24 += sign * cosv;
~~~

## st08/walkers_and_painter / Stg_track_place_record / pair-and-mid-direction

Parent: BASE. Stg_track_place_record 20/665, 392/396 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1636,4 +1636,7 @@
     u32 cosv; /* unsigned steps preserve the MIPS low-word coordinate updates */
     u32 sinv;
+    u8 direction;
+    s32 z;
+    s32 x;
     StgSubCCCell *sub = (StgSubCCCell *)((u8 *)rec + 0xCC); /* PS1-layout: centre, direction and heading cell */

@@ -1643,13 +1646,16 @@
     cosv = rcos(rec->fDE) * 8192;
     sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536; /* PS1-layout */
-    rec->f24 = sub->f18 * 65536; /* PS1-layout */
-    if (rec->fD8 == 0) {
+    x = sub->f16;
+    z = sub->f18;
+    rec->f1C = x * 65536; /* PS1-layout */
+    direction = sub->dir;
+    rec->f24 = z * 65536; /* PS1-layout */
+    if (direction == 0) {
         rec->f24 -= sinv;
         rec->f1C += sign * cosv;
-    } else if (rec->fD8 == 1) {
+    } else if (direction == 1) {
         rec->f1C -= sinv;
         rec->f24 -= sign * cosv;
-    } else if (rec->fD8 == 2) {
+    } else if (direction == 2) {
         rec->f24 += sinv;
         rec->f1C -= sign * cosv;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / branch-origins

Parent: BASE. Stg_route_check_entry 49/850, 456/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1582,4 +1582,5 @@
     s32 cell_offset_sum;
     s32 at_corner;
+    s32 edge_origin;
     s32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */

@@ -1609,8 +1610,11 @@
         sub->f18 = cell_z - 0x40;
         if (sub->dir & 1) {
+            edge_origin = cell_z - 0x41;
             step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 = edge_origin + step;
         } else {
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            edge_origin = cell_x - 0x41;
+            step = ((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2;
+            sub->f16 = edge_origin + step;
         }
         sub->f16 = (u32)(s32)sub->f16 << 9;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / branch-origins-wide

Parent: branch-origins. Stg_route_check_entry 37/1555, 448/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1578,6 +1578,6 @@
     u8 direction;
     u8 turn_bit;
-    s16 cell_z;
-    s16 cell_x;
+    s32 cell_z;
+    s32 cell_x;
     s32 cell_offset_sum;
     s32 at_corner;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / branch-origins-reverse

Parent: BASE. Stg_route_check_entry 51/1115, 456/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1582,4 +1582,5 @@
     s32 cell_offset_sum;
     s32 at_corner;
+    s32 edge_origin;
     s32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */

@@ -1608,9 +1609,12 @@
         sub->f16 = cell_x - 0x40;
         sub->f18 = cell_z - 0x40;
-        if (sub->dir & 1) {
+        if (!(sub->dir & 1)) {
+            edge_origin = cell_x - 0x41;
+            step = ((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2;
+            sub->f16 = edge_origin + step;
+        } else {
+            edge_origin = cell_z - 0x41;
             step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
-        } else {
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f18 = edge_origin + step;
         }
         sub->f16 = (u32)(s32)sub->f16 << 9;
~~~

## st09/ground_objects / Stg_actor_init / chase-record-init

Parent: BASE. Stg_actor_init 9/335, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1840,8 +1840,12 @@
 void Stg_actor_init(StgRec *actor) {
     u32 type_flags;
-
-    actor->f158 = 0x02000200;
-    actor->f15C = 0x200;
-    actor->f15E = 0x4210;
+    StgChase348 *chase = (StgChase348 *)((u8 *)actor + 0x348);
+    s32 life;
+    StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
+
+    scale->x = 0x200;
+    scale->y = 0x200;
+    scale->z = 0x200;
+    scale->colour = 0x4210;
     actor->f54 = 0;
     actor->f58 = 0;
@@ -1854,11 +1858,12 @@
     actor->f00 |= 2;
     func_8002F9C4((u8 *)actor, 0);
-    Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
+    Chase_init(chase->chase, 4, -0x60);
     actor->f78 = PS1_A(D_8011E0A8);
+    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
     actor->f74 = 0;
-    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
-    actor->f6E = actor->fB0;
+    actor->fB0 = life << 4;
+    actor->f6E = life << 4;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
+    chase->hit = 0;
     *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
     *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
~~~

## st09/ground_objects / Stg_actor_init / hit-tail-clears

Parent: chase-record-init. Stg_actor_init 3/65, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1840,6 +1840,7 @@
 void Stg_actor_init(StgRec *actor) {
     u32 type_flags;
-    StgChase348 *chase = (StgChase348 *)((u8 *)actor + 0x348);
     s32 life;
+    struct ActorHitWords { u32 motion; u32 middle[2]; u32 status; u32 flags; };
+    struct ActorHitWords *hit = (struct ActorHitWords *)((u8 *)actor + 0x35C);
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);

@@ -1858,5 +1859,5 @@
     actor->f00 |= 2;
     func_8002F9C4((u8 *)actor, 0);
-    Chase_init(chase->chase, 4, -0x60);
+    Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
     actor->f78 = PS1_A(D_8011E0A8);
     life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -1865,8 +1866,8 @@
     actor->f6E = life << 4;
     actor->fB2 = 0;
-    chase->hit = 0;
-    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
-    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
+    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
+    hit->motion = 0;
+    hit->status = 0;
+    hit->flags = 0;
     type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
     actor->f37C = 0x100;
~~~

## st09/ground_objects / Stg_actor_init / chase-and-hit-tail

Parent: hit-tail-clears. Stg_actor_init 0/0, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1840,4 +1840,5 @@
 void Stg_actor_init(StgRec *actor) {
     u32 type_flags;
+    StgChase348 *chase = (StgChase348 *)((u8 *)actor + 0x348);
     s32 life;
     struct ActorHitWords { u32 motion; u32 middle[2]; u32 status; u32 flags; };
@@ -1859,5 +1860,5 @@
     actor->f00 |= 2;
     func_8002F9C4((u8 *)actor, 0);
-    Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
+    Chase_init(chase->chase, 4, -0x60);
     actor->f78 = PS1_A(D_8011E0A8);
     life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -1866,5 +1867,5 @@
     actor->f6E = life << 4;
     actor->fB2 = 0;
-    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
+    chase->hit = 0;
     hit->motion = 0;
     hit->status = 0;
~~~

## st09/ground_objects / Stg_actor_init / field-clears-flags

Parent: chase-and-hit-tail. Stg_actor_init 0/0, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1874,5 +1874,5 @@
     actor->f37C = 0x100;
     actor->f37E = 0x40;
-    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
+    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
     func_800322A8((u8 *)actor, 0, 0);
     actor->f08 = 1;
~~~

## st09/ground_objects / Stg_actor_init / field-clears-record

Parent: field-clears-flags. Stg_actor_init 9/335, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1842,6 +1842,4 @@
     StgChase348 *chase = (StgChase348 *)((u8 *)actor + 0x348);
     s32 life;
-    struct ActorHitWords { u32 motion; u32 middle[2]; u32 status; u32 flags; };
-    struct ActorHitWords *hit = (struct ActorHitWords *)((u8 *)actor + 0x35C);
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);

@@ -1868,7 +1866,7 @@
     actor->fB2 = 0;
     chase->hit = 0;
-    hit->motion = 0;
-    hit->status = 0;
-    hit->flags = 0;
+    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
     type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
     actor->f37C = 0x100;
~~~

## st09/ground_objects / Stg_actor_init / field-clears-subrecord

Parent: field-clears-record. Stg_actor_init 9/335, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1842,4 +1842,6 @@
     StgChase348 *chase = (StgChase348 *)((u8 *)actor + 0x348);
     s32 life;
+    struct ActorHitWords { s16 f35C, f35E; u8 reserved[8]; u16 f368; u8 f36A, f36B; u16 f36C; u8 f36E, f36F; };
+    struct ActorHitWords *hit = (struct ActorHitWords *)((u8 *)actor + 0x35C);
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);

@@ -1866,7 +1868,7 @@
     actor->fB2 = 0;
     chase->hit = 0;
-    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(actor->f36C, actor->f36E, actor->f36F, 0, 0, 0);
+    STG_SET_HALF_PAIR(hit->f35C, hit->f35E, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(hit->f368, hit->f36A, hit->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
     type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
     actor->f37C = 0x100;
~~~

## st09/ground_objects / Stg_actor_init / group-init-fields-word

Parent: field-clears-subrecord. Stg_actor_init 4/210, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1869,6 +1869,6 @@
     chase->hit = 0;
     STG_SET_HALF_PAIR(hit->f35C, hit->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(hit->f368, hit->f36A, hit->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(hit->f368, hit->f36A, hit->f36B, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
     type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
     actor->f37C = 0x100;
~~~

## st09/ground_objects / Stg_actor_init / group-init-pair-parts

Parent: group-init-fields-word. Stg_actor_init 23/1719, 324/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1842,5 +1842,7 @@
     StgChase348 *chase = (StgChase348 *)((u8 *)actor + 0x348);
     s32 life;
-    struct ActorHitWords { s16 f35C, f35E; u8 reserved[8]; u16 f368; u8 f36A, f36B; u16 f36C; u8 f36E, f36F; };
+    struct MotionPair { s16 x, z; };
+    struct MotionPair stopped = { 0, 0 };
+    struct ActorHitWords { struct MotionPair motion; u8 reserved[8]; u16 f368; u8 f36A, f36B; u16 f36C; u8 f36E, f36F; };
     struct ActorHitWords *hit = (struct ActorHitWords *)((u8 *)actor + 0x35C);
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
@@ -1868,7 +1870,7 @@
     actor->fB2 = 0;
     chase->hit = 0;
-    STG_SET_HALF_PAIR(hit->f35C, hit->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE_WORD(hit->f368, hit->f36A, hit->f36B, 0);
-    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
+    hit->motion = stopped;
+    STG_SET_HALF_BYTE_BYTE(hit->f368, hit->f36A, hit->f36B, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
     type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
     actor->f37C = 0x100;
~~~

## st09/ground_objects / Stg_actor_init / group-init-pair-word

Parent: group-init-pair-parts. Stg_actor_init 22/1629, 324/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1871,6 +1871,6 @@
     chase->hit = 0;
     hit->motion = stopped;
-    STG_SET_HALF_BYTE_BYTE(hit->f368, hit->f36A, hit->f36B, 0, 0, 0);
-    STG_SET_HALF_BYTE_BYTE(hit->f36C, hit->f36E, hit->f36F, 0, 0, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(hit->f368, hit->f36A, hit->f36B, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
     type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
     actor->f37C = 0x100;
~~~

## st09/ground_objects / Stg_actor_init / motion-clear-before-f36C

Parent: group-init-pair-word. Stg_actor_init 4/210, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1842,7 +1842,5 @@
     StgChase348 *chase = (StgChase348 *)((u8 *)actor + 0x348);
     s32 life;
-    struct MotionPair { s16 x, z; };
-    struct MotionPair stopped = { 0, 0 };
-    struct ActorHitWords { struct MotionPair motion; u8 reserved[8]; u16 f368; u8 f36A, f36B; u16 f36C; u8 f36E, f36F; };
+    struct ActorHitWords { s16 f35C, f35E; u8 reserved[8]; u16 f368; u8 f36A, f36B; u16 f36C; u8 f36E, f36F; };
     struct ActorHitWords *hit = (struct ActorHitWords *)((u8 *)actor + 0x35C);
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
@@ -1870,6 +1868,6 @@
     actor->fB2 = 0;
     chase->hit = 0;
-    hit->motion = stopped;
     STG_SET_HALF_BYTE_BYTE_WORD(hit->f368, hit->f36A, hit->f36B, 0);
+    STG_SET_HALF_PAIR(hit->f35C, hit->f35E, 0, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
     type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
~~~

## st09/ground_objects / Stg_actor_init / motion-clear-before-type_flags

Parent: motion-clear-before-f36C. Stg_actor_init 4/210, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1869,6 +1869,6 @@
     chase->hit = 0;
     STG_SET_HALF_BYTE_BYTE_WORD(hit->f368, hit->f36A, hit->f36B, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
     STG_SET_HALF_PAIR(hit->f35C, hit->f35E, 0, 0);
-    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
     type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
     actor->f37C = 0x100;
~~~

## st09/ground_objects / Stg_actor_init / motion-clear-before-f37C

Parent: motion-clear-before-type_flags. Stg_actor_init 4/210, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1870,6 +1870,6 @@
     STG_SET_HALF_BYTE_BYTE_WORD(hit->f368, hit->f36A, hit->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
+    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
     STG_SET_HALF_PAIR(hit->f35C, hit->f35E, 0, 0);
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
~~~

## st09/ground_objects / Stg_actor_init / word-through-tail

Parent: motion-clear-before-f37C. Stg_actor_init 4/210, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1868,8 +1868,8 @@
     actor->fB2 = 0;
     chase->hit = 0;
+    STG_SET_HALF_PAIR_WORD(hit->f35C, hit->f35E, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(hit->f368, hit->f36A, hit->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
     type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
-    STG_SET_HALF_PAIR(hit->f35C, hit->f35E, 0, 0);
     actor->f37C = 0x100;
     actor->f37E = 0x40;
~~~

## st09/ground_objects / Stg_actor_init / word-through-actor

Parent: word-through-tail. Stg_actor_init 4/210, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1868,5 +1868,5 @@
     actor->fB2 = 0;
     chase->hit = 0;
-    STG_SET_HALF_PAIR_WORD(hit->f35C, hit->f35E, 0);
+    STG_SET_HALF_PAIR_WORD(actor->f35C, actor->f35E, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(hit->f368, hit->f36A, hit->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
~~~

## st09/ground_objects / Stg_actor_init / all-words-through-actor

Parent: word-through-actor. Stg_actor_init 4/210, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1842,6 +1842,4 @@
     StgChase348 *chase = (StgChase348 *)((u8 *)actor + 0x348);
     s32 life;
-    struct ActorHitWords { s16 f35C, f35E; u8 reserved[8]; u16 f368; u8 f36A, f36B; u16 f36C; u8 f36E, f36F; };
-    struct ActorHitWords *hit = (struct ActorHitWords *)((u8 *)actor + 0x35C);
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);

@@ -1869,6 +1867,6 @@
     chase->hit = 0;
     STG_SET_HALF_PAIR_WORD(actor->f35C, actor->f35E, 0);
-    STG_SET_HALF_BYTE_BYTE_WORD(hit->f368, hit->f36A, hit->f36B, 0);
-    STG_SET_HALF_BYTE_BYTE_WORD(hit->f36C, hit->f36E, hit->f36F, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
+    STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
     type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
     actor->f37C = 0x100;
~~~

## st09/ground_objects / Stg_actor_init / chase-ground-flag-word

Parent: all-words-through-actor. Stg_actor_init 0/0, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1840,5 +1840,6 @@
 void Stg_actor_init(StgRec *actor) {
     u32 type_flags;
-    StgChase348 *chase = (StgChase348 *)((u8 *)actor + 0x348);
+    struct GroundChase { StgChase348 motion; u32 flags; };
+    struct GroundChase *tail = (struct GroundChase *)((u8 *)actor + 0x348);
     s32 life;
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
@@ -1858,5 +1859,5 @@
     actor->f00 |= 2;
     func_8002F9C4((u8 *)actor, 0);
-    Chase_init(chase->chase, 4, -0x60);
+    Chase_init(tail->motion.chase, 4, -0x60);
     actor->f78 = PS1_A(D_8011E0A8);
     life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -1865,6 +1866,6 @@
     actor->f6E = life << 4;
     actor->fB2 = 0;
-    chase->hit = 0;
-    STG_SET_HALF_PAIR_WORD(actor->f35C, actor->f35E, 0);
+    tail->motion.hit = 0;
+    tail->flags = 0;
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
~~~

## st09/ground_objects / Stg_actor_init / chase-ground-flag-halves

Parent: chase-ground-flag-word. Stg_actor_init 4/210, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1840,5 +1840,5 @@
 void Stg_actor_init(StgRec *actor) {
     u32 type_flags;
-    struct GroundChase { StgChase348 motion; u32 flags; };
+    struct GroundChase { StgChase348 motion; s16 lo, hi; };
     struct GroundChase *tail = (struct GroundChase *)((u8 *)actor + 0x348);
     s32 life;
@@ -1867,5 +1867,5 @@
     actor->fB2 = 0;
     tail->motion.hit = 0;
-    tail->flags = 0;
+    STG_SET_HALF_PAIR_WORD(tail->lo, tail->hi, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
~~~

## st09/ground_objects / Stg_actor_init / shared-ground-check-tail

Parent: chase-ground-flag-halves. Stg_actor_init 4/210, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1840,6 +1840,6 @@
 void Stg_actor_init(StgRec *actor) {
     u32 type_flags;
-    struct GroundChase { StgChase348 motion; s16 lo, hi; };
-    struct GroundChase *tail = (struct GroundChase *)((u8 *)actor + 0x348);
+    StgChase348 *chase = (StgChase348 *)((u8 *)actor + 0x348);
+    StgSubTail *ground = (StgSubTail *)((u8 *)actor + 0x348);
     s32 life;
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
@@ -1859,5 +1859,5 @@
     actor->f00 |= 2;
     func_8002F9C4((u8 *)actor, 0);
-    Chase_init(tail->motion.chase, 4, -0x60);
+    Chase_init(chase->chase, 4, -0x60);
     actor->f78 = PS1_A(D_8011E0A8);
     life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
@@ -1866,6 +1866,6 @@
     actor->f6E = life << 4;
     actor->fB2 = 0;
-    tail->motion.hit = 0;
-    STG_SET_HALF_PAIR_WORD(tail->lo, tail->hi, 0);
+    chase->hit = 0;
+    STG_SET_HALF_PAIR_WORD(ground->f14, ground->f16, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
~~~

## st13/text_80104F90 / Stg_actor_variant_step / variant-matrix-members

Parent: effect-and-named-fields. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4375,4 +4375,6 @@
 PS1_LAYOUT(St13VariantEffect, 0x3C);

+typedef struct { u8 before[0x228]; MATRIX first; u8 gap[0x20]; MATRIX second; } St13EffectMatrices;
+PS1_LAYOUT(St13EffectMatrices, 0x288);
 void Stg_actor_variant_step(StgRec *rec) {
     SVECTOR ofs;
@@ -4565,10 +4567,10 @@
         ofs.vy = 0x4D0;
         ofs.vz = -0x20;
-        ApplyMatrix((MATRIX *)((u8 *)rec + 0x228) /* PS1-layout */, &ofs, &rot);
+        ApplyMatrix(&((St13EffectMatrices *)rec)->first, &ofs, &rot);
         s->effect.vx = rec->f180[2].vx + rot.vx;
         s->effect.vy = rec->f180[2].vy + rot.vy;
         s->effect.vz = rec->f180[2].vz + rot.vz;
         func_800341BC((u8 *)&s->effect, 0x28, 0, 0x8000, rec->f01, s->second, c4->f4 | 0x05080000, 0, 0x80);
-        ApplyMatrix((MATRIX *)((u8 *)rec + 0x268) /* PS1-layout */, &ofs, &rot);
+        ApplyMatrix(&((St13EffectMatrices *)rec)->second, &ofs, &rot);
         s->effect.vx = rec->f180[4].vx + rot.vx;
         s->effect.vy = rec->f180[4].vy + rot.vy;
~~~

## st13/text_80104F90 / Stg_actor_variant_step / bearing-pose-members

Parent: variant-matrix-members. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4375,6 +4375,6 @@
 PS1_LAYOUT(St13VariantEffect, 0x3C);

-typedef struct { u8 before[0x228]; MATRIX first; u8 gap[0x20]; MATRIX second; } St13EffectMatrices;
-PS1_LAYOUT(St13EffectMatrices, 0x288);
+typedef struct { u8 before[0x14]; SVECTOR pos; VECTOR fix; } St13BearingPose;
+PS1_LAYOUT(St13BearingPose, 0x2C);
 void Stg_actor_variant_step(StgRec *rec) {
     SVECTOR ofs;
@@ -4448,8 +4448,8 @@
                     rec->f1DD = 0x1E;
                     rec->f1DC = 0;
-                    if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) == 0 && rec->f09 != 8) {
+                    if (Bearing_in_opposed_windows_vec(&((St13BearingPose *)rec)->fix, rec->f56, 0x400, &((St13BearingPose *)pl)->fix, pl->rot.y, 0x400) == 0 && rec->f09 != 8) {
                         rec->f09 = 6;
                         rec->state = 4;
-                        func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->f382);
+                        func_80031BEC(&((St13BearingPose *)rec)->pos, &((St13BearingPose *)pl)->pos, rec->f56, rec->f382);
                         rec->fAC = 0xD;
                         func_800322A8((u8 *)rec, 0xD, 0);
@@ -4464,5 +4464,5 @@
         if (rec->fCA & 8) {
             if (rec->f09 != 1) {
-                if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
+                if (Bearing_in_opposed_windows_vec(&((St13BearingPose *)rec)->fix, rec->f56, 0x400, &((St13BearingPose *)pl)->fix, pl->rot.y, 0x400) != 0) {
                     if ((u32)rec->f80 > 0x80000) {
                         rec->f09 = 1;
@@ -4567,10 +4567,10 @@
         ofs.vy = 0x4D0;
         ofs.vz = -0x20;
-        ApplyMatrix(&((St13EffectMatrices *)rec)->first, &ofs, &rot);
+        ApplyMatrix((MATRIX *)((u8 *)rec + 0x228) /* PS1-layout */, &ofs, &rot);
         s->effect.vx = rec->f180[2].vx + rot.vx;
         s->effect.vy = rec->f180[2].vy + rot.vy;
         s->effect.vz = rec->f180[2].vz + rot.vz;
         func_800341BC((u8 *)&s->effect, 0x28, 0, 0x8000, rec->f01, s->second, c4->f4 | 0x05080000, 0, 0x80);
-        ApplyMatrix(&((St13EffectMatrices *)rec)->second, &ofs, &rot);
+        ApplyMatrix((MATRIX *)((u8 *)rec + 0x268) /* PS1-layout */, &ofs, &rot);
         s->effect.vx = rec->f180[4].vx + rot.vx;
         s->effect.vy = rec->f180[4].vy + rot.vy;
~~~

## st13/text_80104F90 / Stg_actor_variant_step / matrix-and-bearing-members

Parent: bearing-pose-members. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4377,4 +4377,6 @@
 typedef struct { u8 before[0x14]; SVECTOR pos; VECTOR fix; } St13BearingPose;
 PS1_LAYOUT(St13BearingPose, 0x2C);
+typedef struct { u8 before[0x228]; MATRIX first; u8 gap[0x20]; MATRIX second; } St13EffectMatrices;
+PS1_LAYOUT(St13EffectMatrices, 0x288);
 void Stg_actor_variant_step(StgRec *rec) {
     SVECTOR ofs;
@@ -4567,10 +4569,10 @@
         ofs.vy = 0x4D0;
         ofs.vz = -0x20;
-        ApplyMatrix((MATRIX *)((u8 *)rec + 0x228) /* PS1-layout */, &ofs, &rot);
+        ApplyMatrix(&((St13EffectMatrices *)rec)->first, &ofs, &rot);
         s->effect.vx = rec->f180[2].vx + rot.vx;
         s->effect.vy = rec->f180[2].vy + rot.vy;
         s->effect.vz = rec->f180[2].vz + rot.vz;
         func_800341BC((u8 *)&s->effect, 0x28, 0, 0x8000, rec->f01, s->second, c4->f4 | 0x05080000, 0, 0x80);
-        ApplyMatrix((MATRIX *)((u8 *)rec + 0x268) /* PS1-layout */, &ofs, &rot);
+        ApplyMatrix(&((St13EffectMatrices *)rec)->second, &ofs, &rot);
         s->effect.vx = rec->f180[4].vx + rot.vx;
         s->effect.vy = rec->f180[4].vy + rot.vy;
~~~

## st13/text_80104F90 / Stg_actor_variant_step / hit-bearing-vector

Parent: matrix-and-bearing-members. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4340,5 +4340,5 @@
 extern u32 D_80118490[];
 void Stg_actor_ground_follow(StgRec *arg0);
-s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
+s32 func_80031F84(SVECTOR *pos, SVECTOR *sub, s16 angle, s32 flag);

 /* The small groups the handler keeps registers on (PS1-layout, offsets from the record start in the comments). */
@@ -4369,5 +4369,5 @@
     SVECTOR effect;
     u8 hit[8];
-    u8 bearing[8];
+    SVECTOR bearing;
     u8 second[0x22];
     s16 f382;
@@ -4422,5 +4422,5 @@
                     cnt->f5 = 0x1E;
                     rec->f09 = 6;
-                    r = func_80031F84(&rec->pos, s->bearing, rec->f56, 0);
+                    r = func_80031F84(&((St13BearingPose *)rec)->pos, &s->bearing, rec->f56, 0);
                     rec->f44 = 0xC0;
                     rec->f46 = -0xC0;
~~~

## st13/text_80104F90 / Stg_actor_variant_step / effect-owner-slots

Parent: hit-bearing-vector. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4340,5 +4340,5 @@
 extern u32 D_80118490[];
 void Stg_actor_ground_follow(StgRec *arg0);
-s32 func_80031F84(SVECTOR *pos, SVECTOR *sub, s16 angle, s32 flag);
+s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);

 /* The small groups the handler keeps registers on (PS1-layout, offsets from the record start in the comments). */
@@ -4368,7 +4368,8 @@
 typedef struct {
     SVECTOR effect;
-    u8 hit[8];
-    SVECTOR bearing;
-    u8 second[0x22];
+    struct { u32 hit, slots; } hit;
+    u8 bearing[8];
+    struct { u32 hit, slots; } second;
+    u8 gap[0x1A];
     s16 f382;
 } St13VariantEffect;
@@ -4422,5 +4423,5 @@
                     cnt->f5 = 0x1E;
                     rec->f09 = 6;
-                    r = func_80031F84(&((St13BearingPose *)rec)->pos, &s->bearing, rec->f56, 0);
+                    r = func_80031F84(&rec->pos, s->bearing, rec->f56, 0);
                     rec->f44 = 0xC0;
                     rec->f46 = -0xC0;
@@ -4556,12 +4557,12 @@
             /* matching: the copy and the call are written in each arm (the last arg is 0x80 here, 0 in the others); a shared call takes another form */
             s->effect = rec->f180[0];
-            func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, s->hit, (s8)rec->f73 /* PS1-layout */ | 0x04080000, 0x800000, 0x80);
+            func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, (u8 *)&s->hit, (s8)rec->f73 /* PS1-layout */ | 0x04080000, 0x800000, 0x80);
         } else {
             s->effect = rec->f180[0];
-            func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, s->hit, (s8)rec->f73 /* PS1-layout */ | 0x04080000, 0x800000, 0);
+            func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, (u8 *)&s->hit, (s8)rec->f73 /* PS1-layout */ | 0x04080000, 0x800000, 0);
         }
     } else {
         s->effect = rec->f180[0];
-        func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, s->hit, (s8)rec->f73 /* PS1-layout */ | 0x04080000, 0x800000, 0);
+        func_800341BC((u8 *)&s->effect, 0x50, 0, 0x8000, rec->f01, (u8 *)&s->hit, (s8)rec->f73 /* PS1-layout */ | 0x04080000, 0x800000, 0);
     }
     if (c4->f6 & 2) {
@@ -4573,10 +4574,10 @@
         s->effect.vy = rec->f180[2].vy + rot.vy;
         s->effect.vz = rec->f180[2].vz + rot.vz;
-        func_800341BC((u8 *)&s->effect, 0x28, 0, 0x8000, rec->f01, s->second, c4->f4 | 0x05080000, 0, 0x80);
+        func_800341BC((u8 *)&s->effect, 0x28, 0, 0x8000, rec->f01, (u8 *)&s->second, c4->f4 | 0x05080000, 0, 0x80);
         ApplyMatrix(&((St13EffectMatrices *)rec)->second, &ofs, &rot);
         s->effect.vx = rec->f180[4].vx + rot.vx;
         s->effect.vy = rec->f180[4].vy + rot.vy;
         s->effect.vz = rec->f180[4].vz + rot.vz;
-        func_800341BC((u8 *)&s->effect, 0x28, 0, 0x8000, rec->f01, s->second, c4->f4 | 0x05080000, 0, 0x80);
+        func_800341BC((u8 *)&s->effect, 0x28, 0, 0x8000, rec->f01, (u8 *)&s->second, c4->f4 | 0x05080000, 0, 0x80);
     }
     if (rec->f03 != 2 && (rec->f00 & 2)) {
~~~

## st13/text_80104F90 / Stg_actor_variant_step / bearing-and-owner-slots

Parent: effect-owner-slots. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4340,5 +4340,5 @@
 extern u32 D_80118490[];
 void Stg_actor_ground_follow(StgRec *arg0);
-s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
+s32 func_80031F84(SVECTOR *pos, SVECTOR *sub, s16 angle, s32 flag);

 /* The small groups the handler keeps registers on (PS1-layout, offsets from the record start in the comments). */
@@ -4369,5 +4369,5 @@
     SVECTOR effect;
     struct { u32 hit, slots; } hit;
-    u8 bearing[8];
+    SVECTOR bearing;
     struct { u32 hit, slots; } second;
     u8 gap[0x1A];
@@ -4423,5 +4423,5 @@
                     cnt->f5 = 0x1E;
                     rec->f09 = 6;
-                    r = func_80031F84(&rec->pos, s->bearing, rec->f56, 0);
+                    r = func_80031F84(&((St13BearingPose *)rec)->pos, &s->bearing, rec->f56, 0);
                     rec->f44 = 0xC0;
                     rec->f46 = -0xC0;
~~~

## st13/text_80104F90 / Stg_actor_variant_step / state-byte-members

Parent: bearing-and-owner-slots. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4386,5 +4386,5 @@
     St13GrpC4 *c4 = (St13GrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
     St13Grp1D8 *cnt = (St13Grp1D8 *)((u8 *)rec + 0x1D8); /* PS1-layout */
-    s8 *g64 = (s8 *)((u8 *)rec + 0x64); /* PS1-layout */
+    StgBytes64 *g64 = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     s32 dmg;
@@ -4478,7 +4478,7 @@
                             rec->f09 = 3;
                             rec->state = 5;
-                            ((u8 *)rec)[0x66] = 0; /* PS1-layout */
-                            ((u8 *)rec)[0x65] = 0; /* PS1-layout */
-                            ((u8 *)rec)[0x64] = 0; /* PS1-layout */
+                            g64->f2 = 0; /* PS1-layout */
+                            g64->f1 = 0; /* PS1-layout */
+                            g64->f0 = 0; /* PS1-layout */
                         }
                         s->f382 = 0x80;
@@ -4514,7 +4514,7 @@
                                 rec->f09 = 3;
                                 rec->state = 5;
-                                ((u8 *)rec)[0x66] = 0; /* PS1-layout */
-                                ((u8 *)rec)[0x65] = 0; /* PS1-layout */
-                                ((u8 *)rec)[0x64] = 0; /* PS1-layout */
+                                g64->f2 = 0; /* PS1-layout */
+                                g64->f1 = 0; /* PS1-layout */
+                                g64->f0 = 0; /* PS1-layout */
                             }
                             c4->f6 &= 0x7F;
@@ -4551,5 +4551,5 @@
     }
     if (rec->f03 == 2) {
-        if (((s16)rec->f15E & 0x8000) && g64[2] /* PS1-layout */ == 0) {
+        if (((s16)rec->f15E & 0x8000) && g64->f2 /* PS1-layout */ == 0) {
             rec->f00 &= 0xFD;
         }
~~~

## st13/text_80104F90 / Stg_actor_variant_step / embedded-chase

Parent: state-byte-members. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4371,5 +4371,6 @@
     SVECTOR bearing;
     struct { u32 hit, slots; } second;
-    u8 gap[0x1A];
+    u8 chase[16];
+    u8 gap[10];
     s16 f382;
 } St13VariantEffect;
@@ -4386,5 +4387,5 @@
     St13GrpC4 *c4 = (St13GrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
     St13Grp1D8 *cnt = (St13Grp1D8 *)((u8 *)rec + 0x1D8); /* PS1-layout */
-    StgBytes64 *g64 = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
+    s8 *g64 = (s8 *)((u8 *)rec + 0x64); /* PS1-layout */
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     s32 dmg;
@@ -4393,5 +4394,5 @@

     rec->fCA &= 0xF7;
-    if (func_8003648C((u8 *)rec + 0x368 /* PS1-layout */, (u8 *)rec) != 0) {
+    if (func_8003648C(s->chase, (u8 *)rec) != 0) {
         rec->fCA |= 8;
     }
@@ -4478,7 +4479,7 @@
                             rec->f09 = 3;
                             rec->state = 5;
-                            g64->f2 = 0; /* PS1-layout */
-                            g64->f1 = 0; /* PS1-layout */
-                            g64->f0 = 0; /* PS1-layout */
+                            ((u8 *)rec)[0x66] = 0; /* PS1-layout */
+                            ((u8 *)rec)[0x65] = 0; /* PS1-layout */
+                            ((u8 *)rec)[0x64] = 0; /* PS1-layout */
                         }
                         s->f382 = 0x80;
@@ -4514,7 +4515,7 @@
                                 rec->f09 = 3;
                                 rec->state = 5;
-                                g64->f2 = 0; /* PS1-layout */
-                                g64->f1 = 0; /* PS1-layout */
-                                g64->f0 = 0; /* PS1-layout */
+                                ((u8 *)rec)[0x66] = 0; /* PS1-layout */
+                                ((u8 *)rec)[0x65] = 0; /* PS1-layout */
+                                ((u8 *)rec)[0x64] = 0; /* PS1-layout */
                             }
                             c4->f6 &= 0x7F;
@@ -4551,5 +4552,5 @@
     }
     if (rec->f03 == 2) {
-        if (((s16)rec->f15E & 0x8000) && g64->f2 /* PS1-layout */ == 0) {
+        if (((s16)rec->f15E & 0x8000) && g64[2] /* PS1-layout */ == 0) {
             rec->f00 &= 0xFD;
         }
~~~

## st13/text_80104F90 / Stg_actor_variant_step / state-members-and-chase

Parent: embedded-chase. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4387,5 +4387,5 @@
     St13GrpC4 *c4 = (St13GrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
     St13Grp1D8 *cnt = (St13Grp1D8 *)((u8 *)rec + 0x1D8); /* PS1-layout */
-    s8 *g64 = (s8 *)((u8 *)rec + 0x64); /* PS1-layout */
+    StgBytes64 *g64 = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     s32 dmg;
@@ -4479,7 +4479,7 @@
                             rec->f09 = 3;
                             rec->state = 5;
-                            ((u8 *)rec)[0x66] = 0; /* PS1-layout */
-                            ((u8 *)rec)[0x65] = 0; /* PS1-layout */
-                            ((u8 *)rec)[0x64] = 0; /* PS1-layout */
+                            g64->f2 = 0; /* PS1-layout */
+                            g64->f1 = 0; /* PS1-layout */
+                            g64->f0 = 0; /* PS1-layout */
                         }
                         s->f382 = 0x80;
@@ -4515,7 +4515,7 @@
                                 rec->f09 = 3;
                                 rec->state = 5;
-                                ((u8 *)rec)[0x66] = 0; /* PS1-layout */
-                                ((u8 *)rec)[0x65] = 0; /* PS1-layout */
-                                ((u8 *)rec)[0x64] = 0; /* PS1-layout */
+                                g64->f2 = 0; /* PS1-layout */
+                                g64->f1 = 0; /* PS1-layout */
+                                g64->f0 = 0; /* PS1-layout */
                             }
                             c4->f6 &= 0x7F;
@@ -4552,5 +4552,5 @@
     }
     if (rec->f03 == 2) {
-        if (((s16)rec->f15E & 0x8000) && g64[2] /* PS1-layout */ == 0) {
+        if (((s16)rec->f15E & 0x8000) && g64->f2 /* PS1-layout */ == 0) {
             rec->f00 &= 0xFD;
         }
~~~

## st13/text_80104F90 / Stg_actor_variant_step / registered-position-arguments

Parent: state-members-and-chase. Stg_actor_variant_step 0/0, 2324/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4424,5 +4424,5 @@
                     cnt->f5 = 0x1E;
                     rec->f09 = 6;
-                    r = func_80031F84(&((St13BearingPose *)rec)->pos, &s->bearing, rec->f56, 0);
+                    r = func_80031F84(PS1_STGPOS_VECTOR_ARG(rec->pos), &s->bearing, rec->f56, 0);
                     rec->f44 = 0xC0;
                     rec->f46 = -0xC0;
@@ -4455,5 +4455,5 @@
                         rec->f09 = 6;
                         rec->state = 4;
-                        func_80031BEC(&((St13BearingPose *)rec)->pos, &((St13BearingPose *)pl)->pos, rec->f56, rec->f382);
+                        func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(pl->pos), rec->f56, rec->f382);
                         rec->fAC = 0xD;
                         func_800322A8((u8 *)rec, 0xD, 0);
~~~

## st13/text_80104F90 / Stg_actor_variant_step / fixed-vector-values

Parent: registered-position-arguments. Stg_actor_variant_step 97/5722, 2492/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4384,4 +4384,5 @@
     SVECTOR ofs;
     VECTOR rot;
+    VECTOR rec_fixed, pl_fixed;
     St13VariantEffect *s = (St13VariantEffect *)((u8 *)rec + 0x348); /* PS1-layout */
     St13GrpC4 *c4 = (St13GrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
@@ -4424,5 +4425,5 @@
                     cnt->f5 = 0x1E;
                     rec->f09 = 6;
-                    r = func_80031F84(PS1_STGPOS_VECTOR_ARG(rec->pos), &s->bearing, rec->f56, 0);
+                    r = func_80031F84(&((St13BearingPose *)rec)->pos, &s->bearing, rec->f56, 0);
                     rec->f44 = 0xC0;
                     rec->f46 = -0xC0;
@@ -4452,8 +4453,16 @@
                     rec->f1DD = 0x1E;
                     rec->f1DC = 0;
-                    if (Bearing_in_opposed_windows_vec(&((St13BearingPose *)rec)->fix, rec->f56, 0x400, &((St13BearingPose *)pl)->fix, pl->rot.y, 0x400) == 0 && rec->f09 != 8) {
+                    rec_fixed.vx = ((StgMove *)rec)->fix.x;
+                    rec_fixed.vy = ((StgMove *)rec)->fix.y;
+                    rec_fixed.vz = ((StgMove *)rec)->fix.z;
+                    rec_fixed.pad = ((StgMove *)rec)->fix.w;
+                    pl_fixed.vx = pl->fix.x;
+                    pl_fixed.vy = pl->fix.y;
+                    pl_fixed.vz = pl->fix.z;
+                    pl_fixed.pad = pl->fix.w;
+                    if (Bearing_in_opposed_windows_vec(&rec_fixed, rec->f56, 0x400, &pl_fixed, pl->rot.y, 0x400) == 0 && rec->f09 != 8) {
                         rec->f09 = 6;
                         rec->state = 4;
-                        func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(pl->pos), rec->f56, rec->f382);
+                        func_80031BEC(&((St13BearingPose *)rec)->pos, &((St13BearingPose *)pl)->pos, rec->f56, rec->f382);
                         rec->fAC = 0xD;
                         func_800322A8((u8 *)rec, 0xD, 0);
@@ -4468,5 +4477,13 @@
         if (rec->fCA & 8) {
             if (rec->f09 != 1) {
-                if (Bearing_in_opposed_windows_vec(&((St13BearingPose *)rec)->fix, rec->f56, 0x400, &((St13BearingPose *)pl)->fix, pl->rot.y, 0x400) != 0) {
+                rec_fixed.vx = ((StgMove *)rec)->fix.x;
+                rec_fixed.vy = ((StgMove *)rec)->fix.y;
+                rec_fixed.vz = ((StgMove *)rec)->fix.z;
+                rec_fixed.pad = ((StgMove *)rec)->fix.w;
+                pl_fixed.vx = pl->fix.x;
+                pl_fixed.vy = pl->fix.y;
+                pl_fixed.vz = pl->fix.z;
+                pl_fixed.pad = pl->fix.w;
+                if (Bearing_in_opposed_windows_vec(&rec_fixed, rec->f56, 0x400, &pl_fixed, pl->rot.y, 0x400) != 0) {
                     if ((u32)rec->f80 > 0x80000) {
                         rec->f09 = 1;
~~~

## st13/text_80104F90 / Stg_actor_variant_step / all-position-values

Parent: fixed-vector-values. Stg_actor_variant_step 97/5722, 2492/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4425,5 +4425,5 @@
                     cnt->f5 = 0x1E;
                     rec->f09 = 6;
-                    r = func_80031F84(&((St13BearingPose *)rec)->pos, &s->bearing, rec->f56, 0);
+                    r = func_80031F84(PS1_STGPOS_VECTOR_ARG(rec->pos), &s->bearing, rec->f56, 0);
                     rec->f44 = 0xC0;
                     rec->f46 = -0xC0;
@@ -4464,5 +4464,5 @@
                         rec->f09 = 6;
                         rec->state = 4;
-                        func_80031BEC(&((St13BearingPose *)rec)->pos, &((St13BearingPose *)pl)->pos, rec->f56, rec->f382);
+                        func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(pl->pos), rec->f56, rec->f382);
                         rec->fAC = 0xD;
                         func_800322A8((u8 *)rec, 0xD, 0);
~~~

## st13/text_80104F90 / Stg_actor_variant_step / fixed-value-rec

Parent: all-position-values. Stg_actor_variant_step 72/3495, 2404/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4384,5 +4384,5 @@
     SVECTOR ofs;
     VECTOR rot;
-    VECTOR rec_fixed, pl_fixed;
+    VECTOR fixed;
     St13VariantEffect *s = (St13VariantEffect *)((u8 *)rec + 0x348); /* PS1-layout */
     St13GrpC4 *c4 = (St13GrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
@@ -4453,13 +4453,9 @@
                     rec->f1DD = 0x1E;
                     rec->f1DC = 0;
-                    rec_fixed.vx = ((StgMove *)rec)->fix.x;
-                    rec_fixed.vy = ((StgMove *)rec)->fix.y;
-                    rec_fixed.vz = ((StgMove *)rec)->fix.z;
-                    rec_fixed.pad = ((StgMove *)rec)->fix.w;
-                    pl_fixed.vx = pl->fix.x;
-                    pl_fixed.vy = pl->fix.y;
-                    pl_fixed.vz = pl->fix.z;
-                    pl_fixed.pad = pl->fix.w;
-                    if (Bearing_in_opposed_windows_vec(&rec_fixed, rec->f56, 0x400, &pl_fixed, pl->rot.y, 0x400) == 0 && rec->f09 != 8) {
+                    fixed.vx = ((StgMove *)rec)->fix.x;
+                    fixed.vy = ((StgMove *)rec)->fix.y;
+                    fixed.vz = ((StgMove *)rec)->fix.z;
+                    fixed.pad = ((StgMove *)rec)->fix.w;
+                    if (Bearing_in_opposed_windows_vec(&fixed, rec->f56, 0x400, &((St13BearingPose *)pl)->fix, pl->rot.y, 0x400) == 0 && rec->f09 != 8) {
                         rec->f09 = 6;
                         rec->state = 4;
@@ -4477,13 +4473,9 @@
         if (rec->fCA & 8) {
             if (rec->f09 != 1) {
-                rec_fixed.vx = ((StgMove *)rec)->fix.x;
-                rec_fixed.vy = ((StgMove *)rec)->fix.y;
-                rec_fixed.vz = ((StgMove *)rec)->fix.z;
-                rec_fixed.pad = ((StgMove *)rec)->fix.w;
-                pl_fixed.vx = pl->fix.x;
-                pl_fixed.vy = pl->fix.y;
-                pl_fixed.vz = pl->fix.z;
-                pl_fixed.pad = pl->fix.w;
-                if (Bearing_in_opposed_windows_vec(&rec_fixed, rec->f56, 0x400, &pl_fixed, pl->rot.y, 0x400) != 0) {
+                fixed.vx = ((StgMove *)rec)->fix.x;
+                fixed.vy = ((StgMove *)rec)->fix.y;
+                fixed.vz = ((StgMove *)rec)->fix.z;
+                fixed.pad = ((StgMove *)rec)->fix.w;
+                if (Bearing_in_opposed_windows_vec(&fixed, rec->f56, 0x400, &((St13BearingPose *)pl)->fix, pl->rot.y, 0x400) != 0) {
                     if ((u32)rec->f80 > 0x80000) {
                         rec->f09 = 1;
~~~

## st13/text_80104F90 / Stg_actor_variant_step / fixed-value-pl

Parent: fixed-value-rec. Stg_actor_variant_step 72/3526, 2420/2324 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -4453,9 +4453,9 @@
                     rec->f1DD = 0x1E;
                     rec->f1DC = 0;
-                    fixed.vx = ((StgMove *)rec)->fix.x;
-                    fixed.vy = ((StgMove *)rec)->fix.y;
-                    fixed.vz = ((StgMove *)rec)->fix.z;
-                    fixed.pad = ((StgMove *)rec)->fix.w;
-                    if (Bearing_in_opposed_windows_vec(&fixed, rec->f56, 0x400, &((St13BearingPose *)pl)->fix, pl->rot.y, 0x400) == 0 && rec->f09 != 8) {
+                    fixed.vx = pl->fix.x;
+                    fixed.vy = pl->fix.y;
+                    fixed.vz = pl->fix.z;
+                    fixed.pad = pl->fix.w;
+                    if (Bearing_in_opposed_windows_vec(&((St13BearingPose *)rec)->fix, rec->f56, 0x400, &fixed, pl->rot.y, 0x400) == 0 && rec->f09 != 8) {
                         rec->f09 = 6;
                         rec->state = 4;
@@ -4473,9 +4473,9 @@
         if (rec->fCA & 8) {
             if (rec->f09 != 1) {
-                fixed.vx = ((StgMove *)rec)->fix.x;
-                fixed.vy = ((StgMove *)rec)->fix.y;
-                fixed.vz = ((StgMove *)rec)->fix.z;
-                fixed.pad = ((StgMove *)rec)->fix.w;
-                if (Bearing_in_opposed_windows_vec(&fixed, rec->f56, 0x400, &((St13BearingPose *)pl)->fix, pl->rot.y, 0x400) != 0) {
+                fixed.vx = pl->fix.x;
+                fixed.vy = pl->fix.y;
+                fixed.vz = pl->fix.z;
+                fixed.pad = pl->fix.w;
+                if (Bearing_in_opposed_windows_vec(&((St13BearingPose *)rec)->fix, rec->f56, 0x400, &fixed, pl->rot.y, 0x400) != 0) {
                     if ((u32)rec->f80 > 0x80000) {
                         rec->f09 = 1;
~~~

## st09/ground_objects / Stg_enemy_hit_step / registered-from

Parent: same-record-hit-word. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -3118,5 +3118,5 @@
     ret = 0;
     tail = &actor->hit; /* PS1-layout: the tail of the record from +0x348 */
-    hit_word = actor->hit.hit_word;
+    hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
     damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
     limit = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]; /* PS1-layout: limit byte at descriptor +9 */
@@ -3130,5 +3130,5 @@
             rec->f6E = 0;
         }
-        hit = func_80031F84(&actor->pos, &actor->hit.bearing, rec->f56, 0);
+        hit = func_80031F84(PS1_STGPOS_VECTOR_ARG(rec->pos), &actor->hit.bearing, rec->f56, 0);
         STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
         rec->f15E = 0x7FFF;
~~~

## st09/ground_objects / Stg_enemy_hit_step / bearing-value

Parent: registered-from. Stg_enemy_hit_step 27/1031, 420/384 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -3112,4 +3112,5 @@
     u32 hit_word;
     u32 damage;
+    SVECTOR bearing;
     s32 hit;
     s32 limit; /* int, not u8: the compare below is signed (slt) */
@@ -3130,5 +3131,9 @@
             rec->f6E = 0;
         }
-        hit = func_80031F84(PS1_STGPOS_VECTOR_ARG(rec->pos), &actor->hit.bearing, rec->f56, 0);
+        bearing.vx = (s16)rec->f370;
+        bearing.vy = (s16)(rec->f370 >> 16);
+        bearing.vz = rec->f374;
+        bearing.pad = rec->f376;
+        hit = func_80031F84(&actor->pos, &bearing, rec->f56, 0);
         STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
         rec->f15E = 0x7FFF;
~~~

## st09/ground_objects / Stg_enemy_hit_step / registered-from-and-bearing-value

Parent: bearing-value. Stg_enemy_hit_step 27/1031, 420/384 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -3135,5 +3135,5 @@
         bearing.vz = rec->f374;
         bearing.pad = rec->f376;
-        hit = func_80031F84(&actor->pos, &bearing, rec->f56, 0);
+        hit = func_80031F84(PS1_STGPOS_VECTOR_ARG(rec->pos), &bearing, rec->f56, 0);
         STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
         rec->f15E = 0x7FFF;
~~~

## st13/text_80104F90 / Stg_enemy_hit_step / registered-from

Parent: same-record-hit-word. Stg_enemy_hit_step 0/0, 384/384 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -6404,5 +6404,5 @@
     ret = 0;
     tail = &actor->hit; /* PS1-layout: the tail of the record from +0x348 */
-    hit_word = actor->hit.hit_word;
+    hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
     damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
     limit = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]; /* PS1-layout: limit byte at descriptor +9 */
@@ -6416,5 +6416,5 @@
             rec->f6E = 0;
         }
-        hit = func_80031F84(&actor->pos, &actor->hit.bearing, rec->f56, 0);
+        hit = func_80031F84(PS1_STGPOS_VECTOR_ARG(rec->pos), &actor->hit.bearing, rec->f56, 0);
         STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
         rec->f15E = 0x7FFF;
~~~

## st13/text_80104F90 / Stg_enemy_hit_step / bearing-value

Parent: registered-from. Stg_enemy_hit_step 27/1031, 420/384 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -6398,4 +6398,5 @@
     u32 hit_word;
     u32 damage;
+    SVECTOR bearing;
     s32 hit;
     s32 limit; /* int, not u8: the compare below is signed (slt) */
@@ -6416,5 +6417,9 @@
             rec->f6E = 0;
         }
-        hit = func_80031F84(PS1_STGPOS_VECTOR_ARG(rec->pos), &actor->hit.bearing, rec->f56, 0);
+        bearing.vx = (s16)rec->f370;
+        bearing.vy = (s16)(rec->f370 >> 16);
+        bearing.vz = rec->f374;
+        bearing.pad = rec->f376;
+        hit = func_80031F84(&actor->pos, &bearing, rec->f56, 0);
         STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
         rec->f15E = 0x7FFF;
~~~

## st13/text_80104F90 / Stg_enemy_hit_step / registered-from-and-bearing-value

Parent: bearing-value. Stg_enemy_hit_step 27/1031, 420/384 B.

~~~diff
--- src/ovl/st13/text_80104F90.c
+++ src/ovl/st13/text_80104F90.c
@@ -6421,5 +6421,5 @@
         bearing.vz = rec->f374;
         bearing.pad = rec->f376;
-        hit = func_80031F84(&actor->pos, &bearing, rec->f56, 0);
+        hit = func_80031F84(PS1_STGPOS_VECTOR_ARG(rec->pos), &bearing, rec->f56, 0);
         STG_SET_HALF_PAIR_WORD(tail->position.x, tail->position.y, hit);
         rec->f15E = 0x7FFF;
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / paired-state-clear

Parent: constant-and-state. Stg_update_multi_part_actor 2/10, 2076/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2185,9 +2185,7 @@
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        u32 active = 2;
-        u32 state = actor->f09;
-        if (state == 0) actor->f09 = active;
+        if (actor->f09 == 0) actor->f09 = 2;
         else actor->f09 = 0;
-        *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
+        PS1_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
         tail->flags &= ~1;
     }
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / next-mode-expression

Parent: paired-state-clear. Stg_update_multi_part_actor 17/815, 2064/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2185,6 +2185,5 @@
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        if (actor->f09 == 0) actor->f09 = 2;
-        else actor->f09 = 0;
+        actor->f09 = actor->f09 == 0 ? 2 : 0;
         PS1_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
         tail->flags &= ~1;
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / local-mode-branch

Parent: next-mode-expression. Stg_update_multi_part_actor 13/350, 2072/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2185,5 +2185,8 @@
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        actor->f09 = actor->f09 == 0 ? 2 : 0;
+        u32 mode = actor->f09;
+        if (!mode) mode = 2;
+        else mode = 0;
+        actor->f09 = mode;
         PS1_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
         tail->flags &= ~1;
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / branch-specific-clear

Parent: local-mode-branch. Stg_update_multi_part_actor 2/10, 2076/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2185,9 +2185,12 @@
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        u32 mode = actor->f09;
-        if (!mode) mode = 2;
-        else mode = 0;
-        actor->f09 = mode;
-        PS1_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
+        if (!actor->f09) {
+            actor->f09 = 2;
+            PS1_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
+        } else {
+            actor->f09 = 0;
+            PS1_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
+        }
+
         tail->flags &= ~1;
     }
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / turn-arguments

Parent: five-scene-words. Stg_camera_scene_step 127/6723, 972/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1,2 +1,3 @@
+#include "stgpos.h"
 /* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
 #include "common.h"
@@ -1953,11 +1954,11 @@
     case 0:
         if (player->f184 == PS1_A(rec)) {
-            s32 first = (s16)St0d_scene_turn(rec, player, 0x800);
+            s32 first = (s16)func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800);
             s32 target[4];
             SVECTOR from, to;
             if (first < 0) {
-                rec->f64 = (0u - (u32)(s16)St0d_scene_turn(rec, player, 0x800)) >> 3;
+                rec->f64 = (0u - (u32)(s16)func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800)) >> 3;
             } else {
-                rec->f64 = (s16)St0d_scene_turn(rec, player, 0x800) >> 3;
+                rec->f64 = (s16)func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800) >> 3;
             }
             player->f184 = 0;
@@ -1976,5 +1977,5 @@
         break;
     case 1:
-        turn = St0d_scene_turn(rec, player, rec->f64);
+        turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, rec->f64);
         rec->f56 = ((u32)rec->f56 + (u32)turn) & 0xfff;
         if ((s16)turn == 0 && func_8003A13C() == 0) {
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / bearing-arguments

Parent: turn-arguments. Stg_camera_scene_step 155/7070, 904/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1954,11 +1954,10 @@
     case 0:
         if (player->f184 == PS1_A(rec)) {
-            s32 first = (s16)func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800);
+            s32 first = (s16)St0d_scene_turn(rec, player, 0x800);
             s32 target[4];
-            SVECTOR from, to;
             if (first < 0) {
-                rec->f64 = (0u - (u32)(s16)func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800)) >> 3;
+                rec->f64 = (0u - (u32)(s16)St0d_scene_turn(rec, player, 0x800)) >> 3;
             } else {
-                rec->f64 = (s16)func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800) >> 3;
+                rec->f64 = (s16)St0d_scene_turn(rec, player, 0x800) >> 3;
             }
             player->f184 = 0;
@@ -1969,13 +1968,11 @@
             target[2] = rec->f180[0].vz;
             PS1_RESIDUE(target[3]); /* The fourth camera word is undefined in the original. */
-            memcpy(&from, &player->pos, sizeof(from));
-            memcpy(&to, &rec->pos, sizeof(to));
             Camera_move_start_scene_hold(target, 0x100,
-                (u32)Bearing_between_svec(&from, &to) + 0x800u, D_800A396C);
+                (u32)Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(player->pos), PS1_STGPOS_VECTOR_ARG(rec->pos)) + 0x800u, D_800A396C);
             rec->f09++;
         }
         break;
     case 1:
-        turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, rec->f64);
+        turn = St0d_scene_turn(rec, player, rec->f64);
         rec->f56 = ((u32)rec->f56 + (u32)turn) & 0xfff;
         if ((s16)turn == 0 && func_8003A13C() == 0) {
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / both-position-calls

Parent: bearing-arguments. Stg_camera_scene_step 106/5671, 936/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1954,10 +1954,10 @@
     case 0:
         if (player->f184 == PS1_A(rec)) {
-            s32 first = (s16)St0d_scene_turn(rec, player, 0x800);
+            s32 first = (s16)func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800);
             s32 target[4];
             if (first < 0) {
-                rec->f64 = (0u - (u32)(s16)St0d_scene_turn(rec, player, 0x800)) >> 3;
+                rec->f64 = (0u - (u32)(s16)func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800)) >> 3;
             } else {
-                rec->f64 = (s16)St0d_scene_turn(rec, player, 0x800) >> 3;
+                rec->f64 = (s16)func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800) >> 3;
             }
             player->f184 = 0;
@@ -1974,5 +1974,5 @@
         break;
     case 1:
-        turn = St0d_scene_turn(rec, player, rec->f64);
+        turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, rec->f64);
         rec->f56 = ((u32)rec->f56 + (u32)turn) & 0xfff;
         if ((s16)turn == 0 && func_8003A13C() == 0) {
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / separate-message-dispatch

Parent: both-position-calls. Stg_camera_scene_step 79/3601, 1004/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1986,24 +1986,47 @@
         break;
     case 2:
-        if (scene->message != 0x7fffffff && (D_80098A58 & 0x08000000)) break;
-        switch ((s8)rec->f0E) {
-        case 0:
-            Camera_move_end_scene_restore(); rec->f09 = 4;
-            break;
-        case 1:
-            Fade_start_task(0xa); rec->f09 = 3;
-            break;
-        case 2: {
-            u32 flag = scene->condition;
-            if (flag == 0x7fffffff) {
+        if (scene->message != 0x7fffffff) {
+            if (D_80098A58 & 0x08000000) break;
+            switch ((s8)rec->f0E) {
+            case 0:
                 Camera_move_end_scene_restore(); rec->f09 = 4;
-            } else if (Sce_flag_test(flag)) {
+                break;
+            case 1:
                 Fade_start_task(0xa); rec->f09 = 3;
-            } else {
-                scene->latch = 0;
+                break;
+            case 2: {
+                u32 flag = scene->condition;
+                if (flag == 0x7fffffff) {
+                    Camera_move_end_scene_restore(); rec->f09 = 4;
+                } else if (Sce_flag_test(flag)) {
+                    Fade_start_task(0xa); rec->f09 = 3;
+                } else {
+                    scene->latch = 0;
+                    Camera_move_end_scene_restore(); rec->f09 = 4;
+                }
+                break;
+            }
+            }
+        } else {
+            switch ((s8)rec->f0E) {
+            case 0:
                 Camera_move_end_scene_restore(); rec->f09 = 4;
+                break;
+            case 1:
+                Fade_start_task(0xa); rec->f09 = 3;
+                break;
+            case 2: {
+                u32 flag = scene->condition;
+                if (flag == 0x7fffffff) {
+                    Camera_move_end_scene_restore(); rec->f09 = 4;
+                } else if (Sce_flag_test(flag)) {
+                    Fade_start_task(0xa); rec->f09 = 3;
+                } else {
+                    scene->latch = 0;
+                    Camera_move_end_scene_restore(); rec->f09 = 4;
+                }
+                break;
             }
-            break;
-        }
+            }
         }
         break;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / reuse-message-sentinel

Parent: separate-message-dispatch. Stg_camera_scene_step 79/3601, 1004/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -2018,5 +2018,5 @@
             case 2: {
                 u32 flag = scene->condition;
-                if (flag == 0x7fffffff) {
+                if (flag == scene->message) {
                     Camera_move_end_scene_restore(); rec->f09 = 4;
                 } else if (Sce_flag_test(flag)) {
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / sentinel-path-first

Parent: reuse-message-sentinel. Stg_camera_scene_step 96/4716, 1004/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1986,6 +1986,26 @@
         break;
     case 2:
-        if (scene->message != 0x7fffffff) {
-            if (D_80098A58 & 0x08000000) break;
+        if (scene->message == 0x7fffffff) {
+            switch ((s8)rec->f0E) {
+            case 0:
+                Camera_move_end_scene_restore(); rec->f09 = 4;
+                break;
+            case 1:
+                Fade_start_task(0xa); rec->f09 = 3;
+                break;
+            case 2: {
+                u32 flag = scene->condition;
+                if (flag == scene->message) {
+                    Camera_move_end_scene_restore(); rec->f09 = 4;
+                } else if (Sce_flag_test(flag)) {
+                    Fade_start_task(0xa); rec->f09 = 3;
+                } else {
+                    scene->latch = 0;
+                    Camera_move_end_scene_restore(); rec->f09 = 4;
+                }
+                break;
+            }
+            }
+        } else if (!(D_80098A58 & 0x08000000)) {
             switch ((s8)rec->f0E) {
             case 0:
@@ -1998,25 +2018,4 @@
                 u32 flag = scene->condition;
                 if (flag == 0x7fffffff) {
-                    Camera_move_end_scene_restore(); rec->f09 = 4;
-                } else if (Sce_flag_test(flag)) {
-                    Fade_start_task(0xa); rec->f09 = 3;
-                } else {
-                    scene->latch = 0;
-                    Camera_move_end_scene_restore(); rec->f09 = 4;
-                }
-                break;
-            }
-            }
-        } else {
-            switch ((s8)rec->f0E) {
-            case 0:
-                Camera_move_end_scene_restore(); rec->f09 = 4;
-                break;
-            case 1:
-                Fade_start_task(0xa); rec->f09 = 3;
-                break;
-            case 2: {
-                u32 flag = scene->condition;
-                if (flag == scene->message) {
                     Camera_move_end_scene_restore(); rec->f09 = 4;
                 } else if (Sce_flag_test(flag)) {
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / camera-entry-per-field

Parent: sentinel-path-first. Stg_camera_scene_step 74/3436, 1028/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1986,26 +1986,6 @@
         break;
     case 2:
-        if (scene->message == 0x7fffffff) {
-            switch ((s8)rec->f0E) {
-            case 0:
-                Camera_move_end_scene_restore(); rec->f09 = 4;
-                break;
-            case 1:
-                Fade_start_task(0xa); rec->f09 = 3;
-                break;
-            case 2: {
-                u32 flag = scene->condition;
-                if (flag == scene->message) {
-                    Camera_move_end_scene_restore(); rec->f09 = 4;
-                } else if (Sce_flag_test(flag)) {
-                    Fade_start_task(0xa); rec->f09 = 3;
-                } else {
-                    scene->latch = 0;
-                    Camera_move_end_scene_restore(); rec->f09 = 4;
-                }
-                break;
-            }
-            }
-        } else if (!(D_80098A58 & 0x08000000)) {
+        if (scene->message != 0x7fffffff) {
+            if (D_80098A58 & 0x08000000) break;
             switch ((s8)rec->f0E) {
             case 0:
@@ -2028,4 +2008,25 @@
             }
             }
+        } else {
+            switch ((s8)rec->f0E) {
+            case 0:
+                Camera_move_end_scene_restore(); rec->f09 = 4;
+                break;
+            case 1:
+                Fade_start_task(0xa); rec->f09 = 3;
+                break;
+            case 2: {
+                u32 flag = scene->condition;
+                if (flag == 0x7fffffff) {
+                    Camera_move_end_scene_restore(); rec->f09 = 4;
+                } else if (Sce_flag_test(flag)) {
+                    Fade_start_task(0xa); rec->f09 = 3;
+                } else {
+                    scene->latch = 0;
+                    Camera_move_end_scene_restore(); rec->f09 = 4;
+                }
+                break;
+            }
+            }
         }
         break;
@@ -2051,13 +2052,12 @@
             u32 address = scene->camera;
             if (address != 0x7fffffff) {
-                St0dCamEnt *entry = PS1_P(St0dCamEnt, address);
                 s16 angle;
-                D_800C356C = entry->mode;
-                Stage_request_stage = entry->b9;
-                Stage_request_entry = entry->b10;
-                D_800C3560 = entry->x;
-                D_800C3562 = entry->y;
-                D_800C3564 = entry->z;
-                angle = entry->angle;
+                D_800C356C = PS1_P(St0dCamEnt, scene->camera)->mode;
+                Stage_request_stage = PS1_P(St0dCamEnt, scene->camera)->b9;
+                Stage_request_entry = PS1_P(St0dCamEnt, scene->camera)->b10;
+                D_800C3560 = PS1_P(St0dCamEnt, scene->camera)->x;
+                D_800C3562 = PS1_P(St0dCamEnt, scene->camera)->y;
+                D_800C3564 = PS1_P(St0dCamEnt, scene->camera)->z;
+                angle = PS1_P(St0dCamEnt, scene->camera)->angle;
                 D_800C3571 = 0xff;
                 D_800C356D = 0;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / reload-release-after-test

Parent: camera-entry-per-field. Stg_camera_scene_step 75/3661, 1016/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -2047,17 +2047,19 @@
         if (set_flag != 0x7fffffff) {
             u32 flag = scene->condition;
-            if (flag == 0x7fffffff || Sce_flag_test(flag)) func_8001DA8C(set_flag);
+            if (flag == 0x7fffffff) func_8001DA8C(set_flag);
+            else if (Sce_flag_test(flag)) func_8001DA8C(scene->on_release);
         }
         if (scene->latch == 1) {
             u32 address = scene->camera;
             if (address != 0x7fffffff) {
+                St0dCamEnt *entry = PS1_P(St0dCamEnt, address);
                 s16 angle;
-                D_800C356C = PS1_P(St0dCamEnt, scene->camera)->mode;
-                Stage_request_stage = PS1_P(St0dCamEnt, scene->camera)->b9;
-                Stage_request_entry = PS1_P(St0dCamEnt, scene->camera)->b10;
-                D_800C3560 = PS1_P(St0dCamEnt, scene->camera)->x;
-                D_800C3562 = PS1_P(St0dCamEnt, scene->camera)->y;
-                D_800C3564 = PS1_P(St0dCamEnt, scene->camera)->z;
-                angle = PS1_P(St0dCamEnt, scene->camera)->angle;
+                D_800C356C = entry->mode;
+                Stage_request_stage = entry->b9;
+                Stage_request_entry = entry->b10;
+                D_800C3560 = entry->x;
+                D_800C3562 = entry->y;
+                D_800C3564 = entry->z;
+                angle = entry->angle;
                 D_800C3571 = 0xff;
                 D_800C356D = 0;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / reload-camera-and-release

Parent: reload-release-after-test. Stg_camera_scene_step 73/3511, 1040/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -2053,13 +2053,12 @@
             u32 address = scene->camera;
             if (address != 0x7fffffff) {
-                St0dCamEnt *entry = PS1_P(St0dCamEnt, address);
                 s16 angle;
-                D_800C356C = entry->mode;
-                Stage_request_stage = entry->b9;
-                Stage_request_entry = entry->b10;
-                D_800C3560 = entry->x;
-                D_800C3562 = entry->y;
-                D_800C3564 = entry->z;
-                angle = entry->angle;
+                D_800C356C = PS1_P(St0dCamEnt, scene->camera)->mode;
+                Stage_request_stage = PS1_P(St0dCamEnt, scene->camera)->b9;
+                Stage_request_entry = PS1_P(St0dCamEnt, scene->camera)->b10;
+                D_800C3560 = PS1_P(St0dCamEnt, scene->camera)->x;
+                D_800C3562 = PS1_P(St0dCamEnt, scene->camera)->y;
+                D_800C3564 = PS1_P(St0dCamEnt, scene->camera)->z;
+                angle = PS1_P(St0dCamEnt, scene->camera)->angle;
                 D_800C3571 = 0xff;
                 D_800C356D = 0;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / live-condition-first

Parent: reload-camera-and-release. Stg_camera_scene_step 69/2821, 1044/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -2047,6 +2047,9 @@
         if (set_flag != 0x7fffffff) {
             u32 flag = scene->condition;
-            if (flag == 0x7fffffff) func_8001DA8C(set_flag);
-            else if (Sce_flag_test(flag)) func_8001DA8C(scene->on_release);
+            if (flag != 0x7fffffff) {
+                if (Sce_flag_test(flag)) func_8001DA8C(scene->on_release);
+            } else {
+                func_8001DA8C(set_flag);
+            }
         }
         if (scene->latch == 1) {
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / join-selected-release

Parent: live-condition-first. Stg_camera_scene_step 72/3651, 1032/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -2048,9 +2048,10 @@
             u32 flag = scene->condition;
             if (flag != 0x7fffffff) {
-                if (Sce_flag_test(flag)) func_8001DA8C(scene->on_release);
-            } else {
-                func_8001DA8C(set_flag);
+                if (!Sce_flag_test(flag)) goto release_latch;
+                set_flag = scene->on_release;
             }
-        }
+            func_8001DA8C(set_flag);
+        }
+release_latch:
         if (scene->latch == 1) {
             u32 address = scene->camera;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / load-state-before-player

Parent: live-condition-first. Stg_camera_scene_step 69/2821, 1044/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1948,8 +1948,9 @@
 void Stg_camera_scene_step(void *object, void *args) {
     StgRec *rec = (StgRec *)object;
+    u8 state = rec->f09;
     PL_WORK *player = (PL_WORK *)D_800B51B0;
     St0dSceneArgs *scene = args;
     s32 turn;
-    switch (rec->f09) {
+    switch (state) {
     case 0:
         if (player->f184 == PS1_A(rec)) {
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / arm-local-player-pointer

Parent: live-condition-first. Stg_camera_scene_step 102/4669, 1072/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1948,9 +1948,10 @@
 void Stg_camera_scene_step(void *object, void *args) {
     StgRec *rec = (StgRec *)object;
-    PL_WORK *player = (PL_WORK *)D_800B51B0;
+    PL_WORK *player;
     St0dSceneArgs *scene = args;
     s32 turn;
     switch (rec->f09) {
     case 0:
+        player = (PL_WORK *)D_800B51B0;
         if (player->f184 == PS1_A(rec)) {
             s32 first = (s16)func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800);
@@ -1974,4 +1975,5 @@
         break;
     case 1:
+        player = (PL_WORK *)D_800B51B0;
         turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, rec->f64);
         rec->f56 = ((u32)rec->f56 + (u32)turn) & 0xfff;
@@ -2037,4 +2039,5 @@
         break;
     case 4:
+        player = (PL_WORK *)D_800B51B0;
         if (func_8003A13C() == 0) {
             player->fBD &= 0x7f;
~~~

## st09/kind_actors / Stg_init_actor_with_children / explicit-first-failure-effect

Parent: BASE. Stg_init_actor_with_children 20/1260, 960/968 B.

~~~diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -836,5 +836,5 @@
                 while (slot == 0) {
                     slot = slot - 1;
-                    func_80031988(PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))); /* PS1-layout */
+                    func_80031988(PS1_P(u8, *(u32 *)(group + 0x4C))); /* PS1-layout */
                 }
                 return;
~~~

## st09/kind_actors / Stg_init_actor_with_children / five-address-group

Parent: explicit-first-failure-effect. Stg_init_actor_with_children 92/863, 980/968 B.

~~~diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -815,4 +815,5 @@
     s32 hit_points;
     u8 *group;
+    struct { u32 address[5]; } *slots;
     u8 *kind_row;
     s16 slot; /* a halfword (width recovered from the asm's sign-extensions, so a MATCHING form, not a device): the original sign-extends the counter after every step (a shift-left / shift-right-arithmetic by 16 pair at the loop tails and before the index scaling), which only a 16-bit variable produces; with an s32 49 lines differ, 968 -> 912 B, and the pairs are gone (formlint) */
@@ -822,19 +823,20 @@

     group = (u8 *)actor + 0x328; /* PS1-layout: the group, its pool slot addresses at +0x50..+0x5C and the effect object at +0x4C */
+    slots = (void *)(group + 0x4C);
     if (!(actor->f0F & 0x40)) {
         slot = 0;
         do {
             child = func_80031618();
-            *(u32 *)(group + 0x50 + slot * 4) = PS1_A(child); /* PS1-layout */
+            slots->address[slot + 1] = PS1_A(child); /* PS1-layout */
             if (child != NULL) {
                 *child = 9;
-                PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))[2] = 0xF; /* PS1-layout */
-                PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))[3] = 1; /* PS1-layout */
-                PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))[0xC] = ((u8 *)actor)[3] >> 4; /* PS1-layout */
+                PS1_P(u8, slots->address[slot + 1])[2] = 0xF; /* PS1-layout */
+                PS1_P(u8, slots->address[slot + 1])[3] = 1; /* PS1-layout */
+                PS1_P(u8, slots->address[slot + 1])[0xC] = ((u8 *)actor)[3] >> 4; /* PS1-layout */
             } else {
                 func_80031824((u8 *)actor);
                 while (slot == 0) {
                     slot = slot - 1;
-                    func_80031988(PS1_P(u8, *(u32 *)(group + 0x4C))); /* PS1-layout */
+                    func_80031988(PS1_P(u8, slots->address[slot + 1])); /* PS1-layout */
                 }
                 return;
@@ -842,32 +844,32 @@
             slot = slot + 1;
         } while (slot < 4);
-        actor->f0D = PS1_P(u8, *(u32 *)(group + 0x58))[1]; /* PS1-layout */
-        actor->f0E = PS1_P(u8, *(u32 *)(group + 0x5C))[1]; /* PS1-layout */
+        actor->f0D = PS1_P(u8, slots->address[3])[1]; /* PS1-layout */
+        actor->f0E = PS1_P(u8, slots->address[4])[1]; /* PS1-layout */
         extra = Pool_take_class20_actor();
-        *(u32 *)(group + 0x4C) = PS1_A(extra); /* PS1-layout */
+        slots->address[0] = PS1_A(extra); /* PS1-layout */
         if (extra != NULL) {
             kind_row = D_8011C9A0 + actor->f0C * 0x14;
             *extra = kind_row[0];
-            PS1_P(u8, *(u32 *)(group + 0x4C))[2] = kind_row[2]; /* PS1-layout */
-            PS1_P(u8, *(u32 *)(group + 0x4C))[3] = kind_row[3]; /* PS1-layout */
-            PS1_P(u8, *(u32 *)(group + 0x4C))[4] = kind_row[4]; /* PS1-layout */
-            PS1_P(u8, *(u32 *)(group + 0x4C))[5] = kind_row[5]; /* PS1-layout */
+            PS1_P(u8, slots->address[0])[2] = kind_row[2]; /* PS1-layout */
+            PS1_P(u8, slots->address[0])[3] = kind_row[3]; /* PS1-layout */
+            PS1_P(u8, slots->address[0])[4] = kind_row[4]; /* PS1-layout */
+            PS1_P(u8, slots->address[0])[5] = kind_row[5]; /* PS1-layout */
             /* device: table-word copy over f0C..f0F, refused 2026-11-10 */
-            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C)) + 0xC) = *(u32 *)(kind_row + 8); /* PS1-layout */
-            extra_rec = PS1_P(u8, *(u32 *)(group + 0x4C)); /* PS1-layout */
+            *(u32 *)(PS1_P(u8, slots->address[0]) + 0xC) = *(u32 *)(kind_row + 8); /* PS1-layout */
+            extra_rec = PS1_P(u8, slots->address[0]); /* PS1-layout */
             *(P8 *)(extra_rec + 0x2C) = *(P8 *)(kind_row + 0xC); /* PS1-layout */
             *(P8 *)(extra_rec + 0x14) = *(P8 *)(extra_rec + 0x2C); /* PS1-layout */
-            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x1C) = *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x34) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x14) << 16;
-            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x20) = *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x38) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x16) << 16;
-            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x24) = *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x3C) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x18) << 16;
-            *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x54) = *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x5C) = 0;
-            *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x56) = *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x5E) = kind_row[7] << 4;
-            *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x58) = *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x60) = 0;
-            PS1_P(u8, *(u32 *)(group + 0x4C))[0xD] = ((u8 *)actor)[1]; /* PS1-layout */
+            *(u32 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x1C) = *(u32 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x34) = (u32)(s32)*(s16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x14) << 16;
+            *(u32 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x20) = *(u32 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x38) = (u32)(s32)*(s16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x16) << 16;
+            *(u32 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x24) = *(u32 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x3C) = (u32)(s32)*(s16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x18) << 16;
+            *(u16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x54) = *(u16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x5C) = 0;
+            *(u16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x56) = *(u16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x5E) = kind_row[7] << 4;
+            *(u16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x58) = *(u16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x60) = 0;
+            PS1_P(u8, slots->address[0])[0xD] = ((u8 *)actor)[1]; /* PS1-layout */
         } else {
             func_80031824((u8 *)actor);
             slot = 0;
             do {
-                func_80031988(PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))); /* PS1-layout */
+                func_80031988(PS1_P(u8, slots->address[slot + 1])); /* PS1-layout */
                 slot = slot + 1;
             } while (slot < 4);
~~~

## st09/kind_actors / Stg_init_actor_with_children / five-address-first-failure

Parent: five-address-group. Stg_init_actor_with_children 88/2003, 972/968 B.

~~~diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -838,5 +838,5 @@
                 while (slot == 0) {
                     slot = slot - 1;
-                    func_80031988(PS1_P(u8, slots->address[slot + 1])); /* PS1-layout */
+                    func_80031988(PS1_P(u8, slots->address[0])); /* PS1-layout */
                 }
                 return;
~~~

## st09/kind_actors / Stg_init_actor_with_children / sibling-child-registered

Parent: five-address-first-failure. Stg_init_actor_with_children 0/0, 968/968 B.

~~~diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -812,103 +812,115 @@
  * FUNCTIONAL: the copy of the table row's word +8 into the extra record's +0xC is one word store over its bytes f0C..f0F; a
  * table-word copy macro is refused (user 2026-11-10; docs/hard/hard-m7-retry21a.md). The PS1 build is INCLUDE_ASM. */
-void Stg_init_actor_with_children(StgRec *actor) {
-    s32 hit_points;
-    u8 *group;
-    struct { u32 address[5]; } *slots;
-    u8 *kind_row;
-    s16 slot; /* a halfword (width recovered from the asm's sign-extensions, so a MATCHING form, not a device): the original sign-extends the counter after every step (a shift-left / shift-right-arithmetic by 16 pair at the loop tails and before the index scaling), which only a 16-bit variable produces; with an s32 49 lines differ, 968 -> 912 B, and the pairs are gone (formlint) */
-    u8 *child;
-    u8 *extra_rec; /* the fifth record read once for the 8-byte copy pair: the original loads the slot word one time there and reuses it (without this local the function is 8 B longer, the slot word reloaded for each access) */
-    u8 *extra;
-
-    group = (u8 *)actor + 0x328; /* PS1-layout: the group, its pool slot addresses at +0x50..+0x5C and the effect object at +0x4C */
-    slots = (void *)(group + 0x4C);
-    if (!(actor->f0F & 0x40)) {
-        slot = 0;
+typedef struct St09ChildSpawnRow {
+u8 kind, f01, f02, f03, f04, f05, f06, turn;
+u8 f08, f09, f0A, f0B; StgPos pos;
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
+    s16 i; /* s16: an s32 counter makes the loops 56 B smaller (formlint); asm: `sll v0,s1,16; sra s0,v0,16` narrows the counter (s1/s0) that an addiu steps */
+    u8 *o;
+    StgMove *m;
+    u8 *n;
+
+    g = &((StgChildrenRec *)rec)->children; /* PS1-layout: the group, its pool slot addresses at +0x50..+0x5C and the effect object at +0x4C */
+    if (!(rec->f0F & 0x40)) {
+        i = 0;
         do {
-            child = func_80031618();
-            slots->address[slot + 1] = PS1_A(child); /* PS1-layout */
-            if (child != NULL) {
-                *child = 9;
-                PS1_P(u8, slots->address[slot + 1])[2] = 0xF; /* PS1-layout */
-                PS1_P(u8, slots->address[slot + 1])[3] = 1; /* PS1-layout */
-                PS1_P(u8, slots->address[slot + 1])[0xC] = ((u8 *)actor)[3] >> 4; /* PS1-layout */
+            o = func_80031618();
+            (&g->slots[1])[i] = PS1_A(o); /* PS1-layout */
+            if (o != NULL) {
+                *o = 9;
+                PS1_P(u8, (&g->slots[1])[i])[2] = 0xF; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[3] = 1; /* PS1-layout */
+                PS1_P(u8, (&g->slots[1])[i])[0xC] = rec->f03 >> 4; /* PS1-layout */
             } else {
-                func_80031824((u8 *)actor);
-                while (slot == 0) {
-                    slot = slot - 1;
-                    func_80031988(PS1_P(u8, slots->address[0])); /* PS1-layout */
+                func_80031824((u8 *)rec);
+                while (i == 0) {
+                    i = i - 1;
+                    func_80031988(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
                 }
                 return;
             }
-            slot = slot + 1;
-        } while (slot < 4);
-        actor->f0D = PS1_P(u8, slots->address[3])[1]; /* PS1-layout */
-        actor->f0E = PS1_P(u8, slots->address[4])[1]; /* PS1-layout */
-        extra = Pool_take_class20_actor();
-        slots->address[0] = PS1_A(extra); /* PS1-layout */
-        if (extra != NULL) {
-            kind_row = D_8011C9A0 + actor->f0C * 0x14;
-            *extra = kind_row[0];
-            PS1_P(u8, slots->address[0])[2] = kind_row[2]; /* PS1-layout */
-            PS1_P(u8, slots->address[0])[3] = kind_row[3]; /* PS1-layout */
-            PS1_P(u8, slots->address[0])[4] = kind_row[4]; /* PS1-layout */
-            PS1_P(u8, slots->address[0])[5] = kind_row[5]; /* PS1-layout */
-            /* device: table-word copy over f0C..f0F, refused 2026-11-10 */
-            *(u32 *)(PS1_P(u8, slots->address[0]) + 0xC) = *(u32 *)(kind_row + 8); /* PS1-layout */
-            extra_rec = PS1_P(u8, slots->address[0]); /* PS1-layout */
-            *(P8 *)(extra_rec + 0x2C) = *(P8 *)(kind_row + 0xC); /* PS1-layout */
-            *(P8 *)(extra_rec + 0x14) = *(P8 *)(extra_rec + 0x2C); /* PS1-layout */
-            *(u32 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x1C) = *(u32 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x34) = (u32)(s32)*(s16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x14) << 16;
-            *(u32 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x20) = *(u32 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x38) = (u32)(s32)*(s16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x16) << 16;
-            *(u32 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x24) = *(u32 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x3C) = (u32)(s32)*(s16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x18) << 16;
-            *(u16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x54) = *(u16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x5C) = 0;
-            *(u16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x56) = *(u16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x5E) = kind_row[7] << 4;
-            *(u16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x58) = *(u16 *)(PS1_P(u8, slots->address[0] /* PS1-layout */) + 0x60) = 0;
-            PS1_P(u8, slots->address[0])[0xD] = ((u8 *)actor)[1]; /* PS1-layout */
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
+            PS1_SET_BYTE_QUAD_WORD(PS1_P(StgRec, g->slots[0])->f0C, PS1_P(StgRec, g->slots[0])->f0D, PS1_P(StgRec, g->slots[0])->f0E, PS1_P(StgRec, g->slots[0])->f0F, PS1_GET_BYTE_QUAD_WORD(row->f08, row->f09, row->f0A, row->f0B)); /* PS1-layout */
+            m = PS1_P(StgMove, g->slots[0]); /* PS1-layout */
+            m->pos2 = row->pos; /* PS1-layout */
+            m->pos = m->pos2; /* PS1-layout */
+            PS1_P(StgMove, g->slots[0])->fix.x = PS1_P(StgMove, g->slots[0])->fix2.x = (u32)(s32)PS1_P(StgMove, g->slots[0])->pos.x << 16;
+            PS1_P(StgMove, g->slots[0])->fix.y = PS1_P(StgMove, g->slots[0])->fix2.y = (u32)(s32)PS1_P(StgMove, g->slots[0])->pos.y << 16;
+            PS1_P(StgMove, g->slots[0])->fix.z = PS1_P(StgMove, g->slots[0])->fix2.z = (u32)(s32)PS1_P(StgMove, g->slots[0])->pos.z << 16;
+            PS1_P(StgMove, g->slots[0])->rot.x = PS1_P(StgMove, g->slots[0])->rot2.x = 0;
+            PS1_P(StgMove, g->slots[0])->rot.y = PS1_P(StgMove, g->slots[0])->rot2.y = row->turn << 4;
+            PS1_P(StgMove, g->slots[0])->rot.z = PS1_P(StgMove, g->slots[0])->rot2.z = 0;
+            PS1_P(u8, g->slots[0])[0xD] = rec->f01; /* PS1-layout */
         } else {
-            func_80031824((u8 *)actor);
-            slot = 0;
+            func_80031824((u8 *)rec);
+            i = 0;
             do {
-                func_80031988(PS1_P(u8, slots->address[slot + 1])); /* PS1-layout */
-                slot = slot + 1;
-            } while (slot < 4);
+                func_80031988(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
+                i = i + 1;
+            } while (i < 4);
             return;
         }
     }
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
     } else {
-        actor->f09 = 0;
-    }
-    *(u16 *)((u8 *)actor + 0xA) = 0; /* PS1-layout: the state byte and the one after it */ /* PS1-layout: a halfword over state and f0B */
-    actor->f15E = 0x4210;
+        rec->f09 = 0;
+    }
+    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* PS1-layout: the state byte and the one after it */ /* PS1-layout: a halfword over state and f0B */
+    rec->f15E = 0x4210;
 }

~~~

## st09/kind_actors / Stg_init_actor_with_children / sibling-child-scalar

Parent: sibling-child-registered. Stg_init_actor_with_children 22/1455, 1016/968 B.

~~~diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -868,5 +868,8 @@
             PS1_P(u8, g->slots[0])[4] = row->f04; /* PS1-layout */
             PS1_P(u8, g->slots[0])[5] = row->f05; /* PS1-layout */
-            PS1_SET_BYTE_QUAD_WORD(PS1_P(StgRec, g->slots[0])->f0C, PS1_P(StgRec, g->slots[0])->f0D, PS1_P(StgRec, g->slots[0])->f0E, PS1_P(StgRec, g->slots[0])->f0F, PS1_GET_BYTE_QUAD_WORD(row->f08, row->f09, row->f0A, row->f0B)); /* PS1-layout */
+            PS1_P(StgRec, g->slots[0])->f0C = row->f08;
+            PS1_P(StgRec, g->slots[0])->f0D = row->f09;
+            PS1_P(StgRec, g->slots[0])->f0E = row->f0A;
+            PS1_P(StgRec, g->slots[0])->f0F = row->f0B;
             m = PS1_P(StgMove, g->slots[0]); /* PS1-layout */
             m->pos2 = row->pos; /* PS1-layout */
~~~

## st09/kind_actors / Stg_init_actor_with_children / sibling-child-direct-index

Parent: sibling-child-registered. Stg_init_actor_with_children 3/30, 968/968 B.

~~~diff
--- src/ovl/st09/kind_actors.c
+++ src/ovl/st09/kind_actors.c
@@ -841,15 +841,15 @@
         do {
             o = func_80031618();
-            (&g->slots[1])[i] = PS1_A(o); /* PS1-layout */
+            g->slots[i + 1] = PS1_A(o); /* PS1-layout */
             if (o != NULL) {
                 *o = 9;
-                PS1_P(u8, (&g->slots[1])[i])[2] = 0xF; /* PS1-layout */
-                PS1_P(u8, (&g->slots[1])[i])[3] = 1; /* PS1-layout */
-                PS1_P(u8, (&g->slots[1])[i])[0xC] = rec->f03 >> 4; /* PS1-layout */
+                PS1_P(u8, g->slots[i + 1])[2] = 0xF; /* PS1-layout */
+                PS1_P(u8, g->slots[i + 1])[3] = 1; /* PS1-layout */
+                PS1_P(u8, g->slots[i + 1])[0xC] = rec->f03 >> 4; /* PS1-layout */
             } else {
                 func_80031824((u8 *)rec);
                 while (i == 0) {
                     i = i - 1;
-                    func_80031988(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
+                    func_80031988(PS1_P(u8, g->slots[i + 1])); /* PS1-layout */
                 }
                 return;
@@ -883,5 +883,5 @@
             i = 0;
             do {
-                func_80031988(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
+                func_80031988(PS1_P(u8, g->slots[i + 1])); /* PS1-layout */
                 i = i + 1;
             } while (i < 4);
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / request-coordinates

Parent: live-condition-first. Stg_camera_scene_step 61/2781, 1052/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -2056,16 +2056,17 @@
             u32 address = scene->camera;
             if (address != 0x7fffffff) {
+                St0dReq *request = (St0dReq *)Stage_request;
                 s16 angle;
                 D_800C356C = PS1_P(St0dCamEnt, scene->camera)->mode;
                 Stage_request_stage = PS1_P(St0dCamEnt, scene->camera)->b9;
                 Stage_request_entry = PS1_P(St0dCamEnt, scene->camera)->b10;
-                D_800C3560 = PS1_P(St0dCamEnt, scene->camera)->x;
-                D_800C3562 = PS1_P(St0dCamEnt, scene->camera)->y;
-                D_800C3564 = PS1_P(St0dCamEnt, scene->camera)->z;
+                request->dst[0] = PS1_P(St0dCamEnt, scene->camera)->x;
+                request->dst[1] = PS1_P(St0dCamEnt, scene->camera)->y;
+                request->dst[2] = PS1_P(St0dCamEnt, scene->camera)->z;
                 angle = PS1_P(St0dCamEnt, scene->camera)->angle;
                 D_800C3571 = 0xff;
                 D_800C356D = 0;
                 D_800C3570 = 2;
-                D_800C356A = angle;
+                request->ang = angle;
             }
             func_80031824((u8 *)rec);
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / request-control

Parent: live-condition-first. Stg_camera_scene_step 63/3031, 1052/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -2056,15 +2056,16 @@
             u32 address = scene->camera;
             if (address != 0x7fffffff) {
+                St0dReq *request = (St0dReq *)Stage_request;
                 s16 angle;
-                D_800C356C = PS1_P(St0dCamEnt, scene->camera)->mode;
-                Stage_request_stage = PS1_P(St0dCamEnt, scene->camera)->b9;
-                Stage_request_entry = PS1_P(St0dCamEnt, scene->camera)->b10;
+                request->mode = PS1_P(St0dCamEnt, scene->camera)->mode;
+                request->b16 = PS1_P(St0dCamEnt, scene->camera)->b9;
+                request->b17 = PS1_P(St0dCamEnt, scene->camera)->b10;
                 D_800C3560 = PS1_P(St0dCamEnt, scene->camera)->x;
                 D_800C3562 = PS1_P(St0dCamEnt, scene->camera)->y;
                 D_800C3564 = PS1_P(St0dCamEnt, scene->camera)->z;
                 angle = PS1_P(St0dCamEnt, scene->camera)->angle;
-                D_800C3571 = 0xff;
-                D_800C356D = 0;
-                D_800C3570 = 2;
+                request->b19 = 0xff;
+                request->b15 = 0;
+                request->b18 = 2;
                 D_800C356A = angle;
             }
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / whole-request

Parent: request-control. Stg_camera_scene_step 43/711, 1068/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -2061,12 +2061,12 @@
                 request->b16 = PS1_P(St0dCamEnt, scene->camera)->b9;
                 request->b17 = PS1_P(St0dCamEnt, scene->camera)->b10;
-                D_800C3560 = PS1_P(St0dCamEnt, scene->camera)->x;
-                D_800C3562 = PS1_P(St0dCamEnt, scene->camera)->y;
-                D_800C3564 = PS1_P(St0dCamEnt, scene->camera)->z;
+                request->dst[0] = PS1_P(St0dCamEnt, scene->camera)->x;
+                request->dst[1] = PS1_P(St0dCamEnt, scene->camera)->y;
+                request->dst[2] = PS1_P(St0dCamEnt, scene->camera)->z;
                 angle = PS1_P(St0dCamEnt, scene->camera)->angle;
                 request->b19 = 0xff;
                 request->b15 = 0;
                 request->b18 = 2;
-                D_800C356A = angle;
+                request->ang = angle;
             }
             func_80031824((u8 *)rec);
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / typed-actor-argument

Parent: whole-request. Stg_camera_scene_step 43/711, 1068/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1853,5 +1853,5 @@
 void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
 void St0d_init_camera_scene_actor(StgRec *, void *);
-void Stg_camera_scene_step(void *, void *);
+void Stg_camera_scene_step(StgRec *, void *);

 /* Copies pos, fix and rot to pos2, fix2 and rot2 and sets fAD = fAC. Calls St0d_init_camera_scene_actor(rec,
@@ -1946,6 +1946,5 @@
 /* Holds the player during a camera scene, waits for dialogue/fades, then
  * restores control and optionally publishes a camera request before release. */
-void Stg_camera_scene_step(void *object, void *args) {
-    StgRec *rec = (StgRec *)object;
+void Stg_camera_scene_step(StgRec *rec, void *args) {
     PL_WORK *player = (PL_WORK *)D_800B51B0;
     St0dSceneArgs *scene = args;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / typed-scene-argument

Parent: whole-request. Stg_camera_scene_step 39/389, 1064/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1853,5 +1853,7 @@
 void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
 void St0d_init_camera_scene_actor(StgRec *, void *);
-void Stg_camera_scene_step(void *, void *);
+typedef struct { u32 message, on_release, condition, latch, camera; } St0dSceneArgs;
+PS1_LAYOUT(St0dSceneArgs, 20);
+void Stg_camera_scene_step(void *, St0dSceneArgs *);

 /* Copies pos, fix and rot to pos2, fix2 and rot2 and sets fAD = fAC. Calls St0d_init_camera_scene_actor(rec,
@@ -1871,5 +1873,5 @@
         St0d_init_camera_scene_actor(rec, (u8 *)rec + 0x348); /* PS1-layout */
     } else {
-        Stg_camera_scene_step(rec, (u8 *)rec + 0x348); /* PS1-layout */
+        Stg_camera_scene_step(rec, (St0dSceneArgs *)((u8 *)rec + 0x348)); /* PS1-layout */
     }
     func_80051B68((u8 *)rec, 1, -1, 0);
@@ -1927,6 +1929,5 @@
 INCLUDE_RODATA("asm/us/ovl/st0d/nonmatchings/near_actors_and_awards", D_80100118);

-typedef struct { u32 message, on_release, condition, latch, camera; } St0dSceneArgs;
-PS1_LAYOUT(St0dSceneArgs, 20);
+
 /* Returns how far rec should turn toward the player (func_80031BEC, capped at limit), measured on
  * copies of both positions. */
@@ -1946,8 +1947,7 @@
 /* Holds the player during a camera scene, waits for dialogue/fades, then
  * restores control and optionally publishes a camera request before release. */
-void Stg_camera_scene_step(void *object, void *args) {
+void Stg_camera_scene_step(void *object, St0dSceneArgs *scene) {
     StgRec *rec = (StgRec *)object;
     PL_WORK *player = (PL_WORK *)D_800B51B0;
-    St0dSceneArgs *scene = args;
     s32 turn;
     switch (rec->f09) {
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / both-state-arguments

Parent: typed-scene-argument. Stg_camera_scene_step 36/180, 1064/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1855,5 +1855,5 @@
 typedef struct { u32 message, on_release, condition, latch, camera; } St0dSceneArgs;
 PS1_LAYOUT(St0dSceneArgs, 20);
-void Stg_camera_scene_step(void *, St0dSceneArgs *);
+void Stg_camera_scene_step(StgRec *, St0dSceneArgs *);

 /* Copies pos, fix and rot to pos2, fix2 and rot2 and sets fAD = fAC. Calls St0d_init_camera_scene_actor(rec,
@@ -1947,6 +1947,5 @@
 /* Holds the player during a camera scene, waits for dialogue/fades, then
  * restores control and optionally publishes a camera request before release. */
-void Stg_camera_scene_step(void *object, St0dSceneArgs *scene) {
-    StgRec *rec = (StgRec *)object;
+void Stg_camera_scene_step(StgRec *rec, St0dSceneArgs *scene) {
     PL_WORK *player = (PL_WORK *)D_800B51B0;
     s32 turn;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / typed-actor-argument-without-helper

Parent: typed-actor-argument. Stg_camera_scene_step 35/671, 1068/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1929,12 +1929,4 @@
 typedef struct { u32 message, on_release, condition, latch, camera; } St0dSceneArgs;
 PS1_LAYOUT(St0dSceneArgs, 20);
-/* Returns how far rec should turn toward the player (func_80031BEC, capped at limit), measured on
- * copies of both positions. */
-static s32 St0d_scene_turn(StgRec *rec, PL_WORK *player, s32 limit) {
-    SVECTOR from, to;
-    memcpy(&from, &rec->pos, sizeof(from));
-    memcpy(&to, &player->pos, sizeof(to));
-    return func_80031BEC(&from, &to, rec->f56, limit);
-}
 typedef struct {
     s16 x, y, z, angle;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / typed-scene-argument-without-helper

Parent: typed-scene-argument. Stg_camera_scene_step 3/209, 1064/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1930,12 +1930,4 @@


-/* Returns how far rec should turn toward the player (func_80031BEC, capped at limit), measured on
- * copies of both positions. */
-static s32 St0d_scene_turn(StgRec *rec, PL_WORK *player, s32 limit) {
-    SVECTOR from, to;
-    memcpy(&from, &rec->pos, sizeof(from));
-    memcpy(&to, &player->pos, sizeof(to));
-    return func_80031BEC(&from, &to, rec->f56, limit);
-}
 typedef struct {
     s16 x, y, z, angle;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / both-state-arguments-without-helper

Parent: both-state-arguments. Stg_camera_scene_step 0/0, 1064/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1930,12 +1930,4 @@


-/* Returns how far rec should turn toward the player (func_80031BEC, capped at limit), measured on
- * copies of both positions. */
-static s32 St0d_scene_turn(StgRec *rec, PL_WORK *player, s32 limit) {
-    SVECTOR from, to;
-    memcpy(&from, &rec->pos, sizeof(from));
-    memcpy(&to, &player->pos, sizeof(to));
-    return func_80031BEC(&from, &to, rec->f56, limit);
-}
 typedef struct {
     s16 x, y, z, angle;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / helper

Parent: both-state-arguments-without-helper. Stg_camera_scene_step 123/5218, 888/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1939,4 +1939,27 @@
 /* Holds the player during a camera scene, waits for dialogue/fades, then
  * restores control and optionally publishes a camera request before release. */
+static void St0d_camera_dispatch(StgRec *rec, St0dSceneArgs *scene) {
+    switch ((s8)rec->f0E) {
+    case 0:
+        Camera_move_end_scene_restore(); rec->f09 = 4;
+        break;
+    case 1:
+        Fade_start_task(0xa); rec->f09 = 3;
+        break;
+    case 2: {
+        u32 flag = scene->condition;
+        if (flag == 0x7fffffff) {
+            Camera_move_end_scene_restore(); rec->f09 = 4;
+        } else if (Sce_flag_test(flag)) {
+            Fade_start_task(0xa); rec->f09 = 3;
+        } else {
+            scene->latch = 0;
+            Camera_move_end_scene_restore(); rec->f09 = 4;
+        }
+        break;
+    }
+    }
+}
+
 void Stg_camera_scene_step(StgRec *rec, St0dSceneArgs *scene) {
     PL_WORK *player = (PL_WORK *)D_800B51B0;
@@ -1979,45 +2002,7 @@
         if (scene->message != 0x7fffffff) {
             if (D_80098A58 & 0x08000000) break;
-            switch ((s8)rec->f0E) {
-            case 0:
-                Camera_move_end_scene_restore(); rec->f09 = 4;
-                break;
-            case 1:
-                Fade_start_task(0xa); rec->f09 = 3;
-                break;
-            case 2: {
-                u32 flag = scene->condition;
-                if (flag == 0x7fffffff) {
-                    Camera_move_end_scene_restore(); rec->f09 = 4;
-                } else if (Sce_flag_test(flag)) {
-                    Fade_start_task(0xa); rec->f09 = 3;
-                } else {
-                    scene->latch = 0;
-                    Camera_move_end_scene_restore(); rec->f09 = 4;
-                }
-                break;
-            }
-            }
+            St0d_camera_dispatch(rec, scene);
         } else {
-            switch ((s8)rec->f0E) {
-            case 0:
-                Camera_move_end_scene_restore(); rec->f09 = 4;
-                break;
-            case 1:
-                Fade_start_task(0xa); rec->f09 = 3;
-                break;
-            case 2: {
-                u32 flag = scene->condition;
-                if (flag == 0x7fffffff) {
-                    Camera_move_end_scene_restore(); rec->f09 = 4;
-                } else if (Sce_flag_test(flag)) {
-                    Fade_start_task(0xa); rec->f09 = 3;
-                } else {
-                    scene->latch = 0;
-                    Camera_move_end_scene_restore(); rec->f09 = 4;
-                }
-                break;
-            }
-            }
+            St0d_camera_dispatch(rec, scene);
         }
         break;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / inline-helper

Parent: helper. Stg_camera_scene_step 0/0, 1064/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1939,5 +1939,5 @@
 /* Holds the player during a camera scene, waits for dialogue/fades, then
  * restores control and optionally publishes a camera request before release. */
-static void St0d_camera_dispatch(StgRec *rec, St0dSceneArgs *scene) {
+static inline void St0d_camera_dispatch(StgRec *rec, St0dSceneArgs *scene) {
     switch ((s8)rec->f0E) {
     case 0:
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / void-scene-first

Parent: both-state-arguments-without-helper. Stg_camera_scene_step 3/209, 1064/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1855,5 +1855,5 @@
 typedef struct { u32 message, on_release, condition, latch, camera; } St0dSceneArgs;
 PS1_LAYOUT(St0dSceneArgs, 20);
-void Stg_camera_scene_step(StgRec *, St0dSceneArgs *);
+void Stg_camera_scene_step(void *, void *);

 /* Copies pos, fix and rot to pos2, fix2 and rot2 and sets fAD = fAC. Calls St0d_init_camera_scene_actor(rec,
@@ -1939,5 +1939,8 @@
 /* Holds the player during a camera scene, waits for dialogue/fades, then
  * restores control and optionally publishes a camera request before release. */
-void Stg_camera_scene_step(StgRec *rec, St0dSceneArgs *scene) {
+void Stg_camera_scene_step(void *object, void *args) {
+    St0dSceneArgs *scene = args;
+    StgRec *rec = object;
+
     PL_WORK *player = (PL_WORK *)D_800B51B0;
     s32 turn;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / void-actor-first

Parent: void-scene-first. Stg_camera_scene_step 0/0, 1064/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1940,6 +1940,6 @@
  * restores control and optionally publishes a camera request before release. */
 void Stg_camera_scene_step(void *object, void *args) {
+    StgRec *rec = object;
     St0dSceneArgs *scene = args;
-    StgRec *rec = object;

     PL_WORK *player = (PL_WORK *)D_800B51B0;
~~~

## st0d/near_actors_and_awards / Stg_camera_scene_step / scene-mode-helper-and-original-interface

Parent: inline-helper. Stg_camera_scene_step 0/0, 1064/1064 B.

~~~diff
--- src/ovl/st0d/near_actors_and_awards.c
+++ src/ovl/st0d/near_actors_and_awards.c
@@ -1,3 +1,2 @@
-#include "stgpos.h"
 /* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
 #include "common.h"
@@ -1853,7 +1852,5 @@
 void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
 void St0d_init_camera_scene_actor(StgRec *, void *);
-typedef struct { u32 message, on_release, condition, latch, camera; } St0dSceneArgs;
-PS1_LAYOUT(St0dSceneArgs, 20);
-void Stg_camera_scene_step(StgRec *, St0dSceneArgs *);
+void Stg_camera_scene_step(void *, void *);

 /* Copies pos, fix and rot to pos2, fix2 and rot2 and sets fAD = fAC. Calls St0d_init_camera_scene_actor(rec,
@@ -1873,5 +1870,5 @@
         St0d_init_camera_scene_actor(rec, (u8 *)rec + 0x348); /* PS1-layout */
     } else {
-        Stg_camera_scene_step(rec, (St0dSceneArgs *)((u8 *)rec + 0x348)); /* PS1-layout */
+        Stg_camera_scene_step(rec, (u8 *)rec + 0x348); /* PS1-layout */
     }
     func_80051B68((u8 *)rec, 1, -1, 0);
@@ -1930,4 +1927,10 @@


+/* St0d_init_camera_scene_actor fills these five words at record +0x348. */
+typedef struct {
+    u32 message, on_release, condition, latch, camera;
+} St0dSceneArgs;
+PS1_LAYOUT(St0dSceneArgs, 20);
+
 typedef struct {
     s16 x, y, z, angle;
@@ -1937,23 +1940,27 @@
 PS1_LAYOUT(St0dCamEnt, 12);

-/* Holds the player during a camera scene, waits for dialogue/fades, then
- * restores control and optionally publishes a camera request before release. */
+/* Dispatches the scene mode once dialogue permits the transition. */
 static inline void St0d_camera_dispatch(StgRec *rec, St0dSceneArgs *scene) {
     switch ((s8)rec->f0E) {
     case 0:
-        Camera_move_end_scene_restore(); rec->f09 = 4;
+        Camera_move_end_scene_restore();
+            rec->f09 = 4;
         break;
     case 1:
-        Fade_start_task(0xa); rec->f09 = 3;
+        Fade_start_task(0xa);
+            rec->f09 = 3;
         break;
     case 2: {
         u32 flag = scene->condition;
         if (flag == 0x7fffffff) {
-            Camera_move_end_scene_restore(); rec->f09 = 4;
+            Camera_move_end_scene_restore();
+            rec->f09 = 4;
         } else if (Sce_flag_test(flag)) {
-            Fade_start_task(0xa); rec->f09 = 3;
+            Fade_start_task(0xa);
+            rec->f09 = 3;
         } else {
             scene->latch = 0;
-            Camera_move_end_scene_restore(); rec->f09 = 4;
+            Camera_move_end_scene_restore();
+            rec->f09 = 4;
         }
         break;
@@ -1962,5 +1969,11 @@
 }

-void Stg_camera_scene_step(StgRec *rec, St0dSceneArgs *scene) {
+/* Holds the player during a camera scene, waits for dialogue/fades, then
+ * restores control and optionally publishes a camera request before release. */
+/* FAKEMATCH(ps1-split, edited body): pass the two positions as read-only vectors and
+ * supply native stack residue for the fourth camera word (user rulings R1/R2). */
+void Stg_camera_scene_step(void *object, void *args) {
+    StgRec *rec = object;
+    St0dSceneArgs *scene = args;
     PL_WORK *player = (PL_WORK *)D_800B51B0;
     s32 turn;
@@ -2009,5 +2022,6 @@
     case 3:
         if (Fade_timer == 0) {
-            Camera_move_end_scene_restore(); rec->f09++;
+            Camera_move_end_scene_restore();
+            rec->f09++;
         }
         break;
~~~

## st0a/woods_boss / Stg_launch_from_third_point / launch-motion-record

Parent: destination-position. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1646,18 +1646,19 @@
         fx->f2 = 0x80;
         fx->f3 = 0x40;
-        fx->f38 = *(StgPos *)&rec->f180[2]; /* PS1-layout */
+        PS1_COPY_BYTES8_VIEW(fx->f38, rec->f180[2]);
         Stage_pickup_drop_first((u8 *)rec, &rec->f180);
     }
     if (rec->f03 == 0) {
+        StgMove *motion = (StgMove *)rec;
         rec->f00 = 1;
         rec->f02 = 0;
         rec->f03 = 1;
         rec->f04 = 1;
-        *(u32 *)((u8 *)rec + 0x8) = 0; /* PS1-layout */
-        *(u32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */
-        rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
-        rec->f1C = (u32)(s32)rec->pos.x << 0x10;
-        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
-        rec->f24 = (u32)(s32)rec->pos.z << 0x10;
+        PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
+        PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
+        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
+        motion->fix.x = (u32)(s32)rec->f180[2].vx << 0x10;
+        motion->fix.y = (u32)(s32)rec->f180[2].vy << 0x10;
+        motion->fix.z = (u32)(s32)rec->f180[2].vz << 0x10;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0a/woods_boss / Stg_launch_from_third_point / launch-actor-argument

Parent: launch-motion-record. Stg_launch_from_third_point 16/370, 272/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1638,5 +1638,6 @@
  * pos, sets f1C, f20 and f24 to its three halfwords shifted left by 16 and calls func_8002FEA4(rec, -0x300, -0x400, 0); otherwise it sets f08 to 2. */
 /* FUNCTIONAL: device-free form is 260 B against 260 B and 7 lines off (the tail addresses the record through a0 instead of s0; no permuter run was spent on it); covered by functest st0a_Stg_launch_from_third_point. The PS1 build is INCLUDE_ASM. */
-void Stg_launch_from_third_point(StgRec *rec) {
+void Stg_launch_from_third_point(u8 *actor) {
+    StgRec *rec = (StgRec *)actor;
     StgFx *fx;

@@ -1650,5 +1651,4 @@
     }
     if (rec->f03 == 0) {
-        StgMove *motion = (StgMove *)rec;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1657,9 +1657,9 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
-        motion->fix.x = (u32)(s32)rec->f180[2].vx << 0x10;
-        motion->fix.y = (u32)(s32)rec->f180[2].vy << 0x10;
-        motion->fix.z = (u32)(s32)rec->f180[2].vz << 0x10;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        PS1_COPY_BYTES8_VIEW(rec->pos, rec->f180[2]);
+        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
+        rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
+        rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
+        func_8002FEA4(actor, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
~~~

## st0a/woods_boss / Stg_launch_from_third_point / launch-motion-and-actor

Parent: launch-actor-argument. Stg_launch_from_third_point 16/370, 272/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1651,4 +1651,5 @@
     }
     if (rec->f03 == 0) {
+        StgMove *motion = (StgMove *)rec;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1657,8 +1658,8 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        PS1_COPY_BYTES8_VIEW(rec->pos, rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
-        rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
-        rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
+        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
+        motion->fix.x = (u32)(s32)rec->f180[2].vx << 0x10;
+        motion->fix.y = (u32)(s32)rec->f180[2].vy << 0x10;
+        motion->fix.z = (u32)(s32)rec->f180[2].vz << 0x10;
         func_8002FEA4(actor, -0x300, -0x400, 0);
     } else {
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / launch-motion-record

Parent: destination-position. Stg_launch_from_third_point 7/35, 260/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1430,7 +1430,5 @@
 void Stg_effect_bind_pos(void *, void *);
 /* Copy all four vector halfwords, including pad, into a stage position. */
-static __inline__ void Stg_copy_position(StgPos *dst, const SVECTOR *src) {
-    memcpy(dst, src, sizeof(*dst));
-}
+
 void Stg_launch_from_third_point(StgRec *rec) {
     StgFx *fx = (StgFx *)func_80031618();
@@ -1440,8 +1438,9 @@
         fx->f2 = 0x80;
         fx->f3 = 0x40;
-        Stg_copy_position(&fx->f38, &rec->f180[2]);
+        PS1_COPY_BYTES8_VIEW(fx->f38, rec->f180[2]);
         Stg_effect_bind_pos(rec, &rec->f180);
     }
     if (rec->f03 == 0) {
+        StgMove *motion = (StgMove *)rec;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1450,8 +1449,8 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->pos.x << 16;
-        rec->f20 = (u32)(s32)rec->pos.y << 16;
-        rec->f24 = (u32)(s32)rec->pos.z << 16;
+        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
+        motion->fix.x = (u32)(s32)rec->f180[2].vx << 16;
+        motion->fix.y = (u32)(s32)rec->f180[2].vy << 16;
+        motion->fix.z = (u32)(s32)rec->f180[2].vz << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / launch-actor-argument

Parent: launch-motion-record. Stg_launch_from_third_point 17/375, 272/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1431,5 +1431,6 @@
 /* Copy all four vector halfwords, including pad, into a stage position. */

-void Stg_launch_from_third_point(StgRec *rec) {
+void Stg_launch_from_third_point(u8 *actor) {
+    StgRec *rec = (StgRec *)actor;
     StgFx *fx = (StgFx *)func_80031618();

@@ -1442,5 +1443,4 @@
     }
     if (rec->f03 == 0) {
-        StgMove *motion = (StgMove *)rec;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1449,9 +1449,9 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
-        motion->fix.x = (u32)(s32)rec->f180[2].vx << 16;
-        motion->fix.y = (u32)(s32)rec->f180[2].vy << 16;
-        motion->fix.z = (u32)(s32)rec->f180[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        PS1_COPY_BYTES8_VIEW(rec->pos, rec->f180[2]);
+        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
+        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
+        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        func_8002FEA4(actor, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / launch-motion-and-actor

Parent: launch-motion-record. Stg_launch_from_third_point 17/375, 272/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1431,5 +1431,6 @@
 /* Copy all four vector halfwords, including pad, into a stage position. */

-void Stg_launch_from_third_point(StgRec *rec) {
+void Stg_launch_from_third_point(u8 *actor) {
+    StgRec *rec = (StgRec *)actor;
     StgFx *fx = (StgFx *)func_80031618();

@@ -1453,5 +1454,5 @@
         motion->fix.y = (u32)(s32)rec->f180[2].vy << 16;
         motion->fix.z = (u32)(s32)rec->f180[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        func_8002FEA4(actor, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
~~~

## st10/text_8010558C / Stg_launch_from_third_point / launch-motion-record

Parent: destination-position. Stg_launch_from_third_point 7/35, 260/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1585,7 +1585,5 @@
 void Stg_effect_bind_pos(void *, void *);
 /* Copy all four vector halfwords, including pad, into a stage position. */
-static __inline__ void Stg_copy_position(StgPos *dst, const SVECTOR *src) {
-    memcpy(dst, src, sizeof(*dst));
-}
+
 void Stg_launch_from_third_point(StgRec *rec) {
     StgFx *fx = (StgFx *)func_80031618();
@@ -1595,8 +1593,9 @@
         fx->f2 = 0x80;
         fx->f3 = 0x40;
-        Stg_copy_position(&fx->f38, &rec->f180[2]);
+        PS1_COPY_BYTES8_VIEW(fx->f38, rec->f180[2]);
         Stg_effect_bind_pos(rec, &rec->f180);
     }
     if (rec->f03 == 0) {
+        StgMove *motion = (StgMove *)rec;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1605,8 +1604,8 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->pos.x << 16;
-        rec->f20 = (u32)(s32)rec->pos.y << 16;
-        rec->f24 = (u32)(s32)rec->pos.z << 16;
+        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
+        motion->fix.x = (u32)(s32)rec->f180[2].vx << 16;
+        motion->fix.y = (u32)(s32)rec->f180[2].vy << 16;
+        motion->fix.z = (u32)(s32)rec->f180[2].vz << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st10/text_8010558C / Stg_launch_from_third_point / launch-actor-argument

Parent: launch-motion-record. Stg_launch_from_third_point 17/375, 272/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1586,5 +1586,6 @@
 /* Copy all four vector halfwords, including pad, into a stage position. */

-void Stg_launch_from_third_point(StgRec *rec) {
+void Stg_launch_from_third_point(u8 *actor) {
+    StgRec *rec = (StgRec *)actor;
     StgFx *fx = (StgFx *)func_80031618();

@@ -1597,5 +1598,4 @@
     }
     if (rec->f03 == 0) {
-        StgMove *motion = (StgMove *)rec;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1604,9 +1604,9 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
-        motion->fix.x = (u32)(s32)rec->f180[2].vx << 16;
-        motion->fix.y = (u32)(s32)rec->f180[2].vy << 16;
-        motion->fix.z = (u32)(s32)rec->f180[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        PS1_COPY_BYTES8_VIEW(rec->pos, rec->f180[2]);
+        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
+        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
+        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        func_8002FEA4(actor, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
~~~

## st10/text_8010558C / Stg_launch_from_third_point / launch-motion-and-actor

Parent: launch-motion-record. Stg_launch_from_third_point 17/375, 272/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1586,5 +1586,6 @@
 /* Copy all four vector halfwords, including pad, into a stage position. */

-void Stg_launch_from_third_point(StgRec *rec) {
+void Stg_launch_from_third_point(u8 *actor) {
+    StgRec *rec = (StgRec *)actor;
     StgFx *fx = (StgFx *)func_80031618();

@@ -1608,5 +1609,5 @@
         motion->fix.y = (u32)(s32)rec->f180[2].vy << 16;
         motion->fix.z = (u32)(s32)rec->f180[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        func_8002FEA4(actor, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / launch-motion-record

Parent: destination-position. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1545,7 +1545,5 @@
  * position and fixed-point coordinates from f180[2], func_8002FEA4) or sets f08 = 2. */
 /* Copy all four vector halfwords, including pad, into a stage position. */
-static __inline__ void Stg_copy_position(StgPos *dst, const SVECTOR *src) {
-    memcpy(dst, src, sizeof(*dst));
-}
+
 void Stg_launch_from_third_point(StgRec *rec) {
     StgFx *fx = (StgFx *)func_80031618();
@@ -1555,8 +1553,9 @@
         fx->f2 = 0x80;
         fx->f3 = 0x40;
-        Stg_copy_position(&fx->f38, &rec->f180[2]);
+        PS1_COPY_BYTES8_VIEW(fx->f38, rec->f180[2]);
         Stage_pickup_drop_first(rec, &rec->f180);
     }
     if (rec->f03 == 0) {
+        StgMove *motion = (StgMove *)rec;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1565,8 +1564,8 @@
         *(u32 *)((u8 *)rec + 0x08) = 0; /* PS1-layout: clear the words at 0x08 and 0x0C */
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
-        Stg_copy_position(&rec->pos, &rec->f180[2]);
-        rec->f1C = (u32)(s32)rec->pos.x << 16;
-        rec->f20 = (u32)(s32)rec->pos.y << 16;
-        rec->f24 = (u32)(s32)rec->pos.z << 16;
+        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
+        motion->fix.x = (u32)(s32)rec->f180[2].vx << 16;
+        motion->fix.y = (u32)(s32)rec->f180[2].vy << 16;
+        motion->fix.z = (u32)(s32)rec->f180[2].vz << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / launch-actor-argument

Parent: launch-motion-record. Stg_launch_from_third_point 16/370, 272/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1546,5 +1546,6 @@
 /* Copy all four vector halfwords, including pad, into a stage position. */

-void Stg_launch_from_third_point(StgRec *rec) {
+void Stg_launch_from_third_point(u8 *actor) {
+    StgRec *rec = (StgRec *)actor;
     StgFx *fx = (StgFx *)func_80031618();

@@ -1557,5 +1558,4 @@
     }
     if (rec->f03 == 0) {
-        StgMove *motion = (StgMove *)rec;
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1564,9 +1564,9 @@
         *(u32 *)((u8 *)rec + 0x08) = 0; /* PS1-layout: clear the words at 0x08 and 0x0C */
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
-        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
-        motion->fix.x = (u32)(s32)rec->f180[2].vx << 16;
-        motion->fix.y = (u32)(s32)rec->f180[2].vy << 16;
-        motion->fix.z = (u32)(s32)rec->f180[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        PS1_COPY_BYTES8_VIEW(rec->pos, rec->f180[2]);
+        rec->f1C = (u32)(s32)rec->f180[2].vx << 16;
+        rec->f20 = (u32)(s32)rec->f180[2].vy << 16;
+        rec->f24 = (u32)(s32)rec->f180[2].vz << 16;
+        func_8002FEA4(actor, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / launch-motion-and-actor

Parent: launch-motion-record. Stg_launch_from_third_point 16/370, 272/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1546,5 +1546,6 @@
 /* Copy all four vector halfwords, including pad, into a stage position. */

-void Stg_launch_from_third_point(StgRec *rec) {
+void Stg_launch_from_third_point(u8 *actor) {
+    StgRec *rec = (StgRec *)actor;
     StgFx *fx = (StgFx *)func_80031618();

@@ -1568,5 +1569,5 @@
         motion->fix.y = (u32)(s32)rec->f180[2].vy << 16;
         motion->fix.z = (u32)(s32)rec->f180[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        func_8002FEA4(actor, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
~~~

## st0a/woods_boss / Stg_launch_from_third_point / launch-points-owner

Parent: launch-motion-record. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1638,5 +1638,16 @@
  * pos, sets f1C, f20 and f24 to its three halfwords shifted left by 16 and calls func_8002FEA4(rec, -0x300, -0x400, 0); otherwise it sets f08 to 2. */
 /* FUNCTIONAL: device-free form is 260 B against 260 B and 7 lines off (the tail addresses the record through a0 instead of s0; no permuter run was spent on it); covered by functest st0a_Stg_launch_from_third_point. The PS1 build is INCLUDE_ASM. */
-void Stg_launch_from_third_point(StgRec *rec) {
+typedef struct {
+    u8 f00, f01, f02, f03, f04;
+    u8 pad05[3];
+    u8 f08, f09, state, f0B, f0C, f0D, f0E, f0F;
+    u8 pad10[4];
+    StgPos pos;
+    StgPos32 fix;
+    u8 pad2C[0x154];
+    SVECTOR points[11];
+} LaunchPointActor;
+PS1_LAYOUT(LaunchPointActor, 0x1D8);
+void Stg_launch_from_third_point(LaunchPointActor *rec) {
     StgFx *fx;

@@ -1646,9 +1657,9 @@
         fx->f2 = 0x80;
         fx->f3 = 0x40;
-        PS1_COPY_BYTES8_VIEW(fx->f38, rec->f180[2]);
-        Stage_pickup_drop_first((u8 *)rec, &rec->f180);
+        PS1_COPY_BYTES8_VIEW(fx->f38, rec->points[2]);
+        Stage_pickup_drop_first((u8 *)rec, &rec->points);
     }
     if (rec->f03 == 0) {
-        StgMove *motion = (StgMove *)rec;
+
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1657,8 +1668,8 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
-        motion->fix.x = (u32)(s32)rec->f180[2].vx << 0x10;
-        motion->fix.y = (u32)(s32)rec->f180[2].vy << 0x10;
-        motion->fix.z = (u32)(s32)rec->f180[2].vz << 0x10;
+        PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
+        rec->fix.x = (u32)(s32)rec->points[2].vx << 0x10;
+        rec->fix.y = (u32)(s32)rec->points[2].vy << 0x10;
+        rec->fix.z = (u32)(s32)rec->points[2].vz << 0x10;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0a/woods_boss / Stg_launch_from_third_point / launch-points-head-address

Parent: launch-points-owner. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1672,5 +1672,5 @@
         rec->fix.y = (u32)(s32)rec->points[2].vy << 0x10;
         rec->fix.z = (u32)(s32)rec->points[2].vz << 0x10;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        func_8002FEA4(&rec->f00, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
~~~

## st0a/woods_boss / Stg_launch_from_third_point / launch-points-local-owner

Parent: launch-points-head-address. Stg_launch_from_third_point 16/370, 272/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1649,5 +1649,6 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
-void Stg_launch_from_third_point(LaunchPointActor *rec) {
+void Stg_launch_from_third_point(StgRec *actor) {
+    LaunchPointActor *rec = (LaunchPointActor *)actor;
     StgFx *fx;

~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / launch-points-owner

Parent: launch-motion-record. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1431,5 +1431,16 @@
 /* Copy all four vector halfwords, including pad, into a stage position. */

-void Stg_launch_from_third_point(StgRec *rec) {
+typedef struct {
+    u8 f00, f01, f02, f03, f04;
+    u8 pad05[3];
+    u8 f08, f09, state, f0B, f0C, f0D, f0E, f0F;
+    u8 pad10[4];
+    StgPos pos;
+    StgPos32 fix;
+    u8 pad2C[0x154];
+    SVECTOR points[11];
+} LaunchPointActor;
+PS1_LAYOUT(LaunchPointActor, 0x1D8);
+void Stg_launch_from_third_point(LaunchPointActor *rec) {
     StgFx *fx = (StgFx *)func_80031618();

@@ -1438,9 +1449,9 @@
         fx->f2 = 0x80;
         fx->f3 = 0x40;
-        PS1_COPY_BYTES8_VIEW(fx->f38, rec->f180[2]);
-        Stg_effect_bind_pos(rec, &rec->f180);
+        PS1_COPY_BYTES8_VIEW(fx->f38, rec->points[2]);
+        Stage_pickup_drop_first(rec, &rec->points);
     }
     if (rec->f03 == 0) {
-        StgMove *motion = (StgMove *)rec;
+
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1449,8 +1460,8 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
-        motion->fix.x = (u32)(s32)rec->f180[2].vx << 16;
-        motion->fix.y = (u32)(s32)rec->f180[2].vy << 16;
-        motion->fix.z = (u32)(s32)rec->f180[2].vz << 16;
+        PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
+        rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
+        rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
+        rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / launch-points-head-address

Parent: launch-points-owner. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1464,5 +1464,5 @@
         rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
         rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        func_8002FEA4(&rec->f00, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / launch-points-local-owner

Parent: launch-points-head-address. Stg_launch_from_third_point 16/370, 272/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1442,5 +1442,6 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
-void Stg_launch_from_third_point(LaunchPointActor *rec) {
+void Stg_launch_from_third_point(StgRec *actor) {
+    LaunchPointActor *rec = (LaunchPointActor *)actor;
     StgFx *fx = (StgFx *)func_80031618();

~~~

## st10/text_8010558C / Stg_launch_from_third_point / launch-points-owner

Parent: launch-motion-record. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1586,5 +1586,16 @@
 /* Copy all four vector halfwords, including pad, into a stage position. */

-void Stg_launch_from_third_point(StgRec *rec) {
+typedef struct {
+    u8 f00, f01, f02, f03, f04;
+    u8 pad05[3];
+    u8 f08, f09, state, f0B, f0C, f0D, f0E, f0F;
+    u8 pad10[4];
+    StgPos pos;
+    StgPos32 fix;
+    u8 pad2C[0x154];
+    SVECTOR points[11];
+} LaunchPointActor;
+PS1_LAYOUT(LaunchPointActor, 0x1D8);
+void Stg_launch_from_third_point(LaunchPointActor *rec) {
     StgFx *fx = (StgFx *)func_80031618();

@@ -1593,9 +1604,9 @@
         fx->f2 = 0x80;
         fx->f3 = 0x40;
-        PS1_COPY_BYTES8_VIEW(fx->f38, rec->f180[2]);
-        Stg_effect_bind_pos(rec, &rec->f180);
+        PS1_COPY_BYTES8_VIEW(fx->f38, rec->points[2]);
+        Stage_pickup_drop_first(rec, &rec->points);
     }
     if (rec->f03 == 0) {
-        StgMove *motion = (StgMove *)rec;
+
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1604,8 +1615,8 @@
         PS1_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
-        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
-        motion->fix.x = (u32)(s32)rec->f180[2].vx << 16;
-        motion->fix.y = (u32)(s32)rec->f180[2].vy << 16;
-        motion->fix.z = (u32)(s32)rec->f180[2].vz << 16;
+        PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
+        rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
+        rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
+        rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st10/text_8010558C / Stg_launch_from_third_point / launch-points-head-address

Parent: launch-points-owner. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1619,5 +1619,5 @@
         rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
         rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        func_8002FEA4(&rec->f00, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
~~~

## st10/text_8010558C / Stg_launch_from_third_point / launch-points-local-owner

Parent: launch-points-head-address. Stg_launch_from_third_point 16/370, 272/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1597,5 +1597,6 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
-void Stg_launch_from_third_point(LaunchPointActor *rec) {
+void Stg_launch_from_third_point(StgRec *actor) {
+    LaunchPointActor *rec = (LaunchPointActor *)actor;
     StgFx *fx = (StgFx *)func_80031618();

~~~

## st11/text_801041A4 / Stg_launch_from_third_point / launch-points-owner

Parent: launch-motion-record. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1546,5 +1546,16 @@
 /* Copy all four vector halfwords, including pad, into a stage position. */

-void Stg_launch_from_third_point(StgRec *rec) {
+typedef struct {
+    u8 f00, f01, f02, f03, f04;
+    u8 pad05[3];
+    u8 f08, f09, state, f0B, f0C, f0D, f0E, f0F;
+    u8 pad10[4];
+    StgPos pos;
+    StgPos32 fix;
+    u8 pad2C[0x154];
+    SVECTOR points[11];
+} LaunchPointActor;
+PS1_LAYOUT(LaunchPointActor, 0x1D8);
+void Stg_launch_from_third_point(LaunchPointActor *rec) {
     StgFx *fx = (StgFx *)func_80031618();

@@ -1553,9 +1564,9 @@
         fx->f2 = 0x80;
         fx->f3 = 0x40;
-        PS1_COPY_BYTES8_VIEW(fx->f38, rec->f180[2]);
-        Stage_pickup_drop_first(rec, &rec->f180);
+        PS1_COPY_BYTES8_VIEW(fx->f38, rec->points[2]);
+        Stage_pickup_drop_first(rec, &rec->points);
     }
     if (rec->f03 == 0) {
-        StgMove *motion = (StgMove *)rec;
+
         rec->f00 = 1;
         rec->f02 = 0;
@@ -1564,8 +1575,8 @@
         *(u32 *)((u8 *)rec + 0x08) = 0; /* PS1-layout: clear the words at 0x08 and 0x0C */
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
-        PS1_COPY_BYTES8_VIEW(motion->pos, rec->f180[2]);
-        motion->fix.x = (u32)(s32)rec->f180[2].vx << 16;
-        motion->fix.y = (u32)(s32)rec->f180[2].vy << 16;
-        motion->fix.z = (u32)(s32)rec->f180[2].vz << 16;
+        PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
+        rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
+        rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
+        rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / launch-points-head-address

Parent: launch-points-owner. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1579,5 +1579,5 @@
         rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
         rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        func_8002FEA4(&rec->f00, -0x300, -0x400, 0);
     } else {
         rec->f08 = 2;
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / launch-points-local-owner

Parent: launch-points-head-address. Stg_launch_from_third_point 16/370, 272/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1557,5 +1557,6 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
-void Stg_launch_from_third_point(LaunchPointActor *rec) {
+void Stg_launch_from_third_point(StgRec *actor) {
+    LaunchPointActor *rec = (LaunchPointActor *)actor;
     StgFx *fx = (StgFx *)func_80031618();

~~~

## st09/ground_objects / Stg_interactive_object_state / sibling-price-scale

Parent: BASE. Stg_interactive_object_state 41/1520, 1040/1080 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -164,5 +164,5 @@
                 s32 n = ((v & 0x7F) << 8) | rec->f0E;

-                Moji_start_row_message(2, 1, n, 0);
+                Moji_start_row_message(2, 1, (n * 10) / 10, 0);
                 func_8001DA8C((s8)rec->f0C + 0x400);
             } else if ((s8)rec->f0E == -1) {
~~~

## st09/ground_objects / Stg_interactive_object_state / unsigned-price-scale

Parent: BASE. Stg_interactive_object_state 41/1520, 1040/1080 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -164,5 +164,5 @@
                 s32 n = ((v & 0x7F) << 8) | rec->f0E;

-                Moji_start_row_message(2, 1, n, 0);
+                Moji_start_row_message(2, 1, (n * 10u) / 10u, 0);
                 func_8001DA8C((s8)rec->f0C + 0x400);
             } else if ((s8)rec->f0E == -1) {
~~~

## st09/ground_objects / Stg_interactive_object_state / item-price-units

Parent: BASE. Stg_interactive_object_state 1/200, 1080/1080 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -162,7 +162,7 @@
                 func_80063BC8(PS1_A(&rec->pos), 2, 0, 0);
             } else if (v & 0x80) {
-                s32 n = ((v & 0x7F) << 8) | rec->f0E;
-
-                Moji_start_row_message(2, 1, n, 0);
+                s32 price = ((v & 0x7F) << 8) * 10 + rec->f0E * 10;
+
+                Moji_start_row_message(2, 1, price / 10, 0);
                 func_8001DA8C((s8)rec->f0C + 0x400);
             } else if ((s8)rec->f0E == -1) {
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / sample-both-sides

Parent: ordered-coordinate-loads. Stg_lake_trigger_row_reached 10/165, 320/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1042,6 +1042,7 @@
         hit = *playerX > row->x;
     } else {
-        s32 player_x = *playerX;
-        hit = player_x < row->x;
+        s32 player_coord = *playerX;
+        s32 boundary = row->x;
+        hit = player_coord < boundary;
     }
     if (!hit) goto done;
@@ -1050,6 +1051,7 @@
 above:
     {
-        s32 player_z = D_800B51C8[0];
-        hit = player_z < row->z;
+        s32 player_coord = D_800B51C8[0];
+        s32 boundary = row->z;
+        hit = player_coord < boundary;
     }
 test_z:
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / reject-x-at-boundary

Parent: BASE. Stg_lake_trigger_row_reached 5/225, 316/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1039,6 +1039,9 @@
         goto test_z;
     }
-    hit = row->kind == 0 ? *playerX > row->x : row->x > *playerX;
-    if (!hit) goto done;
+    if (row->kind == 0) {
+        if (*playerX <= row->x) goto done;
+    } else {
+        if (*playerX >= row->x) goto done;
+    }
     if (row->direction == 3) goto below;
     if (row->direction != 5) goto found;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / reject-x-sample-z

Parent: reject-x-at-boundary. Stg_lake_trigger_row_reached 7/145, 320/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1047,5 +1047,9 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    {
+        s32 player_coord = D_800B51C8[0];
+        s32 boundary = row->z;
+        hit = player_coord < boundary;
+    }
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / reject-upper-boundary

Parent: reject-x-at-boundary. Stg_lake_trigger_row_reached 8/515, 336/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1047,5 +1047,6 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    if (D_800B51C8[0] >= row->z) goto done;
+    goto found;
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / upper-player-pointer

Parent: reject-x-at-boundary. Stg_lake_trigger_row_reached 7/145, 320/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1025,4 +1025,5 @@
     s32 hit;
     s16 *playerX;
+    s16 *playerZ;

     switch (table_index) {
@@ -1047,5 +1048,6 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    playerZ = D_800B51C8;
+    hit = *playerZ < row->z;
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / accept-upper-boundary

Parent: reject-x-at-boundary. Stg_lake_trigger_row_reached 8/515, 336/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1047,5 +1047,6 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    if (D_800B51C8[0] < row->z) goto found;
+    goto done;
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / sample-player-z-at-directions

Parent: reject-x-at-boundary. Stg_lake_trigger_row_reached 19/775, 312/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1024,4 +1024,5 @@
     s32 ready = 0;
     s32 hit;
+    s32 z;
     s16 *playerX;

@@ -1033,8 +1034,9 @@
     if (row->kind == 0xFF) return 0;
     playerX = D_800B51C4;
+    z = D_800B51C8[0];
     if (row->kind == 1) {
         if (row->direction != 3) goto above;
     below:
-        hit = D_800B51C8[0] > row->z;
+        hit = z > row->z;
         goto test_z;
     }
@@ -1047,5 +1049,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    hit = row->z > z;
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / sample-row-z-at-directions

Parent: sample-player-z-at-directions. Stg_lake_trigger_row_reached 14/475, 316/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1034,9 +1034,9 @@
     if (row->kind == 0xFF) return 0;
     playerX = D_800B51C4;
-    z = D_800B51C8[0];
+    z = row->z;
     if (row->kind == 1) {
         if (row->direction != 3) goto above;
     below:
-        hit = z > row->z;
+        hit = D_800B51C8[0] > z;
         goto test_z;
     }
@@ -1049,5 +1049,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > z;
+    hit = z > D_800B51C8[0];
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / sample-player-z-per-kind

Parent: sample-player-z-at-directions. Stg_lake_trigger_row_reached 18/1020, 312/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1034,6 +1034,6 @@
     if (row->kind == 0xFF) return 0;
     playerX = D_800B51C4;
-    z = D_800B51C8[0];
     if (row->kind == 1) {
+        z = D_800B51C8[0];
         if (row->direction != 3) goto above;
     below:
@@ -1046,4 +1046,5 @@
         if (*playerX >= row->x) goto done;
     }
+    z = D_800B51C8[0];
     if (row->direction == 3) goto below;
     if (row->direction != 5) goto found;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / upper-signed-distance

Parent: reject-x-at-boundary. Stg_lake_trigger_row_reached 8/435, 324/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1047,5 +1047,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    hit = (D_800B51C8[0] - row->z) < 0;
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / upper-reverse-comparison

Parent: reject-x-at-boundary. Stg_lake_trigger_row_reached 7/145, 320/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1047,5 +1047,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    hit = D_800B51C8[0] < row->z;
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / upper-complement-distance

Parent: reject-x-at-boundary. Stg_lake_trigger_row_reached 10/355, 324/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1047,5 +1047,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    hit = (row->z - D_800B51C8[0]) > 0;
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / upper-helper-player-first

Parent: reject-x-at-boundary. Stg_lake_trigger_row_reached 7/145, 320/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1020,4 +1020,8 @@
 typedef struct { u8 kind, direction; s16 x, z; } StgTriggerRow;
 STATIC_ASSERT(sizeof(StgTriggerRow)==6, stgtriggerrow_size);
+static inline s32 Lake_below_edge(s32 player, s32 edge) {
+    return player < edge;
+}
+
 s32 Stg_lake_trigger_row_reached(StgRec *rec, s32 table_index) {
     StgTriggerRow *row;
@@ -1047,5 +1051,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    hit = Lake_below_edge(D_800B51C8[0], row->z);
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / upper-helper-edge-first

Parent: upper-helper-player-first. Stg_lake_trigger_row_reached 5/225, 316/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1020,5 +1020,5 @@
 typedef struct { u8 kind, direction; s16 x, z; } StgTriggerRow;
 STATIC_ASSERT(sizeof(StgTriggerRow)==6, stgtriggerrow_size);
-static inline s32 Lake_below_edge(s32 player, s32 edge) {
+static inline s32 Lake_below_edge(s32 edge, s32 player) {
     return player < edge;
 }
@@ -1051,5 +1051,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = Lake_below_edge(D_800B51C8[0], row->z);
+    hit = Lake_below_edge(row->z, D_800B51C8[0]);
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / upper-helper-row

Parent: reject-x-at-boundary. Stg_lake_trigger_row_reached 7/145, 320/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1020,4 +1020,8 @@
 typedef struct { u8 kind, direction; s16 x, z; } StgTriggerRow;
 STATIC_ASSERT(sizeof(StgTriggerRow)==6, stgtriggerrow_size);
+static inline s32 Lake_below_edge(s32 player, const StgTriggerRow *row) {
+    return player < row->z;
+}
+
 s32 Stg_lake_trigger_row_reached(StgRec *rec, s32 table_index) {
     StgTriggerRow *row;
@@ -1047,5 +1051,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    hit = Lake_below_edge(D_800B51C8[0], row);
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / upper-helper-player-address

Parent: reject-x-at-boundary. Stg_lake_trigger_row_reached 5/225, 316/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1020,4 +1020,8 @@
 typedef struct { u8 kind, direction; s16 x, z; } StgTriggerRow;
 STATIC_ASSERT(sizeof(StgTriggerRow)==6, stgtriggerrow_size);
+static inline s32 Lake_below_edge(const s16 *player, s32 edge) {
+    return *player < edge;
+}
+
 s32 Stg_lake_trigger_row_reached(StgRec *rec, s32 table_index) {
     StgTriggerRow *row;
@@ -1047,5 +1051,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    hit = Lake_below_edge(D_800B51C8, row->z);
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / declared-trigger-tables

Parent: reject-x-at-boundary. Stg_lake_trigger_row_reached 5/225, 316/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1012,5 +1012,6 @@
 }

-extern u8 D_8011C190[], D_8011C1E4[], D_8011C1F0[];
+typedef struct { u8 kind, direction; s16 x, z; } StgTriggerRow;
+extern StgTriggerRow D_8011C190[], D_8011C1E4[], D_8011C1F0[];

 /* Whether the player has reached the trigger row of record `rec` (row f0C of 6 bytes in D_8011C190 for mode 0, D_8011C1E4 for mode 1,
@@ -1018,5 +1019,5 @@
  * (3: z below the row's, 5 or kind 1: z above, other: none), halfwords +2 (x) and +4 (z). The player's x and z are D_800B51C4/C8.
  * FUNCTIONAL, functest st0b_Stg_lake_trigger_row_reached: 6 lines off: two comparison load orders remain. */
-typedef struct { u8 kind, direction; s16 x, z; } StgTriggerRow;
+
 STATIC_ASSERT(sizeof(StgTriggerRow)==6, stgtriggerrow_size);
 s32 Stg_lake_trigger_row_reached(StgRec *rec, s32 table_index) {
@@ -1027,7 +1028,7 @@

     switch (table_index) {
-    case 0: row = (StgTriggerRow *)D_8011C190 + rec->f0C; break;
-    case 1: row = (StgTriggerRow *)D_8011C1E4 + rec->f0C; break;
-    default: row = (StgTriggerRow *)D_8011C1F0 + rec->f0C; break;
+    case 0: row = D_8011C190 + rec->f0C; break;
+    case 1: row = D_8011C1E4 + rec->f0C; break;
+    default: row = D_8011C1F0 + rec->f0C; break;
     }
     if (row->kind == 0xFF) return 0;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / declared-tables-per-kind-upper

Parent: declared-trigger-tables. Stg_lake_trigger_row_reached 15/950, 336/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1035,5 +1035,8 @@
     playerX = D_800B51C4;
     if (row->kind == 1) {
-        if (row->direction != 3) goto above;
+        if (row->direction != 3) {
+            hit = D_800B51C8[0] < row->z;
+            goto test_z;
+        }
     below:
         hit = D_800B51C8[0] > row->z;
@@ -1047,5 +1050,4 @@
     if (row->direction == 3) goto below;
     if (row->direction != 5) goto found;
-above:
     hit = row->z > D_800B51C8[0];
 test_z:
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / declared-tables-common-z

Parent: declared-trigger-tables. Stg_lake_trigger_row_reached 20/1375, 332/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1036,7 +1036,5 @@
     if (row->kind == 1) {
         if (row->direction != 3) goto above;
-    below:
-        hit = D_800B51C8[0] > row->z;
-        goto test_z;
+            goto below;
     }
     if (row->kind == 0) {
@@ -1047,4 +1045,8 @@
     if (row->direction == 3) goto below;
     if (row->direction != 5) goto found;
+    goto above;
+below:
+    hit = D_800B51C8[0] > row->z;
+    goto test_z;
 above:
     hit = row->z > D_800B51C8[0];
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / return-upper-test

Parent: declared-trigger-tables. Stg_lake_trigger_row_reached 10/410, 320/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1048,5 +1048,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    return D_800B51C8[0] < row->z;
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / return-shared-z-result

Parent: declared-trigger-tables. Stg_lake_trigger_row_reached 14/610, 308/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1050,5 +1050,5 @@
     hit = row->z > D_800B51C8[0];
 test_z:
-    if (!hit) goto done;
+    return hit;
 found:
     ready = 1;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / return-ready-after-z

Parent: return-shared-z-result. Stg_lake_trigger_row_reached 10/350, 308/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1050,5 +1050,6 @@
     hit = row->z > D_800B51C8[0];
 test_z:
-    return hit;
+    ready = hit;
+    goto done;
 found:
     ready = 1;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / assign-upper-hit-only

Parent: declared-trigger-tables. Stg_lake_trigger_row_reached 5/225, 316/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1048,5 +1048,6 @@
     if (row->direction != 5) goto found;
 above:
-    hit = row->z > D_800B51C8[0];
+    if (row->z > D_800B51C8[0]) ready = 1;
+    goto done;
 test_z:
     if (!hit) goto done;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / call-site-vector-values

Parent: role-specific-position. Stg_jump_toward_player_step 61/1309, 812/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1704,6 +1704,4 @@
 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
-    SVECTOR *selfpos;
     StgFx *effect;
     u16 rot;
@@ -1715,11 +1713,9 @@
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        D_8011E9A8 = PS1_RAM_REF(StgPos32, *(StgPos32 *)D_800B51CC); /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
-        selfpos = (SVECTOR *)&rec->pos;
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, selfpos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(pl->pos), PS1_STGPOS_VECTOR_ARG(rec->pos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
@@ -1727,5 +1723,5 @@
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec(selfpos, plpos);
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(pl->pos));
         rec->f44 = (pl->pos.x - rec->pos.x) / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / call-site-rotation-member

Parent: call-site-vector-values. Stg_jump_toward_player_step 61/1309, 812/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1717,5 +1717,5 @@
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(pl->pos), PS1_STGPOS_VECTOR_ARG(rec->pos));
+        pl->rot.y = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(pl->pos), PS1_STGPOS_VECTOR_ARG(rec->pos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / inline-both-bearings

Parent: call-site-rotation-member. Stg_jump_toward_player_step 61/1309, 812/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1702,4 +1702,8 @@
 extern s16 D_800B5206[];

+static inline s32 St09_jump_bearing(StgPos *from, StgPos *to) {
+    return Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*from), PS1_STGPOS_VECTOR_ARG(*to));
+}
+
 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
@@ -1717,5 +1721,5 @@
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        pl->rot.y = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(pl->pos), PS1_STGPOS_VECTOR_ARG(rec->pos));
+        PS1_RAM_REF(s16, D_800B5206[0]) = St09_jump_bearing(&pl->pos, &rec->pos);
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
@@ -1723,5 +1727,5 @@
             func_8002FEA4((u8 *)pl, 0, 0, -0x800);
         }
-        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(pl->pos));
+        rec->f56 = St09_jump_bearing(&rec->pos, &pl->pos);
         rec->f44 = (pl->pos.x - rec->pos.x) / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / inline-rotation-member

Parent: inline-both-bearings. Stg_jump_toward_player_step 61/1309, 812/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1721,5 +1721,5 @@
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = St09_jump_bearing(&pl->pos, &rec->pos);
+        pl->rot.y = St09_jump_bearing(&pl->pos, &rec->pos);
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / coordinate-through-actor

Parent: player-fix-snapshot. Stg_jump_toward_player_step 2/20, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1704,5 +1704,6 @@
 void Stg_jump_toward_player_step(StgRec *rec) {
     StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
-    SVECTOR *plpos;
+    StgPos *plpos;
+    StgPos *actorpos;
     StgFx *mypos;
     u16 rot;
@@ -1714,11 +1715,11 @@
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14); /* PS1-layout: pos and the words after it */
+        actorpos = &rec->pos;
         D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
-        plpos = (SVECTOR *)&pl->pos;
+        plpos = &pl->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
             func_8002FEA4((u8 *)pl, 0, 0, 0x800);
@@ -1726,7 +1727,7 @@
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
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / coordinate-through-player

Parent: coordinate-through-actor. Stg_jump_toward_player_step 37/241, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1728,7 +1728,7 @@
         }
         rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
-        rec->f44 = (pl->pos.x - actorpos->x) / 32;
-        rec->f48 = (pl->pos.z - actorpos->z) / 32;
-        pl->pos = D_8011E9A0;
+        rec->f44 = (plpos->x - rec->pos.x) / 32;
+        rec->f48 = (plpos->z - rec->pos.z) / 32;
+        *plpos = D_8011E9A0;
         pl->fix = D_8011E9A8;
         pl->rot.y = rot;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / coordinate-through-actor-player

Parent: coordinate-through-player. Stg_jump_toward_player_step 36/246, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1728,6 +1728,6 @@
         }
         rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
-        rec->f44 = (plpos->x - rec->pos.x) / 32;
-        rec->f48 = (plpos->z - rec->pos.z) / 32;
+        rec->f44 = (plpos->x - actorpos->x) / 32;
+        rec->f48 = (plpos->z - actorpos->z) / 32;
         *plpos = D_8011E9A0;
         pl->fix = D_8011E9A8;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / x-coordinate

Parent: coordinate-through-actor. Stg_jump_toward_player_step 1/10, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1729,5 +1729,5 @@
         rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
         rec->f44 = (pl->pos.x - actorpos->x) / 32;
-        rec->f48 = (pl->pos.z - actorpos->z) / 32;
+        rec->f48 = (pl->pos.z - rec->pos.z) / 32;
         pl->pos = D_8011E9A0;
         pl->fix = D_8011E9A8;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / z-coordinate

Parent: coordinate-through-actor. Stg_jump_toward_player_step 36/206, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1728,5 +1728,5 @@
         }
         rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
-        rec->f44 = (pl->pos.x - actorpos->x) / 32;
+        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
         rec->f48 = (pl->pos.z - actorpos->z) / 32;
         pl->pos = D_8011E9A0;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / player-then-actor

Parent: x-coordinate. Stg_jump_toward_player_step 35/196, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1715,7 +1715,7 @@
         rec->state = 1;
         D_8011E9A0 = pl->pos;
-        actorpos = &rec->pos;
         D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
         plpos = &pl->pos;
+        actorpos = &rec->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
@@ -1728,5 +1728,5 @@
         }
         rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*actorpos), PS1_STGPOS_VECTOR_ARG(*plpos));
-        rec->f44 = (pl->pos.x - actorpos->x) / 32;
+        rec->f44 = (pl->pos.x - rec->pos.x) / 32;
         rec->f48 = (pl->pos.z - rec->pos.z) / 32;
         pl->pos = D_8011E9A0;
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / actor-on-first-bearing

Parent: player-then-actor. Stg_jump_toward_player_step 35/196, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1717,8 +1717,8 @@
         D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
         plpos = &pl->pos;
-        actorpos = &rec->pos;
         rot = pl->rot.y;
         rec->f54 = 0;
         rec->f58 = 0xC00;
+        actorpos = &rec->pos;
         PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(*plpos), PS1_STGPOS_VECTOR_ARG(*actorpos));
         if (rec->f0E & 0x40) {
~~~

## st09/slam_and_throwables / Stg_jump_toward_player_step / positions-before-snapshots

Parent: player-then-actor. Stg_jump_toward_player_step 35/196, 836/836 B.

~~~diff
--- src/ovl/st09/slam_and_throwables.c
+++ src/ovl/st09/slam_and_throwables.c
@@ -1714,8 +1714,8 @@
     case 0:
         rec->state = 1;
-        D_8011E9A0 = pl->pos;
-        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
         plpos = &pl->pos;
         actorpos = &rec->pos;
+        D_8011E9A0 = *plpos;
+        D_8011E9A8 = pl->fix; /* PS1-layout: Player_work + 0x1C */
         rot = pl->rot.y;
         rec->f54 = 0;
~~~

## st08/near_actors / Stg_update_bouncing_actor / move-position-member

Parent: embedded-hit-record. Stg_update_bouncing_actor 7/330, 416/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2087,12 +2087,12 @@
     motion->fix2 = motion->fix;
     motion->rot2 = motion->rot;
-    rec->pos.x = rec->pos.x + rec->f44;
-    rec->pos.y = rec->pos.y + rec->f46;
-    rec->pos.z = rec->pos.z + rec->f48;
-    motion->fix.x = (u32)(s32)rec->pos.x << 16;
-    motion->fix.y = (u32)(s32)rec->pos.y << 16;
-    motion->fix.z = (u32)(s32)rec->pos.z << 16;
-    if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) { /* PS1-layout */
-        func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
+    motion->pos.x = motion->pos.x + rec->f44;
+    motion->pos.y = motion->pos.y + rec->f46;
+    motion->pos.z = motion->pos.z + rec->f48;
+    motion->fix.x = (u32)(s32)motion->pos.x << 16;
+    motion->fix.y = (u32)(s32)motion->pos.y << 16;
+    motion->fix.z = (u32)(s32)motion->pos.z << 16;
+    if (motion->pos.z >= 0x400 || (hit->hits & 0x04000000)) { /* PS1-layout */
+        func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, &motion->pos); /* PS1-layout */
         if (rec->f44 < 0) {
             rec->f44 = -0x50;
~~~

## st08/near_actors / Stg_update_bouncing_actor / position-pointer-motion

Parent: embedded-hit-record. Stg_update_bouncing_actor 7/330, 416/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2084,15 +2084,16 @@
     struct BounceHitRecord *owner = (struct BounceHitRecord *)rec;
     StgSubHit *hit = &owner->hit; /* PS1-layout */
+    StgPos *position = &rec->pos;
     motion->pos2 = motion->pos;
     motion->fix2 = motion->fix;
     motion->rot2 = motion->rot;
-    rec->pos.x = rec->pos.x + rec->f44;
-    rec->pos.y = rec->pos.y + rec->f46;
-    rec->pos.z = rec->pos.z + rec->f48;
-    motion->fix.x = (u32)(s32)rec->pos.x << 16;
-    motion->fix.y = (u32)(s32)rec->pos.y << 16;
-    motion->fix.z = (u32)(s32)rec->pos.z << 16;
-    if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) { /* PS1-layout */
-        func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
+    position->x = position->x + rec->f44;
+    position->y = position->y + rec->f46;
+    position->z = position->z + rec->f48;
+    motion->fix.x = (u32)(s32)position->x << 16;
+    motion->fix.y = (u32)(s32)position->y << 16;
+    motion->fix.z = (u32)(s32)position->z << 16;
+    if (position->z >= 0x400 || (hit->hits & 0x04000000)) { /* PS1-layout */
+        func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, position); /* PS1-layout */
         if (rec->f44 < 0) {
             rec->f44 = -0x50;
~~~

## st08/near_actors / Stg_update_bouncing_actor / position-pointer-step

Parent: position-pointer-motion. Stg_update_bouncing_actor 7/330, 416/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2091,8 +2091,8 @@
     position->y = position->y + rec->f46;
     position->z = position->z + rec->f48;
-    motion->fix.x = (u32)(s32)position->x << 16;
-    motion->fix.y = (u32)(s32)position->y << 16;
-    motion->fix.z = (u32)(s32)position->z << 16;
-    if (position->z >= 0x400 || (hit->hits & 0x04000000)) { /* PS1-layout */
+    motion->fix.x = (u32)(s32)rec->pos.x << 16;
+    motion->fix.y = (u32)(s32)rec->pos.y << 16;
+    motion->fix.z = (u32)(s32)rec->pos.z << 16;
+    if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) { /* PS1-layout */
         func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, position); /* PS1-layout */
         if (rec->f44 < 0) {
~~~

## st08/near_actors / Stg_update_bouncing_actor / hit-owner-after-snapshot

Parent: embedded-hit-record. Stg_update_bouncing_actor 7/330, 416/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2083,8 +2083,9 @@
     struct BounceHitRecord { u8 prefix[0x348]; StgSubHit hit; };
     struct BounceHitRecord *owner = (struct BounceHitRecord *)rec;
-    StgSubHit *hit = &owner->hit; /* PS1-layout */
+    StgSubHit *hit; /* PS1-layout */
     motion->pos2 = motion->pos;
     motion->fix2 = motion->fix;
     motion->rot2 = motion->rot;
+    hit = &owner->hit;
     rec->pos.x = rec->pos.x + rec->f44;
     rec->pos.y = rec->pos.y + rec->f46;
@@ -2093,6 +2094,6 @@
     motion->fix.y = (u32)(s32)rec->pos.y << 16;
     motion->fix.z = (u32)(s32)rec->pos.z << 16;
-    if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) { /* PS1-layout */
-        func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
+    if (rec->pos.z >= 0x400 || (owner->hit.hits & 0x04000000)) { /* PS1-layout */
+        func_8001A050((owner->hit.hits & 0x04000000) ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
         if (rec->f44 < 0) {
             rec->f44 = -0x50;
~~~

## st08/near_actors / Stg_update_bouncing_actor / inline-bounce-contact

Parent: embedded-hit-record. Stg_update_bouncing_actor 7/330, 416/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2079,4 +2079,20 @@
  * tail address would restore the omitted instruction but is a D7 device.
  * The independent fixture covers engine-call effects and signed boundaries. */
+static inline void St08_apply_contact(StgSubHit *hit, StgRec *rec) {
+    if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) { /* PS1-layout */
+        func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
+        if (rec->f44 < 0) {
+            rec->f44 = -0x50;
+        } else {
+            rec->f44 = 0x50;
+        }
+        rec->f48 = 0;
+        rec->f46 = -0x3C;
+        rec->f09 += 1;
+    } else {
+        St08_add_actor_near_entry_raised(rec, hit); /* PS1-layout */
+    }
+}
+
 void Stg_update_bouncing_actor(StgRec *rec) {
     StgMove *motion = (StgMove *)rec;
@@ -2093,17 +2109,5 @@
     motion->fix.y = (u32)(s32)rec->pos.y << 16;
     motion->fix.z = (u32)(s32)rec->pos.z << 16;
-    if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) { /* PS1-layout */
-        func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
-        if (rec->f44 < 0) {
-            rec->f44 = -0x50;
-        } else {
-            rec->f44 = 0x50;
-        }
-        rec->f48 = 0;
-        rec->f46 = -0x3C;
-        rec->f09 += 1;
-    } else {
-        St08_add_actor_near_entry_raised(rec, hit); /* PS1-layout */
-    }
+    St08_apply_contact(hit, rec);
     rec->f58 = rec->f58 + 0x400;
     Actor_anim_step_pose(rec);
~~~

## st08/near_actors / Stg_update_bouncing_actor / choose-sound-at-contact

Parent: embedded-hit-record. Stg_update_bouncing_actor 7/330, 416/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2093,6 +2093,8 @@
     motion->fix.y = (u32)(s32)rec->pos.y << 16;
     motion->fix.z = (u32)(s32)rec->pos.z << 16;
-    if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) { /* PS1-layout */
-        func_8001A050((hit->hits & 0x04000000) ? 0x162 : 0x161, &rec->pos); /* PS1-layout */
+    if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) {
+        s32 sound = 0x161;
+        if (hit->hits & 0x04000000) sound = 0x162;
+        func_8001A050(sound, &rec->pos);
         if (rec->f44 < 0) {
             rec->f44 = -0x50;
~~~

## st08/near_actors / Stg_update_bouncing_actor / choose-contact-path

Parent: choose-sound-at-contact. Stg_update_bouncing_actor 22/1590, 412/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2093,7 +2093,10 @@
     motion->fix.y = (u32)(s32)rec->pos.y << 16;
     motion->fix.z = (u32)(s32)rec->pos.z << 16;
-    if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) {
-        s32 sound = 0x161;
+    {
+        s32 sound;
         if (hit->hits & 0x04000000) sound = 0x162;
+        else if (rec->pos.z >= 0x400) sound = 0x161;
+        else sound = 0;
+        if (sound) {
         func_8001A050(sound, &rec->pos);
         if (rec->f44 < 0) {
@@ -2107,4 +2110,5 @@
     } else {
         St08_add_actor_near_entry_raised(rec, hit); /* PS1-layout */
+    }
     }
     rec->f58 = rec->f58 + 0x400;
~~~

## st08/near_actors / Stg_update_bouncing_actor / split-contact-sounds

Parent: choose-sound-at-contact. Stg_update_bouncing_actor 0/0, 420/420 B.

~~~diff
--- src/ovl/st08/near_actors.c
+++ src/ovl/st08/near_actors.c
@@ -2094,7 +2094,6 @@
     motion->fix.z = (u32)(s32)rec->pos.z << 16;
     if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) {
-        s32 sound = 0x161;
-        if (hit->hits & 0x04000000) sound = 0x162;
-        func_8001A050(sound, &rec->pos);
+        if (hit->hits & 0x04000000) func_8001A050(0x162, &rec->pos);
+        else func_8001A050(0x161, &rec->pos);
         if (rec->f44 < 0) {
             rec->f44 = -0x50;
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / switch-mode-default

Parent: next-mode-expression. Stg_update_multi_part_actor 2/10, 2076/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2185,5 +2185,8 @@
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        actor->f09 = actor->f09 == 0 ? 2 : 0;
+        switch (actor->f09) {
+        case 0: actor->f09 = 2; break;
+        default: actor->f09 = 0; break;
+        }
         PS1_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
         tail->flags &= ~1;
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / toggle-mode-helper

Parent: next-mode-expression. Stg_update_multi_part_actor 2/10, 2076/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2138,4 +2138,9 @@
 } StgMultipartActor;
 PS1_LAYOUT(StgMultipartActor, 0x464);
+static inline void St0b_toggle_multipart_mode(StgMultipartActor *actor) {
+    if (actor->f09 == 0) actor->f09 = 2;
+        else actor->f09 = 0;
+}
+
 void Stg_update_multi_part_actor(StgRec *obj) {
     StgMultipartActor *actor = (StgMultipartActor *)obj;
@@ -2185,5 +2190,5 @@
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        actor->f09 = actor->f09 == 0 ? 2 : 0;
+        St0b_toggle_multipart_mode(actor);
         PS1_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
         tail->flags &= ~1;
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / toggle-mode-by-address

Parent: next-mode-expression. Stg_update_multi_part_actor 2/10, 2076/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2138,4 +2138,9 @@
 } StgMultipartActor;
 PS1_LAYOUT(StgMultipartActor, 0x464);
+static inline void St0b_toggle_multipart_mode(u8 *mode) {
+    if (*mode == 0) *mode = 2;
+    else *mode = 0;
+}
+
 void Stg_update_multi_part_actor(StgRec *obj) {
     StgMultipartActor *actor = (StgMultipartActor *)obj;
@@ -2185,5 +2190,5 @@
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        actor->f09 = actor->f09 == 0 ? 2 : 0;
+        St0b_toggle_multipart_mode(&actor->f09);
         PS1_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
         tail->flags &= ~1;
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / state-from-flag

Parent: local-mode-branch. Stg_update_multi_part_actor 5/220, 2076/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2186,7 +2186,7 @@
     if (tail->flags & 1) {
         u32 mode = actor->f09;
-        if (!mode) mode = 2;
-        else mode = 0;
-        actor->f09 = mode;
+        u32 active = 2;
+        if (mode) actor->f09 = 0;
+        else actor->f09 = active;
         PS1_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
         tail->flags &= ~1;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / upper-player-owner

Parent: upper-reverse-comparison. Stg_lake_trigger_row_reached 5/225, 316/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1047,5 +1047,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = D_800B51C8[0] < row->z;
+    hit = row->z > ((PL_WORK *)D_800B51B0)->pos.z;
 test_z:
     if (!hit) goto done;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / both-z-player-owner

Parent: upper-player-owner. Stg_lake_trigger_row_reached 5/225, 316/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1036,5 +1036,5 @@
         if (row->direction != 3) goto above;
     below:
-        hit = D_800B51C8[0] > row->z;
+        hit = ((PL_WORK *)D_800B51B0)->pos.z > row->z;
         goto test_z;
     }
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / xz-player-owner

Parent: both-z-player-owner. Stg_lake_trigger_row_reached 5/225, 316/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1032,5 +1032,5 @@
     }
     if (row->kind == 0xFF) return 0;
-    playerX = D_800B51C4;
+    playerX = &((PL_WORK *)D_800B51B0)->pos.x;
     if (row->kind == 1) {
         if (row->direction != 3) goto above;
~~~

## st0b/lake_encounter / Stg_lake_trigger_row_reached / only-x-player-owner

Parent: upper-reverse-comparison. Stg_lake_trigger_row_reached 5/225, 316/316 B.

~~~diff
--- src/ovl/st0b/lake_encounter.c
+++ src/ovl/st0b/lake_encounter.c
@@ -1032,5 +1032,5 @@
     }
     if (row->kind == 0xFF) return 0;
-    playerX = D_800B51C4;
+    playerX = &((PL_WORK *)D_800B51B0)->pos.x;
     if (row->kind == 1) {
         if (row->direction != 3) goto above;
@@ -1047,5 +1047,5 @@
     if (row->direction != 5) goto found;
 above:
-    hit = D_800B51C8[0] < row->z;
+    hit = row->z > D_800B51C8[0];
 test_z:
     if (!hit) goto done;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / typed-route-row

Parent: BASE. Stg_route_check_entry 13/515, 456/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1576,4 +1576,5 @@
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
+    const struct RouteEntry { u8 x, z, flags, rest[5]; } *entry;
     u8 direction;
     u8 turn_bit;
@@ -1599,6 +1600,7 @@
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    entry = PS1_P(struct RouteEntry, sub->tbl) + sub->idx;
+    if (cell_x == entry->x && cell_z == entry->z) {
+        turn_bit = (entry->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->f12 = cell_offset_sum;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / turn-from-row-mask

Parent: typed-route-row. Stg_route_check_entry 42/1330, 460/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1602,5 +1602,5 @@
     entry = PS1_P(struct RouteEntry, sub->tbl) + sub->idx;
     if (cell_x == entry->x && cell_z == entry->z) {
-        turn_bit = (entry->flags & 0x10) >> 4;
+        turn_bit = entry->flags & 0x10;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->f12 = cell_offset_sum;
@@ -1611,8 +1611,8 @@
         sub->f18 = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
+            step = (((turn_bit >> 4) + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
             sub->f18 = sub->f18 + (step - 1);
         } else {
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += ((((turn_bit >> 4) + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         }
         sub->f16 = (u32)(s32)sub->f16 << 9;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / corner-direction-local

Parent: axis-before-coordinates. Stg_route_check_entry 47/1430, 444/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1576,4 +1576,5 @@
     StgRec *obj = (StgRec *)record_bytes;
     StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
+    const struct RouteEntry { u8 x, z, flags, rest[5]; } *entry;
     u8 direction;
     u8 turn_bit;
@@ -1599,12 +1600,13 @@
         cell_x += 1;
     }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    entry = PS1_P(struct RouteEntry, sub->tbl) + sub->idx;
+    if (cell_x == entry->x && cell_z == entry->z) {
+        turn_bit = (entry->flags & 0x10) >> 4;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->f12 = cell_offset_sum;
-        if (sub->dir < 2) {
+        direction = sub->dir;
+        if (direction < 2) {
             sub->f12 = 0x200 - cell_offset_sum;
         }
-        direction = sub->dir;
         sub->f16 = cell_x - 0x40;
         sub->f18 = cell_z - 0x40;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / corner-byte-and-direction

Parent: corner-direction-local. Stg_route_check_entry 61/2035, 448/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1602,5 +1602,5 @@
     entry = PS1_P(struct RouteEntry, sub->tbl) + sub->idx;
     if (cell_x == entry->x && cell_z == entry->z) {
-        turn_bit = (entry->flags & 0x10) >> 4;
+        turn_bit = entry->flags & 0x10;
         cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
         sub->f12 = cell_offset_sum;
@@ -1612,8 +1612,8 @@
         sub->f18 = cell_z - 0x40;
         if (direction & 1) {
-            step = ((turn_bit + ((direction >> 1) & 1) + 1) & 1) * 2;
+            step = (((turn_bit >> 4) + ((direction >> 1) & 1) + 1) & 1) * 2;
             sub->f18 = sub->f18 + (step - 1);
         } else {
-            sub->f16 += (((turn_bit + ((direction >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += ((((turn_bit >> 4) + ((direction >> 1) & 1)) & 1) * 2) - 1;
         }
         sub->f16 = (u32)(s32)sub->f16 << 9;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / edge-step-before-turn

Parent: BASE. Stg_route_check_entry 11/200, 460/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1609,6 +1609,5 @@
         sub->f18 = cell_z - 0x40;
         if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 += (((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2) - 1;
         } else {
             sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / edge-coordinate-minus-one

Parent: stored-edge. Stg_route_check_entry 18/760, 460/456 B.

Identical C to the parent.

## st08/walkers_and_painter / Stg_route_check_entry / edge-negated-parity

Parent: edge-step-before-turn. Stg_route_check_entry 9/620, 456/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1609,5 +1609,5 @@
         sub->f18 = cell_z - 0x40;
         if (sub->dir & 1) {
-            sub->f18 += (((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2) - 1;
+            sub->f18 -= (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
         } else {
             sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
~~~

## st08/walkers_and_painter / Stg_route_check_entry / edge-offset-local

Parent: edge-negated-parity. Stg_route_check_entry 24/1530, 472/456 B.

~~~diff
--- src/ovl/st08/walkers_and_painter.c
+++ src/ovl/st08/walkers_and_painter.c
@@ -1609,7 +1609,7 @@
         sub->f18 = cell_z - 0x40;
         if (sub->dir & 1) {
-            sub->f18 -= (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            step = sub->f18 - 1; sub->f18 = step + (((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2);
         } else {
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            step = sub->f16 - 1; sub->f16 = step + (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2);
         }
         sub->f16 = (u32)(s32)sub->f16 << 9;
~~~

## st09/ground_objects / Stg_actor_init / ground-pair-value

Parent: chase-ground-flag-word. Stg_actor_init 19/1422, 324/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1840,5 +1840,6 @@
 void Stg_actor_init(StgRec *actor) {
     u32 type_flags;
-    struct GroundChase { StgChase348 motion; u32 flags; };
+    struct GroundPair { s16 low, high; };
+    struct GroundChase { StgChase348 motion; struct GroundPair flags; };
     struct GroundChase *tail = (struct GroundChase *)((u8 *)actor + 0x348);
     s32 life;
@@ -1867,5 +1868,5 @@
     actor->fB2 = 0;
     tail->motion.hit = 0;
-    tail->flags = 0;
+    { struct GroundPair zero = {0, 0}; tail->flags = zero; }
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
~~~

## st09/ground_objects / Stg_actor_init / ground-pair-memset

Parent: ground-pair-value. Stg_actor_init 13/1250, 308/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1868,5 +1868,5 @@
     actor->fB2 = 0;
     tail->motion.hit = 0;
-    { struct GroundPair zero = {0, 0}; tail->flags = zero; }
+    memset(&tail->flags, 0, sizeof(tail->flags));
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
~~~

## st09/ground_objects / Stg_actor_init / ground-pair-scalars

Parent: ground-pair-memset. Stg_actor_init 2/300, 304/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1868,5 +1868,5 @@
     actor->fB2 = 0;
     tail->motion.hit = 0;
-    memset(&tail->flags, 0, sizeof(tail->flags));
+    tail->flags.low = 0; tail->flags.high = 0;
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
~~~

## st09/ground_objects / Stg_actor_init / ground-pair-literal

Parent: ground-pair-scalars. Stg_actor_init 4/210, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1868,5 +1868,5 @@
     actor->fB2 = 0;
     tail->motion.hit = 0;
-    tail->flags.low = 0; tail->flags.high = 0;
+    STG_SET_HALF_PAIR(tail->flags.low, tail->flags.high, 0, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
~~~

## st09/ground_objects / Stg_actor_init / ground-descriptor-fields

Parent: chase-ground-flag-halves. Stg_actor_init 4/210, 300/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1842,4 +1842,5 @@
     struct GroundChase { StgChase348 motion; s16 lo, hi; };
     struct GroundChase *tail = (struct GroundChase *)((u8 *)actor + 0x348);
+    struct KindPrefix { u8 prefix[8]; u8 life, limit, animation, model; };
     s32 life;
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
@@ -1861,5 +1862,5 @@
     Chase_init(tail->motion.chase, 4, -0x60);
     actor->f78 = PS1_A(D_8011E0A8);
-    life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
+    life = PS1_P(struct KindPrefix, PS1_P(u32, D_80098844)[actor->f02])->life;
     actor->f74 = 0;
     actor->fB0 = life << 4;
@@ -1870,5 +1871,5 @@
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
-    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
+    type_flags = PS1_P(struct KindPrefix, PS1_P(u32, D_80098844)[actor->f02])->model | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
~~~

## st09/ground_objects / Stg_actor_init / ground-descriptor-single-row

Parent: ground-descriptor-fields. Stg_actor_init 30/1720, 272/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1843,4 +1843,5 @@
     struct GroundChase *tail = (struct GroundChase *)((u8 *)actor + 0x348);
     struct KindPrefix { u8 prefix[8]; u8 life, limit, animation, model; };
+    const struct KindPrefix *kind;
     s32 life;
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
@@ -1862,5 +1863,6 @@
     Chase_init(tail->motion.chase, 4, -0x60);
     actor->f78 = PS1_A(D_8011E0A8);
-    life = PS1_P(struct KindPrefix, PS1_P(u32, D_80098844)[actor->f02])->life;
+    kind = PS1_P(struct KindPrefix, PS1_P(u32, D_80098844)[actor->f02]);
+    life = kind->life;
     actor->f74 = 0;
     actor->fB0 = life << 4;
@@ -1871,5 +1873,5 @@
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
-    type_flags = PS1_P(struct KindPrefix, PS1_P(u32, D_80098844)[actor->f02])->model | 0x01000000;
+    type_flags = kind->model | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
~~~

## st09/ground_objects / Stg_actor_init / ground-second-descriptor

Parent: ground-descriptor-single-row. Stg_actor_init 25/1660, 296/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1863,9 +1863,9 @@
     Chase_init(tail->motion.chase, 4, -0x60);
     actor->f78 = PS1_A(D_8011E0A8);
-    kind = PS1_P(struct KindPrefix, PS1_P(u32, D_80098844)[actor->f02]);
-    life = kind->life;
+    life = PS1_P(struct KindPrefix, PS1_P(u32, D_80098844)[actor->f02])->life;
     actor->f74 = 0;
     actor->fB0 = life << 4;
     actor->f6E = life << 4;
+    kind = PS1_P(struct KindPrefix, PS1_P(u32, D_80098844)[actor->f02]);
     actor->fB2 = 0;
     tail->motion.hit = 0;
~~~

## st09/ground_objects / Stg_actor_init / ground-second-table-before-stores

Parent: ground-descriptor-fields. Stg_actor_init 21/1280, 288/300 B.

~~~diff
--- src/ovl/st09/ground_objects.c
+++ src/ovl/st09/ground_objects.c
@@ -1843,4 +1843,5 @@
     struct GroundChase *tail = (struct GroundChase *)((u8 *)actor + 0x348);
     struct KindPrefix { u8 prefix[8]; u8 life, limit, animation, model; };
+    const u32 *table;
     s32 life;
     StgScale *scale = (StgScale *)((u8 *)actor + 0x158);
@@ -1863,4 +1864,5 @@
     actor->f78 = PS1_A(D_8011E0A8);
     life = PS1_P(struct KindPrefix, PS1_P(u32, D_80098844)[actor->f02])->life;
+    table = PS1_P(u32, D_80098844);
     actor->f74 = 0;
     actor->fB0 = life << 4;
@@ -1871,5 +1873,5 @@
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f368, actor->f36A, actor->f36B, 0);
     STG_SET_HALF_BYTE_BYTE_WORD(actor->f36C, actor->f36E, actor->f36F, 0);
-    type_flags = PS1_P(struct KindPrefix, PS1_P(u32, D_80098844)[actor->f02])->model | 0x01000000;
+    type_flags = PS1_P(struct KindPrefix, table[actor->f02])->model | 0x01000000;
     actor->f37C = 0x100;
     actor->f37E = 0x40;
~~~

## st0a/woods_boss / Stg_launch_from_third_point / launch-copy-fix-helper

Parent: launch-points-owner. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1649,4 +1649,9 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
+static inline void Launch_set_fix(LaunchPointActor *rec) {
+    rec->fix.x = (u32)(s32)rec->points[2].vx << 0x10;
+    rec->fix.y = (u32)(s32)rec->points[2].vy << 0x10;
+    rec->fix.z = (u32)(s32)rec->points[2].vz << 0x10;
+}
 void Stg_launch_from_third_point(LaunchPointActor *rec) {
     StgFx *fx;
@@ -1669,7 +1674,5 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
-        rec->fix.x = (u32)(s32)rec->points[2].vx << 0x10;
-        rec->fix.y = (u32)(s32)rec->points[2].vy << 0x10;
-        rec->fix.z = (u32)(s32)rec->points[2].vz << 0x10;
+        Launch_set_fix(rec);
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0a/woods_boss / Stg_launch_from_third_point / launch-velocity-helper

Parent: launch-copy-fix-helper. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1649,8 +1649,9 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
-static inline void Launch_set_fix(LaunchPointActor *rec) {
+static inline void Launch_start_motion(LaunchPointActor *rec) {
     rec->fix.x = (u32)(s32)rec->points[2].vx << 0x10;
     rec->fix.y = (u32)(s32)rec->points[2].vy << 0x10;
     rec->fix.z = (u32)(s32)rec->points[2].vz << 0x10;
+    func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
 }
 void Stg_launch_from_third_point(LaunchPointActor *rec) {
@@ -1674,6 +1675,5 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
-        Launch_set_fix(rec);
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        Launch_start_motion(rec);
     } else {
         rec->f08 = 2;
~~~

## st0a/woods_boss / Stg_launch_from_third_point / launch-coordinate-source

Parent: launch-points-owner. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st0a/woods_boss.c
+++ src/ovl/st0a/woods_boss.c
@@ -1649,4 +1649,9 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
+static inline void Launch_set_fix(StgPos32 *fix, const SVECTOR *point) {
+    fix->x = (u32)(s32)point->vx << 0x10;
+    fix->y = (u32)(s32)point->vy << 0x10;
+    fix->z = (u32)(s32)point->vz << 0x10;
+}
 void Stg_launch_from_third_point(LaunchPointActor *rec) {
     StgFx *fx;
@@ -1669,7 +1674,5 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
-        rec->fix.x = (u32)(s32)rec->points[2].vx << 0x10;
-        rec->fix.y = (u32)(s32)rec->points[2].vy << 0x10;
-        rec->fix.z = (u32)(s32)rec->points[2].vz << 0x10;
+        Launch_set_fix(&rec->fix, &rec->points[2]);
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / launch-copy-fix-helper

Parent: launch-points-owner. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1442,4 +1442,9 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
+static inline void Launch_set_fix(LaunchPointActor *rec) {
+    rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
+    rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
+    rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
+}
 void Stg_launch_from_third_point(LaunchPointActor *rec) {
     StgFx *fx = (StgFx *)func_80031618();
@@ -1461,7 +1466,5 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
-        rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
-        rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
-        rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
+        Launch_set_fix(rec);
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / launch-velocity-helper

Parent: launch-copy-fix-helper. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1442,8 +1442,9 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
-static inline void Launch_set_fix(LaunchPointActor *rec) {
+static inline void Launch_start_motion(LaunchPointActor *rec) {
     rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
     rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
     rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
+    func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
 }
 void Stg_launch_from_third_point(LaunchPointActor *rec) {
@@ -1466,6 +1467,5 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
-        Launch_set_fix(rec);
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        Launch_start_motion(rec);
     } else {
         rec->f08 = 2;
~~~

## st0c/turning_and_leashed_actors / Stg_launch_from_third_point / launch-coordinate-source

Parent: launch-points-owner. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st0c/turning_and_leashed_actors.c
+++ src/ovl/st0c/turning_and_leashed_actors.c
@@ -1442,4 +1442,9 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
+static inline void Launch_set_fix(StgPos32 *fix, const SVECTOR *point) {
+    fix->x = (u32)(s32)point->vx << 16;
+    fix->y = (u32)(s32)point->vy << 16;
+    fix->z = (u32)(s32)point->vz << 16;
+}
 void Stg_launch_from_third_point(LaunchPointActor *rec) {
     StgFx *fx = (StgFx *)func_80031618();
@@ -1461,7 +1466,5 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
-        rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
-        rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
-        rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
+        Launch_set_fix(&rec->fix, &rec->points[2]);
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st10/text_8010558C / Stg_launch_from_third_point / launch-copy-fix-helper

Parent: launch-points-owner. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1597,4 +1597,9 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
+static inline void Launch_set_fix(LaunchPointActor *rec) {
+    rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
+    rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
+    rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
+}
 void Stg_launch_from_third_point(LaunchPointActor *rec) {
     StgFx *fx = (StgFx *)func_80031618();
@@ -1616,7 +1621,5 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
-        rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
-        rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
-        rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
+        Launch_set_fix(rec);
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st10/text_8010558C / Stg_launch_from_third_point / launch-velocity-helper

Parent: launch-copy-fix-helper. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1597,8 +1597,9 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
-static inline void Launch_set_fix(LaunchPointActor *rec) {
+static inline void Launch_start_motion(LaunchPointActor *rec) {
     rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
     rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
     rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
+    func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
 }
 void Stg_launch_from_third_point(LaunchPointActor *rec) {
@@ -1621,6 +1622,5 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
-        Launch_set_fix(rec);
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        Launch_start_motion(rec);
     } else {
         rec->f08 = 2;
~~~

## st10/text_8010558C / Stg_launch_from_third_point / launch-coordinate-source

Parent: launch-points-owner. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st10/text_8010558C.c
+++ src/ovl/st10/text_8010558C.c
@@ -1597,4 +1597,9 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
+static inline void Launch_set_fix(StgPos32 *fix, const SVECTOR *point) {
+    fix->x = (u32)(s32)point->vx << 16;
+    fix->y = (u32)(s32)point->vy << 16;
+    fix->z = (u32)(s32)point->vz << 16;
+}
 void Stg_launch_from_third_point(LaunchPointActor *rec) {
     StgFx *fx = (StgFx *)func_80031618();
@@ -1616,7 +1621,5 @@
         PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
         PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
-        rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
-        rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
-        rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
+        Launch_set_fix(&rec->fix, &rec->points[2]);
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / launch-copy-fix-helper

Parent: launch-points-owner. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1557,4 +1557,9 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
+static inline void Launch_set_fix(LaunchPointActor *rec) {
+    rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
+    rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
+    rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
+}
 void Stg_launch_from_third_point(LaunchPointActor *rec) {
     StgFx *fx = (StgFx *)func_80031618();
@@ -1576,7 +1581,5 @@
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
         PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
-        rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
-        rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
-        rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
+        Launch_set_fix(rec);
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / launch-velocity-helper

Parent: launch-copy-fix-helper. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1557,8 +1557,9 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
-static inline void Launch_set_fix(LaunchPointActor *rec) {
+static inline void Launch_start_motion(LaunchPointActor *rec) {
     rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
     rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
     rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
+    func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
 }
 void Stg_launch_from_third_point(LaunchPointActor *rec) {
@@ -1581,6 +1582,5 @@
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
         PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
-        Launch_set_fix(rec);
-        func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
+        Launch_start_motion(rec);
     } else {
         rec->f08 = 2;
~~~

## st11/text_801041A4 / Stg_launch_from_third_point / launch-coordinate-source

Parent: launch-points-owner. Stg_launch_from_third_point 6/30, 260/260 B.

~~~diff
--- src/ovl/st11/text_801041A4.c
+++ src/ovl/st11/text_801041A4.c
@@ -1557,4 +1557,9 @@
 } LaunchPointActor;
 PS1_LAYOUT(LaunchPointActor, 0x1D8);
+static inline void Launch_set_fix(StgPos32 *fix, const SVECTOR *point) {
+    fix->x = (u32)(s32)point->vx << 16;
+    fix->y = (u32)(s32)point->vy << 16;
+    fix->z = (u32)(s32)point->vz << 16;
+}
 void Stg_launch_from_third_point(LaunchPointActor *rec) {
     StgFx *fx = (StgFx *)func_80031618();
@@ -1576,7 +1581,5 @@
         *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
         PS1_COPY_BYTES8_VIEW(rec->pos, rec->points[2]);
-        rec->fix.x = (u32)(s32)rec->points[2].vx << 16;
-        rec->fix.y = (u32)(s32)rec->points[2].vy << 16;
-        rec->fix.z = (u32)(s32)rec->points[2].vz << 16;
+        Launch_set_fix(&rec->fix, &rec->points[2]);
         func_8002FEA4((u8 *)rec, -0x300, -0x400, 0);
     } else {
~~~

## st0b/effects_and_shots / Stg_aim_state_start / rowtab-two-position-words

Parent: both-allocation-inputs. Stg_aim_state_start 5/75, 372/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4131,4 +4131,5 @@
     StgAimRec *aim = (StgAimRec *)state_data; /* the table calls it with an s32 * */
     StgFx *fx;
+    s32 row_pos[2];

     rec->f00 |= 6;
@@ -4175,5 +4176,7 @@
         fx->f06 = flags | 0x20;
     }
-    aim->f28 = PS1_A(Stg_rowtab_create(rec, 2, PS1_A(&rec->pos)));
+    row_pos[1] = PS1_A(&rec->pos);
+    row_pos[0] = row_pos[1];
+    aim->f28 = PS1_A(Stg_rowtab_create(rec, 2, row_pos[0]));
     rec->f09 = 0;
     rec->f08++;
~~~

## st0b/effects_and_shots / Stg_aim_state_start / rowtab-first-then-second

Parent: rowtab-two-position-words. Stg_aim_state_start 7/83, 372/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4176,6 +4176,6 @@
         fx->f06 = flags | 0x20;
     }
-    row_pos[1] = PS1_A(&rec->pos);
-    row_pos[0] = row_pos[1];
+    row_pos[0] = PS1_A(&rec->pos);
+    row_pos[1] = row_pos[0];
     aim->f28 = PS1_A(Stg_rowtab_create(rec, 2, row_pos[0]));
     rec->f09 = 0;
~~~

## st0b/effects_and_shots / Stg_aim_state_start / rowtab-second-only

Parent: rowtab-two-position-words. Stg_aim_state_start 9/339, 368/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4177,6 +4177,5 @@
     }
     row_pos[1] = PS1_A(&rec->pos);
-    row_pos[0] = row_pos[1];
-    aim->f28 = PS1_A(Stg_rowtab_create(rec, 2, row_pos[0]));
+    aim->f28 = PS1_A(Stg_rowtab_create(rec, 2, row_pos[1]));
     rec->f09 = 0;
     rec->f08++;
~~~

## st0d/text / Stg_aim_state_start / rowtab-two-position-words

Parent: both-allocation-inputs. Stg_aim_state_start 5/75, 372/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2390,4 +2390,5 @@
     StgAimRec *aim = (StgAimRec *)sub; /* the table calls it with an s32 * */
     StgFx *fx;
+    s32 row_pos[2];

     rec->f00 |= 6;
@@ -2434,5 +2435,7 @@
         fx->f06 = flags | 0x20;
     }
-    aim->f28 = PS1_A(Stg_rowtab_create(rec, 2, PS1_A(&rec->pos)));
+    row_pos[1] = PS1_A(&rec->pos);
+    row_pos[0] = row_pos[1];
+    aim->f28 = PS1_A(Stg_rowtab_create(rec, 2, row_pos[0]));
     rec->f09 = 0;
     rec->f08++;
~~~

## st0d/text / Stg_aim_state_start / rowtab-first-then-second

Parent: rowtab-two-position-words. Stg_aim_state_start 7/83, 372/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2435,6 +2435,6 @@
         fx->f06 = flags | 0x20;
     }
-    row_pos[1] = PS1_A(&rec->pos);
-    row_pos[0] = row_pos[1];
+    row_pos[0] = PS1_A(&rec->pos);
+    row_pos[1] = row_pos[0];
     aim->f28 = PS1_A(Stg_rowtab_create(rec, 2, row_pos[0]));
     rec->f09 = 0;
~~~

## st0d/text / Stg_aim_state_start / rowtab-second-only

Parent: rowtab-two-position-words. Stg_aim_state_start 9/339, 368/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2436,6 +2436,5 @@
     }
     row_pos[1] = PS1_A(&rec->pos);
-    row_pos[0] = row_pos[1];
-    aim->f28 = PS1_A(Stg_rowtab_create(rec, 2, row_pos[0]));
+    aim->f28 = PS1_A(Stg_rowtab_create(rec, 2, row_pos[1]));
     rec->f09 = 0;
     rec->f08++;
~~~

## st0b/effects_and_shots / Stg_aim_state_start / second-effect-enable-first

Parent: rowtab-two-position-words. Stg_aim_state_start 6/320, 376/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4142,5 +4142,5 @@
     aim->f10 = rec->f44 * 0x10000;
     aim->f14 = rec->f48 * 0x10000;
-    aim->f20 = rec->f56 * 0x10000;
+    aim->f20 = (u32)(s32)rec->f56 << 16;
     if (rec->f03 == 1) {
         aim->f2C = PS1_A(D_8011B788);
@@ -4149,8 +4149,8 @@
     }
     Stg_aim_load_path_step(rec, aim);
-    *(u32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout */
+    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout */
     rec->fC0 = 0;
     rec->fC4 = 0;
-    *(u32 *)((u8 *)rec + 0xC8) = 0; /* PS1-layout */
+    STG_SET_HALF_BYTE_BYTE_WORD(rec->fC8, rec->fCA, rec->fCB, 0); /* PS1-layout */
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
@@ -4168,11 +4168,9 @@
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
-        u8 flags;
         fx->f2 = 0x15;
-        flags = fx->f06;
+        fx->f06 |= 0x20;
         fx->kind = 1;
         fx->f3 = 1;
         fx->f0C = rec->f01;
-        fx->f06 = flags | 0x20;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0b/effects_and_shots / Stg_aim_state_start / second-effect-flags-first

Parent: second-effect-enable-first. Stg_aim_state_start 5/75, 372/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4168,9 +4168,10 @@
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
+        u32 flags = fx->f06 | 0x20;
         fx->f2 = 0x15;
-        fx->f06 |= 0x20;
         fx->kind = 1;
         fx->f3 = 1;
         fx->f0C = rec->f01;
+        fx->f06 = flags;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0b/effects_and_shots / Stg_aim_state_start / second-effect-last-owner

Parent: second-effect-enable-first. Stg_aim_state_start 6/320, 376/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4168,8 +4168,9 @@
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
+        u32 flags = fx->f06;
         fx->f2 = 0x15;
-        fx->f06 |= 0x20;
         fx->kind = 1;
         fx->f3 = 1;
+        fx->f06 = flags | 0x20;
         fx->f0C = rec->f01;
     }
~~~

## st0b/effects_and_shots / Stg_aim_state_start / second-effect-both-inputs

Parent: second-effect-last-owner. Stg_aim_state_start 21/520, 372/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4169,9 +4169,10 @@
     if (fx != NULL) {
         u32 flags = fx->f06;
+        u8 owner = rec->f01;
         fx->f2 = 0x15;
         fx->kind = 1;
         fx->f3 = 1;
+        fx->f0C = owner;
         fx->f06 = flags | 0x20;
-        fx->f0C = rec->f01;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0b/effects_and_shots / Stg_aim_state_start / second-effect-kind-copy

Parent: second-effect-last-owner. Stg_aim_state_start 5/75, 372/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4171,7 +4171,7 @@
         fx->f2 = 0x15;
         fx->kind = 1;
-        fx->f3 = 1;
+        fx->f3 = fx->kind;
+        fx->f0C = rec->f01;
         fx->f06 = flags | 0x20;
-        fx->f0C = rec->f01;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0d/text / Stg_aim_state_start / second-effect-enable-first

Parent: rowtab-two-position-words. Stg_aim_state_start 6/320, 376/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2401,5 +2401,5 @@
     aim->f10 = rec->f44 * 0x10000;
     aim->f14 = rec->f48 * 0x10000;
-    aim->f20 = rec->f56 * 0x10000;
+    aim->f20 = (u32)(s32)rec->f56 << 16;
     if (rec->f03 == 1) {
         aim->f2C = PS1_A(D_8010D7D0);
@@ -2408,8 +2408,8 @@
     }
     Stg_aim_load_path_step(rec, aim);
-    *(u32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout */
+    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout */
     rec->fC0 = 0;
     rec->fC4 = 0;
-    *(u32 *)((u8 *)rec + 0xC8) = 0; /* PS1-layout */
+    STG_SET_HALF_BYTE_BYTE_WORD(rec->fC8, rec->fCA, rec->fCB, 0); /* PS1-layout */
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
@@ -2427,11 +2427,9 @@
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
-        u8 flags;
         fx->f2 = 0x15;
-        flags = fx->f06;
+        fx->f06 |= 0x20;
         fx->kind = 1;
         fx->f3 = 1;
         fx->f0C = rec->f01;
-        fx->f06 = flags | 0x20;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0d/text / Stg_aim_state_start / second-effect-flags-first

Parent: second-effect-enable-first. Stg_aim_state_start 5/75, 372/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2427,9 +2427,10 @@
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
+        u32 flags = fx->f06 | 0x20;
         fx->f2 = 0x15;
-        fx->f06 |= 0x20;
         fx->kind = 1;
         fx->f3 = 1;
         fx->f0C = rec->f01;
+        fx->f06 = flags;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0d/text / Stg_aim_state_start / second-effect-last-owner

Parent: second-effect-enable-first. Stg_aim_state_start 6/320, 376/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2427,8 +2427,9 @@
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
+        u32 flags = fx->f06;
         fx->f2 = 0x15;
-        fx->f06 |= 0x20;
         fx->kind = 1;
         fx->f3 = 1;
+        fx->f06 = flags | 0x20;
         fx->f0C = rec->f01;
     }
~~~

## st0d/text / Stg_aim_state_start / second-effect-both-inputs

Parent: second-effect-last-owner. Stg_aim_state_start 21/520, 372/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2428,9 +2428,10 @@
     if (fx != NULL) {
         u32 flags = fx->f06;
+        u8 owner = rec->f01;
         fx->f2 = 0x15;
         fx->kind = 1;
         fx->f3 = 1;
+        fx->f0C = owner;
         fx->f06 = flags | 0x20;
-        fx->f0C = rec->f01;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0d/text / Stg_aim_state_start / second-effect-kind-copy

Parent: second-effect-last-owner. Stg_aim_state_start 5/75, 372/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2430,7 +2430,7 @@
         fx->f2 = 0x15;
         fx->kind = 1;
-        fx->f3 = 1;
+        fx->f3 = fx->kind;
+        fx->f0C = rec->f01;
         fx->f06 = flags | 0x20;
-        fx->f0C = rec->f01;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0b/effects_and_shots / Stg_aim_state_start / sibling-fx-pair

Parent: second-effect-enable-first. Stg_aim_state_start 0/0, 372/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4158,19 +4158,15 @@
         fx->f2 = 0x15;
         fx->f3 = 0;
-        {
-            u8 owner = rec->f01;
-            u8 flags = fx->f06;
-            fx->f0D = 0;
-            fx->f0C = owner;
-            fx->f06 = flags | 0x20;
-        }
+        fx->f0C = rec->f01;
+        fx->f06 |= 0x20;
+        fx->f0D = 0;
     }
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
+        fx->kind = 1;
         fx->f2 = 0x15;
-        fx->f06 |= 0x20;
-        fx->kind = 1;
         fx->f3 = 1;
         fx->f0C = rec->f01;
+        fx->f06 |= 0x20;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0b/effects_and_shots / Stg_aim_state_start / sibling-second-fx

Parent: second-effect-enable-first. Stg_aim_state_start 0/0, 372/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4168,9 +4168,9 @@
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
+        fx->kind = 1;
         fx->f2 = 0x15;
-        fx->f06 |= 0x20;
-        fx->kind = 1;
         fx->f3 = 1;
         fx->f0C = rec->f01;
+        fx->f06 |= 0x20;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0b/effects_and_shots / Stg_aim_state_start / second-flags-before-owner

Parent: sibling-second-fx. Stg_aim_state_start 24/645, 376/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4171,6 +4171,6 @@
         fx->f2 = 0x15;
         fx->f3 = 1;
+        fx->f06 |= 0x20;
         fx->f0C = rec->f01;
-        fx->f06 |= 0x20;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0b/effects_and_shots / Stg_aim_state_start / second-shared-kind

Parent: sibling-second-fx. Stg_aim_state_start 6/290, 372/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4168,7 +4168,6 @@
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
-        fx->kind = 1;
+        fx->kind = fx->f3 = 1;
         fx->f2 = 0x15;
-        fx->f3 = 1;
         fx->f0C = rec->f01;
         fx->f06 |= 0x20;
~~~

## st0d/text / Stg_aim_state_start / sibling-fx-pair

Parent: second-effect-enable-first. Stg_aim_state_start 0/0, 372/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2417,19 +2417,15 @@
         fx->f2 = 0x15;
         fx->f3 = 0;
-        {
-            u8 owner = rec->f01;
-            u8 flags = fx->f06;
-            fx->f0D = 0;
-            fx->f0C = owner;
-            fx->f06 = flags | 0x20;
-        }
+        fx->f0C = rec->f01;
+        fx->f06 |= 0x20;
+        fx->f0D = 0;
     }
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
+        fx->kind = 1;
         fx->f2 = 0x15;
-        fx->f06 |= 0x20;
-        fx->kind = 1;
         fx->f3 = 1;
         fx->f0C = rec->f01;
+        fx->f06 |= 0x20;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0d/text / Stg_aim_state_start / sibling-second-fx

Parent: second-effect-enable-first. Stg_aim_state_start 0/0, 372/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2427,9 +2427,9 @@
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
+        fx->kind = 1;
         fx->f2 = 0x15;
-        fx->f06 |= 0x20;
-        fx->kind = 1;
         fx->f3 = 1;
         fx->f0C = rec->f01;
+        fx->f06 |= 0x20;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0d/text / Stg_aim_state_start / second-flags-before-owner

Parent: sibling-second-fx. Stg_aim_state_start 24/645, 376/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2430,6 +2430,6 @@
         fx->f2 = 0x15;
         fx->f3 = 1;
+        fx->f06 |= 0x20;
         fx->f0C = rec->f01;
-        fx->f06 |= 0x20;
     }
     row_pos[1] = PS1_A(&rec->pos);
~~~

## st0d/text / Stg_aim_state_start / second-shared-kind

Parent: sibling-second-fx. Stg_aim_state_start 6/290, 372/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2427,7 +2427,6 @@
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
-        fx->kind = 1;
+        fx->kind = fx->f3 = 1;
         fx->f2 = 0x15;
-        fx->f3 = 1;
         fx->f0C = rec->f01;
         fx->f06 |= 0x20;
~~~

## st0b/effects_and_shots / Stg_aim_state_start / plain-half-pair

Parent: sibling-fx-pair. Stg_aim_state_start 3/305, 376/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4149,5 +4149,6 @@
     }
     Stg_aim_load_path_step(rec, aim);
-    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout */
+    rec->fBC = 0;
+    rec->fBE = 0; /* PS1-layout */
     rec->fC0 = 0;
     rec->fC4 = 0;
~~~

## st0b/effects_and_shots / Stg_aim_state_start / plain-half-bytes

Parent: sibling-fx-pair. Stg_aim_state_start 4/405, 380/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4152,5 +4152,7 @@
     rec->fC0 = 0;
     rec->fC4 = 0;
-    STG_SET_HALF_BYTE_BYTE_WORD(rec->fC8, rec->fCA, rec->fCB, 0); /* PS1-layout */
+    rec->fC8 = 0;
+    rec->fCA = 0;
+    rec->fCB = 0; /* PS1-layout */
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
~~~

## st0b/effects_and_shots / Stg_aim_state_start / both-plain-clears

Parent: plain-half-pair. Stg_aim_state_start 8/715, 384/372 B.

~~~diff
--- src/ovl/st0b/effects_and_shots.c
+++ src/ovl/st0b/effects_and_shots.c
@@ -4149,9 +4149,8 @@
     }
     Stg_aim_load_path_step(rec, aim);
-    rec->fBC = 0;
-    rec->fBE = 0; /* PS1-layout */
+    rec->fBC = rec->fBE = 0; /* PS1-layout */
     rec->fC0 = 0;
     rec->fC4 = 0;
-    STG_SET_HALF_BYTE_BYTE_WORD(rec->fC8, rec->fCA, rec->fCB, 0); /* PS1-layout */
+    rec->fC8 = rec->fCA = rec->fCB = 0; /* PS1-layout */
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
~~~

## st0d/text / Stg_aim_state_start / plain-half-pair

Parent: sibling-fx-pair. Stg_aim_state_start 3/305, 376/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2408,5 +2408,6 @@
     }
     Stg_aim_load_path_step(rec, aim);
-    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout */
+    rec->fBC = 0;
+    rec->fBE = 0; /* PS1-layout */
     rec->fC0 = 0;
     rec->fC4 = 0;
~~~

## st0d/text / Stg_aim_state_start / plain-half-bytes

Parent: sibling-fx-pair. Stg_aim_state_start 4/405, 380/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2411,5 +2411,7 @@
     rec->fC0 = 0;
     rec->fC4 = 0;
-    STG_SET_HALF_BYTE_BYTE_WORD(rec->fC8, rec->fCA, rec->fCB, 0); /* PS1-layout */
+    rec->fC8 = 0;
+    rec->fCA = 0;
+    rec->fCB = 0; /* PS1-layout */
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
~~~

## st0d/text / Stg_aim_state_start / both-plain-clears

Parent: plain-half-pair. Stg_aim_state_start 8/715, 384/372 B.

~~~diff
--- src/ovl/st0d/text.c
+++ src/ovl/st0d/text.c
@@ -2408,9 +2408,8 @@
     }
     Stg_aim_load_path_step(rec, aim);
-    rec->fBC = 0;
-    rec->fBE = 0; /* PS1-layout */
+    rec->fBC = rec->fBE = 0; /* PS1-layout */
     rec->fC0 = 0;
     rec->fC4 = 0;
-    STG_SET_HALF_BYTE_BYTE_WORD(rec->fC8, rec->fCA, rec->fCB, 0); /* PS1-layout */
+    rec->fC8 = rec->fCA = rec->fCB = 0; /* PS1-layout */
     fx = (StgFx *)func_80031618();
     if (fx != NULL) {
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / clear-before-mode-store

Parent: local-mode-branch. Stg_update_multi_part_actor 20/780, 2064/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2186,9 +2186,9 @@
     if (tail->flags & 1) {
         u32 mode = actor->f09;
-        if (!mode) mode = 2;
-        else mode = 0;
-        actor->f09 = mode;
-        PS1_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
         tail->flags &= ~1;
+        if (mode == 0) actor->f09 = 2;
+        else actor->f09 = 0;
+        *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
+
     }
     if (tail->timerC) --tail->timerC;
~~~

## st0b/scene_and_near_actors / Stg_update_multi_part_actor / mode-store-from-comparison

Parent: assign-active-first. Stg_update_multi_part_actor 17/815, 2064/2076 B.

~~~diff
--- src/ovl/st0b/scene_and_near_actors.c
+++ src/ovl/st0b/scene_and_near_actors.c
@@ -2185,6 +2185,5 @@
     if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
     if (tail->flags & 1) {
-        if (actor->f09 != 0) actor->f09 = 0;
-        else actor->f09 = 2;
+        actor->f09 = (actor->f09 == 0) << 1;
         *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
         tail->flags &= ~1;
~~~

## Fix round 1

Each change below is relative to the matching body for its row. Figures give differing lines / score and built / expected bytes.

**P076 and P087.** The same substitutions in each original promoted body produced 0/0, 372/372 B. Both received D17.

```diff
-    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
+    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
-    STG_SET_HALF_BYTE_BYTE_WORD(rec->fC8, rec->fCA, rec->fCB, 0);
+    PS1_SET_HALF_BYTE_BYTE_WORD(rec->fC8, rec->fCA, rec->fCB, 0);
```

**P088.** Independent replacements in the case 2 and case 5 arms produced 55/2070, 996/1064 B and 22/395, 1052/1064 B respectively. Case 5 must read the release word again after the flag helper. The retained typed request and duplicated calls give 0/0, 1064/1064 B.

```diff
-        if (scene->message != 0x7fffffff) {
-            if (D_80098A58 & 0x08000000) break;
-            St0d_camera_dispatch(rec, scene);
-        } else {
-            St0d_camera_dispatch(rec, scene);
-        }
+        if (scene->message != 0x7fffffff && (D_80098A58 & 0x08000000)) break;
+        St0d_camera_dispatch(rec, scene);
```

```diff
-            if (flag != 0x7fffffff) {
-                if (Sce_flag_test(flag)) func_8001DA8C(scene->on_release);
-            } else {
-                func_8001DA8C(set_flag);
-            }
+            if (flag == 0x7fffffff || Sce_flag_test(flag))
+                func_8001DA8C(scene->on_release);
```

**P091.** Replacing `pad` by `brightness` in the owning type, offset assertion and both field accesses preserved 0/0, 252/252 B, but the edited-body check rejected the local member rename. The plain form below, with the brightness spelling, gave 16/964, 236/252 B. The retained owner uses the old member spelling with the meaning documented at its declaration.

```diff
-    StgTabRec *sub = &((St0eTitleControllerRec *)rec)->script;
@@
-    Stg_init_script_pair_cursor((s32)PS1_A(rec), sub, 0);
+    Stg_init_script_pair_cursor((s32)PS1_A(rec), &((St0eTitleControllerRec *)rec)->script, 0);
```
