# Main FUNCTIONAL pass 8: measured source changes

Every measured form of [the main log](hard-m7-fnlmain8.md) has its own section here: the C diff of the form as compiled (with
the declarations and types it needs) and that form's own linked figure: differing lines / score, built / expected bytes
(`tools/diff.py FUNC --nonmatching`; a section marked "plain" ran `tools/diff.py FUNC` on the built object, for a function that is
C in the build). Diffs contain project C only (never asm or game bytes).

Part 1 was generated in m7-fnlmain8 from the saved candidate bodies; each diff compares a candidate to the function's FUNCTIONAL
body at BASE `b95e794ae9caf7d258d5f3038a950725b4f07ba8` and its hunk line numbers count from the function's first line. A form built
with declaration, type or include edits above the function names its block in [the prerequisite edits](#prerequisite-edits-for-part-1)
(m7-fnlmain8fix2). m7-fnlmain8fix2 applied every Part 1 form (its prerequisite block first) to the source, compiled it and measured
it again: all 94 give the figure their section records.

Part 2 (the sections titled "(remeasured)") was generated in m7-fnlmain8fix1 for the forms whose bodies were not saved. Each form
was rebuilt from the log's description, applied to the source at the fix round's BASE `1dde869b13` (the function bodies measured
there are those of `b95e794ae9`: the range changed only the four promoted functions), compiled, linked and measured one at a time,
and the diff below is the exact edit measured (whole-file line numbers). Where a remeasured figure differs from the figure the first
pass wrote, the log row now gives the remeasured one and says which unsaved first-pass form was not reproduced. m7-fnlmain8fix2 applied every Part 2 diff to the files at `1dde869b13`, built
and measured it again: all 249 sections give the figure they record (csr-order-0123 is the BASE body, an empty diff; esf-promoted-without-ps1ops-include's
object gives its figure, and its link stops on the undefined `PS1_SET_HALF_PAIR_WORD`, as a form without that include must). No Part 2 form needs an edit
outside its own diff.

# Part 1: saved candidate bodies (m7-fnlmain8)

## Actor_test_pool_room

### atp-E1-swap

Linked figure: 23/1100, 244/244 B.

Prerequisite: `atp-pre-2d-slot` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-E1-swap/src/main/game_800358F0.c
@@ -5,11 +5,11 @@
     s32 mode;
-    u8 *slot = D_800BFB20;

+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[0], D_8009856C[1], D_8009856C[2], D_8009856C[3], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[4], D_8009856C[5], D_8009856C[6], D_8009856C[7], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[8], D_8009856C[9], D_8009856C[10], D_8009856C[11], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[12], D_8009856C[13], D_8009856C[14], D_8009856C[15], 0);
+    mode = D_800B5320[0];
     for (i = 0; i < 16; i++) {
-        D_8009856C[i] = 0;
-    }
-    mode = D_800B5320[0];
-    for (i = 0; i < 16; i++, slot += 0x10C) {
-        if (slot[0] & 1) {
-            id = slot[2] - 0x80;
+        if (((RoomSlot *)D_800BFB20)[i].flags & 1) {
+            id = ((RoomSlot *)D_800BFB20)[i].kind - 0x80;
             if (id < 0x10) {
@@ -27,2 +27,2 @@
     }
-    return D_8009856C[mode] < D_800899E0[limit_row * 16 + mode];
+    return D_800899E0[limit_row][mode] > D_8009856C[mode];
```

### atp-E2-slotalias

Linked figure: 18/390, 256/244 B (typed pool alias: R1 device, evidence only).

Prerequisite: `atp-pre-slot-alias` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-E2-slotalias/src/main/game_800358F0.c
@@ -5,11 +5,11 @@
     s32 mode;
-    u8 *slot = D_800BFB20;

+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[0], D_8009856C[1], D_8009856C[2], D_8009856C[3], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[4], D_8009856C[5], D_8009856C[6], D_8009856C[7], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[8], D_8009856C[9], D_8009856C[10], D_8009856C[11], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[12], D_8009856C[13], D_8009856C[14], D_8009856C[15], 0);
+    mode = D_800B5320[0];
     for (i = 0; i < 16; i++) {
-        D_8009856C[i] = 0;
-    }
-    mode = D_800B5320[0];
-    for (i = 0; i < 16; i++, slot += 0x10C) {
-        if (slot[0] & 1) {
-            id = slot[2] - 0x80;
+        if (D_800BFB20_slots[i].flags & 1) {
+            id = D_800BFB20_slots[i].kind - 0x80;
             if (id < 0x10) {
@@ -27,2 +27,2 @@
     }
-    return D_8009856C[mode] < D_800899E0[limit_row * 16 + mode];
+    return D_800899E0[limit_row][mode] > D_8009856C[mode];
```

### atp-E3-wordalias

Linked figure: 13/65 (relocation lines only), 244/244 B; real link MATCH (R1 alias views, private, never committed).

Prerequisite: `atp-pre-word-alias` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-E3-wordalias/src/main/game_800358F0.c
@@ -5,11 +5,11 @@
     s32 mode;
-    u8 *slot = D_800BFB20;

+    D_8009856C_w0 = 0;
+    D_80098570 = 0;
+    D_80098574 = 0;
+    D_80098578 = 0;
+    mode = D_800B5320[0];
     for (i = 0; i < 16; i++) {
-        D_8009856C[i] = 0;
-    }
-    mode = D_800B5320[0];
-    for (i = 0; i < 16; i++, slot += 0x10C) {
-        if (slot[0] & 1) {
-            id = slot[2] - 0x80;
+        if (D_800BFB20_slots[i].flags & 1) {
+            id = D_800BFB20_slots[i].kind - 0x80;
             if (id < 0x10) {
@@ -27,2 +27,2 @@
     }
-    return D_8009856C[mode] < D_800899E0[limit_row * 16 + mode];
+    return D_800899E0[limit_row][mode] > D_8009856C[mode];
```

### atp-m-raw-2d

Linked figure: 39/1480, 256/244 B (raw byte index, P181: evidence only).

Prerequisite: `atp-pre-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-m-raw-2d/src/main/game_800358F0.c
@@ -5,11 +5,11 @@
     s32 mode;
-    u8 *slot = D_800BFB20;

+    mode = D_800B5320[0];
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[0], D_8009856C[1], D_8009856C[2], D_8009856C[3], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[4], D_8009856C[5], D_8009856C[6], D_8009856C[7], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[8], D_8009856C[9], D_8009856C[10], D_8009856C[11], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[12], D_8009856C[13], D_8009856C[14], D_8009856C[15], 0);
     for (i = 0; i < 16; i++) {
-        D_8009856C[i] = 0;
-    }
-    mode = D_800B5320[0];
-    for (i = 0; i < 16; i++, slot += 0x10C) {
-        if (slot[0] & 1) {
-            id = slot[2] - 0x80;
+        if (D_800BFB20[i * 0x10C] & 1) {
+            id = D_800BFB20[i * 0x10C + 2] - 0x80;
             if (id < 0x10) {
@@ -27,2 +27,2 @@
     }
-    return D_8009856C[mode] < D_800899E0[limit_row * 16 + mode];
+    return D_8009856C[mode] < D_800899E0[limit_row][mode];
```

### atp-m-view-2d

Linked figure: 27/1320, 244/244 B.

Prerequisite: `atp-pre-2d-slot` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-m-view-2d/src/main/game_800358F0.c
@@ -5,11 +5,11 @@
     s32 mode;
-    u8 *slot = D_800BFB20;

+    mode = D_800B5320[0];
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[0], D_8009856C[1], D_8009856C[2], D_8009856C[3], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[4], D_8009856C[5], D_8009856C[6], D_8009856C[7], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[8], D_8009856C[9], D_8009856C[10], D_8009856C[11], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[12], D_8009856C[13], D_8009856C[14], D_8009856C[15], 0);
     for (i = 0; i < 16; i++) {
-        D_8009856C[i] = 0;
-    }
-    mode = D_800B5320[0];
-    for (i = 0; i < 16; i++, slot += 0x10C) {
-        if (slot[0] & 1) {
-            id = slot[2] - 0x80;
+        if (((RoomSlot *)D_800BFB20)[i].flags & 1) {
+            id = ((RoomSlot *)D_800BFB20)[i].kind - 0x80;
             if (id < 0x10) {
@@ -27,2 +27,2 @@
     }
-    return D_8009856C[mode] < D_800899E0[limit_row * 16 + mode];
+    return D_8009856C[mode] < D_800899E0[limit_row][mode];
```

### atp-z-ptr-flat

Linked figure: 37/1485, 240/244 B.

Prerequisite: `atp-pre-flat` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-z-ptr-flat/src/main/game_800358F0.c
@@ -7,5 +7,6 @@

-    for (i = 0; i < 16; i++) {
-        D_8009856C[i] = 0;
-    }
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[0], D_8009856C[1], D_8009856C[2], D_8009856C[3], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[4], D_8009856C[5], D_8009856C[6], D_8009856C[7], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[8], D_8009856C[9], D_8009856C[10], D_8009856C[11], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[12], D_8009856C[13], D_8009856C[14], D_8009856C[15], 0);
     mode = D_800B5320[0];
@@ -27,2 +28,2 @@
     }
-    return D_8009856C[mode] < D_800899E0[limit_row * 16 + mode];
+    return D_8009856C[mode] < D_800899E0[limit_row * 16 + mode];
```

### atp-z-raw-2d

Linked figure: 39/1480, 256/244 B (raw byte index, P181: evidence only).

Prerequisite: `atp-pre-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-z-raw-2d/src/main/game_800358F0.c
@@ -5,11 +5,11 @@
     s32 mode;
-    u8 *slot = D_800BFB20;

+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[0], D_8009856C[1], D_8009856C[2], D_8009856C[3], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[4], D_8009856C[5], D_8009856C[6], D_8009856C[7], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[8], D_8009856C[9], D_8009856C[10], D_8009856C[11], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[12], D_8009856C[13], D_8009856C[14], D_8009856C[15], 0);
+    mode = D_800B5320[0];
     for (i = 0; i < 16; i++) {
-        D_8009856C[i] = 0;
-    }
-    mode = D_800B5320[0];
-    for (i = 0; i < 16; i++, slot += 0x10C) {
-        if (slot[0] & 1) {
-            id = slot[2] - 0x80;
+        if (D_800BFB20[i * 0x10C] & 1) {
+            id = D_800BFB20[i * 0x10C + 2] - 0x80;
             if (id < 0x10) {
@@ -27,2 +27,2 @@
     }
-    return D_8009856C[mode] < D_800899E0[limit_row * 16 + mode];
+    return D_8009856C[mode] < D_800899E0[limit_row][mode];
```

### atp-z-view-2d

Linked figure: 27/1320, 244/244 B.

Prerequisite: `atp-pre-2d-slot` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-z-view-2d/src/main/game_800358F0.c
@@ -5,11 +5,11 @@
     s32 mode;
-    u8 *slot = D_800BFB20;

+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[0], D_8009856C[1], D_8009856C[2], D_8009856C[3], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[4], D_8009856C[5], D_8009856C[6], D_8009856C[7], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[8], D_8009856C[9], D_8009856C[10], D_8009856C[11], 0);
+    PS1_SET_BYTE_QUAD_WORD(D_8009856C[12], D_8009856C[13], D_8009856C[14], D_8009856C[15], 0);
+    mode = D_800B5320[0];
     for (i = 0; i < 16; i++) {
-        D_8009856C[i] = 0;
-    }
-    mode = D_800B5320[0];
-    for (i = 0; i < 16; i++, slot += 0x10C) {
-        if (slot[0] & 1) {
-            id = slot[2] - 0x80;
+        if (((RoomSlot *)D_800BFB20)[i].flags & 1) {
+            id = ((RoomSlot *)D_800BFB20)[i].kind - 0x80;
             if (id < 0x10) {
@@ -27,2 +27,2 @@
     }
-    return D_8009856C[mode] < D_800899E0[limit_row * 16 + mode];
+    return D_8009856C[mode] < D_800899E0[limit_row][mode];
```

## func_80031D5C

### d5c1

Linked figure: 14/185, 108/112 B.

```diff
--- BASE/src/main/game_80031618.c
+++ d5c1/src/main/game_80031618.c
@@ -1,13 +1,14 @@
 s32 func_80031D5C(s32 target, s32 current, s32 limit) {
-    s32 step = limit;
+    s32 delta;
+    s32 step;

-    target -= current;
-    current = target;
-    if ((s16)target < 0) {
-        current = target + 0x1000;
+    step = limit;
+    delta = target - current;
+    if ((s16)delta < 0) {
+        delta += 0x1000;
     }
-    target = (s16)current;
+    target = (s16)delta;
     if (target < 0x800) {
         if (target < (s16)limit) {
-            step = current;
+            step = delta;
         }
@@ -16,3 +17,3 @@

-        step = current - 0x1000;
+        step = delta - 0x1000;
         if (0x1000 - target >= signed_limit) {
```

### d5c2

Linked figure: 22/1100, 104/112 B.

```diff
--- BASE/src/main/game_80031618.c
+++ d5c2/src/main/game_80031618.c
@@ -13,9 +13,6 @@
         }
+    } else if (0x1000 - target < (s16)limit) {
+        step = current - 0x1000;
     } else {
-        s32 signed_limit = (s16)limit;
-
-        step = current - 0x1000;
-        if (0x1000 - target >= signed_limit) {
-            step = -limit;
-        }
+        step = -limit;
     }
```

### d5c3

Linked figure: 19/845, 116/112 B.

```diff
--- BASE/src/main/game_80031618.c
+++ d5c3/src/main/game_80031618.c
@@ -13,10 +13,9 @@
         }
-    } else {
-        s32 signed_limit = (s16)limit;
-
-        step = current - 0x1000;
-        if (0x1000 - target >= signed_limit) {
-            step = -limit;
-        }
+        goto done;
     }
+    step = current - 0x1000;
+    if (0x1000 - target >= (s16)limit) {
+        step = -limit;
+    }
+done:
     return (s16)step;
```

### d5c4

Linked figure: 8/105, 112/112 B (unchanged).

```diff
--- BASE/src/main/game_80031618.c
+++ d5c4/src/main/game_80031618.c
@@ -10,3 +10,3 @@
     if (target < 0x800) {
-        if (target < (s16)limit) {
+        if (target < (s16)step) {
             step = current;
```

## Effect_scale_step_fade

### esf-all-ifelse

Linked figure: 60/2605, 1064/1064 B.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-all-ifelse/src/main/game_80047318.c
@@ -12,3 +12,2 @@
     case 3:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -24,2 +23,6 @@
                 grey = fx->scale - 100;
+            else
+                grey = 0x80;
+        } else {
+            grey = 0x80;
         }
@@ -29,3 +32,2 @@
     case 1:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -38,2 +40,4 @@
             grey = fx->scale >> 1;
+        else
+            grey = 0x80;
         colour = (u32)grey;
@@ -57,3 +61,2 @@
     case 4:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -69,2 +72,6 @@
                 grey = fx->scale >> 3;
+            else
+                grey = 0x80;
+        } else {
+            grey = 0x80;
         }
```

### esf-all-keepinit-else

Linked figure: 60/2885, 1064/1064 B.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-all-keepinit-else/src/main/game_80047318.c
@@ -24,2 +24,4 @@
                 grey = fx->scale - 100;
+            else
+                grey = 0x80;
         }
@@ -38,2 +40,4 @@
             grey = fx->scale >> 1;
+        else
+            grey = 0x80;
         colour = (u32)grey;
@@ -69,2 +73,4 @@
                 grey = fx->scale >> 3;
+            else
+                grey = 0x80;
         }
```

### esf-c0-ifelse

Linked figure: 72/3080, 1064/1064 B.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-c0-ifelse/src/main/game_80047318.c
@@ -12,3 +12,2 @@
     case 3:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -24,2 +23,6 @@
                 grey = fx->scale - 100;
+            else
+                grey = 0x80;
+        } else {
+            grey = 0x80;
         }
```

### esf-c0-keepinit-else

Linked figure: 72/3220, 1064/1064 B.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-c0-keepinit-else/src/main/game_80047318.c
@@ -24,2 +24,4 @@
                 grey = fx->scale - 100;
+            else
+                grey = 0x80;
         }
```

### esf-c0-tern-keepinit

Linked figure: 72/3220, 1064/1064 B.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-c0-tern-keepinit/src/main/game_80047318.c
@@ -22,4 +22,3 @@
             motion->speed = -10;
-            if (fx->scale < 0x100)
-                grey = fx->scale - 100;
+            grey = fx->scale < 0x100 ? fx->scale - 100 : 0x80;
         }
```

### esf-ifelse+c26

Linked figure: 40/1590, 1080/1064 B.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-ifelse+c26/src/main/game_80047318.c
@@ -12,3 +12,2 @@
     case 3:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -24,2 +23,6 @@
                 grey = fx->scale - 100;
+            else
+                grey = 0x80;
+        } else {
+            grey = 0x80;
         }
@@ -29,3 +32,2 @@
     case 1:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -38,2 +40,4 @@
             grey = fx->scale >> 1;
+        else
+            grey = 0x80;
         colour = (u32)grey;
@@ -42,3 +46,2 @@
     case 2:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -52,2 +55,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
@@ -57,3 +62,2 @@
     case 4:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -69,2 +73,6 @@
                 grey = fx->scale >> 3;
+            else
+                grey = 0x80;
+        } else {
+            grey = 0x80;
         }
@@ -87,3 +95,2 @@
     case 6:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -93,2 +100,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
```

### esf-inv+c26

Linked figure: 37/1530, 1080/1064 B.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-inv+c26/src/main/game_80047318.c
@@ -12,3 +12,2 @@
     case 3:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -22,4 +21,8 @@
             motion->speed = -10;
-            if (fx->scale < 0x100)
+            if (fx->scale >= 0x100)
+                grey = 0x80;
+            else
                 grey = fx->scale - 100;
+        } else {
+            grey = 0x80;
         }
@@ -29,3 +32,2 @@
     case 1:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -36,3 +38,5 @@
         }
-        if (motion->speed <= 0 && fx->scale < 0x100)
+        if (motion->speed > 0 || fx->scale >= 0x100)
+            grey = 0x80;
+        else
             grey = fx->scale >> 1;
@@ -42,3 +46,2 @@
     case 2:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -52,2 +55,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
@@ -57,3 +62,2 @@
     case 4:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -67,4 +71,8 @@
             motion->speed = -20;
-            if (fx->scale <= 0x400)
+            if (fx->scale > 0x400)
+                grey = 0x80;
+            else
                 grey = fx->scale >> 3;
+        } else {
+            grey = 0x80;
         }
@@ -87,3 +95,2 @@
     case 6:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -93,2 +100,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
```

### esf-inv-c1A+c26

Linked figure: 34/1070, 1080/1064 B.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-inv-c1A+c26/src/main/game_80047318.c
@@ -12,3 +12,2 @@
     case 3:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -22,4 +21,8 @@
             motion->speed = -10;
-            if (fx->scale < 0x100)
+            if (fx->scale >= 0x100)
+                grey = 0x80;
+            else
                 grey = fx->scale - 100;
+        } else {
+            grey = 0x80;
         }
@@ -29,3 +32,2 @@
     case 1:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -38,2 +40,4 @@
             grey = fx->scale >> 1;
+        else
+            grey = 0x80;
         colour = (u32)grey;
@@ -42,3 +46,2 @@
     case 2:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -52,2 +55,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
@@ -57,3 +62,2 @@
     case 4:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -67,4 +71,8 @@
             motion->speed = -20;
-            if (fx->scale <= 0x400)
+            if (fx->scale > 0x400)
+                grey = 0x80;
+            else
                 grey = fx->scale >> 3;
+        } else {
+            grey = 0x80;
         }
@@ -87,3 +95,2 @@
     case 6:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -93,2 +100,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
```

### esf-inv

Linked figure: 57/2405, 1064/1064 B.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-inv/src/main/game_80047318.c
@@ -12,3 +12,2 @@
     case 3:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -22,4 +21,8 @@
             motion->speed = -10;
-            if (fx->scale < 0x100)
+            if (fx->scale >= 0x100)
+                grey = 0x80;
+            else
                 grey = fx->scale - 100;
+        } else {
+            grey = 0x80;
         }
@@ -29,3 +32,2 @@
     case 1:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -36,3 +38,5 @@
         }
-        if (motion->speed <= 0 && fx->scale < 0x100)
+        if (motion->speed > 0 || fx->scale >= 0x100)
+            grey = 0x80;
+        else
             grey = fx->scale >> 1;
@@ -57,3 +61,2 @@
     case 4:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -67,4 +70,8 @@
             motion->speed = -20;
-            if (fx->scale <= 0x400)
+            if (fx->scale > 0x400)
+                grey = 0x80;
+            else
                 grey = fx->scale >> 3;
+        } else {
+            grey = 0x80;
         }
```

### esf-tail-chain

Linked figure: 14/70 nonmatching view (i lines only), 1064/1064 B; real link MATCH with ps1ops.h included (promoted).

Prerequisite: `esf-pre-include` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-tail-chain/src/main/game_80047318.c
@@ -6,3 +6,2 @@
     u32 colour;
-    u32 *matrix;

@@ -12,3 +11,2 @@
     case 3:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -22,4 +20,8 @@
             motion->speed = -10;
-            if (fx->scale < 0x100)
+            if (fx->scale >= 0x100)
+                grey = 0x80;
+            else
                 grey = fx->scale - 100;
+        } else {
+            grey = 0x80;
         }
@@ -29,3 +31,2 @@
     case 1:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -38,2 +39,4 @@
             grey = fx->scale >> 1;
+        else
+            grey = 0x80;
         colour = (u32)grey;
@@ -42,3 +45,2 @@
     case 2:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -52,2 +54,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
@@ -57,3 +61,2 @@
     case 4:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -67,4 +70,8 @@
             motion->speed = -20;
-            if (fx->scale <= 0x400)
+            if (fx->scale > 0x400)
+                grey = 0x80;
+            else
                 grey = fx->scale >> 3;
+        } else {
+            grey = 0x80;
         }
@@ -87,3 +94,2 @@
     case 6:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -93,2 +99,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
@@ -102,9 +110,11 @@
     }
-    /* Packed clears include matrix padding; typing the first diagonal too gives 157 lines off. */
-    matrix = (u32 *)(rec + 0x18); /* PS1-layout */
-    matrix[0] = matrix[2] = matrix[4] = 0x1000;
-    matrix[1] = matrix[3] = matrix[5] = matrix[6] = matrix[7] = 0;
-    *(u16 *)(rec + 0x18) = fx->scale; /* PS1-layout */
-    fx->mat.m[1][1] = fx->scale;
-    fx->mat.m[2][2] = fx->scale;
+    PS1_SET_HALF_PAIR_WORD(fx->mat.m[0][0], fx->mat.m[0][1], 0x1000);
+    PS1_SET_HALF_PAIR_WORD(fx->mat.m[1][1], fx->mat.m[1][2], 0x1000);
+    PS1_SET_MATRIX_PAD_WORD(fx->mat, 0x1000);
+    PS1_SET_HALF_PAIR_WORD(fx->mat.m[0][2], fx->mat.m[1][0], 0);
+    PS1_SET_HALF_PAIR_WORD(fx->mat.m[2][0], fx->mat.m[2][1], 0);
+    fx->mat.t[0] = 0;
+    fx->mat.t[1] = 0;
+    fx->mat.t[2] = 0;
+    fx->mat.m[0][0] = fx->mat.m[1][1] = fx->mat.m[2][2] = fx->scale;
     fx->angle++;
```

### esf-tail-rot

Linked figure: 14/70, 1064/1064 B (with ps1ops.h).

Prerequisite: `esf-pre-include` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-tail-rot/src/main/game_80047318.c
@@ -6,3 +6,2 @@
     u32 colour;
-    u32 *matrix;

@@ -12,3 +11,2 @@
     case 3:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -22,4 +20,8 @@
             motion->speed = -10;
-            if (fx->scale < 0x100)
+            if (fx->scale >= 0x100)
+                grey = 0x80;
+            else
                 grey = fx->scale - 100;
+        } else {
+            grey = 0x80;
         }
@@ -29,3 +31,2 @@
     case 1:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -38,2 +39,4 @@
             grey = fx->scale >> 1;
+        else
+            grey = 0x80;
         colour = (u32)grey;
@@ -42,3 +45,2 @@
     case 2:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -52,2 +54,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
@@ -57,3 +61,2 @@
     case 4:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -67,4 +70,8 @@
             motion->speed = -20;
-            if (fx->scale <= 0x400)
+            if (fx->scale > 0x400)
+                grey = 0x80;
+            else
                 grey = fx->scale >> 3;
+        } else {
+            grey = 0x80;
         }
@@ -87,3 +94,2 @@
     case 6:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -93,2 +99,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
@@ -102,9 +110,8 @@
     }
-    /* Packed clears include matrix padding; typing the first diagonal too gives 157 lines off. */
-    matrix = (u32 *)(rec + 0x18); /* PS1-layout */
-    matrix[0] = matrix[2] = matrix[4] = 0x1000;
-    matrix[1] = matrix[3] = matrix[5] = matrix[6] = matrix[7] = 0;
-    *(u16 *)(rec + 0x18) = fx->scale; /* PS1-layout */
-    fx->mat.m[1][1] = fx->scale;
-    fx->mat.m[2][2] = fx->scale;
+    PS1_SET_MATRIX_ROT_WORDS(fx->mat, 0x1000, 0, 0x1000, 0, 0);
+    PS1_SET_MATRIX_PAD_WORD(fx->mat, 0x1000);
+    fx->mat.t[0] = 0;
+    fx->mat.t[1] = 0;
+    fx->mat.t[2] = 0;
+    fx->mat.m[0][0] = fx->mat.m[1][1] = fx->mat.m[2][2] = fx->scale;
     fx->angle++;
```

### esf-tail-seq

Linked figure: 111/1155, 1072/1064 B (with ps1ops.h).

Prerequisite: `esf-pre-include` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-tail-seq/src/main/game_80047318.c
@@ -6,3 +6,2 @@
     u32 colour;
-    u32 *matrix;

@@ -12,3 +11,2 @@
     case 3:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -22,4 +20,8 @@
             motion->speed = -10;
-            if (fx->scale < 0x100)
+            if (fx->scale >= 0x100)
+                grey = 0x80;
+            else
                 grey = fx->scale - 100;
+        } else {
+            grey = 0x80;
         }
@@ -29,3 +31,2 @@
     case 1:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -38,2 +39,4 @@
             grey = fx->scale >> 1;
+        else
+            grey = 0x80;
         colour = (u32)grey;
@@ -42,3 +45,2 @@
     case 2:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -52,2 +54,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
@@ -57,3 +61,2 @@
     case 4:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -67,4 +70,8 @@
             motion->speed = -20;
-            if (fx->scale <= 0x400)
+            if (fx->scale > 0x400)
+                grey = 0x80;
+            else
                 grey = fx->scale >> 3;
+        } else {
+            grey = 0x80;
         }
@@ -87,3 +94,2 @@
     case 6:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -93,2 +99,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
@@ -102,7 +110,11 @@
     }
-    /* Packed clears include matrix padding; typing the first diagonal too gives 157 lines off. */
-    matrix = (u32 *)(rec + 0x18); /* PS1-layout */
-    matrix[0] = matrix[2] = matrix[4] = 0x1000;
-    matrix[1] = matrix[3] = matrix[5] = matrix[6] = matrix[7] = 0;
-    *(u16 *)(rec + 0x18) = fx->scale; /* PS1-layout */
+    PS1_SET_HALF_PAIR_WORD(fx->mat.m[0][0], fx->mat.m[0][1], 0x1000);
+    PS1_SET_HALF_PAIR_WORD(fx->mat.m[1][1], fx->mat.m[1][2], 0x1000);
+    PS1_SET_MATRIX_PAD_WORD(fx->mat, 0x1000);
+    PS1_SET_HALF_PAIR_WORD(fx->mat.m[0][2], fx->mat.m[1][0], 0);
+    PS1_SET_HALF_PAIR_WORD(fx->mat.m[2][0], fx->mat.m[2][1], 0);
+    fx->mat.t[0] = 0;
+    fx->mat.t[1] = 0;
+    fx->mat.t[2] = 0;
+    fx->mat.m[0][0] = fx->scale;
     fx->mat.m[1][1] = fx->scale;
```

### esf-tail-seqrev

Linked figure: 111/1160, 1072/1064 B (with ps1ops.h).

Prerequisite: `esf-pre-include` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-tail-seqrev/src/main/game_80047318.c
@@ -6,3 +6,2 @@
     u32 colour;
-    u32 *matrix;

@@ -12,3 +11,2 @@
     case 3:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -22,4 +20,8 @@
             motion->speed = -10;
-            if (fx->scale < 0x100)
+            if (fx->scale >= 0x100)
+                grey = 0x80;
+            else
                 grey = fx->scale - 100;
+        } else {
+            grey = 0x80;
         }
@@ -29,3 +31,2 @@
     case 1:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -38,2 +39,4 @@
             grey = fx->scale >> 1;
+        else
+            grey = 0x80;
         colour = (u32)grey;
@@ -42,3 +45,2 @@
     case 2:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -52,2 +54,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
@@ -57,3 +61,2 @@
     case 4:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -67,4 +70,8 @@
             motion->speed = -20;
-            if (fx->scale <= 0x400)
+            if (fx->scale > 0x400)
+                grey = 0x80;
+            else
                 grey = fx->scale >> 3;
+        } else {
+            grey = 0x80;
         }
@@ -87,3 +94,2 @@
     case 6:
-        grey = 0x80;
         motion->speed = (u16)motion->speed + (u16)motion->accel;
@@ -93,2 +99,4 @@
             grey = fx->fade <= 0x80 ? 0x80 - fx->fade : 0;
+        } else {
+            grey = 0x80;
         }
@@ -102,9 +110,13 @@
     }
-    /* Packed clears include matrix padding; typing the first diagonal too gives 157 lines off. */
-    matrix = (u32 *)(rec + 0x18); /* PS1-layout */
-    matrix[0] = matrix[2] = matrix[4] = 0x1000;
-    matrix[1] = matrix[3] = matrix[5] = matrix[6] = matrix[7] = 0;
-    *(u16 *)(rec + 0x18) = fx->scale; /* PS1-layout */
+    PS1_SET_HALF_PAIR_WORD(fx->mat.m[0][0], fx->mat.m[0][1], 0x1000);
+    PS1_SET_HALF_PAIR_WORD(fx->mat.m[1][1], fx->mat.m[1][2], 0x1000);
+    PS1_SET_MATRIX_PAD_WORD(fx->mat, 0x1000);
+    PS1_SET_HALF_PAIR_WORD(fx->mat.m[0][2], fx->mat.m[1][0], 0);
+    PS1_SET_HALF_PAIR_WORD(fx->mat.m[2][0], fx->mat.m[2][1], 0);
+    fx->mat.t[0] = 0;
+    fx->mat.t[1] = 0;
+    fx->mat.t[2] = 0;
+    fx->mat.m[2][2] = fx->scale;
     fx->mat.m[1][1] = fx->scale;
-    fx->mat.m[2][2] = fx->scale;
+    fx->mat.m[0][0] = fx->scale;
     fx->angle++;
```

## func_80031F84

### f31f84a

Linked figure: linked MATCH 308/308 B (promoted as FAKEMATCH(narrow-latch), commit 576ab5c8a0).

```diff
--- BASE/src/main/game_80031618.c
+++ f31f84a/src/main/game_80031618.c
@@ -3,2 +3,3 @@
     s32 target_bearing;
+    u16 sectors = quadrants;

@@ -9,3 +10,3 @@
     }
-    if ((quadrants & 0xFFFF) == 0) {
+    if (sectors == 0) {
         s32 bearing = (s16)target_bearing;
```

## Memory_clear_mask_bits

### mcm1

Linked figure: 7/625, 44/52 B.

```diff
--- BASE/src/main/game_80017618.c
+++ mcm1/src/main/game_80017618.c
@@ -2,10 +2,6 @@
     s32 *end = src + 0x40;
-    s32 ones = -1;
-    s32 a, b;

     do {
-        a = *src;
-        b = *dst;
-        a = a & b;
-        *dst = b & (a ^ ones);
+        s32 b = *dst;
+        *dst = b & ~(*src & b);
         src++;
```

### mcm2

Linked figure: 11/1240, 52/52 B.

```diff
--- BASE/src/main/game_80017618.c
+++ mcm2/src/main/game_80017618.c
@@ -1,13 +1,8 @@
 void Memory_clear_mask_bits(s32 *src, s32 *dst) {
-    s32 *end = src + 0x40;
-    s32 ones = -1;
-    s32 a, b;
+    s32 i;

-    do {
-        a = *src;
-        b = *dst;
-        a = a & b;
-        *dst = b & (a ^ ones);
-        src++;
-        dst++;
-    } while (end != src);
+    for (i = 0; i < 0x40; i++) {
+        s32 a = src[i];
+        s32 b = dst[i];
+        dst[i] = b & ((a & b) ^ -1);
+    }
```

## Memory_range_zero

### mrz1

Linked figure: 2/300, 24/20 B.

```diff
--- BASE/src/main/game_80017618.c
+++ mrz1/src/main/game_80017618.c
@@ -4,5 +4,9 @@

-    do {
+    for (;;) {
         *p = 0;
         PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+        if (p == end) {
+            return;
+        }
+        p++;
+    }
```

### mrz2

Linked figure: 2/300, 24/20 B.

```diff
--- BASE/src/main/game_80017618.c
+++ mrz2/src/main/game_80017618.c
@@ -7,2 +7,6 @@
         PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+        if (end == p) {
+            return;
+        }
+        p++;
+    } while (1);
```

### mrz3

Linked figure: 2/300, 24/20 B.

```diff
--- BASE/src/main/game_80017618.c
+++ mrz3/src/main/game_80017618.c
@@ -4,5 +4,8 @@

-    do {
-        *p = 0;
-        PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+loop:
+    *p = 0;
+    PC_HOOK(cpu_clear_word);
+    if (end != p) {
+        p++;
+        goto loop;
+    }
```

### mrz4

Linked figure: 2/300, 24/20 B.

```diff
--- BASE/src/main/game_80017618.c
+++ mrz4/src/main/game_80017618.c
@@ -7,2 +7,2 @@
         PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+    } while (end != p && (p++, 1));
```

### mrz5

Linked figure: 4/275, 28/20 B.

```diff
--- BASE/src/main/game_80017618.c
+++ mrz5/src/main/game_80017618.c
@@ -1,8 +1,10 @@
 void Memory_range_zero(void *first, void *last) {
-    u32 *p = first;
-    u32 *end = last;
+    u32 *p;

-    do {
+    for (p = first; ; p++) {
         *p = 0;
         PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+        if (p == (u32 *)last) {
+            break;
+        }
+    }
```

## Pool_reset_actor_pools

### pra-arrays

Linked figure: 107/5975, 580/680 B (pending words declared as incomplete arrays above the function).

Prerequisite: `pra-pre-arrays` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_8002D004.c
+++ pra-arrays/src/main/game_8002D004.c
@@ -12,3 +12,3 @@
     Pool_child_effect_in_use[0] = 0;
-    D_80098A60 = 0;
+    D_80098A60[0] = 0;
     for (i = 0; i < 0x10; i++) {
@@ -18,3 +18,3 @@
     D_800987E8[0] = 0;
-    D_8009880C = 0;
+    D_8009880C[0] = 0;
     for (i = 0; i < 0x10; i++) {
@@ -24,3 +24,3 @@
     D_80098B20[0] = 0;
-    D_80098B64 = 0;
+    D_80098B64[0] = 0;
     for (i = 0; i < 0x4; i++) {
@@ -30,3 +30,3 @@
     D_800987CC[0] = 0;
-    D_80098808 = 0;
+    D_80098808[0] = 0;
     for (i = 0; i < 0x20; i++) {
@@ -36,5 +36,5 @@
     Pool_class80_in_use[0] = 0;
-    D_8009883C = 0;
+    D_8009883C[0] = 0;
     D_800988C8[0] = 0;
-    D_800988CC = 0;
+    D_800988CC[0] = 0;
     for (i = 0; i < 0x40; i++) {
@@ -44,3 +44,3 @@
     Pool_classC0_in_use[0] = 0;
-    Pool_classC0_pending = 0;
+    Pool_classC0_pending[0] = 0;
     for (i = 0; i < 0x10; i++) {
@@ -50,3 +50,3 @@
     D_800989CC[0] = 0;
-    Pool_classE0_pending = 0;
+    Pool_classE0_pending[0] = 0;
     for (i = 0; i < 0x20; i++) {
```

### pra-tag+arrays+glob

Linked figure: 115/3969, 624/680 B (arrays declared above the function).

Prerequisite: `pra-pre-arrays` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_8002D004.c
+++ pra-tag+arrays+glob/src/main/game_8002D004.c
@@ -2,4 +2,5 @@
     u32 i;
+    u32 tag;
     if (with_players != 0) {
-        PL_WORK *players = (PL_WORK *)D_800B51B0;
+        tag = 0;
         Memory_range_zero(D_800B51B0, D_800B51B0 + 0xBE4 /* PS1-layout: inclusive last word of two complete player records */);
@@ -7,48 +8,55 @@
             /* Byte +1 is the player slot index, within PL_WORK.pad01. */
-            players[i].pad01[0] = i;
+            ((PL_WORK *)D_800B51B0)[i].pad01[0] = tag | i;
         }
     }
+    tag = 0x10;
     Memory_range_zero(D_800BFB20, D_800BFB20 + 0x10BC);
     Pool_child_effect_in_use[0] = 0;
-    D_80098A60 = 0;
+    D_80098A60[0] = 0;
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot10C *)D_800BFB20)[i].slot = 0x10 | i;
+        ((PoolSlot10C *)D_800BFB20)[i].slot = tag | i;
     }
+    tag = 0x20;
     Memory_range_zero(D_8009F108, D_8009F108 + 0x3BFC);
     D_800987E8[0] = 0;
-    D_8009880C = 0;
+    D_8009880C[0] = 0;
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot3C0 *)D_8009F108)[i].slot = 0x20 | i;
+        ((PoolSlot3C0 *)D_8009F108)[i].slot = tag | i;
     }
+    tag = 0x40;
     Memory_range_zero(D_800C3580, D_800C3580 + 0x168C);
     D_80098B20[0] = 0;
-    D_80098B64 = 0;
+    D_80098B64[0] = 0;
     for (i = 0; i < 0x4; i++) {
-        ((PoolSlot5A4 *)D_800C3580)[i].slot = 0x40 | i;
+        ((PoolSlot5A4 *)D_800C3580)[i].slot = tag | i;
     }
+    tag = 0x60;
     Memory_range_zero(D_8009CF88, D_8009CF88 + 0x217C);
     D_800987CC[0] = 0;
-    D_80098808 = 0;
+    D_80098808[0] = 0;
     for (i = 0; i < 0x20; i++) {
-        ((PoolSlot10C *)D_8009CF88)[i].slot = 0x60 | i;
+        ((PoolSlot10C *)D_8009CF88)[i].slot = tag | i;
     }
+    tag = 0x80;
     Memory_range_zero(Pool_class80_records, Pool_class80_records + 0x11FC);
     Pool_class80_in_use[0] = 0;
-    D_8009883C = 0;
+    D_8009883C[0] = 0;
     D_800988C8[0] = 0;
-    D_800988CC = 0;
+    D_800988CC[0] = 0;
     for (i = 0; i < 0x40; i++) {
-        ((PoolSlot48 *)Pool_class80_records)[i].slot = 0x80 | i;
+        ((PoolSlot48 *)Pool_class80_records)[i].slot = tag | i;
     }
+    tag = 0xC0;
     Memory_range_zero(Pool_classC0_records, Pool_classC0_records + 0x23C);
     Pool_classC0_in_use[0] = 0;
-    Pool_classC0_pending = 0;
+    Pool_classC0_pending[0] = 0;
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot24 *)Pool_classC0_records)[i].slot = 0xC0 | i;
+        ((PoolSlot24 *)Pool_classC0_records)[i].slot = tag | i;
     }
+    tag = 0xE0;
     Memory_range_zero(Pool_classE0_records, Pool_classE0_records + 0x9FC);
     D_800989CC[0] = 0;
-    Pool_classE0_pending = 0;
+    Pool_classE0_pending[0] = 0;
     for (i = 0; i < 0x20; i++) {
-        ((PoolSlot50 *)Pool_classE0_records)[i].slot = 0xE0 | i;
+        ((PoolSlot50 *)Pool_classE0_records)[i].slot = tag | i;
     }
```

### pra-tag+arrays

Linked figure: 115/3969, 624/680 B (arrays declared above the function).

Prerequisite: `pra-pre-arrays` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_8002D004.c
+++ pra-tag+arrays/src/main/game_8002D004.c
@@ -2,4 +2,6 @@
     u32 i;
+    u32 tag;
     if (with_players != 0) {
         PL_WORK *players = (PL_WORK *)D_800B51B0;
+        tag = 0;
         Memory_range_zero(D_800B51B0, D_800B51B0 + 0xBE4 /* PS1-layout: inclusive last word of two complete player records */);
@@ -7,48 +9,55 @@
             /* Byte +1 is the player slot index, within PL_WORK.pad01. */
-            players[i].pad01[0] = i;
+            players[i].pad01[0] = tag | i;
         }
     }
+    tag = 0x10;
     Memory_range_zero(D_800BFB20, D_800BFB20 + 0x10BC);
     Pool_child_effect_in_use[0] = 0;
-    D_80098A60 = 0;
+    D_80098A60[0] = 0;
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot10C *)D_800BFB20)[i].slot = 0x10 | i;
+        ((PoolSlot10C *)D_800BFB20)[i].slot = tag | i;
     }
+    tag = 0x20;
     Memory_range_zero(D_8009F108, D_8009F108 + 0x3BFC);
     D_800987E8[0] = 0;
-    D_8009880C = 0;
+    D_8009880C[0] = 0;
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot3C0 *)D_8009F108)[i].slot = 0x20 | i;
+        ((PoolSlot3C0 *)D_8009F108)[i].slot = tag | i;
     }
+    tag = 0x40;
     Memory_range_zero(D_800C3580, D_800C3580 + 0x168C);
     D_80098B20[0] = 0;
-    D_80098B64 = 0;
+    D_80098B64[0] = 0;
     for (i = 0; i < 0x4; i++) {
-        ((PoolSlot5A4 *)D_800C3580)[i].slot = 0x40 | i;
+        ((PoolSlot5A4 *)D_800C3580)[i].slot = tag | i;
     }
+    tag = 0x60;
     Memory_range_zero(D_8009CF88, D_8009CF88 + 0x217C);
     D_800987CC[0] = 0;
-    D_80098808 = 0;
+    D_80098808[0] = 0;
     for (i = 0; i < 0x20; i++) {
-        ((PoolSlot10C *)D_8009CF88)[i].slot = 0x60 | i;
+        ((PoolSlot10C *)D_8009CF88)[i].slot = tag | i;
     }
+    tag = 0x80;
     Memory_range_zero(Pool_class80_records, Pool_class80_records + 0x11FC);
     Pool_class80_in_use[0] = 0;
-    D_8009883C = 0;
+    D_8009883C[0] = 0;
     D_800988C8[0] = 0;
-    D_800988CC = 0;
+    D_800988CC[0] = 0;
     for (i = 0; i < 0x40; i++) {
-        ((PoolSlot48 *)Pool_class80_records)[i].slot = 0x80 | i;
+        ((PoolSlot48 *)Pool_class80_records)[i].slot = tag | i;
     }
+    tag = 0xC0;
     Memory_range_zero(Pool_classC0_records, Pool_classC0_records + 0x23C);
     Pool_classC0_in_use[0] = 0;
-    Pool_classC0_pending = 0;
+    Pool_classC0_pending[0] = 0;
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot24 *)Pool_classC0_records)[i].slot = 0xC0 | i;
+        ((PoolSlot24 *)Pool_classC0_records)[i].slot = tag | i;
     }
+    tag = 0xE0;
     Memory_range_zero(Pool_classE0_records, Pool_classE0_records + 0x9FC);
     D_800989CC[0] = 0;
-    Pool_classE0_pending = 0;
+    Pool_classE0_pending[0] = 0;
     for (i = 0; i < 0x20; i++) {
-        ((PoolSlot50 *)Pool_classE0_records)[i].slot = 0xE0 | i;
+        ((PoolSlot50 *)Pool_classE0_records)[i].slot = tag | i;
     }
```

### pra-tag-s32+arrays

Linked figure: 115/3969, 624/680 B (arrays declared above the function).

Prerequisite: `pra-pre-arrays` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_8002D004.c
+++ pra-tag-s32+arrays/src/main/game_8002D004.c
@@ -2,4 +2,6 @@
     u32 i;
+    s32 tag;
     if (with_players != 0) {
         PL_WORK *players = (PL_WORK *)D_800B51B0;
+        tag = 0;
         Memory_range_zero(D_800B51B0, D_800B51B0 + 0xBE4 /* PS1-layout: inclusive last word of two complete player records */);
@@ -7,48 +9,55 @@
             /* Byte +1 is the player slot index, within PL_WORK.pad01. */
-            players[i].pad01[0] = i;
+            players[i].pad01[0] = tag | i;
         }
     }
+    tag = 0x10;
     Memory_range_zero(D_800BFB20, D_800BFB20 + 0x10BC);
     Pool_child_effect_in_use[0] = 0;
-    D_80098A60 = 0;
+    D_80098A60[0] = 0;
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot10C *)D_800BFB20)[i].slot = 0x10 | i;
+        ((PoolSlot10C *)D_800BFB20)[i].slot = tag | i;
     }
+    tag = 0x20;
     Memory_range_zero(D_8009F108, D_8009F108 + 0x3BFC);
     D_800987E8[0] = 0;
-    D_8009880C = 0;
+    D_8009880C[0] = 0;
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot3C0 *)D_8009F108)[i].slot = 0x20 | i;
+        ((PoolSlot3C0 *)D_8009F108)[i].slot = tag | i;
     }
+    tag = 0x40;
     Memory_range_zero(D_800C3580, D_800C3580 + 0x168C);
     D_80098B20[0] = 0;
-    D_80098B64 = 0;
+    D_80098B64[0] = 0;
     for (i = 0; i < 0x4; i++) {
-        ((PoolSlot5A4 *)D_800C3580)[i].slot = 0x40 | i;
+        ((PoolSlot5A4 *)D_800C3580)[i].slot = tag | i;
     }
+    tag = 0x60;
     Memory_range_zero(D_8009CF88, D_8009CF88 + 0x217C);
     D_800987CC[0] = 0;
-    D_80098808 = 0;
+    D_80098808[0] = 0;
     for (i = 0; i < 0x20; i++) {
-        ((PoolSlot10C *)D_8009CF88)[i].slot = 0x60 | i;
+        ((PoolSlot10C *)D_8009CF88)[i].slot = tag | i;
     }
+    tag = 0x80;
     Memory_range_zero(Pool_class80_records, Pool_class80_records + 0x11FC);
     Pool_class80_in_use[0] = 0;
-    D_8009883C = 0;
+    D_8009883C[0] = 0;
     D_800988C8[0] = 0;
-    D_800988CC = 0;
+    D_800988CC[0] = 0;
     for (i = 0; i < 0x40; i++) {
-        ((PoolSlot48 *)Pool_class80_records)[i].slot = 0x80 | i;
+        ((PoolSlot48 *)Pool_class80_records)[i].slot = tag | i;
     }
+    tag = 0xC0;
     Memory_range_zero(Pool_classC0_records, Pool_classC0_records + 0x23C);
     Pool_classC0_in_use[0] = 0;
-    Pool_classC0_pending = 0;
+    Pool_classC0_pending[0] = 0;
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot24 *)Pool_classC0_records)[i].slot = 0xC0 | i;
+        ((PoolSlot24 *)Pool_classC0_records)[i].slot = tag | i;
     }
+    tag = 0xE0;
     Memory_range_zero(Pool_classE0_records, Pool_classE0_records + 0x9FC);
     D_800989CC[0] = 0;
-    Pool_classE0_pending = 0;
+    Pool_classE0_pending[0] = 0;
     for (i = 0; i < 0x20; i++) {
-        ((PoolSlot50 *)Pool_classE0_records)[i].slot = 0xE0 | i;
+        ((PoolSlot50 *)Pool_classE0_records)[i].slot = tag | i;
     }
```

### pra-tag

Linked figure: 122/4824, 592/680 B.

```diff
--- BASE/src/main/game_8002D004.c
+++ pra-tag/src/main/game_8002D004.c
@@ -2,4 +2,6 @@
     u32 i;
+    u32 tag;
     if (with_players != 0) {
         PL_WORK *players = (PL_WORK *)D_800B51B0;
+        tag = 0;
         Memory_range_zero(D_800B51B0, D_800B51B0 + 0xBE4 /* PS1-layout: inclusive last word of two complete player records */);
@@ -7,5 +9,6 @@
             /* Byte +1 is the player slot index, within PL_WORK.pad01. */
-            players[i].pad01[0] = i;
+            players[i].pad01[0] = tag | i;
         }
     }
+    tag = 0x10;
     Memory_range_zero(D_800BFB20, D_800BFB20 + 0x10BC);
@@ -14,4 +17,5 @@
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot10C *)D_800BFB20)[i].slot = 0x10 | i;
+        ((PoolSlot10C *)D_800BFB20)[i].slot = tag | i;
     }
+    tag = 0x20;
     Memory_range_zero(D_8009F108, D_8009F108 + 0x3BFC);
@@ -20,4 +24,5 @@
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot3C0 *)D_8009F108)[i].slot = 0x20 | i;
+        ((PoolSlot3C0 *)D_8009F108)[i].slot = tag | i;
     }
+    tag = 0x40;
     Memory_range_zero(D_800C3580, D_800C3580 + 0x168C);
@@ -26,4 +31,5 @@
     for (i = 0; i < 0x4; i++) {
-        ((PoolSlot5A4 *)D_800C3580)[i].slot = 0x40 | i;
+        ((PoolSlot5A4 *)D_800C3580)[i].slot = tag | i;
     }
+    tag = 0x60;
     Memory_range_zero(D_8009CF88, D_8009CF88 + 0x217C);
@@ -32,4 +38,5 @@
     for (i = 0; i < 0x20; i++) {
-        ((PoolSlot10C *)D_8009CF88)[i].slot = 0x60 | i;
+        ((PoolSlot10C *)D_8009CF88)[i].slot = tag | i;
     }
+    tag = 0x80;
     Memory_range_zero(Pool_class80_records, Pool_class80_records + 0x11FC);
@@ -40,4 +47,5 @@
     for (i = 0; i < 0x40; i++) {
-        ((PoolSlot48 *)Pool_class80_records)[i].slot = 0x80 | i;
+        ((PoolSlot48 *)Pool_class80_records)[i].slot = tag | i;
     }
+    tag = 0xC0;
     Memory_range_zero(Pool_classC0_records, Pool_classC0_records + 0x23C);
@@ -46,4 +54,5 @@
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot24 *)Pool_classC0_records)[i].slot = 0xC0 | i;
+        ((PoolSlot24 *)Pool_classC0_records)[i].slot = tag | i;
     }
+    tag = 0xE0;
     Memory_range_zero(Pool_classE0_records, Pool_classE0_records + 0x9FC);
@@ -52,3 +61,3 @@
     for (i = 0; i < 0x20; i++) {
-        ((PoolSlot50 *)Pool_classE0_records)[i].slot = 0xE0 | i;
+        ((PoolSlot50 *)Pool_classE0_records)[i].slot = tag | i;
     }
```

## Start_pair_digits_draw

### spd-cpl+giv

Linked figure: 64/2760, 252/236 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ spd-cpl+giv/src/main/game_8005ECE0.c
@@ -3,3 +3,2 @@
     s32 i;
-    u32 position = xy + (u32)rightmost * 7;
     for (i = rightmost; i >= 0; i--) {
@@ -8,6 +7,5 @@
             u32 *packet = PS1_P(u32, prim);
-            catPrim(packet, packet + 5);
-            setlen(packet, 4);
+            catPrimLen(packet, packet + 5, 4);
             packet[1] = 0x64808080;
-            packet[2] = position;
+            packet[2] = xy + (u32)i * 7;
             packet[4] = 0x80006;
@@ -16,3 +14,2 @@
         }
-        position -= 7;
         value /= 10;
```

### spd-cpl+giv2

Linked figure: 64/2760, 252/236 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ spd-cpl+giv2/src/main/game_8005ECE0.c
@@ -3,3 +3,2 @@
     s32 i;
-    u32 position = xy + (u32)rightmost * 7;
     for (i = rightmost; i >= 0; i--) {
@@ -8,6 +7,5 @@
             u32 *packet = PS1_P(u32, prim);
-            catPrim(packet, packet + 5);
-            setlen(packet, 4);
+            catPrimLen(packet, packet + 5, 4);
             packet[1] = 0x64808080;
-            packet[2] = position;
+            packet[2] = xy + i * 7;
             packet[4] = 0x80006;
@@ -16,3 +14,2 @@
         }
-        position -= 7;
         value /= 10;
```

### spd-cpl

Linked figure: 66/3645, 252/236 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ spd-cpl/src/main/game_8005ECE0.c
@@ -8,4 +8,3 @@
             u32 *packet = PS1_P(u32, prim);
-            catPrim(packet, packet + 5);
-            setlen(packet, 4);
+            catPrimLen(packet, packet + 5, 4);
             packet[1] = 0x64808080;
```

### spd-flags-locals

Linked figure: 67/4400, 248/236 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ spd-flags-locals/src/main/game_8005ECE0.c
@@ -3,11 +3,11 @@
     s32 i;
-    u32 position = xy + (u32)rightmost * 7;
+    s32 all = flags & 0x200;
+    s32 blank = flags & 0x100;
     for (i = rightmost; i >= 0; i--) {
         s32 digit = value % 10;
-        if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
+        if (!((i != rightmost || all) && value == 0 && blank)) {
             u32 *packet = PS1_P(u32, prim);
-            catPrim(packet, packet + 5);
-            setlen(packet, 4);
+            catPrimLen(packet, packet + 5, 4);
             packet[1] = 0x64808080;
-            packet[2] = position;
+            packet[2] = xy + (u32)i * 7;
             packet[4] = 0x80006;
@@ -16,3 +16,2 @@
         }
-        position -= 7;
         value /= 10;
```

### spd-giv

Linked figure: 55/3470, 248/236 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ spd-giv/src/main/game_8005ECE0.c
@@ -3,3 +3,2 @@
     s32 i;
-    u32 position = xy + (u32)rightmost * 7;
     for (i = rightmost; i >= 0; i--) {
@@ -11,3 +10,3 @@
             packet[1] = 0x64808080;
-            packet[2] = position;
+            packet[2] = xy + (u32)i * 7;
             packet[4] = 0x80006;
@@ -16,3 +15,2 @@
         }
-        position -= 7;
         value /= 10;
```

### spd-guard-do

Linked figure: 64/2760, 252/236 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ spd-guard-do/src/main/game_8005ECE0.c
@@ -3,17 +3,18 @@
     s32 i;
-    u32 position = xy + (u32)rightmost * 7;
-    for (i = rightmost; i >= 0; i--) {
-        s32 digit = value % 10;
-        if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
-            u32 *packet = PS1_P(u32, prim);
-            catPrim(packet, packet + 5);
-            setlen(packet, 4);
-            packet[1] = 0x64808080;
-            packet[2] = position;
-            packet[4] = 0x80006;
-            packet[3] = 0x3E82C000u | ((u32)digit * 8);
-            prim += 20;
-        }
-        position -= 7;
-        value /= 10;
+    i = rightmost;
+    if (i >= 0) {
+        do {
+            s32 digit = value % 10;
+            if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
+                u32 *packet = PS1_P(u32, prim);
+                catPrimLen(packet, packet + 5, 4);
+                packet[1] = 0x64808080;
+                packet[2] = xy + (u32)i * 7;
+                packet[4] = 0x80006;
+                packet[3] = 0x3E82C000u | ((u32)digit * 8);
+                prim += 20;
+            }
+            value /= 10;
+            i--;
+        } while (i >= 0);
     }
```

### spd-pkt-outer

Linked figure: 64/2760, 252/236 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ spd-pkt-outer/src/main/game_8005ECE0.c
@@ -3,3 +3,3 @@
     s32 i;
-    u32 position = xy + (u32)rightmost * 7;
+    u32 *packet;
     for (i = rightmost; i >= 0; i--) {
@@ -7,7 +7,6 @@
         if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
-            u32 *packet = PS1_P(u32, prim);
-            catPrim(packet, packet + 5);
-            setlen(packet, 4);
+            packet = PS1_P(u32, prim);
+            catPrimLen(packet, packet + 5, 4);
             packet[1] = 0x64808080;
-            packet[2] = position;
+            packet[2] = xy + (u32)i * 7;
             packet[4] = 0x80006;
@@ -16,3 +15,2 @@
         }
-        position -= 7;
         value /= 10;
```

### spd-prim-copy

Linked figure: 65/3355, 252/236 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ spd-prim-copy/src/main/game_8005ECE0.c
@@ -1,5 +1,5 @@
-u32 Start_pair_digits_draw(u32 prim, u32 xy, s32 value, s32 flags) {
+u32 Start_pair_digits_draw(u32 prim_in, u32 xy, s32 value, s32 flags) {
     s32 rightmost = (flags & 0xFF) - 1;
     s32 i;
-    u32 position = xy + (u32)rightmost * 7;
+    u32 prim = prim_in;
     for (i = rightmost; i >= 0; i--) {
@@ -8,6 +8,5 @@
             u32 *packet = PS1_P(u32, prim);
-            catPrim(packet, packet + 5);
-            setlen(packet, 4);
+            catPrimLen(packet, packet + 5, 4);
             packet[1] = 0x64808080;
-            packet[2] = position;
+            packet[2] = xy + (u32)i * 7;
             packet[4] = 0x80006;
@@ -16,3 +15,2 @@
         }
-        position -= 7;
         value /= 10;
```

### spd-vcopy-u

Linked figure: 65/3355, 252/236 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ spd-vcopy-u/src/main/game_8005ECE0.c
@@ -3,11 +3,11 @@
     s32 i;
-    u32 position = xy + (u32)rightmost * 7;
+    s32 v;
+    v = value;
     for (i = rightmost; i >= 0; i--) {
-        s32 digit = value % 10;
-        if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
+        s32 digit = v % 10;
+        if (!((i != rightmost || (flags & 0x200)) && v == 0 && (flags & 0x100))) {
             u32 *packet = PS1_P(u32, prim);
-            catPrim(packet, packet + 5);
-            setlen(packet, 4);
+            catPrimLen(packet, packet + 5, 4);
             packet[1] = 0x64808080;
-            packet[2] = position;
+            packet[2] = xy + (u32)i * 7;
             packet[4] = 0x80006;
@@ -16,4 +16,3 @@
         }
-        position -= 7;
-        value /= 10;
+        v /= 10;
     }
```

### spd-vcopy

Linked figure: 65/3355, 252/236 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ spd-vcopy/src/main/game_8005ECE0.c
@@ -3,11 +3,10 @@
     s32 i;
-    u32 position = xy + (u32)rightmost * 7;
+    s32 v = value;
     for (i = rightmost; i >= 0; i--) {
-        s32 digit = value % 10;
-        if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
+        s32 digit = v % 10;
+        if (!((i != rightmost || (flags & 0x200)) && v == 0 && (flags & 0x100))) {
             u32 *packet = PS1_P(u32, prim);
-            catPrim(packet, packet + 5);
-            setlen(packet, 4);
+            catPrimLen(packet, packet + 5, 4);
             packet[1] = 0x64808080;
-            packet[2] = position;
+            packet[2] = xy + (u32)i * 7;
             packet[4] = 0x80006;
@@ -16,4 +15,3 @@
         }
-        position -= 7;
-        value /= 10;
+        v /= 10;
     }
```

### spd-while

Linked figure: 64/2760, 252/236 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ spd-while/src/main/game_8005ECE0.c
@@ -3,4 +3,4 @@
     s32 i;
-    u32 position = xy + (u32)rightmost * 7;
-    for (i = rightmost; i >= 0; i--) {
+    i = rightmost;
+    while (i >= 0) {
         s32 digit = value % 10;
@@ -8,6 +8,5 @@
             u32 *packet = PS1_P(u32, prim);
-            catPrim(packet, packet + 5);
-            setlen(packet, 4);
+            catPrimLen(packet, packet + 5, 4);
             packet[1] = 0x64808080;
-            packet[2] = position;
+            packet[2] = xy + (u32)i * 7;
             packet[4] = 0x80006;
@@ -16,4 +15,4 @@
         }
-        position -= 7;
         value /= 10;
+        i--;
     }
```

## Stage_pickup_spray

### sps-2d-bt+sep

Linked figure: 23/625, 1032/1028 B (with the [][16] declaration).

Prerequisite: `sps-pre-rows-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-2d-bt+sep/src/main/game_80043F34.c
@@ -15,5 +15,6 @@

-    count = count_a;
-    if (count > 0x10) {
+    if (count_a > 0x10) {
         count = 0x10;
+    } else {
+        count = count_a;
     }
@@ -21,4 +22,4 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_a = Stage_pickup_spray_type_rows[row_a];
         rec = func_80031618();
@@ -61,5 +62,6 @@
     }
-    count = count_b;
-    if (count > 0x10) {
+    if (count_b > 0x10) {
         count = 0x10;
+    } else {
+        count = count_b;
     }
@@ -67,4 +69,4 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_b = Stage_pickup_spray_type_rows[row_b];
         rec = func_80031618();
```

### sps-2d-bt

Linked figure: 31/955, 1028/1028 B (with `extern u8 Stage_pickup_spray_type_rows[][16];`).

Prerequisite: `sps-pre-rows-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-2d-bt/src/main/game_80043F34.c
@@ -21,4 +21,4 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_a = Stage_pickup_spray_type_rows[row_a];
         rec = func_80031618();
@@ -67,4 +67,4 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_b = Stage_pickup_spray_type_rows[row_b];
         rec = func_80031618();
```

### sps-2d-inloop

Linked figure: 22/400, 1024/1028 B (with the [][16] declaration; only the count copy into s7 left).

Prerequisite: `sps-pre-rows-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-2d-inloop/src/main/game_80043F34.c
@@ -21,3 +21,2 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +34,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_a][type_roll & 0xF];
         if (type >= 5) {
@@ -67,3 +66,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +79,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_b][type_roll & 0xF];
         if (type >= 5) {
```

### sps-2d-top+sep

Linked figure: 31/1020, 1028/1028 B (with the [][16] declaration).

Prerequisite: `sps-pre-rows-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-2d-top+sep/src/main/game_80043F34.c
@@ -15,5 +15,6 @@

-    count = count_a;
-    if (count > 0x10) {
+    if (count_a > 0x10) {
         count = 0x10;
+    } else {
+        count = count_a;
     }
@@ -21,3 +22,3 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
+    types_a = Stage_pickup_spray_type_rows[row_a];
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -61,5 +62,6 @@
     }
-    count = count_b;
-    if (count > 0x10) {
+    if (count_b > 0x10) {
         count = 0x10;
+    } else {
+        count = count_b;
     }
@@ -67,3 +69,3 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
+    types_b = Stage_pickup_spray_type_rows[row_b];
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
```

### sps-2d-top

Linked figure: 32/1320, 1024/1028 B (with the [][16] declaration).

Prerequisite: `sps-pre-rows-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-2d-top/src/main/game_80043F34.c
@@ -21,3 +21,3 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
+    types_a = Stage_pickup_spray_type_rows[row_a];
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -67,3 +67,3 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
+    types_b = Stage_pickup_spray_type_rows[row_b];
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
```

### sps-body-top+sep

Linked figure: 23/625, 1032/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-body-top+sep/src/main/game_80043F34.c
@@ -15,5 +15,6 @@

-    count = count_a;
-    if (count > 0x10) {
+    if (count_a > 0x10) {
         count = 0x10;
+    } else {
+        count = count_a;
     }
@@ -21,4 +22,4 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_a = Stage_pickup_spray_type_rows + row_a * 16;
         rec = func_80031618();
@@ -61,5 +62,6 @@
     }
-    count = count_b;
-    if (count > 0x10) {
+    if (count_b > 0x10) {
         count = 0x10;
+    } else {
+        count = count_b;
     }
@@ -67,4 +69,4 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_b = Stage_pickup_spray_type_rows + row_b * 16;
         rec = func_80031618();
```

### sps-body-top

Linked figure: 31/955, 1028/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-body-top/src/main/game_80043F34.c
@@ -21,4 +21,4 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_a = Stage_pickup_spray_type_rows + row_a * 16;
         rec = func_80031618();
@@ -67,4 +67,4 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_b = Stage_pickup_spray_type_rows + row_b * 16;
         rec = func_80031618();
```

### sps-bt-amp

Linked figure: 31/955, 1028/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-bt-amp/src/main/game_80043F34.c
@@ -21,4 +21,4 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_a = &Stage_pickup_spray_type_rows[row_a * 16];
         rec = func_80031618();
@@ -67,4 +67,4 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_b = &Stage_pickup_spray_type_rows[row_b * 16];
         rec = func_80031618();
```

### sps-bt-amprev

Linked figure: 31/955, 1028/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-bt-amprev/src/main/game_80043F34.c
@@ -21,4 +21,4 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_a = &(row_a * 16)[Stage_pickup_spray_type_rows];
         rec = func_80031618();
@@ -67,4 +67,4 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_b = &(row_b * 16)[Stage_pickup_spray_type_rows];
         rec = func_80031618();
```

### sps-bt-rev

Linked figure: 31/955, 1028/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-bt-rev/src/main/game_80043F34.c
@@ -21,4 +21,4 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_a = row_a * 16 + Stage_pickup_spray_type_rows;
         rec = func_80031618();
@@ -67,4 +67,4 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_b = row_b * 16 + Stage_pickup_spray_type_rows;
         rec = func_80031618();
```

### sps-bt-shl

Linked figure: 31/955, 1028/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-bt-shl/src/main/game_80043F34.c
@@ -21,4 +21,4 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_a = Stage_pickup_spray_type_rows + (row_a << 4);
         rec = func_80031618();
@@ -67,4 +67,4 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+        types_b = Stage_pickup_spray_type_rows + (row_b << 4);
         rec = func_80031618();
```

### sps-for-init+sep

Linked figure: 31/1020, 1028/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-for-init+sep/src/main/game_80043F34.c
@@ -15,5 +15,6 @@

-    count = count_a;
-    if (count > 0x10) {
+    if (count_a > 0x10) {
         count = 0x10;
+    } else {
+        count = count_a;
     }
@@ -21,4 +22,3 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
-    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+    for (drop_index = 0, types_a = Stage_pickup_spray_type_rows + row_a * 16; drop_index < count; drop_index++, angle += step) {
         rec = func_80031618();
@@ -61,5 +61,6 @@
     }
-    count = count_b;
-    if (count > 0x10) {
+    if (count_b > 0x10) {
         count = 0x10;
+    } else {
+        count = count_b;
     }
@@ -67,4 +68,3 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
-    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+    for (drop_index = 0, types_b = Stage_pickup_spray_type_rows + row_b * 16; drop_index < count; drop_index++, angle += step) {
         rec = func_80031618();
```

### sps-for-init

Linked figure: 32/1320, 1024/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-for-init/src/main/game_80043F34.c
@@ -21,4 +21,3 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
-    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+    for (drop_index = 0, types_a = Stage_pickup_spray_type_rows + row_a * 16; drop_index < count; drop_index++, angle += step) {
         rec = func_80031618();
@@ -67,4 +66,3 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
-    for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
+    for (drop_index = 0, types_b = Stage_pickup_spray_type_rows + row_b * 16; drop_index < count; drop_index++, angle += step) {
         rec = func_80031618();
```

### sps-il-clampvar-a

Linked figure: 34/634, 1028/1028 B.

Prerequisite: `sps-pre-rows-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-il-clampvar-a/src/main/game_80043F34.c
@@ -15,9 +15,8 @@

+    if (count_a > 0x10) {
+        count_a = 0x10;
+    }
     count = count_a;
-    if (count > 0x10) {
-        count = 0x10;
-    }
     step = Stage_pickup_spray_angle_steps[count];
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +34,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_a][type_roll & 0xF];
         if (type >= 5) {
@@ -67,3 +66,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +79,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_b][type_roll & 0xF];
         if (type >= 5) {
```

### sps-il-nocount-a

Linked figure: 22/400, 1024/1028 B.

Prerequisite: `sps-pre-rows-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-il-nocount-a/src/main/game_80043F34.c
@@ -5,3 +5,3 @@
     u32 drop_index;
-    u32 count_a = spec & 0xFF;
+    u32 count_a;
     u32 row_a = (spec >> 8) & 0xFF;
@@ -15,3 +15,3 @@

-    count = count_a;
+    count = spec & 0xFF;
     if (count > 0x10) {
@@ -21,3 +21,2 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +34,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_a][type_roll & 0xF];
         if (type >= 5) {
@@ -67,3 +66,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +79,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_b][type_roll & 0xF];
         if (type >= 5) {
```

### sps-il-s32-count_a

Linked figure: 22/400, 1024/1028 B.

Prerequisite: `sps-pre-rows-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-il-s32-count_a/src/main/game_80043F34.c
@@ -5,3 +5,3 @@
     u32 drop_index;
-    u32 count_a = spec & 0xFF;
+    s32 count_a = spec & 0xFF;
     u32 row_a = (spec >> 8) & 0xFF;
@@ -21,3 +21,2 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +34,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_a][type_roll & 0xF];
         if (type >= 5) {
@@ -67,3 +66,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +79,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_b][type_roll & 0xF];
         if (type >= 5) {
```

### sps-il-sep-a

Linked figure: 19/95, 1028/1028 B: every remaining line a relocation or address shift (MATCH in the real link).

Prerequisite: `sps-pre-rows-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-il-sep-a/src/main/game_80043F34.c
@@ -15,5 +15,6 @@

-    count = count_a;
-    if (count > 0x10) {
+    if (count_a > 0x10) {
         count = 0x10;
+    } else {
+        count = count_a;
     }
@@ -21,3 +22,2 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +35,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_a][type_roll & 0xF];
         if (type >= 5) {
@@ -67,3 +67,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +80,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_b][type_roll & 0xF];
         if (type >= 5) {
```

### sps-il-sep-both

Linked figure: 19/95, 1028/1028 B: committed form (95387a62ac), diff.py MATCH, make check green.

Prerequisite: `sps-pre-rows-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-il-sep-both/src/main/game_80043F34.c
@@ -15,5 +15,6 @@

-    count = count_a;
-    if (count > 0x10) {
+    if (count_a > 0x10) {
         count = 0x10;
+    } else {
+        count = count_a;
     }
@@ -21,3 +22,2 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +35,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_a][type_roll & 0xF];
         if (type >= 5) {
@@ -61,5 +61,6 @@
     }
-    count = count_b;
-    if (count > 0x10) {
+    if (count_b > 0x10) {
         count = 0x10;
+    } else {
+        count = count_b;
     }
@@ -67,3 +68,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +81,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_b][type_roll & 0xF];
         if (type >= 5) {
```

### sps-il-tern-a

Linked figure: 25/820, 1028/1028 B.

Prerequisite: `sps-pre-rows-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-il-tern-a/src/main/game_80043F34.c
@@ -15,9 +15,5 @@

-    count = count_a;
-    if (count > 0x10) {
-        count = 0x10;
-    }
+    count = count_a > 0x10 ? 0x10 : count_a;
     step = Stage_pickup_spray_angle_steps[count];
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +31,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_a][type_roll & 0xF];
         if (type >= 5) {
@@ -67,3 +63,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +76,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_b][type_roll & 0xF];
         if (type >= 5) {
```

### sps-il-u8-count_a

Linked figure: 22/400, 1024/1028 B.

Prerequisite: `sps-pre-rows-2d` ([prerequisite edits](#prerequisite-edits-for-part-1)), applied before the hunks below.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-il-u8-count_a/src/main/game_80043F34.c
@@ -5,3 +5,3 @@
     u32 drop_index;
-    u32 count_a = spec & 0xFF;
+    u8 count_a = spec;
     u32 row_a = (spec >> 8) & 0xFF;
@@ -21,3 +21,2 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +34,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_a][type_roll & 0xF];
         if (type >= 5) {
@@ -67,3 +66,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +79,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_b][type_roll & 0xF];
         if (type >= 5) {
```

### sps-inloop-idx+sep

Linked figure: 71/2261, 1016/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-inloop-idx+sep/src/main/game_80043F34.c
@@ -15,5 +15,6 @@

-    count = count_a;
-    if (count > 0x10) {
+    if (count_a > 0x10) {
         count = 0x10;
+    } else {
+        count = count_a;
     }
@@ -21,3 +22,2 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +35,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_a * 16 + (type_roll & 0xF)];
         if (type >= 5) {
@@ -61,5 +61,6 @@
     }
-    count = count_b;
-    if (count > 0x10) {
+    if (count_b > 0x10) {
         count = 0x10;
+    } else {
+        count = count_b;
     }
@@ -67,3 +68,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +81,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_b * 16 + (type_roll & 0xF)];
         if (type >= 5) {
```

### sps-inloop-idx

Linked figure: 74/2566, 1012/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-inloop-idx/src/main/game_80043F34.c
@@ -21,3 +21,2 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +34,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_a * 16 + (type_roll & 0xF)];
         if (type >= 5) {
@@ -67,3 +66,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +79,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[row_b * 16 + (type_roll & 0xF)];
         if (type >= 5) {
```

### sps-inloop-idx2

Linked figure: 74/2566, 1012/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-inloop-idx2/src/main/game_80043F34.c
@@ -21,3 +21,2 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +34,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[(type_roll & 0xF) + row_a * 16];
         if (type >= 5) {
@@ -67,3 +66,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +79,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = Stage_pickup_spray_type_rows[(type_roll & 0xF) + row_b * 16];
         if (type >= 5) {
```

### sps-inloop-ptr+sep

Linked figure: 71/2261, 1016/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-inloop-ptr+sep/src/main/game_80043F34.c
@@ -15,5 +15,6 @@

-    count = count_a;
-    if (count > 0x10) {
+    if (count_a > 0x10) {
         count = 0x10;
+    } else {
+        count = count_a;
     }
@@ -21,3 +22,2 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +35,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = (Stage_pickup_spray_type_rows + row_a * 16)[type_roll & 0xF];
         if (type >= 5) {
@@ -61,5 +61,6 @@
     }
-    count = count_b;
-    if (count > 0x10) {
+    if (count_b > 0x10) {
         count = 0x10;
+    } else {
+        count = count_b;
     }
@@ -67,3 +68,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +81,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = (Stage_pickup_spray_type_rows + row_b * 16)[type_roll & 0xF];
         if (type >= 5) {
```

### sps-inloop-ptr

Linked figure: 74/2566, 1012/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-inloop-ptr/src/main/game_80043F34.c
@@ -21,3 +21,2 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +34,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = (Stage_pickup_spray_type_rows + row_a * 16)[type_roll & 0xF];
         if (type >= 5) {
@@ -67,3 +66,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +79,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = (Stage_pickup_spray_type_rows + row_b * 16)[type_roll & 0xF];
         if (type >= 5) {
```

### sps-inloop-ptr2

Linked figure: 74/2566, 1012/1028 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-inloop-ptr2/src/main/game_80043F34.c
@@ -21,3 +21,2 @@
     angle = rand() & 0xFFF;
-    types_a = Stage_pickup_spray_type_rows + row_a * 16; /* PS1-layout: the type rows of Stage_pickup_spray_type_rows are 16 bytes apart */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -35,3 +34,3 @@
         type_roll = rand();
-        type = types_a[type_roll & 0xF];
+        type = (row_a * 16 + Stage_pickup_spray_type_rows)[type_roll & 0xF];
         if (type >= 5) {
@@ -67,3 +66,2 @@
     angle = (angle + 0x800) & 0xFFF;
-    types_b = Stage_pickup_spray_type_rows + row_b * 16; /* PS1-layout */
     for (drop_index = 0; drop_index < count; drop_index++, angle += step) {
@@ -81,3 +79,3 @@
         type_roll = rand();
-        type = types_b[type_roll & 0xF];
+        type = (row_b * 16 + Stage_pickup_spray_type_rows)[type_roll & 0xF];
         if (type >= 5) {
```

## Score_records_init

### sri-a12first

Linked figure: 36/805, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-a12first/src/main/game_80064060.c
@@ -1,7 +1,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

@@ -9,6 +6,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,12 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].b = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-asg-after-a

Linked figure: 34/605, 396/396 B (best; only the [12+i].b store's address form differs).

```diff
--- BASE/src/main/game_80064060.c
+++ sri-asg-after-a/src/main/game_80064060.c
@@ -1,7 +1,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

@@ -9,6 +6,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,12 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].b = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-ipost

Linked figure: 35/800, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-ipost/src/main/game_80064060.c
@@ -1,7 +1,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

@@ -9,6 +6,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,12 +14,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
-            D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
-            D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
-            D_800C1B94[12 + i].zero = 0;
+            pb = &D_800C1B94[i + 9].b;
+            pc = &D_800C1B94[i + 9].c;
+            qc = &D_800C1B94[i + 12].c;
+            D_800C1B94[i + 9].a = Score_default_values_9[i];
+            D_800C1B94[i + 12].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[i + 12].b = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
+            D_800C1B94[i + 9].zero = 0;
+            D_800C1B94[i + 12].zero = 0;
         }
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-nat

Linked figure: 91/3580, 388/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-nat/src/main/game_80064060.c
@@ -1,7 +1,3 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */

@@ -9,6 +5,5 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            D_800C1B94[i].b = Score_default_names_0[i * 2];
+            D_800C1B94[i].c = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +11,9 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[9 + i].b = Score_default_names_9[i * 2];
+            D_800C1B94[9 + i].c = Score_default_names_9[i * 2 + 1];
             D_800C1B94[9 + i].zero = 0;
             D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
+            D_800C1B94[12 + i].b = Score_default_names_9[i * 2 + 6];
+            D_800C1B94[12 + i].c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +22,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-pb12

Linked figure: 41/875, 388/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-pb12/src/main/game_80064060.c
@@ -1,7 +1,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

@@ -9,6 +6,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,12 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            pb[12] = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-plain12

Linked figure: 70/2120, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-plain12/src/main/game_80064060.c
@@ -1,7 +1,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc;

@@ -9,6 +6,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,11 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].b = Score_default_names_9[i * 2 + 6];
+            D_800C1B94[12 + i].c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +27,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-plain4

Linked figure: 35/800, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-plain4/src/main/game_80064060.c
@@ -1,7 +1,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

@@ -9,6 +6,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,12 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].b = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-plain8

Linked figure: 41/1625, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-plain8/src/main/game_80064060.c
@@ -1,7 +1,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb;

@@ -9,6 +6,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,12 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qb = Score_default_names_9[i * 2 + 6];
+            D_800C1B94[12 + i].c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-qc-first

Linked figure: 51/1335, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-qc-first/src/main/game_80064060.c
@@ -1,7 +1,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

@@ -9,6 +6,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,12 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            qc = &D_800C1B94[12 + i].c;
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].b = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-rec-qb

Linked figure: 51/1165, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-rec-qb/src/main/game_80064060.c
@@ -1,7 +1,5 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;
+    Rec16 *rec;

@@ -9,18 +7,21 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
         }
+        rec = &D_800C1B94[9];
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            rec[i + 3].b = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +30,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-recb-qb

Linked figure: 51/965, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-recb-qb/src/main/game_80064060.c
@@ -1,7 +1,5 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;
+    u32 *base;

@@ -9,18 +7,21 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
         }
+        base = &D_800C1B94[9].b;
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            base[(i + 3) * 4] = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +30,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-sep-natsep

Linked figure: 75/2940, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-natsep/src/main/game_80064060.c
@@ -1,7 +1,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -9,6 +6,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
             D_800C1B94[9 + i].zero = 0;
             D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +29,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-sep-sep

Linked figure: 49/1665, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep/src/main/game_80064060.c
@@ -1,7 +1,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -9,6 +6,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +29,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-sep-tgt

Linked figure: 77/2395, 392/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-tgt/src/main/game_80064060.c
@@ -1,7 +1,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc;

@@ -9,6 +6,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,9 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            D_800C1B94[9 + i].b = Score_default_names_9[i * 2];
+            D_800C1B94[9 + i].c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].b = Score_default_names_9[i * 2 + 6];
+            D_800C1B94[12 + i].c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +25,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-tgt-i3

Linked figure: 92/3385, 388/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-tgt-i3/src/main/game_80064060.c
@@ -1,7 +1,3 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */

@@ -9,6 +5,5 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            D_800C1B94[i].b = Score_default_names_0[i * 2];
+            D_800C1B94[i].c = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +11,9 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            D_800C1B94[9 + i].b = Score_default_names_9[i * 2];
+            D_800C1B94[9 + i].c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].b = Score_default_names_9[(i + 3) * 2];
+            D_800C1B94[12 + i].c = Score_default_names_9[(i + 3) * 2 + 1];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +22,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-tgt

Linked figure: 92/3385, 388/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-tgt/src/main/game_80064060.c
@@ -1,7 +1,3 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */

@@ -9,6 +5,5 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            D_800C1B94[i].b = Score_default_names_0[i * 2];
+            D_800C1B94[i].c = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +11,9 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            D_800C1B94[9 + i].b = Score_default_names_9[i * 2];
+            D_800C1B94[9 + i].c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].b = Score_default_names_9[i * 2 + 6];
+            D_800C1B94[12 + i].c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +22,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-w-tgt

Linked figure: 86/2685, 384/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-w-tgt/src/main/game_80064060.c
@@ -1,7 +1,3 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */

@@ -9,6 +5,6 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            u32 *w = &D_800C1B94[i].b;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            w[0] = Score_default_names_0[i * 2];
+            w[1] = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +12,9 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            D_800C1B94[9 + i].b = Score_default_names_9[i * 2];
+            D_800C1B94[9 + i].c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].b = Score_default_names_9[i * 2 + 6];
+            D_800C1B94[12 + i].c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +23,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

### sri-z12first

Linked figure: 35/800, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-z12first/src/main/game_80064060.c
@@ -1,7 +1,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

@@ -9,6 +6,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,12 +14,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].b = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
+            D_800C1B94[12 + i].zero = 0;
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
-            D_800C1B94[12 + i].zero = 0;
         }
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(Save_image_score_records, D_800C1B94, 0xF);
-    }
+    }
```

## Start_strip_digits_draw

### ssd-cpl

Linked figure: 64/2760, 256/240 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ ssd-cpl/src/main/game_8005ECE0.c
@@ -9,4 +9,3 @@
         if (!((i != n || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
-            catPrim(prim_ptr, prim_ptr + 5);
-            setlen(prim_ptr, 4);
+            catPrimLen(prim_ptr, prim_ptr + 5, 4);
             prim_ptr[1] = 0x64808080;
```

## Prerequisite edits for Part 1

The exact declaration, type and include edits that the Part 1 forms named below were built with. Each block is a whole-file
diff against the file at BASE `b95e794ae9` (whole-file line numbers); a form that names a block was measured with that block applied
first and its own hunks second (its hunk line numbers still count from the function's first line). The `RoomSlot` type,
the sized and two-dimensional arrays and the alias views existed only in the first pass's deleted scratch; m7-fnlmain8fix2
rebuilt them from the log and checked them by measurement: with its block, every form below gives exactly the figure its
section records. The include of `esf-pre-include` is the one commit 266b0a1cdf added; the declaration of `sps-pre-rows-2d`
is the one commit 95387a62ac committed.

**`atp-pre-2d`** (src/main/game_800358F0.c; used by atp-m-raw-2d, atp-z-raw-2d):

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-pre-2d/src/main/game_800358F0.c
@@ -2,6 +2,7 @@
 #include "gamehelpers.h"
 #include "memmap.h"
 #include "ps1ptr.h"
+#include "ps1ops.h"
 #include "gte.h"
 #include "psyq/libgte.h"
 #include "psyq/libetc.h"
@@ -753,7 +754,8 @@
 }

 #ifdef NON_MATCHING
-extern u8 D_800BFB20[], D_8009856C[], D_800899E0[]; /* [] for the NON_MATCHING link (outside the gp window) */
+extern u8 D_800BFB20[], D_8009856C[16];
+extern u8 D_800899E0[][16];
 extern s8 D_800B5320[], D_800B56D8[], D_800B56A7[]; /* [] for the NON_MATCHING link (outside the gp window) */

 /* FUNCTIONAL: equivalence checked by the native test src/pc/functest/Actor_test_pool_room.c (pc_functest). Not matched: the nearest build (14 differing lines of 61, 240 against 244
```

**`atp-pre-2d-slot`** (src/main/game_800358F0.c; used by atp-E1-swap, atp-m-view-2d, atp-z-view-2d):

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-pre-2d-slot/src/main/game_800358F0.c
@@ -2,6 +2,7 @@
 #include "gamehelpers.h"
 #include "memmap.h"
 #include "ps1ptr.h"
+#include "ps1ops.h"
 #include "gte.h"
 #include "psyq/libgte.h"
 #include "psyq/libetc.h"
@@ -753,7 +754,8 @@
 }

 #ifdef NON_MATCHING
-extern u8 D_800BFB20[], D_8009856C[], D_800899E0[]; /* [] for the NON_MATCHING link (outside the gp window) */
+extern u8 D_800BFB20[], D_8009856C[16];
+extern u8 D_800899E0[][16];
 extern s8 D_800B5320[], D_800B56D8[], D_800B56A7[]; /* [] for the NON_MATCHING link (outside the gp window) */

 /* FUNCTIONAL: equivalence checked by the native test src/pc/functest/Actor_test_pool_room.c (pc_functest). Not matched: the nearest build (14 differing lines of 61, 240 against 244
@@ -762,6 +764,8 @@
  * Is there room for another actor of the current mode D_800B5320: counts the live slots (flag byte +0, bit 0) of the 16 slots of 0x10C bytes at D_800BFB20 per class (byte
  * +2 minus 0x80; a class below 0x10, a negative one included, increments that byte of D_8009856C, which is zeroed first), picks limit_row = the signed byte D_800B56D8 for mode 6 else the
  * signed byte D_800B56A7[mode * 8], at most 3, and answers whether the count of the mode is below the byte D_800899E0[limit_row * 16 + mode]. */
+typedef struct { u8 flags; u8 pad1; u8 kind; u8 rest[0x109]; } RoomSlot; /* one 0x10C-byte pool slot */
+PS1_LAYOUT(RoomSlot, 0x10C);
 s32 Actor_test_pool_room(void) {
     s32 i;
     s32 id;
```

**`atp-pre-slot-alias`** (src/main/game_800358F0.c; used by atp-E2-slotalias):

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-pre-slot-alias/src/main/game_800358F0.c
@@ -2,6 +2,7 @@
 #include "gamehelpers.h"
 #include "memmap.h"
 #include "ps1ptr.h"
+#include "ps1ops.h"
 #include "gte.h"
 #include "psyq/libgte.h"
 #include "psyq/libetc.h"
@@ -753,7 +754,8 @@
 }

 #ifdef NON_MATCHING
-extern u8 D_800BFB20[], D_8009856C[], D_800899E0[]; /* [] for the NON_MATCHING link (outside the gp window) */
+extern u8 D_800BFB20[], D_8009856C[16];
+extern u8 D_800899E0[][16];
 extern s8 D_800B5320[], D_800B56D8[], D_800B56A7[]; /* [] for the NON_MATCHING link (outside the gp window) */

 /* FUNCTIONAL: equivalence checked by the native test src/pc/functest/Actor_test_pool_room.c (pc_functest). Not matched: the nearest build (14 differing lines of 61, 240 against 244
@@ -762,6 +764,9 @@
  * Is there room for another actor of the current mode D_800B5320: counts the live slots (flag byte +0, bit 0) of the 16 slots of 0x10C bytes at D_800BFB20 per class (byte
  * +2 minus 0x80; a class below 0x10, a negative one included, increments that byte of D_8009856C, which is zeroed first), picks limit_row = the signed byte D_800B56D8 for mode 6 else the
  * signed byte D_800B56A7[mode * 8], at most 3, and answers whether the count of the mode is below the byte D_800899E0[limit_row * 16 + mode]. */
+typedef struct { u8 flags; u8 pad1; u8 kind; u8 rest[0x109]; } RoomSlot; /* one 0x10C-byte pool slot */
+PS1_LAYOUT(RoomSlot, 0x10C);
+extern RoomSlot D_800BFB20_slots[] __asm__("D_800BFB20");
 s32 Actor_test_pool_room(void) {
     s32 i;
     s32 id;
```

**`atp-pre-word-alias`** (src/main/game_800358F0.c; used by atp-E3-wordalias):

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-pre-word-alias/src/main/game_800358F0.c
@@ -2,6 +2,7 @@
 #include "gamehelpers.h"
 #include "memmap.h"
 #include "ps1ptr.h"
+#include "ps1ops.h"
 #include "gte.h"
 #include "psyq/libgte.h"
 #include "psyq/libetc.h"
@@ -753,7 +754,8 @@
 }

 #ifdef NON_MATCHING
-extern u8 D_800BFB20[], D_8009856C[], D_800899E0[]; /* [] for the NON_MATCHING link (outside the gp window) */
+extern u8 D_800BFB20[], D_8009856C[16];
+extern u8 D_800899E0[][16];
 extern s8 D_800B5320[], D_800B56D8[], D_800B56A7[]; /* [] for the NON_MATCHING link (outside the gp window) */

 /* FUNCTIONAL: equivalence checked by the native test src/pc/functest/Actor_test_pool_room.c (pc_functest). Not matched: the nearest build (14 differing lines of 61, 240 against 244
@@ -762,6 +764,11 @@
  * Is there room for another actor of the current mode D_800B5320: counts the live slots (flag byte +0, bit 0) of the 16 slots of 0x10C bytes at D_800BFB20 per class (byte
  * +2 minus 0x80; a class below 0x10, a negative one included, increments that byte of D_8009856C, which is zeroed first), picks limit_row = the signed byte D_800B56D8 for mode 6 else the
  * signed byte D_800B56A7[mode * 8], at most 3, and answers whether the count of the mode is below the byte D_800899E0[limit_row * 16 + mode]. */
+typedef struct { u8 flags; u8 pad1; u8 kind; u8 rest[0x109]; } RoomSlot; /* one 0x10C-byte pool slot */
+PS1_LAYOUT(RoomSlot, 0x10C);
+extern RoomSlot D_800BFB20_slots[] __asm__("D_800BFB20");
+extern u32 D_8009856C_w0 __asm__("D_8009856C");
+extern u32 D_80098570, D_80098574, D_80098578;
 s32 Actor_test_pool_room(void) {
     s32 i;
     s32 id;
```

**`atp-pre-flat`** (src/main/game_800358F0.c; used by atp-z-ptr-flat):

```diff
--- BASE/src/main/game_800358F0.c
+++ atp-pre-flat/src/main/game_800358F0.c
@@ -2,6 +2,7 @@
 #include "gamehelpers.h"
 #include "memmap.h"
 #include "ps1ptr.h"
+#include "ps1ops.h"
 #include "gte.h"
 #include "psyq/libgte.h"
 #include "psyq/libetc.h"
@@ -753,7 +754,7 @@
 }

 #ifdef NON_MATCHING
-extern u8 D_800BFB20[], D_8009856C[], D_800899E0[]; /* [] for the NON_MATCHING link (outside the gp window) */
+extern u8 D_800BFB20[], D_8009856C[16], D_800899E0[];
 extern s8 D_800B5320[], D_800B56D8[], D_800B56A7[]; /* [] for the NON_MATCHING link (outside the gp window) */

 /* FUNCTIONAL: equivalence checked by the native test src/pc/functest/Actor_test_pool_room.c (pc_functest). Not matched: the nearest build (14 differing lines of 61, 240 against 244
```

**`esf-pre-include`** (src/main/game_80047318.c; used by esf-tail-chain, esf-tail-rot, esf-tail-seq, esf-tail-seqrev):

```diff
--- BASE/src/main/game_80047318.c
+++ esf-pre-include/src/main/game_80047318.c
@@ -2,5 +2,6 @@
 #include "nearobj.h"
 #include "psyq/libgte.h"
 #include "ps1ptr.h"
+#include "ps1ops.h"
 #include "plwork.h"
 #include "psyq/libc.h"
```

**`pra-pre-arrays`** (src/main/game_8002D004.c; used by pra-arrays, pra-tag+arrays+glob, pra-tag+arrays, pra-tag-s32+arrays):

```diff
--- BASE/src/main/game_8002D004.c
+++ pra-pre-arrays/src/main/game_8002D004.c
@@ -804,7 +804,7 @@
 /* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/Pool_reset_actor_pools.c (pc_functest); the boot-rung RAM compare (M7) is pending. Remains FUNCTIONAL after the mainretry5 inline pool reset retry. Empties the actor pools (the player pool only when with_players is nonzero) and numbers their slots:
  * each slot's byte at +1 holds the pool's kind in the high bits and its index in the low ones. Their allocation counters and pending bits
  * are cleared too. */
-extern u32 D_80098A60, D_8009880C, D_80098B64, D_80098808, D_800988CC, Pool_classC0_pending, Pool_classE0_pending, D_8009883C;
+extern u32 D_80098A60[], D_8009880C[], D_80098B64[], D_80098808[], D_800988CC[], Pool_classC0_pending[], Pool_classE0_pending[], D_8009883C[];
 extern s32 D_800988C8[];

 /* Each row is one complete pool slot; byte +1 is its kind/index. */
```

**`sps-pre-rows-2d`** (src/main/game_80043F34.c; used by sps-2d-bt+sep, sps-2d-bt, sps-2d-inloop, sps-2d-top+sep, sps-2d-top, sps-il-clampvar-a, sps-il-nocount-a, sps-il-s32-count_a, sps-il-sep-a, sps-il-sep-both, sps-il-tern-a, sps-il-u8-count_a):

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-pre-rows-2d/src/main/game_80043F34.c
@@ -1582,7 +1582,7 @@
 #endif


-extern u8 Stage_pickup_spray_type_rows[];  /* rows of 16 bytes: effect types (0..4 are real, more means none) picked by rand() & 0xF */
+extern u8 Stage_pickup_spray_type_rows[][16]; /* rows of 16 bytes: effect types (0..4 are real, more means none) picked by rand() & 0xF */
 extern u16 Stage_pickup_spray_angle_steps[]; /* angle step per count (4096 / count) */
 extern s16 Stage_pickup_spray_horizontal_speeds[]; /* per type: the horizontal speed */
 extern u16 Stage_pickup_spray_vertical_speeds[]; /* per type: the vertical speed */
```

# Part 2: remeasured forms (m7-fnlmain8fix1)

## Actor_action_aim_target (remeasured)

Plain builds against the promoted tree with the two-argument prototype put back (header and callee definition): the spellings the first pass measured before the one-parameter lever. The one-parameter form itself is commit 7f44b82fab (`git show 7f44b82fab`), linked MATCH 712/712 (make check).

### aat2-two-arg

Linked figure: 1/200, 712/712 B.

```diff
--- BASE/include/actorhelpers.h
+++ aat2-two-arg/include/actorhelpers.h
@@ -93,3 +93,3 @@
 void Actor_turn_heading(u8 *rec, s32 turn, s32 flag); /* turns the heading +0x56 towards the bearing +0x10A */
-s32 Actor_manual_aim_requested(u8 *actor);
+s32 Actor_manual_aim_requested(u8 *actor, s32 unused);
 void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force); /* starts animation `anim` of the record */
--- BASE/src/main/game_8003BE40.c
+++ aat2-two-arg/src/main/game_8003BE40.c
@@ -1880,3 +1880,3 @@
     tgt = D_80097D08[0];
-    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec) != 0) {
+    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, 2) != 0) {
         Actor_aim_pitch_from_input(rec, 2, 0x40);
@@ -1983,3 +1983,3 @@
  * requests it. In mode 1, it stays active unless +0x140 is held. */
-s32 Actor_manual_aim_requested(u8 *actor) {
+s32 Actor_manual_aim_requested(u8 *actor, s32 unused) {
     u32 held_buttons = *(u16 *)(actor + 0x11C); /* PS1-layout */
```

### aat2-actor-copy

Linked figure: 1/200, 712/712 B.

```diff
--- BASE/include/actorhelpers.h
+++ aat2-actor-copy/include/actorhelpers.h
@@ -93,3 +93,3 @@
 void Actor_turn_heading(u8 *rec, s32 turn, s32 flag); /* turns the heading +0x56 towards the bearing +0x10A */
-s32 Actor_manual_aim_requested(u8 *actor);
+s32 Actor_manual_aim_requested(u8 *actor, s32 unused);
 void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force); /* starts animation `anim` of the record */
--- BASE/src/main/game_8003BE40.c
+++ aat2-actor-copy/src/main/game_8003BE40.c
@@ -1868,3 +1868,4 @@
     s32 aim, cur;
-    s16 cur2, step; /* s16 NEEDED: as s32, cur2 gives 29 and step 32 differing lines, 712 -> 708 B (formlint) */
+    s16 cur2, step;
+    u8 *actor = rec; /* s16 NEEDED: as s32, cur2 gives 29 and step 32 differing lines, 712 -> 708 B (formlint) */

@@ -1880,3 +1881,3 @@
     tgt = D_80097D08[0];
-    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec) != 0) {
+    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(actor, 2) != 0) {
         Actor_aim_pitch_from_input(rec, 2, 0x40);
@@ -1983,3 +1984,3 @@
  * requests it. In mode 1, it stays active unless +0x140 is held. */
-s32 Actor_manual_aim_requested(u8 *actor) {
+s32 Actor_manual_aim_requested(u8 *actor, s32 unused) {
     u32 held_buttons = *(u16 *)(actor + 0x11C); /* PS1-layout */
```

### aat2-mode-var-one

Linked figure: 1/200, 712/712 B.

```diff
--- BASE/include/actorhelpers.h
+++ aat2-mode-var-one/include/actorhelpers.h
@@ -93,3 +93,3 @@
 void Actor_turn_heading(u8 *rec, s32 turn, s32 flag); /* turns the heading +0x56 towards the bearing +0x10A */
-s32 Actor_manual_aim_requested(u8 *actor);
+s32 Actor_manual_aim_requested(u8 *actor, s32 unused);
 void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force); /* starts animation `anim` of the record */
--- BASE/src/main/game_8003BE40.c
+++ aat2-mode-var-one/src/main/game_8003BE40.c
@@ -1868,3 +1868,4 @@
     s32 aim, cur;
-    s16 cur2, step; /* s16 NEEDED: as s32, cur2 gives 29 and step 32 differing lines, 712 -> 708 B (formlint) */
+    s16 cur2, step;
+    s32 mode = 2; /* s16 NEEDED: as s32, cur2 gives 29 and step 32 differing lines, 712 -> 708 B (formlint) */

@@ -1880,3 +1881,3 @@
     tgt = D_80097D08[0];
-    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec) != 0) {
+    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, mode) != 0) {
         Actor_aim_pitch_from_input(rec, 2, 0x40);
@@ -1983,3 +1984,3 @@
  * requests it. In mode 1, it stays active unless +0x140 is held. */
-s32 Actor_manual_aim_requested(u8 *actor) {
+s32 Actor_manual_aim_requested(u8 *actor, s32 unused) {
     u32 held_buttons = *(u16 *)(actor + 0x11C); /* PS1-layout */
```

### aat2-mode-var-both

Linked figure: 1/200, 712/712 B.

```diff
--- BASE/include/actorhelpers.h
+++ aat2-mode-var-both/include/actorhelpers.h
@@ -93,3 +93,3 @@
 void Actor_turn_heading(u8 *rec, s32 turn, s32 flag); /* turns the heading +0x56 towards the bearing +0x10A */
-s32 Actor_manual_aim_requested(u8 *actor);
+s32 Actor_manual_aim_requested(u8 *actor, s32 unused);
 void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force); /* starts animation `anim` of the record */
--- BASE/src/main/game_8003BE40.c
+++ aat2-mode-var-both/src/main/game_8003BE40.c
@@ -1868,3 +1868,4 @@
     s32 aim, cur;
-    s16 cur2, step; /* s16 NEEDED: as s32, cur2 gives 29 and step 32 differing lines, 712 -> 708 B (formlint) */
+    s16 cur2, step;
+    s32 mode = 2; /* s16 NEEDED: as s32, cur2 gives 29 and step 32 differing lines, 712 -> 708 B (formlint) */

@@ -1880,4 +1881,4 @@
     tgt = D_80097D08[0];
-    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec) != 0) {
-        Actor_aim_pitch_from_input(rec, 2, 0x40);
+    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, mode) != 0) {
+        Actor_aim_pitch_from_input(rec, mode, 0x40);
         Camera_set_aim_pitch(*(s16 *)(rec + 0x108), 0x15E); /* PS1-layout: actor aim pitch */
@@ -1983,3 +1984,3 @@
  * requests it. In mode 1, it stays active unless +0x140 is held. */
-s32 Actor_manual_aim_requested(u8 *actor) {
+s32 Actor_manual_aim_requested(u8 *actor, s32 unused) {
     u32 held_buttons = *(u16 *)(actor + 0x11C); /* PS1-layout */
```

### aat2-nested-assign

Linked figure: 1/200, 712/712 B.

```diff
--- BASE/include/actorhelpers.h
+++ aat2-nested-assign/include/actorhelpers.h
@@ -93,3 +93,3 @@
 void Actor_turn_heading(u8 *rec, s32 turn, s32 flag); /* turns the heading +0x56 towards the bearing +0x10A */
-s32 Actor_manual_aim_requested(u8 *actor);
+s32 Actor_manual_aim_requested(u8 *actor, s32 unused);
 void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force); /* starts animation `anim` of the record */
--- BASE/src/main/game_8003BE40.c
+++ aat2-nested-assign/src/main/game_8003BE40.c
@@ -1879,4 +1879,3 @@
     }
-    tgt = D_80097D08[0];
-    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec) != 0) {
+    if ((tgt = D_80097D08[0]) == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, 2) != 0) {
         Actor_aim_pitch_from_input(rec, 2, 0x40);
@@ -1983,3 +1982,3 @@
  * requests it. In mode 1, it stays active unless +0x140 is held. */
-s32 Actor_manual_aim_requested(u8 *actor) {
+s32 Actor_manual_aim_requested(u8 *actor, s32 unused) {
     u32 held_buttons = *(u16 *)(actor + 0x11C); /* PS1-layout */
```

### aat2-target-in-condition

Linked figure: 1/200, 712/712 B.

```diff
--- BASE/include/actorhelpers.h
+++ aat2-target-in-condition/include/actorhelpers.h
@@ -93,3 +93,3 @@
 void Actor_turn_heading(u8 *rec, s32 turn, s32 flag); /* turns the heading +0x56 towards the bearing +0x10A */
-s32 Actor_manual_aim_requested(u8 *actor);
+s32 Actor_manual_aim_requested(u8 *actor, s32 unused);
 void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force); /* starts animation `anim` of the record */
--- BASE/src/main/game_8003BE40.c
+++ aat2-target-in-condition/src/main/game_8003BE40.c
@@ -1880,3 +1880,3 @@
     tgt = D_80097D08[0];
-    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec) != 0) {
+    if (D_80097D08[0] == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, 2) != 0) {
         Actor_aim_pitch_from_input(rec, 2, 0x40);
@@ -1983,3 +1983,3 @@
  * requests it. In mode 1, it stays active unless +0x140 is held. */
-s32 Actor_manual_aim_requested(u8 *actor) {
+s32 Actor_manual_aim_requested(u8 *actor, s32 unused) {
     u32 held_buttons = *(u16 *)(actor + 0x11C); /* PS1-layout */
```

## Camera_scene_reset (remeasured)

The 24 orders of the four tail stores (digits: 0 = D_80098698, 1 = D_80097D2C, 2 = D_80097D34, 3 = Camera_distance_blend_target; order-0123 is BASE), the parked rate in three places and the chained 0x200 stores.

### csr-order-0123

Linked figure: 8/245, 588/588 B.

This order is the BASE body's own, so the diff is empty (no edit); m7-fnlmain8fix2 measured the unchanged body again: 8/245, 588/588 B.

```diff

```

### csr-order-0132

Linked figure: 21/875, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-0132/src/main/game_80037534.c
@@ -608,4 +608,4 @@
     D_80097D2C = 0x200;
+    Camera_distance_blend_target = 0x4B0;
     D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-0213

Linked figure: 8/240, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-0213/src/main/game_80037534.c
@@ -607,4 +607,4 @@
     D_80098698 = 0;
+    D_80097D34 = 0x200;
     D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
     Camera_distance_blend_target = 0x4B0;
```

### csr-order-0231

Linked figure: 22/880, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-0231/src/main/game_80037534.c
@@ -607,5 +607,5 @@
     D_80098698 = 0;
-    D_80097D2C = 0x200;
     D_80097D34 = 0x200;
     Camera_distance_blend_target = 0x4B0;
+    D_80097D2C = 0x200;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-0312

Linked figure: 8/245, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-0312/src/main/game_80037534.c
@@ -607,5 +607,5 @@
     D_80098698 = 0;
+    Camera_distance_blend_target = 0x4B0;
     D_80097D2C = 0x200;
     D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-0321

Linked figure: 8/240, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-0321/src/main/game_80037534.c
@@ -607,5 +607,5 @@
     D_80098698 = 0;
+    Camera_distance_blend_target = 0x4B0;
+    D_80097D34 = 0x200;
     D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-1023

Linked figure: 8/245, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-1023/src/main/game_80037534.c
@@ -606,4 +606,4 @@
     Camera_distance_blend_frames = 1;
+    D_80097D2C = 0x200;
     D_80098698 = 0;
-    D_80097D2C = 0x200;
     D_80097D34 = 0x200;
```

### csr-order-1032

Linked figure: 23/895, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-1032/src/main/game_80037534.c
@@ -606,6 +606,6 @@
     Camera_distance_blend_frames = 1;
+    D_80097D2C = 0x200;
     D_80098698 = 0;
-    D_80097D2C = 0x200;
+    Camera_distance_blend_target = 0x4B0;
     D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-1203

Linked figure: 8/245, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-1203/src/main/game_80037534.c
@@ -606,5 +606,5 @@
     Camera_distance_blend_frames = 1;
-    D_80098698 = 0;
     D_80097D2C = 0x200;
     D_80097D34 = 0x200;
+    D_80098698 = 0;
     Camera_distance_blend_target = 0x4B0;
```

### csr-order-1230

Linked figure: 9/255, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-1230/src/main/game_80037534.c
@@ -606,3 +606,2 @@
     Camera_distance_blend_frames = 1;
-    D_80098698 = 0;
     D_80097D2C = 0x200;
@@ -610,2 +609,3 @@
     Camera_distance_blend_target = 0x4B0;
+    D_80098698 = 0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-1302

Linked figure: 23/895, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-1302/src/main/game_80037534.c
@@ -606,6 +606,6 @@
     Camera_distance_blend_frames = 1;
+    D_80097D2C = 0x200;
+    Camera_distance_blend_target = 0x4B0;
     D_80098698 = 0;
-    D_80097D2C = 0x200;
     D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-1320

Linked figure: 22/885, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-1320/src/main/game_80037534.c
@@ -606,6 +606,6 @@
     Camera_distance_blend_frames = 1;
+    D_80097D2C = 0x200;
+    Camera_distance_blend_target = 0x4B0;
+    D_80097D34 = 0x200;
     D_80098698 = 0;
-    D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-2013

Linked figure: 8/240, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-2013/src/main/game_80037534.c
@@ -606,5 +606,5 @@
     Camera_distance_blend_frames = 1;
+    D_80097D34 = 0x200;
     D_80098698 = 0;
     D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
     Camera_distance_blend_target = 0x4B0;
```

### csr-order-2031

Linked figure: 23/895, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-2031/src/main/game_80037534.c
@@ -606,6 +606,6 @@
     Camera_distance_blend_frames = 1;
+    D_80097D34 = 0x200;
     D_80098698 = 0;
+    Camera_distance_blend_target = 0x4B0;
     D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-2103

Linked figure: 8/240, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-2103/src/main/game_80037534.c
@@ -606,5 +606,5 @@
     Camera_distance_blend_frames = 1;
+    D_80097D34 = 0x200;
+    D_80097D2C = 0x200;
     D_80098698 = 0;
-    D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
     Camera_distance_blend_target = 0x4B0;
```

### csr-order-2130

Linked figure: 9/250, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-2130/src/main/game_80037534.c
@@ -606,6 +606,6 @@
     Camera_distance_blend_frames = 1;
+    D_80097D34 = 0x200;
+    D_80097D2C = 0x200;
+    Camera_distance_blend_target = 0x4B0;
     D_80098698 = 0;
-    D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-2301

Linked figure: 23/895, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-2301/src/main/game_80037534.c
@@ -606,6 +606,6 @@
     Camera_distance_blend_frames = 1;
+    D_80097D34 = 0x200;
+    Camera_distance_blend_target = 0x4B0;
     D_80098698 = 0;
     D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-2310

Linked figure: 23/890, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-2310/src/main/game_80037534.c
@@ -606,6 +606,6 @@
     Camera_distance_blend_frames = 1;
-    D_80098698 = 0;
-    D_80097D2C = 0x200;
     D_80097D34 = 0x200;
     Camera_distance_blend_target = 0x4B0;
+    D_80097D2C = 0x200;
+    D_80098698 = 0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-3012

Linked figure: 8/245, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-3012/src/main/game_80037534.c
@@ -606,2 +606,3 @@
     Camera_distance_blend_frames = 1;
+    Camera_distance_blend_target = 0x4B0;
     D_80098698 = 0;
@@ -609,3 +610,2 @@
     D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-3021

Linked figure: 8/240, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-3021/src/main/game_80037534.c
@@ -606,6 +606,6 @@
     Camera_distance_blend_frames = 1;
+    Camera_distance_blend_target = 0x4B0;
     D_80098698 = 0;
+    D_80097D34 = 0x200;
     D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-3102

Linked figure: 8/240, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-3102/src/main/game_80037534.c
@@ -606,6 +606,6 @@
     Camera_distance_blend_frames = 1;
+    Camera_distance_blend_target = 0x4B0;
+    D_80097D2C = 0x200;
     D_80098698 = 0;
-    D_80097D2C = 0x200;
     D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-3120

Linked figure: 8/240, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-3120/src/main/game_80037534.c
@@ -606,6 +606,6 @@
     Camera_distance_blend_frames = 1;
-    D_80098698 = 0;
+    Camera_distance_blend_target = 0x4B0;
     D_80097D2C = 0x200;
     D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
+    D_80098698 = 0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-3201

Linked figure: 8/245, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-3201/src/main/game_80037534.c
@@ -606,6 +606,6 @@
     Camera_distance_blend_frames = 1;
+    Camera_distance_blend_target = 0x4B0;
+    D_80097D34 = 0x200;
     D_80098698 = 0;
     D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-order-3210

Linked figure: 8/250, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-order-3210/src/main/game_80037534.c
@@ -606,6 +606,6 @@
     Camera_distance_blend_frames = 1;
+    Camera_distance_blend_target = 0x4B0;
+    D_80097D34 = 0x200;
+    D_80097D2C = 0x200;
     D_80098698 = 0;
-    D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
-    Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### csr-rate-after-loop

Linked figure: 8/245, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-rate-after-loop/src/main/game_80037534.c
@@ -541,2 +541,3 @@
     s32 i;
+    s32 rate;

@@ -598,2 +599,3 @@
     }
+    rate = 0x200;
     D_80097D30 = 0x30;
@@ -607,4 +609,4 @@
     D_80098698 = 0;
-    D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
+    D_80097D2C = rate;
+    D_80097D34 = rate;
     Camera_distance_blend_target = 0x4B0;
```

### csr-rate-before-loop

Linked figure: 14/265, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-rate-before-loop/src/main/game_80037534.c
@@ -541,2 +541,3 @@
     s32 i;
+    s32 rate;

@@ -595,2 +596,3 @@
     D_80097D28 = 0;
+    rate = 0x200;
     for (i = 0; i < 16; i++) {
@@ -607,4 +609,4 @@
     D_80098698 = 0;
-    D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
+    D_80097D2C = rate;
+    D_80097D34 = rate;
     Camera_distance_blend_target = 0x4B0;
```

### csr-rate-top

Linked figure: 36/774, 592/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-rate-top/src/main/game_80037534.c
@@ -541,3 +541,5 @@
     s32 i;
-
+    s32 rate;
+
+    rate = 0x200;
     Memory_range_zero(b, b + 0xE0);
@@ -607,4 +609,4 @@
     D_80098698 = 0;
-    D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
+    D_80097D2C = rate;
+    D_80097D34 = rate;
     Camera_distance_blend_target = 0x4B0;
```

### csr-chained-200

Linked figure: 8/240, 588/588 B.

```diff
--- BASE/src/main/game_80037534.c
+++ csr-chained-200/src/main/game_80037534.c
@@ -607,4 +607,3 @@
     D_80098698 = 0;
-    D_80097D2C = 0x200;
-    D_80097D34 = 0x200;
+    D_80097D2C = D_80097D34 = 0x200;
     Camera_distance_blend_target = 0x4B0;
```

## Camera_scene_step (remeasured)

R2. The residue alone and residue + pair macro give the private linked MATCH (never committed); the honest 8-byte probe objects measure 50/450.

### css-residue

Linked figure: linked MATCH 2616/2616 B.

```diff
--- BASE/src/main/game_80037534.c
+++ css-residue/src/main/game_80037534.c
@@ -878,3 +878,3 @@
         vec[2] = pz;
-        vec[3] = 0; /* the PS1 leaves it unwritten; 0 here so the native build reads no stray stack (the camera consumer reads D_80098678[3]) */
+        PS1_RESIDUE(vec[3]); /* the PS1 leaves it unwritten (stack garbage reaches D_80098678[3]); 0 on the PC */
         Camera_build_orbit_matrix(vec, dist, yaw, tilt);
```

### css-residue+pair

Linked figure: linked MATCH 2616/2616 B.

```diff
--- BASE/src/main/game_80037534.c
+++ css-residue+pair/src/main/game_80037534.c
@@ -687,3 +687,3 @@
             if (Scene_work.f00 == 0) {
-                if (*(s32 *)D_800B51C4 != *(s32 *)D_800B51DC || D_800B51C8[0] != D_800B51E0[0]) {
+                if (PS1_GET_HALF_PAIR_WORD(D_800B51C4[0], D_800B51C6[0]) != PS1_GET_HALF_PAIR_WORD(D_800B51DC[0], D_800B51DE[0]) || D_800B51C8[0] != D_800B51E0[0]) {
                     cam->target.w[0] = D_800B51C4[0];
@@ -878,3 +878,3 @@
         vec[2] = pz;
-        vec[3] = 0; /* the PS1 leaves it unwritten; 0 here so the native build reads no stray stack (the camera consumer reads D_80098678[3]) */
+        PS1_RESIDUE(vec[3]); /* the PS1 leaves it unwritten (stack garbage reaches D_80098678[3]); 0 on the PC */
         Camera_build_orbit_matrix(vec, dist, yaw, tilt);
```

### css-residue+pair+svector

Linked figure: 50/450, 2624/2616 B.

```diff
--- BASE/src/main/game_80037534.c
+++ css-residue+pair+svector/src/main/game_80037534.c
@@ -634,3 +634,3 @@
 extern s32 D_80097D60[]; /* three words: the vector func_80049C54 takes the cell list for */
-extern s16 D_80098660, D_80098662, D_80098664; /* PS1 small-data names kept for gp-relative stores; access through PS1_P/PS1_A hides their overlapping host extents. */
+extern SVECTOR D_80098660; /* the collision probe's 8-byte input (small data: gp-relative stores): three halfwords and the fourth func_80049C54 also copies */
 void Camera_build_eye(void);
@@ -687,3 +687,3 @@
             if (Scene_work.f00 == 0) {
-                if (*(s32 *)D_800B51C4 != *(s32 *)D_800B51DC || D_800B51C8[0] != D_800B51E0[0]) {
+                if (PS1_GET_HALF_PAIR_WORD(D_800B51C4[0], D_800B51C6[0]) != PS1_GET_HALF_PAIR_WORD(D_800B51DC[0], D_800B51DE[0]) || D_800B51C8[0] != D_800B51E0[0]) {
                     cam->target.w[0] = D_800B51C4[0];
@@ -759,6 +759,6 @@
                 if (D_800B55FD[0] == 1) {
-                    *PS1_P(s16, PS1_A(&D_80098660)) = cam->f98;
-                    *PS1_P(s16, PS1_A(&D_80098662)) = cam->f9C;
-                    *PS1_P(s16, PS1_A(&D_80098664)) = cam->fA0;
-                    if (func_80049C54(PS1_P(u8, PS1_A(&D_80098660)), PS1_P(u8, PS1_A(&D_80098660)), D_80097D60, 0xFFFF) == 0) {
+                    D_80098660.vx = cam->f98;
+                    D_80098660.vy = cam->f9C;
+                    D_80098660.vz = cam->fA0;
+                    if (func_80049C54((u8 *)&D_80098660, (u8 *)&D_80098660, D_80097D60, 0xFFFF) == 0) {
                         D_80097D48 = 0x3C;
@@ -878,3 +878,3 @@
         vec[2] = pz;
-        vec[3] = 0; /* the PS1 leaves it unwritten; 0 here so the native build reads no stray stack (the camera consumer reads D_80098678[3]) */
+        PS1_RESIDUE(vec[3]); /* the PS1 leaves it unwritten (stack garbage reaches D_80098678[3]); 0 on the PC */
         Camera_build_orbit_matrix(vec, dist, yaw, tilt);
```

### css-residue+pair+s16x4

Linked figure: 50/450, 2624/2616 B.

```diff
--- BASE/src/main/game_80037534.c
+++ css-residue+pair+s16x4/src/main/game_80037534.c
@@ -634,3 +634,3 @@
 extern s32 D_80097D60[]; /* three words: the vector func_80049C54 takes the cell list for */
-extern s16 D_80098660, D_80098662, D_80098664; /* PS1 small-data names kept for gp-relative stores; access through PS1_P/PS1_A hides their overlapping host extents. */
+extern s16 D_80098660[4]; /* the collision probe's 8-byte input */
 void Camera_build_eye(void);
@@ -687,3 +687,3 @@
             if (Scene_work.f00 == 0) {
-                if (*(s32 *)D_800B51C4 != *(s32 *)D_800B51DC || D_800B51C8[0] != D_800B51E0[0]) {
+                if (PS1_GET_HALF_PAIR_WORD(D_800B51C4[0], D_800B51C6[0]) != PS1_GET_HALF_PAIR_WORD(D_800B51DC[0], D_800B51DE[0]) || D_800B51C8[0] != D_800B51E0[0]) {
                     cam->target.w[0] = D_800B51C4[0];
@@ -759,6 +759,6 @@
                 if (D_800B55FD[0] == 1) {
-                    *PS1_P(s16, PS1_A(&D_80098660)) = cam->f98;
-                    *PS1_P(s16, PS1_A(&D_80098662)) = cam->f9C;
-                    *PS1_P(s16, PS1_A(&D_80098664)) = cam->fA0;
-                    if (func_80049C54(PS1_P(u8, PS1_A(&D_80098660)), PS1_P(u8, PS1_A(&D_80098660)), D_80097D60, 0xFFFF) == 0) {
+                    D_80098660[0] = cam->f98;
+                    D_80098660[1] = cam->f9C;
+                    D_80098660[2] = cam->fA0;
+                    if (func_80049C54((u8 *)D_80098660, (u8 *)D_80098660, D_80097D60, 0xFFFF) == 0) {
                         D_80097D48 = 0x3C;
@@ -878,3 +878,3 @@
         vec[2] = pz;
-        vec[3] = 0; /* the PS1 leaves it unwritten; 0 here so the native build reads no stray stack (the camera consumer reads D_80098678[3]) */
+        PS1_RESIDUE(vec[3]); /* the PS1 leaves it unwritten (stack garbage reaches D_80098678[3]); 0 on the PC */
         Camera_build_orbit_matrix(vec, dist, yaw, tilt);
```

## Player_start_hit_effect (remeasured)

The 24 placements of `slot_base = rec + hit_slot * 8;` in the two arms (position 1 = after the hit_slot load ... 5 = after the +0x18 store, the BASE placement; 5/5 is BASE and is not listed).

### phe-sb-side1-1-side0-1

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-1-side0-1/src/main/game_8003545C.c
@@ -146,2 +146,3 @@
             hit_slot = *(s8 *)(rec + 0x170); /* PS1-layout: side 1 hit slot */
+            slot_base = rec + hit_slot * 8;
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
@@ -150,5 +151,5 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
             hit_slot = *(s8 *)(rec + 0x171); /* PS1-layout: side 0 hit slot */
+            slot_base = rec + hit_slot * 8;
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
@@ -157,3 +158,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-1-side0-2

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-1-side0-2/src/main/game_8003545C.c
@@ -146,2 +146,3 @@
             hit_slot = *(s8 *)(rec + 0x170); /* PS1-layout: side 1 hit slot */
+            slot_base = rec + hit_slot * 8;
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
@@ -150,3 +151,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
@@ -154,2 +154,3 @@
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
@@ -157,3 +158,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-1-side0-3

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-1-side0-3/src/main/game_8003545C.c
@@ -146,2 +146,3 @@
             hit_slot = *(s8 *)(rec + 0x170); /* PS1-layout: side 1 hit slot */
+            slot_base = rec + hit_slot * 8;
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
@@ -150,3 +151,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
@@ -155,5 +155,5 @@
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-1-side0-4

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-1-side0-4/src/main/game_8003545C.c
@@ -146,2 +146,3 @@
             hit_slot = *(s8 *)(rec + 0x170); /* PS1-layout: side 1 hit slot */
+            slot_base = rec + hit_slot * 8;
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
@@ -150,3 +151,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
@@ -156,4 +156,4 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-1-side0-5

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-1-side0-5/src/main/game_8003545C.c
@@ -146,2 +146,3 @@
             hit_slot = *(s8 *)(rec + 0x170); /* PS1-layout: side 1 hit slot */
+            slot_base = rec + hit_slot * 8;
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
@@ -150,3 +151,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
```

### phe-sb-side1-2-side0-1

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-2-side0-1/src/main/game_8003545C.c
@@ -147,2 +147,3 @@
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
@@ -150,5 +151,5 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
             hit_slot = *(s8 *)(rec + 0x171); /* PS1-layout: side 0 hit slot */
+            slot_base = rec + hit_slot * 8;
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
@@ -157,3 +158,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-2-side0-2

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-2-side0-2/src/main/game_8003545C.c
@@ -147,2 +147,3 @@
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
@@ -150,3 +151,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
@@ -154,2 +154,3 @@
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
@@ -157,3 +158,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-2-side0-3

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-2-side0-3/src/main/game_8003545C.c
@@ -147,2 +147,3 @@
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
@@ -150,3 +151,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
@@ -155,5 +155,5 @@
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-2-side0-4

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-2-side0-4/src/main/game_8003545C.c
@@ -147,2 +147,3 @@
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
@@ -150,3 +151,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
@@ -156,4 +156,4 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-2-side0-5

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-2-side0-5/src/main/game_8003545C.c
@@ -147,2 +147,3 @@
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
@@ -150,3 +151,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
```

### phe-sb-side1-3-side0-1

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-3-side0-1/src/main/game_8003545C.c
@@ -148,7 +148,8 @@
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
             hit_slot = *(s8 *)(rec + 0x171); /* PS1-layout: side 0 hit slot */
+            slot_base = rec + hit_slot * 8;
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
@@ -157,3 +158,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-3-side0-2

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-3-side0-2/src/main/game_8003545C.c
@@ -148,5 +148,5 @@
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
@@ -154,2 +154,3 @@
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
@@ -157,3 +158,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-3-side0-3

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-3-side0-3/src/main/game_8003545C.c
@@ -148,5 +148,5 @@
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
@@ -155,5 +155,5 @@
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-3-side0-4

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-3-side0-4/src/main/game_8003545C.c
@@ -148,5 +148,5 @@
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
@@ -156,4 +156,4 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-3-side0-5

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-3-side0-5/src/main/game_8003545C.c
@@ -148,5 +148,5 @@
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
```

### phe-sb-side1-4-side0-1

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-4-side0-1/src/main/game_8003545C.c
@@ -149,6 +149,7 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
             hit_slot = *(s8 *)(rec + 0x171); /* PS1-layout: side 0 hit slot */
+            slot_base = rec + hit_slot * 8;
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
@@ -157,3 +158,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-4-side0-2

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-4-side0-2/src/main/game_8003545C.c
@@ -149,4 +149,4 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
@@ -154,2 +154,3 @@
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
@@ -157,3 +158,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-4-side0-3

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-4-side0-3/src/main/game_8003545C.c
@@ -149,4 +149,4 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
@@ -155,5 +155,5 @@
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-4-side0-4

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-4-side0-4/src/main/game_8003545C.c
@@ -149,4 +149,4 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
@@ -156,4 +156,4 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-4-side0-5

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-4-side0-5/src/main/game_8003545C.c
@@ -149,4 +149,4 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
-            slot_base = rec + hit_slot * 8;
         } else {
```

### phe-sb-side1-5-side0-1

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-5-side0-1/src/main/game_8003545C.c
@@ -153,2 +153,3 @@
             hit_slot = *(s8 *)(rec + 0x171); /* PS1-layout: side 0 hit slot */
+            slot_base = rec + hit_slot * 8;
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
@@ -157,3 +158,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-5-side0-2

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-5-side0-2/src/main/game_8003545C.c
@@ -154,2 +154,3 @@
             fx[2] = Weapon_hit_effect_types[hit_slot * 12]; /* PS1-layout: effect type */
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
@@ -157,3 +158,2 @@
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-5-side0-3

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-5-side0-3/src/main/game_8003545C.c
@@ -155,5 +155,5 @@
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

### phe-sb-side1-5-side0-4

Linked figure: 17/1000, 432/452 B.

```diff
--- BASE/src/main/game_8003545C.c
+++ phe-sb-side1-5-side0-4/src/main/game_8003545C.c
@@ -156,4 +156,4 @@
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
+            slot_base = rec + hit_slot * 8;
             *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
-            slot_base = rec + hit_slot * 8;
         }
```

## Sound_stop_used_slots (remeasured)

Nine forms. The first pass wrote "direct forms 24/1032 to 33/1564"; the direct forms rebuilt here measure 32/1384 to 32/2022 and the two-view form 33/1235, so the unsaved first-pass direct spellings are not reproduced (carried as figures only, no diff).

### sss-seq-view

Linked figure: 19/771, 168/168 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sss-seq-view/src/main/game_80017618.c
@@ -2224,3 +2224,3 @@
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(slots[i].acc, D_80098AFC[i * 8]);
             }
```

### sss-mode-view

Linked figure: 19/776, 168/168 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sss-mode-view/src/main/game_80017618.c
@@ -2220,4 +2220,4 @@
     for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
-            if (slots[i].mode == 0) {
+        if (slots[i].acc != -1 && D_80098AFA[i * 8] != -1) {
+            if (D_80098AFA[i * 8] == 0) {
                 func_80070114(slots[i].acc);
```

### sss-mode+seq-view

Linked figure: 33/1235, 168/168 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sss-mode+seq-view/src/main/game_80017618.c
@@ -2220,7 +2220,7 @@
     for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
-            if (slots[i].mode == 0) {
+        if (slots[i].acc != -1 && D_80098AFA[i * 8] != -1) {
+            if (D_80098AFA[i * 8] == 0) {
                 func_80070114(slots[i].acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(slots[i].acc, D_80098AFC[i * 8]);
             }
```

### sss-direct

Linked figure: 32/2022, 156/168 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sss-direct/src/main/game_80017618.c
@@ -2216,3 +2216,2 @@
 void Sound_stop_used_slots(void) {
-    SepSlot *slots = (SepSlot *)D_80098AF8; /* PS1-layout */
     s32 i;
@@ -2220,7 +2219,7 @@
     for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
-            if (slots[i].mode == 0) {
-                func_80070114(slots[i].acc);
+        if (D_80098AF8[i].acc != -1 && D_80098AF8[i].mode != -1) {
+            if (D_80098AF8[i].mode == 0) {
+                func_80070114(D_80098AF8[i].acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(D_80098AF8[i].acc, D_80098AF8[i].seq);
             }
```

### sss-direct-mode-view

Linked figure: 32/1384, 168/168 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sss-direct-mode-view/src/main/game_80017618.c
@@ -2216,3 +2216,2 @@
 void Sound_stop_used_slots(void) {
-    SepSlot *slots = (SepSlot *)D_80098AF8; /* PS1-layout */
     s32 i;
@@ -2220,7 +2219,7 @@
     for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
-            if (slots[i].mode == 0) {
-                func_80070114(slots[i].acc);
+        if (D_80098AF8[i].acc != -1 && D_80098AFA[i * 8] != -1) {
+            if (D_80098AFA[i * 8] == 0) {
+                func_80070114(D_80098AF8[i].acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(D_80098AF8[i].acc, D_80098AF8[i].seq);
             }
```

### sss-direct-both-views

Linked figure: 32/1384, 168/168 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sss-direct-both-views/src/main/game_80017618.c
@@ -2216,3 +2216,2 @@
 void Sound_stop_used_slots(void) {
-    SepSlot *slots = (SepSlot *)D_80098AF8; /* PS1-layout */
     s32 i;
@@ -2220,7 +2219,7 @@
     for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
-            if (slots[i].mode == 0) {
-                func_80070114(slots[i].acc);
+        if (D_80098AF8[i].acc != -1 && D_80098AFA[i * 8] != -1) {
+            if (D_80098AFA[i * 8] == 0) {
+                func_80070114(D_80098AF8[i].acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(D_80098AF8[i].acc, D_80098AFC[i * 8]);
             }
```

### sss-mode-raw-m2

Linked figure: 28/1055, 188/168 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sss-mode-raw-m2/src/main/game_80017618.c
@@ -2220,7 +2220,7 @@
     for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
-            if (slots[i].mode == 0) {
+        if (slots[i].acc != -1 && ((s8 *)&D_80098AFC[i * 8])[-2] != -1) {
+            if (((s8 *)&D_80098AFC[i * 8])[-2] == 0) {
                 func_80070114(slots[i].acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(slots[i].acc, D_80098AFC[i * 8]);
             }
```

### sss-slot-ptr

Linked figure: 20/682, 152/168 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sss-slot-ptr/src/main/game_80017618.c
@@ -2220,7 +2220,9 @@
     for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
-            if (slots[i].mode == 0) {
-                func_80070114(slots[i].acc);
+        SepSlot *slot = &slots[i];
+
+        if (slot->acc != -1 && slot->mode != -1) {
+            if (slot->mode == 0) {
+                func_80070114(slot->acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(slot->acc, slot->seq);
             }
```

### sss-ptr-walk

Linked figure: 21/1500, 176/168 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sss-ptr-walk/src/main/game_80017618.c
@@ -2217,10 +2217,10 @@
     SepSlot *slots = (SepSlot *)D_80098AF8; /* PS1-layout */
-    s32 i;
-
-    for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
-            if (slots[i].mode == 0) {
-                func_80070114(slots[i].acc);
+    SepSlot *slot;
+
+    for (slot = slots; slot < slots + 4; slot++) {
+        if (slot->acc != -1 && slot->mode != -1) {
+            if (slot->mode == 0) {
+                func_80070114(slot->acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(slot->acc, slot->seq);
             }
```

## Start_bar_draw (remeasured)

Parked constants (admitted parked-const) for the tpage 0xC and the CLUT 0x3E83: four types times two orders at the top of the declarations, and s32 in both orders after `DispBuf *ot;`.

### sbd-s32-tc-top

Linked figure: 20/900, 548/548 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sbd-s32-tc-top/src/main/game_8005ECE0.c
@@ -1505,2 +1505,4 @@
     Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    s32 tpage = 0xC;
+    s32 clut = 0x3E83;
     u32 *start;
@@ -1520,4 +1522,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv3 = col2 | 0x61;
@@ -1532,4 +1534,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv1 = col | 0x73;
```

### sbd-s32-ct-top

Linked figure: 20/900, 548/548 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sbd-s32-ct-top/src/main/game_8005ECE0.c
@@ -1505,2 +1505,4 @@
     Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    s32 clut = 0x3E83;
+    s32 tpage = 0xC;
     u32 *start;
@@ -1520,4 +1522,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv3 = col2 | 0x61;
@@ -1532,4 +1534,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv1 = col | 0x73;
```

### sbd-u16-tc-top

Linked figure: 20/900, 548/548 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sbd-u16-tc-top/src/main/game_8005ECE0.c
@@ -1505,2 +1505,4 @@
     Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    u16 tpage = 0xC;
+    u16 clut = 0x3E83;
     u32 *start;
@@ -1520,4 +1522,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv3 = col2 | 0x61;
@@ -1532,4 +1534,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv1 = col | 0x73;
```

### sbd-u16-ct-top

Linked figure: 20/900, 548/548 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sbd-u16-ct-top/src/main/game_8005ECE0.c
@@ -1505,2 +1505,4 @@
     Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    u16 clut = 0x3E83;
+    u16 tpage = 0xC;
     u32 *start;
@@ -1520,4 +1522,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv3 = col2 | 0x61;
@@ -1532,4 +1534,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv1 = col | 0x73;
```

### sbd-s16-tc-top

Linked figure: 20/900, 548/548 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sbd-s16-tc-top/src/main/game_8005ECE0.c
@@ -1505,2 +1505,4 @@
     Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    s16 tpage = 0xC;
+    s16 clut = 0x3E83;
     u32 *start;
@@ -1520,4 +1522,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv3 = col2 | 0x61;
@@ -1532,4 +1534,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv1 = col | 0x73;
```

### sbd-s16-ct-top

Linked figure: 20/900, 548/548 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sbd-s16-ct-top/src/main/game_8005ECE0.c
@@ -1505,2 +1505,4 @@
     Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    s16 clut = 0x3E83;
+    s16 tpage = 0xC;
     u32 *start;
@@ -1520,4 +1522,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv3 = col2 | 0x61;
@@ -1532,4 +1534,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv1 = col | 0x73;
```

### sbd-u32-tc-top

Linked figure: 20/900, 548/548 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sbd-u32-tc-top/src/main/game_8005ECE0.c
@@ -1505,2 +1505,4 @@
     Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    u32 tpage = 0xC;
+    u32 clut = 0x3E83;
     u32 *start;
@@ -1520,4 +1522,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv3 = col2 | 0x61;
@@ -1532,4 +1534,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv1 = col | 0x73;
```

### sbd-u32-ct-top

Linked figure: 20/900, 548/548 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sbd-u32-ct-top/src/main/game_8005ECE0.c
@@ -1505,2 +1505,4 @@
     Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    u32 clut = 0x3E83;
+    u32 tpage = 0xC;
     u32 *start;
@@ -1520,4 +1522,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv3 = col2 | 0x61;
@@ -1532,4 +1534,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv1 = col | 0x73;
```

### sbd-s32-tc-after-ot

Linked figure: 20/900, 548/548 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sbd-s32-tc-after-ot/src/main/game_8005ECE0.c
@@ -1510,2 +1510,4 @@
     DispBuf *ot;
+    s32 tpage = 0xC;
+    s32 clut = 0x3E83;

@@ -1520,4 +1522,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv3 = col2 | 0x61;
@@ -1532,4 +1534,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv1 = col | 0x73;
```

### sbd-s32-ct-after-ot

Linked figure: 20/900, 548/548 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sbd-s32-ct-after-ot/src/main/game_8005ECE0.c
@@ -1510,2 +1510,4 @@
     DispBuf *ot;
+    s32 clut = 0x3E83;
+    s32 tpage = 0xC;

@@ -1520,4 +1522,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv3 = col2 | 0x61;
@@ -1532,4 +1534,4 @@
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = tpage;
+    prim->clut = clut;
     prim->uv1 = col | 0x73;
```

## StgFx_spray (remeasured)

Fifteen forms (the first pass counted 13): parameter types, four placements of the odds copy, the loop index declared first, ternary clamps and the six orders of copying count / row / odds into locals.

### sfs-s32-count

Linked figure: 24/146, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-s32-count/src/main/game_80043F34.c
@@ -1139,3 +1139,3 @@
  * FUNCTIONAL: test src/pc/functest/StgFx_spray.c (docs/hard/hard-m7-mainbig2.md). */
-void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+void StgFx_spray(void *pos, s32 count, u32 odds, u32 row) {
     u32 step;
@@ -1150,3 +1150,3 @@

-    if (count > 0x10) {
+    if ((u32)count > 0x10) {
         count = 0x10;
@@ -1158,3 +1158,3 @@
     angle = rand() & 0xFFF;
-    for (i = 0; i < count; i++, angle += step) {
+    for (i = 0; i < (u32)count; i++, angle += step) {
         rec = func_80031618();
```

### sfs-s32-row

Linked figure: 24/146, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-s32-row/src/main/game_80043F34.c
@@ -1139,3 +1139,3 @@
  * FUNCTIONAL: test src/pc/functest/StgFx_spray.c (docs/hard/hard-m7-mainbig2.md). */
-void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+void StgFx_spray(void *pos, u32 count, u32 odds, s32 row) {
     u32 step;
@@ -1153,3 +1153,3 @@
     }
-    if (row > 5) {
+    if ((u32)row > 5) {
         row = 5;
```

### sfs-u8-pos

Linked figure: 24/146, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-u8-pos/src/main/game_80043F34.c
@@ -1139,3 +1139,3 @@
  * FUNCTIONAL: test src/pc/functest/StgFx_spray.c (docs/hard/hard-m7-mainbig2.md). */
-void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+void StgFx_spray(u8 *pos, u32 count, u32 odds, u32 row) {
     u32 step;
```

### sfs-odds-after-decls

Linked figure: 24/146, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-odds-after-decls/src/main/game_80043F34.c
@@ -1148,3 +1148,5 @@
     u32 type;
-    u32 odds_v = odds;
+    u32 odds_v;
+
+    odds_v = odds;

```

### sfs-odds-after-clamps

Linked figure: 29/554, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-odds-after-clamps/src/main/game_80043F34.c
@@ -1148,3 +1148,3 @@
     u32 type;
-    u32 odds_v = odds;
+    u32 odds_v;

@@ -1156,2 +1156,3 @@
     }
+    odds_v = odds;
     step = StgFx_spray_angle_steps[count];
```

### sfs-odds-after-step

Linked figure: 29/554, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-odds-after-step/src/main/game_80043F34.c
@@ -1148,3 +1148,3 @@
     u32 type;
-    u32 odds_v = odds;
+    u32 odds_v;

@@ -1157,2 +1157,3 @@
     step = StgFx_spray_angle_steps[count];
+    odds_v = odds;
     angle = rand() & 0xFFF;
```

### sfs-odds-first-decl

Linked figure: 24/146, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-odds-first-decl/src/main/game_80043F34.c
@@ -1140,2 +1140,3 @@
 void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+    u32 odds_v = odds;
     u32 step;
@@ -1148,3 +1149,2 @@
     u32 type;
-    u32 odds_v = odds;

```

### sfs-index-first

Linked figure: 24/146, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-index-first/src/main/game_80043F34.c
@@ -1140,5 +1140,5 @@
 void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+    u32 i;
     u32 step;
     u32 angle;
-    u32 i;
     u8 *rec;
```

### sfs-ternary-clamps

Linked figure: 39/1376, 780/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-ternary-clamps/src/main/game_80043F34.c
@@ -1150,8 +1150,4 @@

-    if (count > 0x10) {
-        count = 0x10;
-    }
-    if (row > 5) {
-        row = 5;
-    }
+    count = count > 0x10 ? 0x10 : count;
+    row = row > 5 ? 5 : row;
     step = StgFx_spray_angle_steps[count];
```

### sfs-copy-odds-count-row

Linked figure: 24/146, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-copy-odds-count-row/src/main/game_80043F34.c
@@ -1139,3 +1139,3 @@
  * FUNCTIONAL: test src/pc/functest/StgFx_spray.c (docs/hard/hard-m7-mainbig2.md). */
-void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+void StgFx_spray(void *pos, u32 count_a, u32 odds, u32 row_a) {
     u32 step;
@@ -1149,2 +1149,4 @@
     u32 odds_v = odds;
+    u32 count = count_a;
+    u32 row = row_a;

```

### sfs-copy-odds-row-count

Linked figure: 26/201, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-copy-odds-row-count/src/main/game_80043F34.c
@@ -1139,3 +1139,3 @@
  * FUNCTIONAL: test src/pc/functest/StgFx_spray.c (docs/hard/hard-m7-mainbig2.md). */
-void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+void StgFx_spray(void *pos, u32 count_a, u32 odds, u32 row_a) {
     u32 step;
@@ -1149,2 +1149,4 @@
     u32 odds_v = odds;
+    u32 row = row_a;
+    u32 count = count_a;

```

### sfs-copy-count-odds-row

Linked figure: 24/146, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-copy-count-odds-row/src/main/game_80043F34.c
@@ -1139,3 +1139,3 @@
  * FUNCTIONAL: test src/pc/functest/StgFx_spray.c (docs/hard/hard-m7-mainbig2.md). */
-void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+void StgFx_spray(void *pos, u32 count_a, u32 odds, u32 row_a) {
     u32 step;
@@ -1148,3 +1148,5 @@
     u32 type;
+    u32 count = count_a;
     u32 odds_v = odds;
+    u32 row = row_a;

```

### sfs-copy-count-row-odds

Linked figure: 24/146, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-copy-count-row-odds/src/main/game_80043F34.c
@@ -1139,3 +1139,3 @@
  * FUNCTIONAL: test src/pc/functest/StgFx_spray.c (docs/hard/hard-m7-mainbig2.md). */
-void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+void StgFx_spray(void *pos, u32 count_a, u32 odds, u32 row_a) {
     u32 step;
@@ -1148,2 +1148,4 @@
     u32 type;
+    u32 count = count_a;
+    u32 row = row_a;
     u32 odds_v = odds;
```

### sfs-copy-row-odds-count

Linked figure: 26/201, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-copy-row-odds-count/src/main/game_80043F34.c
@@ -1139,3 +1139,3 @@
  * FUNCTIONAL: test src/pc/functest/StgFx_spray.c (docs/hard/hard-m7-mainbig2.md). */
-void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+void StgFx_spray(void *pos, u32 count_a, u32 odds, u32 row_a) {
     u32 step;
@@ -1148,3 +1148,5 @@
     u32 type;
+    u32 row = row_a;
     u32 odds_v = odds;
+    u32 count = count_a;

```

### sfs-copy-row-count-odds

Linked figure: 26/201, 764/764 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfs-copy-row-count-odds/src/main/game_80043F34.c
@@ -1139,3 +1139,3 @@
  * FUNCTIONAL: test src/pc/functest/StgFx_spray.c (docs/hard/hard-m7-mainbig2.md). */
-void StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
+void StgFx_spray(void *pos, u32 count_a, u32 odds, u32 row_a) {
     u32 step;
@@ -1148,2 +1148,4 @@
     u32 type;
+    u32 row = row_a;
+    u32 count = count_a;
     u32 odds_v = odds;
```

## Fade_draw_overlay (remeasured)

Twelve forms. The first pass wrote a worst of 53/2805; the worst rebuilt here is 51/1710 (buf read first), so that unsaved form is not reproduced (carried as a figure only). The farm permuter job 34duxv5q ran on the fdo-pad6-top body.

### fdo-pad6-top

Linked figure: 21/105, 268/268 B.

```diff
--- BASE/src/main/game_80017618.c
+++ fdo-pad6-top/src/main/game_80017618.c
@@ -362,2 +362,3 @@
 void Fade_draw_overlay(void) {
+    s32 pad[6];
     if (D_80098A70[0] != 0) {
```

### fdo-pad5-top

Linked figure: 21/105, 268/268 B.

```diff
--- BASE/src/main/game_80017618.c
+++ fdo-pad5-top/src/main/game_80017618.c
@@ -362,2 +362,3 @@
 void Fade_draw_overlay(void) {
+    s32 pad[5];
     if (D_80098A70[0] != 0) {
```

### fdo-u8pad18-top

Linked figure: 21/105, 268/268 B.

```diff
--- BASE/src/main/game_80017618.c
+++ fdo-u8pad18-top/src/main/game_80017618.c
@@ -362,2 +362,3 @@
 void Fade_draw_overlay(void) {
+    u8 pad[0x18];
     if (D_80098A70[0] != 0) {
```

### fdo-pad4-top

Linked figure: 23/115, 268/268 B.

```diff
--- BASE/src/main/game_80017618.c
+++ fdo-pad4-top/src/main/game_80017618.c
@@ -362,2 +362,3 @@
 void Fade_draw_overlay(void) {
+    s32 pad[4];
     if (D_80098A70[0] != 0) {
```

### fdo-pad6-inner

Linked figure: 21/105, 268/268 B.

```diff
--- BASE/src/main/game_80017618.c
+++ fdo-pad6-inner/src/main/game_80017618.c
@@ -365,2 +365,3 @@
         u8 buf;
+        s32 pad[6];

```

### fdo-pad6+buf-u32

Linked figure: 21/105, 268/268 B.

```diff
--- BASE/src/main/game_80017618.c
+++ fdo-pad6+buf-u32/src/main/game_80017618.c
@@ -362,5 +362,6 @@
 void Fade_draw_overlay(void) {
+    s32 pad[6];
     if (D_80098A70[0] != 0) {
         FadeDB *db;
-        u8 buf;
+        u32 buf;

```

### fdo-pad6+buf-s32

Linked figure: 21/105, 268/268 B.

```diff
--- BASE/src/main/game_80017618.c
+++ fdo-pad6+buf-s32/src/main/game_80017618.c
@@ -362,5 +362,6 @@
 void Fade_draw_overlay(void) {
+    s32 pad[6];
     if (D_80098A70[0] != 0) {
         FadeDB *db;
-        u8 buf;
+        s32 buf;

```

### fdo-pad6+buf-first

Linked figure: 21/105, 268/268 B.

```diff
--- BASE/src/main/game_80017618.c
+++ fdo-pad6+buf-first/src/main/game_80017618.c
@@ -362,5 +362,6 @@
 void Fade_draw_overlay(void) {
+    s32 pad[6];
     if (D_80098A70[0] != 0) {
+        u8 buf;
         FadeDB *db;
-        u8 buf;

```

### fdo-pad6+buf-read-first

Linked figure: 51/1710, 244/268 B.

```diff
--- BASE/src/main/game_80017618.c
+++ fdo-pad6+buf-read-first/src/main/game_80017618.c
@@ -362,10 +362,10 @@
 void Fade_draw_overlay(void) {
+    s32 pad[6];
     if (D_80098A70[0] != 0) {
         FadeDB *db;
-        u8 buf;
-
-        D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].r0 = D_80098A76;
-        D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].g0 = D_80098A76;
-        D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].b0 = D_80098A76;
-        buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
+        u8 buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
+
+        D_80098A28[buf].r0 = D_80098A76;
+        D_80098A28[buf].g0 = D_80098A76;
+        D_80098A28[buf].b0 = D_80098A76;
         db = PS1_P(FadeDB, D_80098934[0]);
```

### fdo-pad6+tile-ptr

Linked figure: 23/165, 268/268 B.

```diff
--- BASE/src/main/game_80017618.c
+++ fdo-pad6+tile-ptr/src/main/game_80017618.c
@@ -362,2 +362,3 @@
 void Fade_draw_overlay(void) {
+    s32 pad[6];
     if (D_80098A70[0] != 0) {
@@ -365,2 +366,3 @@
         u8 buf;
+        TILE *tile;

@@ -371,3 +373,4 @@
         db = PS1_P(FadeDB, D_80098934[0]);
-        addPrim(&db->ot1, &D_80098A28[buf]);
+        tile = &D_80098A28[buf];
+        addPrim(&db->ot1, tile);
         addPrim(&db->ot1, &D_80098A10[buf]);
```

### fdo-pad6+ot-local

Linked figure: 21/105, 268/268 B.

```diff
--- BASE/src/main/game_80017618.c
+++ fdo-pad6+ot-local/src/main/game_80017618.c
@@ -362,2 +362,3 @@
 void Fade_draw_overlay(void) {
+    s32 pad[6];
     if (D_80098A70[0] != 0) {
@@ -365,2 +366,3 @@
         u8 buf;
+        u32 *ot;

@@ -371,4 +373,5 @@
         db = PS1_P(FadeDB, D_80098934[0]);
-        addPrim(&db->ot1, &D_80098A28[buf]);
-        addPrim(&db->ot1, &D_80098A10[buf]);
+        ot = &db->ot1;
+        addPrim(ot, &D_80098A28[buf]);
+        addPrim(ot, &D_80098A10[buf]);
     }
```

### fdo-pad6+db-first

Linked figure: 21/105, 268/268 B.

```diff
--- BASE/src/main/game_80017618.c
+++ fdo-pad6+db-first/src/main/game_80017618.c
@@ -362,2 +362,3 @@
 void Fade_draw_overlay(void) {
+    s32 pad[6];
     if (D_80098A70[0] != 0) {
@@ -369,4 +370,4 @@
         D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].b0 = D_80098A76;
+        db = PS1_P(FadeDB, D_80098934[0]);
         buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
-        db = PS1_P(FadeDB, D_80098934[0]);
         addPrim(&db->ot1, &D_80098A28[buf]);
```

## Actor_aim_turn_step (remeasured)

### aat-register-held

Linked figure: 27/752, 184/192 B.

```diff
--- BASE/src/main/game_8003BE40.c
+++ aat-register-held/src/main/game_8003BE40.c
@@ -3666,3 +3666,3 @@
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
-    u16 held = *(u16 *)(rec + 0x11C);
+    register u16 held = *(u16 *)(rec + 0x11C);
     u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
```

### aat-held-u32

Linked figure: 27/752, 184/192 B.

```diff
--- BASE/src/main/game_8003BE40.c
+++ aat-held-u32/src/main/game_8003BE40.c
@@ -3666,3 +3666,3 @@
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
-    u16 held = *(u16 *)(rec + 0x11C);
+    u32 held = *(u16 *)(rec + 0x11C);
     u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
```

### aat-register-held+result

Linked figure: 27/752, 184/192 B.

```diff
--- BASE/src/main/game_8003BE40.c
+++ aat-register-held+result/src/main/game_8003BE40.c
@@ -3666,6 +3666,6 @@
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
-    u16 held = *(u16 *)(rec + 0x11C);
+    register u16 held = *(u16 *)(rec + 0x11C);
     u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
     u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
-    s32 result = 0;
+    register s32 result = 0;

```

### aat-result-else

Linked figure: 23/1037, 188/192 B.

```diff
--- BASE/src/main/game_8003BE40.c
+++ aat-result-else/src/main/game_8003BE40.c
@@ -3669,3 +3669,3 @@
     u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
-    s32 result = 0;
+    s32 result;

@@ -3681,2 +3681,3 @@
         *(u16 *)(rec + 0xB4) = 0;
+        result = 0;
     }
```

## Start_down_menu_step (remeasured)

### sdm-copy-u8

Linked figure: 28/240, 1252/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-copy-u8/src/main/game_8005ECE0.c
@@ -929,6 +929,7 @@
             u8 choice = D_80098B2D;
+            u8 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-copy-u8-assigned

Linked figure: 28/240, 1252/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-copy-u8-assigned/src/main/game_8005ECE0.c
@@ -929,6 +929,8 @@
             u8 choice = D_80098B2D;
-
+            u8 pos;
+
+            pos = choice;
             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-u8-choice-u16-pos

Linked figure: 22/318, 1256/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-u8-choice-u16-pos/src/main/game_8005ECE0.c
@@ -929,6 +929,7 @@
             u8 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-u8-choice-u32-pos

Linked figure: 22/318, 1256/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-u8-choice-u32-pos/src/main/game_8005ECE0.c
@@ -929,6 +929,7 @@
             u8 choice = D_80098B2D;
+            u32 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-u8-choice-s32-pos

Linked figure: 22/318, 1256/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-u8-choice-s32-pos/src/main/game_8005ECE0.c
@@ -929,6 +929,7 @@
             u8 choice = D_80098B2D;
+            s32 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-s32-choice-u16-pos

Linked figure: 21/118, 1256/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-s32-choice-u16-pos/src/main/game_8005ECE0.c
@@ -928,7 +928,8 @@
         {
-            u8 choice = D_80098B2D;
+            s32 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-u32-choice-u16-pos

Linked figure: 21/118, 1256/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-u32-choice-u16-pos/src/main/game_8005ECE0.c
@@ -928,7 +928,8 @@
         {
-            u8 choice = D_80098B2D;
+            u32 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-s32u16+list_pos-s32

Linked figure: 21/118, 1256/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-s32u16+list_pos-s32/src/main/game_8005ECE0.c
@@ -848,3 +848,3 @@
 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
+    s32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -928,7 +928,8 @@
         {
-            u8 choice = D_80098B2D;
+            s32 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-s32u16+list_pos-u16

Linked figure: 67/746, 1264/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-s32u16+list_pos-u16/src/main/game_8005ECE0.c
@@ -848,3 +848,3 @@
 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
+    u16 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -928,7 +928,8 @@
         {
-            u8 choice = D_80098B2D;
+            s32 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-s32u16+list_pos-u8

Linked figure: 67/746, 1264/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-s32u16+list_pos-u8/src/main/game_8005ECE0.c
@@ -848,3 +848,3 @@
 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
+    u8 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -928,7 +928,8 @@
         {
-            u8 choice = D_80098B2D;
+            s32 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-s32u16+list_pos-s16

Linked figure: 67/746, 1264/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-s32u16+list_pos-s16/src/main/game_8005ECE0.c
@@ -848,3 +848,3 @@
 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
+    s16 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -928,7 +928,8 @@
         {
-            u8 choice = D_80098B2D;
+            s32 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-s32u16+order-pl-first

Linked figure: 21/118, 1256/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-s32u16+order-pl-first/src/main/game_8005ECE0.c
@@ -848,4 +848,4 @@
 s32 Start_down_menu_step(u32 *state_word) {
+    PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u32 list_pos;
-    PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = D_800C0C2A[0];
@@ -928,7 +928,8 @@
         {
-            u8 choice = D_80098B2D;
+            s32 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-s32u16+order-pad-first

Linked figure: 21/118, 1256/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-s32u16+order-pad-first/src/main/game_8005ECE0.c
@@ -848,5 +848,5 @@
 s32 Start_down_menu_step(u32 *state_word) {
+    u16 pad = D_800C0C2A[0];
     u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
-    u16 pad = D_800C0C2A[0];
     s32 flags;
@@ -928,7 +928,8 @@
         {
-            u8 choice = D_80098B2D;
+            s32 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-s32u16+order-flags-first

Linked figure: 21/118, 1256/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-s32u16+order-flags-first/src/main/game_8005ECE0.c
@@ -848,2 +848,3 @@
 s32 Start_down_menu_step(u32 *state_word) {
+    s32 flags;
     u32 list_pos;
@@ -851,3 +852,2 @@
     u16 pad = D_800C0C2A[0];
-    s32 flags;

@@ -928,7 +928,8 @@
         {
-            u8 choice = D_80098B2D;
+            s32 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-s32u16+order-list_pos-after-pad

Linked figure: 21/118, 1256/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-s32u16+order-list_pos-after-pad/src/main/game_8005ECE0.c
@@ -848,5 +848,5 @@
 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = D_800C0C2A[0];
+    u32 list_pos;
     s32 flags;
@@ -928,7 +928,8 @@
         {
-            u8 choice = D_80098B2D;
+            s32 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-s32u16+order-list_pos-last

Linked figure: 21/118, 1256/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-s32u16+order-list_pos-last/src/main/game_8005ECE0.c
@@ -848,3 +848,2 @@
 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -852,2 +851,3 @@
     s32 flags;
+    u32 list_pos;

@@ -928,7 +928,8 @@
         {
-            u8 choice = D_80098B2D;
+            s32 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

### sdm-s32u16+order-reversed

Linked figure: 21/118, 1256/1256 B.

```diff
--- BASE/src/main/game_8005ECE0.c
+++ sdm-s32u16+order-reversed/src/main/game_8005ECE0.c
@@ -848,6 +848,6 @@
 s32 Start_down_menu_step(u32 *state_word) {
+    s32 flags;
+    u16 pad = D_800C0C2A[0];
+    PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u32 list_pos;
-    PL_WORK *pl = (PL_WORK *)D_800B51B0;
-    u16 pad = D_800C0C2A[0];
-    s32 flags;

@@ -928,7 +928,8 @@
         {
-            u8 choice = D_80098B2D;
+            s32 choice = D_80098B2D;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
```

## Cd_read_buffer_start (remeasured)

The first pass wrote 29/1298 (unchanged from BASE); this form measures 22/565, 228/228. The unsaved first-pass spelling is not reproduced; the log takes this figure.

### crb-scalar-aliases

Linked figure: 22/565, 228/228 B.

```diff
--- BASE/src/main/game_80017618.c
+++ crb-scalar-aliases/src/main/game_80017618.c
@@ -2276,2 +2276,4 @@
 void Cd_sync_cb(u8 intr, u8 *result);
+extern u8 D_80098814_s __asm__("D_80098814");
+extern u8 D_80098A98_s __asm__("D_80098A98");
 void Cd_read_buffer_start(s32 arg0, u8 *arg1);
@@ -3081,4 +3083,4 @@
     CdReadyCallback(Cd_ready_cb_buffer);
-    Cd_control_b_retry(2, D_80098814, D_80098A98);
-    Cd_control_b_retry(6, NULL, D_80098A98);
+    Cd_control_b_retry(2, &D_80098814_s, &D_80098A98_s);
+    Cd_control_b_retry(6, NULL, &D_80098A98_s);
 }
```

## Cd_supervise (remeasured)

Seven forms. They measure better than the first pass wrote (best 22/110 336/336 against 25/125): the remeasured figures replace the first pass's in the log.

### cds-read

Linked figure: 35/765, 344/336 B.

```diff
--- BASE/src/main/game_80017618.c
+++ cds-read/src/main/game_80017618.c
@@ -2960,2 +2960,3 @@

+extern u8 D_80098A98_r[] __asm__("D_80098A98");
 void Cd_supervise(void) {
@@ -2974,4 +2975,4 @@
         Cd_control_b_retry(1, NULL, D_80098A98);
-        D_80098AB8[0] = D_80098A98[0];
-        if (D_80098A98[0] & 0x20) {
+        D_80098AB8[0] = D_80098A98_r[0];
+        if (D_80098A98_r[0] & 0x20) {
             Cd_control_b_retry(0x11, NULL, D_80098A98);
```

### cds-first-call

Linked figure: 31/305, 332/336 B.

```diff
--- BASE/src/main/game_80017618.c
+++ cds-first-call/src/main/game_80017618.c
@@ -2960,2 +2960,3 @@

+extern u8 D_80098A98_r[] __asm__("D_80098A98");
 void Cd_supervise(void) {
@@ -2973,3 +2974,3 @@
     if (D_800988D0 == 2) {
-        Cd_control_b_retry(1, NULL, D_80098A98);
+        Cd_control_b_retry(1, NULL, D_80098A98_r);
         D_80098AB8[0] = D_80098A98[0];
```

### cds-second-call

Linked figure: 34/565, 344/336 B.

```diff
--- BASE/src/main/game_80017618.c
+++ cds-second-call/src/main/game_80017618.c
@@ -2960,2 +2960,3 @@

+extern u8 D_80098A98_s[] __asm__("D_80098A98");
 void Cd_supervise(void) {
@@ -2976,3 +2977,3 @@
         if (D_80098A98[0] & 0x20) {
-            Cd_control_b_retry(0x11, NULL, D_80098A98);
+            Cd_control_b_retry(0x11, NULL, D_80098A98_s);
             Cd_play_sector = CdPosToInt(D_80098A9D);
```

### cds-first+second-two-aliases

Linked figure: 22/110, 336/336 B.

```diff
--- BASE/src/main/game_80017618.c
+++ cds-first+second-two-aliases/src/main/game_80017618.c
@@ -2960,2 +2960,4 @@

+extern u8 D_80098A98_r[] __asm__("D_80098A98");
+extern u8 D_80098A98_s[] __asm__("D_80098A98");
 void Cd_supervise(void) {
@@ -2973,6 +2975,6 @@
     if (D_800988D0 == 2) {
-        Cd_control_b_retry(1, NULL, D_80098A98);
+        Cd_control_b_retry(1, NULL, D_80098A98_r);
         D_80098AB8[0] = D_80098A98[0];
         if (D_80098A98[0] & 0x20) {
-            Cd_control_b_retry(0x11, NULL, D_80098A98);
+            Cd_control_b_retry(0x11, NULL, D_80098A98_s);
             Cd_play_sector = CdPosToInt(D_80098A9D);
```

### cds-first+read

Linked figure: 22/110, 336/336 B.

```diff
--- BASE/src/main/game_80017618.c
+++ cds-first+read/src/main/game_80017618.c
@@ -2960,2 +2960,4 @@

+extern u8 D_80098A98_r[] __asm__("D_80098A98");
+extern u8 D_80098A98_s[] __asm__("D_80098A98");
 void Cd_supervise(void) {
@@ -2973,5 +2975,5 @@
     if (D_800988D0 == 2) {
-        Cd_control_b_retry(1, NULL, D_80098A98);
-        D_80098AB8[0] = D_80098A98[0];
-        if (D_80098A98[0] & 0x20) {
+        Cd_control_b_retry(1, NULL, D_80098A98_r);
+        D_80098AB8[0] = D_80098A98_s[0];
+        if (D_80098A98_s[0] & 0x20) {
             Cd_control_b_retry(0x11, NULL, D_80098A98);
```

### cds-second+read

Linked figure: 22/110, 336/336 B.

```diff
--- BASE/src/main/game_80017618.c
+++ cds-second+read/src/main/game_80017618.c
@@ -2960,2 +2960,4 @@

+extern u8 D_80098A98_r[] __asm__("D_80098A98");
+extern u8 D_80098A98_s[] __asm__("D_80098A98");
 void Cd_supervise(void) {
@@ -2974,5 +2976,5 @@
         Cd_control_b_retry(1, NULL, D_80098A98);
-        D_80098AB8[0] = D_80098A98[0];
-        if (D_80098A98[0] & 0x20) {
-            Cd_control_b_retry(0x11, NULL, D_80098A98);
+        D_80098AB8[0] = D_80098A98_r[0];
+        if (D_80098A98_r[0] & 0x20) {
+            Cd_control_b_retry(0x11, NULL, D_80098A98_s);
             Cd_play_sector = CdPosToInt(D_80098A9D);
```

### cds-one-alias-all

Linked figure: 37/875, 340/336 B.

```diff
--- BASE/src/main/game_80017618.c
+++ cds-one-alias-all/src/main/game_80017618.c
@@ -2960,2 +2960,3 @@

+extern u8 D_80098A98_r[] __asm__("D_80098A98");
 void Cd_supervise(void) {
@@ -2973,6 +2974,6 @@
     if (D_800988D0 == 2) {
-        Cd_control_b_retry(1, NULL, D_80098A98);
-        D_80098AB8[0] = D_80098A98[0];
-        if (D_80098A98[0] & 0x20) {
-            Cd_control_b_retry(0x11, NULL, D_80098A98);
+        Cd_control_b_retry(1, NULL, D_80098A98_r);
+        D_80098AB8[0] = D_80098A98_r[0];
+        if (D_80098A98_r[0] & 0x20) {
+            Cd_control_b_retry(0x11, NULL, D_80098A98_r);
             Cd_play_sector = CdPosToInt(D_80098A9D);
```

## Sound_init (remeasured)

Eleven parked-constant forms (0x7F, 0xF, types, orders, placements), the chained 0x7F stores and loop 2 as do-while, while and with a separate counter.

### sin-park-s32-7f

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-park-s32-7f/src/main/game_80017618.c
@@ -1526,2 +1526,3 @@
     s32 i;
+    s32 v7f = 0x7F;

@@ -1536,8 +1537,8 @@
     D_80098958 = 0;
-    D_800AD144[0] = 0x7F;
-    D_800AD146 = 0x7F;
-    D_800AD152[0] = 0x7F;
-    D_800AD150 = 0x7F;
-    D_800AD14E[0] = 0x7F;
-    D_800AD14C[0] = 0x7F;
+    D_800AD144[0] = v7f;
+    D_800AD146 = v7f;
+    D_800AD152[0] = v7f;
+    D_800AD150 = v7f;
+    D_800AD14E[0] = v7f;
+    D_800AD14C[0] = v7f;
     D_800AD158[0] = 0xF;
```

### sin-park-u8-7f

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-park-u8-7f/src/main/game_80017618.c
@@ -1526,2 +1526,3 @@
     s32 i;
+    u8 v7f = 0x7F;

@@ -1536,8 +1537,8 @@
     D_80098958 = 0;
-    D_800AD144[0] = 0x7F;
-    D_800AD146 = 0x7F;
-    D_800AD152[0] = 0x7F;
-    D_800AD150 = 0x7F;
-    D_800AD14E[0] = 0x7F;
-    D_800AD14C[0] = 0x7F;
+    D_800AD144[0] = v7f;
+    D_800AD146 = v7f;
+    D_800AD152[0] = v7f;
+    D_800AD150 = v7f;
+    D_800AD14E[0] = v7f;
+    D_800AD14C[0] = v7f;
     D_800AD158[0] = 0xF;
```

### sin-park-u32-7f

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-park-u32-7f/src/main/game_80017618.c
@@ -1526,2 +1526,3 @@
     s32 i;
+    u32 v7f = 0x7F;

@@ -1536,8 +1537,8 @@
     D_80098958 = 0;
-    D_800AD144[0] = 0x7F;
-    D_800AD146 = 0x7F;
-    D_800AD152[0] = 0x7F;
-    D_800AD150 = 0x7F;
-    D_800AD14E[0] = 0x7F;
-    D_800AD14C[0] = 0x7F;
+    D_800AD144[0] = v7f;
+    D_800AD146 = v7f;
+    D_800AD152[0] = v7f;
+    D_800AD150 = v7f;
+    D_800AD14E[0] = v7f;
+    D_800AD14C[0] = v7f;
     D_800AD158[0] = 0xF;
```

### sin-park-s16-7f

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-park-s16-7f/src/main/game_80017618.c
@@ -1526,2 +1526,3 @@
     s32 i;
+    s16 v7f = 0x7F;

@@ -1536,8 +1537,8 @@
     D_80098958 = 0;
-    D_800AD144[0] = 0x7F;
-    D_800AD146 = 0x7F;
-    D_800AD152[0] = 0x7F;
-    D_800AD150 = 0x7F;
-    D_800AD14E[0] = 0x7F;
-    D_800AD14C[0] = 0x7F;
+    D_800AD144[0] = v7f;
+    D_800AD146 = v7f;
+    D_800AD152[0] = v7f;
+    D_800AD150 = v7f;
+    D_800AD14E[0] = v7f;
+    D_800AD14C[0] = v7f;
     D_800AD158[0] = 0xF;
```

### sin-park-s32-f

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-park-s32-f/src/main/game_80017618.c
@@ -1526,2 +1526,3 @@
     s32 i;
+    s32 vf = 0xF;

@@ -1542,3 +1543,3 @@
     D_800AD14C[0] = 0x7F;
-    D_800AD158[0] = 0xF;
+    D_800AD158[0] = vf;
     D_800AD159[0] = 0;
```

### sin-park-s32-7f-f

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-park-s32-7f-f/src/main/game_80017618.c
@@ -1526,2 +1526,4 @@
     s32 i;
+    s32 v7f = 0x7F;
+    s32 vf = 0xF;

@@ -1536,9 +1538,9 @@
     D_80098958 = 0;
-    D_800AD144[0] = 0x7F;
-    D_800AD146 = 0x7F;
-    D_800AD152[0] = 0x7F;
-    D_800AD150 = 0x7F;
-    D_800AD14E[0] = 0x7F;
-    D_800AD14C[0] = 0x7F;
-    D_800AD158[0] = 0xF;
+    D_800AD144[0] = v7f;
+    D_800AD146 = v7f;
+    D_800AD152[0] = v7f;
+    D_800AD150 = v7f;
+    D_800AD14E[0] = v7f;
+    D_800AD14C[0] = v7f;
+    D_800AD158[0] = vf;
     D_800AD159[0] = 0;
```

### sin-park-s32-f-7f

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-park-s32-f-7f/src/main/game_80017618.c
@@ -1526,2 +1526,4 @@
     s32 i;
+    s32 vf = 0xF;
+    s32 v7f = 0x7F;

@@ -1536,9 +1538,9 @@
     D_80098958 = 0;
-    D_800AD144[0] = 0x7F;
-    D_800AD146 = 0x7F;
-    D_800AD152[0] = 0x7F;
-    D_800AD150 = 0x7F;
-    D_800AD14E[0] = 0x7F;
-    D_800AD14C[0] = 0x7F;
-    D_800AD158[0] = 0xF;
+    D_800AD144[0] = v7f;
+    D_800AD146 = v7f;
+    D_800AD152[0] = v7f;
+    D_800AD150 = v7f;
+    D_800AD14E[0] = v7f;
+    D_800AD14C[0] = v7f;
+    D_800AD158[0] = vf;
     D_800AD159[0] = 0;
```

### sin-park-u8-7f-f

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-park-u8-7f-f/src/main/game_80017618.c
@@ -1526,2 +1526,4 @@
     s32 i;
+    u8 v7f = 0x7F;
+    u8 vf = 0xF;

@@ -1536,9 +1538,9 @@
     D_80098958 = 0;
-    D_800AD144[0] = 0x7F;
-    D_800AD146 = 0x7F;
-    D_800AD152[0] = 0x7F;
-    D_800AD150 = 0x7F;
-    D_800AD14E[0] = 0x7F;
-    D_800AD14C[0] = 0x7F;
-    D_800AD158[0] = 0xF;
+    D_800AD144[0] = v7f;
+    D_800AD146 = v7f;
+    D_800AD152[0] = v7f;
+    D_800AD150 = v7f;
+    D_800AD14E[0] = v7f;
+    D_800AD14C[0] = v7f;
+    D_800AD158[0] = vf;
     D_800AD159[0] = 0;
```

### sin-park-u16-7f-f

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-park-u16-7f-f/src/main/game_80017618.c
@@ -1526,2 +1526,4 @@
     s32 i;
+    u16 v7f = 0x7F;
+    u16 vf = 0xF;

@@ -1536,9 +1538,9 @@
     D_80098958 = 0;
-    D_800AD144[0] = 0x7F;
-    D_800AD146 = 0x7F;
-    D_800AD152[0] = 0x7F;
-    D_800AD150 = 0x7F;
-    D_800AD14E[0] = 0x7F;
-    D_800AD14C[0] = 0x7F;
-    D_800AD158[0] = 0xF;
+    D_800AD144[0] = v7f;
+    D_800AD146 = v7f;
+    D_800AD152[0] = v7f;
+    D_800AD150 = v7f;
+    D_800AD14E[0] = v7f;
+    D_800AD14C[0] = v7f;
+    D_800AD158[0] = vf;
     D_800AD159[0] = 0;
```

### sin-park-s32-7f-f-after-tick

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-park-s32-7f-f-after-tick/src/main/game_80017618.c
@@ -1526,2 +1526,4 @@
     s32 i;
+    s32 v7f;
+    s32 vf;

@@ -1530,2 +1532,4 @@
     SsSetTickMode(1);
+    v7f = 0x7F;
+    vf = 0xF;
     Sound_queue_tail = PS1_A(D_800BE4F8);
@@ -1536,9 +1540,9 @@
     D_80098958 = 0;
-    D_800AD144[0] = 0x7F;
-    D_800AD146 = 0x7F;
-    D_800AD152[0] = 0x7F;
-    D_800AD150 = 0x7F;
-    D_800AD14E[0] = 0x7F;
-    D_800AD14C[0] = 0x7F;
-    D_800AD158[0] = 0xF;
+    D_800AD144[0] = v7f;
+    D_800AD146 = v7f;
+    D_800AD152[0] = v7f;
+    D_800AD150 = v7f;
+    D_800AD14E[0] = v7f;
+    D_800AD14C[0] = v7f;
+    D_800AD158[0] = vf;
     D_800AD159[0] = 0;
```

### sin-park-s32-7f-f-before-7f

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-park-s32-7f-f-before-7f/src/main/game_80017618.c
@@ -1526,2 +1526,4 @@
     s32 i;
+    s32 v7f;
+    s32 vf;

@@ -1536,9 +1538,11 @@
     D_80098958 = 0;
-    D_800AD144[0] = 0x7F;
-    D_800AD146 = 0x7F;
-    D_800AD152[0] = 0x7F;
-    D_800AD150 = 0x7F;
-    D_800AD14E[0] = 0x7F;
-    D_800AD14C[0] = 0x7F;
-    D_800AD158[0] = 0xF;
+    v7f = 0x7F;
+    vf = 0xF;
+    D_800AD144[0] = v7f;
+    D_800AD146 = v7f;
+    D_800AD152[0] = v7f;
+    D_800AD150 = v7f;
+    D_800AD14E[0] = v7f;
+    D_800AD14C[0] = v7f;
+    D_800AD158[0] = vf;
     D_800AD159[0] = 0;
```

### sin-chained-7f

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-chained-7f/src/main/game_80017618.c
@@ -1536,8 +1536,3 @@
     D_80098958 = 0;
-    D_800AD144[0] = 0x7F;
-    D_800AD146 = 0x7F;
-    D_800AD152[0] = 0x7F;
-    D_800AD150 = 0x7F;
-    D_800AD14E[0] = 0x7F;
-    D_800AD14C[0] = 0x7F;
+    D_800AD144[0] = D_800AD146 = D_800AD152[0] = D_800AD150 = D_800AD14E[0] = D_800AD14C[0] = 0x7F;
     D_800AD158[0] = 0xF;
```

### sin-loop2-do

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-loop2-do/src/main/game_80017618.c
@@ -1553,6 +1553,8 @@
     }
-    for (i = 0; i < 0x20; i += 8) { /* i: the slot's byte offset */
+    i = 0;
+    do { /* i: the slot's byte offset */
         D_80098AFA[i] = -1;
         ((u8 *)&D_80098AD0)[i] = 0xFF; /* PS1-layout */
-    }
+        i += 8;
+    } while (i < 0x20);
     D_80098A50 = PS1_A(D_800B51B0);
```

### sin-loop2-while

Linked figure: 38/950, 436/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-loop2-while/src/main/game_80017618.c
@@ -1553,5 +1553,7 @@
     }
-    for (i = 0; i < 0x20; i += 8) { /* i: the slot's byte offset */
+    i = 0;
+    while (i < 0x20) { /* i: the slot's byte offset */
         D_80098AFA[i] = -1;
         ((u8 *)&D_80098AD0)[i] = 0xFF; /* PS1-layout */
+        i += 8;
     }
```

### sin-loop2-counter

Linked figure: 41/1320, 440/436 B.

```diff
--- BASE/src/main/game_80017618.c
+++ sin-loop2-counter/src/main/game_80017618.c
@@ -1526,2 +1526,3 @@
     s32 i;
+    s32 k;

@@ -1553,3 +1554,3 @@
     }
-    for (i = 0; i < 0x20; i += 8) { /* i: the slot's byte offset */
+    for (k = 0, i = 0; k < 4; k++, i += 8) { /* i: the slot's byte offset */
         D_80098AFA[i] = -1;
```

## Camera_build_orbit_matrix (remeasured)

R1, never committed: scalar alias, incomplete-array alias, and the array alias with the [0] store in two places.

### cbo-scalar-alias

Linked figure: 5/175, 876/880 B.

```diff
--- BASE/src/main/game_80037534.c
+++ cbo-scalar-alias/src/main/game_80037534.c
@@ -379,2 +379,3 @@
  * (0xF4 and 0x30..0x38) and the negated offsets (0x28..0x2C, D_800A39F0..F8). */
+extern s32 D_800A39F0_s __asm__("D_800A39F0");
 void Camera_build_orbit_matrix(s32 *vec, s32 cam_dist, s32 yaw, s32 pitch) {
@@ -408,3 +409,3 @@
     neg[1] = (0u - (u32)p.vy);
-    D_800A39F0[0] = (s16)(0u - (u32)p.vx);
+    D_800A39F0_s = (s16)(0u - (u32)p.vx);
     D_800A39F0[1] = (s16)(0u - (u32)p.vy);
```

### cbo-array-alias

Linked figure: 2/60, 880/880 B.

```diff
--- BASE/src/main/game_80037534.c
+++ cbo-array-alias/src/main/game_80037534.c
@@ -379,2 +379,3 @@
  * (0xF4 and 0x30..0x38) and the negated offsets (0x28..0x2C, D_800A39F0..F8). */
+extern s32 D_800A39F0_w[] __asm__("D_800A39F0");
 void Camera_build_orbit_matrix(s32 *vec, s32 cam_dist, s32 yaw, s32 pitch) {
@@ -408,3 +409,3 @@
     neg[1] = (0u - (u32)p.vy);
-    D_800A39F0[0] = (s16)(0u - (u32)p.vx);
+    D_800A39F0_w[0] = (s16)(0u - (u32)p.vx);
     D_800A39F0[1] = (s16)(0u - (u32)p.vy);
```

### cbo-array-alias+store-before-neg1

Linked figure: linked MATCH 880/880 B.

```diff
--- BASE/src/main/game_80037534.c
+++ cbo-array-alias+store-before-neg1/src/main/game_80037534.c
@@ -379,2 +379,3 @@
  * (0xF4 and 0x30..0x38) and the negated offsets (0x28..0x2C, D_800A39F0..F8). */
+extern s32 D_800A39F0_w[] __asm__("D_800A39F0");
 void Camera_build_orbit_matrix(s32 *vec, s32 cam_dist, s32 yaw, s32 pitch) {
@@ -407,4 +408,4 @@
     neg[0] = (0u - (u32)p.vx);
+    D_800A39F0_w[0] = (s16)(0u - (u32)p.vx);
     neg[1] = (0u - (u32)p.vy);
-    D_800A39F0[0] = (s16)(0u - (u32)p.vx);
     D_800A39F0[1] = (s16)(0u - (u32)p.vy);
```

### cbo-array-alias+store-before-neg0

Linked figure: 34/705, 884/880 B.

```diff
--- BASE/src/main/game_80037534.c
+++ cbo-array-alias+store-before-neg0/src/main/game_80037534.c
@@ -379,2 +379,3 @@
  * (0xF4 and 0x30..0x38) and the negated offsets (0x28..0x2C, D_800A39F0..F8). */
+extern s32 D_800A39F0_w[] __asm__("D_800A39F0");
 void Camera_build_orbit_matrix(s32 *vec, s32 cam_dist, s32 yaw, s32 pitch) {
@@ -406,5 +407,5 @@
     *(VECTOR *)D_800A3A00 = *(VECTOR *)D_800A39F0;
+    D_800A39F0_w[0] = (s16)(0u - (u32)p.vx);
     neg[0] = (0u - (u32)p.vx);
     neg[1] = (0u - (u32)p.vy);
-    D_800A39F0[0] = (s16)(0u - (u32)p.vx);
     D_800A39F0[1] = (s16)(0u - (u32)p.vy);
```

## Pool_flush_pending_frees (remeasured)

R1, never committed.

### pff-scalar-aliases

Linked figure: linked MATCH 328/328 B.

```diff
--- BASE/src/main/game_80031618.c
+++ pff-scalar-aliases/src/main/game_80031618.c
@@ -244,5 +244,7 @@
 /* Flushes the deferred frees during stage frame housekeeping by taking and clearing all eight pending words, then clearing the corresponding in-use bits. */
+extern s32 D_800988C8_w __asm__("D_800988C8");
+extern s32 Pool_class80_in_use_w __asm__("Pool_class80_in_use");
 void Pool_flush_pending_frees(void) {
     u32 pending_16x10c = D_80098A60, pending_3c0 = D_8009880C, pending_5a4 = D_80098B64, pending_32x10c = D_80098808;
-    u32 pending_48_bank0 = D_800988C8[0], pending_48_bank1 = D_800988CC, pending_24 = Pool_classC0_pending, pending_50 = Pool_classE0_pending;
+    u32 pending_48_bank0 = D_800988C8_w, pending_48_bank1 = D_800988CC, pending_24 = Pool_classC0_pending, pending_50 = Pool_classE0_pending;

@@ -252,3 +254,3 @@
     D_80098808 = 0;
-    D_800988C8[0] = 0;
+    D_800988C8_w = 0;
     D_800988CC = 0;
@@ -260,3 +262,3 @@
     D_800987CC &= ~pending_32x10c;
-    Pool_class80_in_use[0] &= ~pending_48_bank0;
+    Pool_class80_in_use_w &= ~pending_48_bank0;
     D_8009883C &= ~pending_48_bank1;
```

## StgFx_step_effect (remeasured)

### sfse-scalar-decl

Linked figure: 52/1725, 564/592 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfse-scalar-decl/src/main/game_80043F34.c
@@ -158,3 +158,3 @@
 extern u8 D_80097DDC[];  /* a byte per f0D */
-extern u32 D_800B5338[]; /* a word of flags and a count (the top byte, the low 24 bits) */
+extern u32 D_800B5338; /* a word of flags and a count (the top byte, the low 24 bits) */
 extern s8 D_800B5224[];  /* a flag byte (outside the gp window) */
@@ -189,3 +189,3 @@
                 if ((u32)(radius * radius) >= ((u32)dx * dx + (u32)dy * dy + (u32)dz * dz) && D_800B5224[0] == 0) {
-                    D_800B5338[0] |= 0x10000000;
+                    D_800B5338 |= 0x10000000;
                     switch (fx->f0F) {
@@ -201,3 +201,3 @@
                     }
-                    D_800B5338[0] = (D_800B5338[0] & ~0x00FFFFFFu) | ((D_800B5338[0] & 0x00FFFFFFu) + color_or_increment) | 0x01000000;
+                    D_800B5338 = (D_800B5338 & ~0x00FFFFFFu) | ((D_800B5338 & 0x00FFFFFFu) + color_or_increment) | 0x01000000;
                 }
```

### sfse-player-view

Linked figure: 43/1335, 576/592 B.

```diff
--- BASE/src/main/game_80043F34.c
+++ sfse-player-view/src/main/game_80043F34.c
@@ -159,2 +159,4 @@
 extern u32 D_800B5338[]; /* a word of flags and a count (the top byte, the low 24 bits) */
+typedef struct { u8 pad[0x188]; u32 f188; u8 pad2[0x46C]; } PwTmp;
+extern PwTmp Pw_tmp __asm__("D_800B51B0");
 extern s8 D_800B5224[];  /* a flag byte (outside the gp window) */
@@ -189,3 +191,3 @@
                 if ((u32)(radius * radius) >= ((u32)dx * dx + (u32)dy * dy + (u32)dz * dz) && D_800B5224[0] == 0) {
-                    D_800B5338[0] |= 0x10000000;
+                    Pw_tmp.f188 |= 0x10000000;
                     switch (fx->f0F) {
@@ -201,3 +203,3 @@
                     }
-                    D_800B5338[0] = (D_800B5338[0] & ~0x00FFFFFFu) | ((D_800B5338[0] & 0x00FFFFFFu) + color_or_increment) | 0x01000000;
+                    Pw_tmp.f188 = (Pw_tmp.f188 & ~0x00FFFFFFu) | ((Pw_tmp.f188 & 0x00FFFFFFu) + color_or_increment) | 0x01000000;
                 }
```

## Stage_idx_apply_choices (remeasured)

All on the pair form (`PS1_GET_BYTE_PAIR_HALF` for the request bytes): the 36 mappings of i/j/k onto the table loops (t: outer, middle, inner) and the walk (w: outer, inner); tijk-wij is the pair form itself. Then fresh walk counters and three declaration orders.

### sia-pair-tijk-wij

Linked figure: 42/237, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tijk-wij/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
```

### sia-pair-tijk-wik

Linked figure: 46/262, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tijk-wik/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
+    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and k reused from the table loops (see above) */
         bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+        for (k = 0; k < 16; k++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (i + k != 0) {
+                switch ((bits >> (k * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tijk-wji

Linked figure: 49/292, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tijk-wji/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (j = 0; j < 0x800; j += 16) { /* NEEDED: j and i reused from the table loops (see above) */
+        bits = base[j >> 4];
+        for (i = 0; i < 16; i++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (j + i != 0) {
+                switch ((bits >> (i * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tijk-wjk

Linked figure: 51/302, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tijk-wjk/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (j = 0; j < 0x800; j += 16) { /* NEEDED: j and k reused from the table loops (see above) */
+        bits = base[j >> 4];
+        for (k = 0; k < 16; k++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (j + k != 0) {
+                switch ((bits >> (k * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tijk-wki

Linked figure: 53/317, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tijk-wki/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (k = 0; k < 0x800; k += 16) { /* NEEDED: k and i reused from the table loops (see above) */
+        bits = base[k >> 4];
+        for (i = 0; i < 16; i++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (k + i != 0) {
+                switch ((bits >> (i * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tijk-wkj

Linked figure: 54/322, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tijk-wkj/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
+    for (k = 0; k < 0x800; k += 16) { /* NEEDED: k and j reused from the table loops (see above) */
+        bits = base[k >> 4];
         for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node == 0) {
                 return;
             }
-            if (i + j != 0) {
+            if (k + j != 0) {
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tikj-wij

Linked figure: 46/262, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tikj-wij/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1887,5 +1887,5 @@
     for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+        for (k = 0; k < 2; k++) {
+            for (j = 0; j < 4; j++) {
+                tbl[i][k][j] = func_8003AC24(Stage_choice_node_keys[i][k][j]);
             }
```

### sia-pair-tikj-wik

Linked figure: 42/237, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tikj-wik/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1887,5 +1887,5 @@
     for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+        for (k = 0; k < 2; k++) {
+            for (j = 0; j < 4; j++) {
+                tbl[i][k][j] = func_8003AC24(Stage_choice_node_keys[i][k][j]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
+    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and k reused from the table loops (see above) */
         bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+        for (k = 0; k < 16; k++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (i + k != 0) {
+                switch ((bits >> (k * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tikj-wji

Linked figure: 53/317, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tikj-wji/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1887,5 +1887,5 @@
     for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+        for (k = 0; k < 2; k++) {
+            for (j = 0; j < 4; j++) {
+                tbl[i][k][j] = func_8003AC24(Stage_choice_node_keys[i][k][j]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (j = 0; j < 0x800; j += 16) { /* NEEDED: j and i reused from the table loops (see above) */
+        bits = base[j >> 4];
+        for (i = 0; i < 16; i++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (j + i != 0) {
+                switch ((bits >> (i * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tikj-wjk

Linked figure: 54/322, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tikj-wjk/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1887,5 +1887,5 @@
     for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+        for (k = 0; k < 2; k++) {
+            for (j = 0; j < 4; j++) {
+                tbl[i][k][j] = func_8003AC24(Stage_choice_node_keys[i][k][j]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (j = 0; j < 0x800; j += 16) { /* NEEDED: j and k reused from the table loops (see above) */
+        bits = base[j >> 4];
+        for (k = 0; k < 16; k++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (j + k != 0) {
+                switch ((bits >> (k * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tikj-wki

Linked figure: 49/292, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tikj-wki/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1887,5 +1887,5 @@
     for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+        for (k = 0; k < 2; k++) {
+            for (j = 0; j < 4; j++) {
+                tbl[i][k][j] = func_8003AC24(Stage_choice_node_keys[i][k][j]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (k = 0; k < 0x800; k += 16) { /* NEEDED: k and i reused from the table loops (see above) */
+        bits = base[k >> 4];
+        for (i = 0; i < 16; i++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (k + i != 0) {
+                switch ((bits >> (i * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tikj-wkj

Linked figure: 51/302, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tikj-wkj/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1887,5 +1887,5 @@
     for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+        for (k = 0; k < 2; k++) {
+            for (j = 0; j < 4; j++) {
+                tbl[i][k][j] = func_8003AC24(Stage_choice_node_keys[i][k][j]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
+    for (k = 0; k < 0x800; k += 16) { /* NEEDED: k and j reused from the table loops (see above) */
+        bits = base[k >> 4];
         for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node == 0) {
                 return;
             }
-            if (i + j != 0) {
+            if (k + j != 0) {
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tjik-wij

Linked figure: 49/292, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tjik-wij/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
+    for (j = 0; j < 2; j++) {
+        for (i = 0; i < 2; i++) {
             for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+                tbl[j][i][k] = func_8003AC24(Stage_choice_node_keys[j][i][k]);
             }
```

### sia-pair-tjik-wik

Linked figure: 51/302, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tjik-wik/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
+    for (j = 0; j < 2; j++) {
+        for (i = 0; i < 2; i++) {
             for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+                tbl[j][i][k] = func_8003AC24(Stage_choice_node_keys[j][i][k]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
+    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and k reused from the table loops (see above) */
         bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+        for (k = 0; k < 16; k++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (i + k != 0) {
+                switch ((bits >> (k * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tjik-wji

Linked figure: 42/237, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tjik-wji/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
+    for (j = 0; j < 2; j++) {
+        for (i = 0; i < 2; i++) {
             for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+                tbl[j][i][k] = func_8003AC24(Stage_choice_node_keys[j][i][k]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (j = 0; j < 0x800; j += 16) { /* NEEDED: j and i reused from the table loops (see above) */
+        bits = base[j >> 4];
+        for (i = 0; i < 16; i++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (j + i != 0) {
+                switch ((bits >> (i * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tjik-wjk

Linked figure: 46/262, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tjik-wjk/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
+    for (j = 0; j < 2; j++) {
+        for (i = 0; i < 2; i++) {
             for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+                tbl[j][i][k] = func_8003AC24(Stage_choice_node_keys[j][i][k]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (j = 0; j < 0x800; j += 16) { /* NEEDED: j and k reused from the table loops (see above) */
+        bits = base[j >> 4];
+        for (k = 0; k < 16; k++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (j + k != 0) {
+                switch ((bits >> (k * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tjik-wki

Linked figure: 54/322, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tjik-wki/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
+    for (j = 0; j < 2; j++) {
+        for (i = 0; i < 2; i++) {
             for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+                tbl[j][i][k] = func_8003AC24(Stage_choice_node_keys[j][i][k]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (k = 0; k < 0x800; k += 16) { /* NEEDED: k and i reused from the table loops (see above) */
+        bits = base[k >> 4];
+        for (i = 0; i < 16; i++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (k + i != 0) {
+                switch ((bits >> (i * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tjik-wkj

Linked figure: 53/317, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tjik-wkj/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
+    for (j = 0; j < 2; j++) {
+        for (i = 0; i < 2; i++) {
             for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+                tbl[j][i][k] = func_8003AC24(Stage_choice_node_keys[j][i][k]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
+    for (k = 0; k < 0x800; k += 16) { /* NEEDED: k and j reused from the table loops (see above) */
+        bits = base[k >> 4];
         for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node == 0) {
                 return;
             }
-            if (i + j != 0) {
+            if (k + j != 0) {
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tjki-wij

Linked figure: 53/317, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tjki-wij/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+    for (j = 0; j < 2; j++) {
+        for (k = 0; k < 2; k++) {
+            for (i = 0; i < 4; i++) {
+                tbl[j][k][i] = func_8003AC24(Stage_choice_node_keys[j][k][i]);
             }
```

### sia-pair-tjki-wik

Linked figure: 54/322, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tjki-wik/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+    for (j = 0; j < 2; j++) {
+        for (k = 0; k < 2; k++) {
+            for (i = 0; i < 4; i++) {
+                tbl[j][k][i] = func_8003AC24(Stage_choice_node_keys[j][k][i]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
+    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and k reused from the table loops (see above) */
         bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+        for (k = 0; k < 16; k++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (i + k != 0) {
+                switch ((bits >> (k * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tjki-wji

Linked figure: 46/262, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tjki-wji/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+    for (j = 0; j < 2; j++) {
+        for (k = 0; k < 2; k++) {
+            for (i = 0; i < 4; i++) {
+                tbl[j][k][i] = func_8003AC24(Stage_choice_node_keys[j][k][i]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (j = 0; j < 0x800; j += 16) { /* NEEDED: j and i reused from the table loops (see above) */
+        bits = base[j >> 4];
+        for (i = 0; i < 16; i++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (j + i != 0) {
+                switch ((bits >> (i * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tjki-wjk

Linked figure: 42/237, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tjki-wjk/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+    for (j = 0; j < 2; j++) {
+        for (k = 0; k < 2; k++) {
+            for (i = 0; i < 4; i++) {
+                tbl[j][k][i] = func_8003AC24(Stage_choice_node_keys[j][k][i]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (j = 0; j < 0x800; j += 16) { /* NEEDED: j and k reused from the table loops (see above) */
+        bits = base[j >> 4];
+        for (k = 0; k < 16; k++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (j + k != 0) {
+                switch ((bits >> (k * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tjki-wki

Linked figure: 51/302, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tjki-wki/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+    for (j = 0; j < 2; j++) {
+        for (k = 0; k < 2; k++) {
+            for (i = 0; i < 4; i++) {
+                tbl[j][k][i] = func_8003AC24(Stage_choice_node_keys[j][k][i]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (k = 0; k < 0x800; k += 16) { /* NEEDED: k and i reused from the table loops (see above) */
+        bits = base[k >> 4];
+        for (i = 0; i < 16; i++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (k + i != 0) {
+                switch ((bits >> (i * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tjki-wkj

Linked figure: 49/292, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tjki-wkj/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+    for (j = 0; j < 2; j++) {
+        for (k = 0; k < 2; k++) {
+            for (i = 0; i < 4; i++) {
+                tbl[j][k][i] = func_8003AC24(Stage_choice_node_keys[j][k][i]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
+    for (k = 0; k < 0x800; k += 16) { /* NEEDED: k and j reused from the table loops (see above) */
+        bits = base[k >> 4];
         for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node == 0) {
                 return;
             }
-            if (i + j != 0) {
+            if (k + j != 0) {
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tkij-wij

Linked figure: 51/302, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tkij-wij/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+    for (k = 0; k < 2; k++) {
+        for (i = 0; i < 2; i++) {
+            for (j = 0; j < 4; j++) {
+                tbl[k][i][j] = func_8003AC24(Stage_choice_node_keys[k][i][j]);
             }
```

### sia-pair-tkij-wik

Linked figure: 49/292, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tkij-wik/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+    for (k = 0; k < 2; k++) {
+        for (i = 0; i < 2; i++) {
+            for (j = 0; j < 4; j++) {
+                tbl[k][i][j] = func_8003AC24(Stage_choice_node_keys[k][i][j]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
+    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and k reused from the table loops (see above) */
         bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+        for (k = 0; k < 16; k++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (i + k != 0) {
+                switch ((bits >> (k * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tkij-wji

Linked figure: 54/322, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tkij-wji/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+    for (k = 0; k < 2; k++) {
+        for (i = 0; i < 2; i++) {
+            for (j = 0; j < 4; j++) {
+                tbl[k][i][j] = func_8003AC24(Stage_choice_node_keys[k][i][j]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (j = 0; j < 0x800; j += 16) { /* NEEDED: j and i reused from the table loops (see above) */
+        bits = base[j >> 4];
+        for (i = 0; i < 16; i++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (j + i != 0) {
+                switch ((bits >> (i * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tkij-wjk

Linked figure: 53/317, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tkij-wjk/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+    for (k = 0; k < 2; k++) {
+        for (i = 0; i < 2; i++) {
+            for (j = 0; j < 4; j++) {
+                tbl[k][i][j] = func_8003AC24(Stage_choice_node_keys[k][i][j]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (j = 0; j < 0x800; j += 16) { /* NEEDED: j and k reused from the table loops (see above) */
+        bits = base[j >> 4];
+        for (k = 0; k < 16; k++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (j + k != 0) {
+                switch ((bits >> (k * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tkij-wki

Linked figure: 42/237, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tkij-wki/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+    for (k = 0; k < 2; k++) {
+        for (i = 0; i < 2; i++) {
+            for (j = 0; j < 4; j++) {
+                tbl[k][i][j] = func_8003AC24(Stage_choice_node_keys[k][i][j]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (k = 0; k < 0x800; k += 16) { /* NEEDED: k and i reused from the table loops (see above) */
+        bits = base[k >> 4];
+        for (i = 0; i < 16; i++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (k + i != 0) {
+                switch ((bits >> (i * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tkij-wkj

Linked figure: 46/262, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tkij-wkj/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
-        for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+    for (k = 0; k < 2; k++) {
+        for (i = 0; i < 2; i++) {
+            for (j = 0; j < 4; j++) {
+                tbl[k][i][j] = func_8003AC24(Stage_choice_node_keys[k][i][j]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
+    for (k = 0; k < 0x800; k += 16) { /* NEEDED: k and j reused from the table loops (see above) */
+        bits = base[k >> 4];
         for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node == 0) {
                 return;
             }
-            if (i + j != 0) {
+            if (k + j != 0) {
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tkji-wij

Linked figure: 54/322, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tkji-wij/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
+    for (k = 0; k < 2; k++) {
         for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+            for (i = 0; i < 4; i++) {
+                tbl[k][j][i] = func_8003AC24(Stage_choice_node_keys[k][j][i]);
             }
```

### sia-pair-tkji-wik

Linked figure: 53/317, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tkji-wik/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
+    for (k = 0; k < 2; k++) {
         for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+            for (i = 0; i < 4; i++) {
+                tbl[k][j][i] = func_8003AC24(Stage_choice_node_keys[k][j][i]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
+    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and k reused from the table loops (see above) */
         bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+        for (k = 0; k < 16; k++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (i + k != 0) {
+                switch ((bits >> (k * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + k) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tkji-wji

Linked figure: 51/302, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tkji-wji/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
+    for (k = 0; k < 2; k++) {
         for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+            for (i = 0; i < 4; i++) {
+                tbl[k][j][i] = func_8003AC24(Stage_choice_node_keys[k][j][i]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (j = 0; j < 0x800; j += 16) { /* NEEDED: j and i reused from the table loops (see above) */
+        bits = base[j >> 4];
+        for (i = 0; i < 16; i++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (j + i != 0) {
+                switch ((bits >> (i * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + i) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tkji-wjk

Linked figure: 49/292, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tkji-wjk/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
+    for (k = 0; k < 2; k++) {
         for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+            for (i = 0; i < 4; i++) {
+                tbl[k][j][i] = func_8003AC24(Stage_choice_node_keys[k][j][i]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (j = 0; j < 0x800; j += 16) { /* NEEDED: j and k reused from the table loops (see above) */
+        bits = base[j >> 4];
+        for (k = 0; k < 16; k++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (j + k != 0) {
+                switch ((bits >> (k * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (j + k) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[j + k].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tkji-wki

Linked figure: 46/262, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tkji-wki/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
+    for (k = 0; k < 2; k++) {
         for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+            for (i = 0; i < 4; i++) {
+                tbl[k][j][i] = func_8003AC24(Stage_choice_node_keys[k][j][i]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (k = 0; k < 0x800; k += 16) { /* NEEDED: k and i reused from the table loops (see above) */
+        bits = base[k >> 4];
+        for (i = 0; i < 16; i++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (k + i != 0) {
+                switch ((bits >> (i * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + i) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + i].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-tkji-wkj

Linked figure: 42/237, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-tkji-wkj/src/main/game_80037534.c
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1886,6 +1886,6 @@
     ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
-    for (i = 0; i < 2; i++) {
+    for (k = 0; k < 2; k++) {
         for (j = 0; j < 2; j++) {
-            for (k = 0; k < 4; k++) {
-                tbl[i][j][k] = func_8003AC24(Stage_choice_node_keys[i][j][k]);
+            for (i = 0; i < 4; i++) {
+                tbl[k][j][i] = func_8003AC24(Stage_choice_node_keys[k][j][i]);
             }
@@ -1915,21 +1915,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
+    for (k = 0; k < 0x800; k += 16) { /* NEEDED: k and j reused from the table loops (see above) */
+        bits = base[k >> 4];
         for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node == 0) {
                 return;
             }
-            if (i + j != 0) {
+            if (k + j != 0) {
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1937,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (k + j) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-fresh-walk

Linked figure: 76/472, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-fresh-walk/src/main/game_80037534.c
@@ -1876,4 +1876,5 @@
     s32 *base;
-
-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    s32 blk, n;
+
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
@@ -1915,21 +1916,21 @@
     /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
-    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
-        bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+    for (blk = 0; blk < 0x800; blk += 16) { /* NEEDED: blk and n reused from the table loops (see above) */
+        bits = base[blk >> 4];
+        for (n = 0; n < 16; n++) {
+            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[blk + n].node == 0) {
                 return;
             }
-            if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+            if (blk + n != 0) {
+                switch ((bits >> (n * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (blk + n) * 12) = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (blk + n) * 12) = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[blk + n].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[blk + n].node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[blk + n].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[blk + n].node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[blk + n].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
@@ -1937,9 +1938,9 @@
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (blk + n) * 12) = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[blk + n].node) & 0xFFFF0000) == 0x81000000) {
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[blk + n].node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[blk + n].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[blk + n].node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[blk + n].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
```

### sia-pair-decl-ijk-first

Linked figure: 42/237, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-decl-ijk-first/src/main/game_80037534.c
@@ -1873,3 +1873,3 @@
     s32 tbl[2][2][4];
-    s32 stage, grp, i, j, k;
+    s32 i, j, k, stage, grp;
     u32 bits;
@@ -1877,3 +1877,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
```

### sia-pair-decl-base-first

Linked figure: 42/237, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-decl-base-first/src/main/game_80037534.c
@@ -1872,8 +1872,8 @@
 void Stage_idx_apply_choices(void) {
+    s32 *base;
+    u32 bits;
+    s32 stage, grp, i, j, k;
     s32 tbl[2][2][4];
-    s32 stage, grp, i, j, k;
-    u32 bits;
-    s32 *base;
-
-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
```

### sia-pair-decl-split

Linked figure: 42/237, 1068/1068 B.

```diff
--- BASE/src/main/game_80037534.c
+++ sia-pair-decl-split/src/main/game_80037534.c
@@ -1873,3 +1873,7 @@
     s32 tbl[2][2][4];
-    s32 stage, grp, i, j, k;
+    s32 stage;
+    s32 i;
+    s32 grp;
+    s32 j;
+    s32 k;
     u32 bits;
@@ -1877,3 +1881,3 @@

-    if (D_800C1B74[0] != 0 || D_800C1B75[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(D_800C1B74[0], D_800C1B75[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
```

## Actor_pools_update_distances (remeasured)

### apd-pad2

Linked figure: 66/3145, 520/552 B.

```diff
--- BASE/src/main/game_800358F0.c
+++ apd-pad2/src/main/game_800358F0.c
@@ -224,2 +224,3 @@
     PL_WORK *players = (PL_WORK *)D_800B51B0;
+    s32 pad[2];
     s32 p, i;
```

### apd-pad1

Linked figure: 58/3075, 520/552 B.

```diff
--- BASE/src/main/game_800358F0.c
+++ apd-pad1/src/main/game_800358F0.c
@@ -224,2 +224,3 @@
     PL_WORK *players = (PL_WORK *)D_800B51B0;
+    s32 pad[1];
     s32 p, i;
```

### apd-global-index

Linked figure: 58/3075, 520/552 B.

```diff
--- BASE/src/main/game_800358F0.c
+++ apd-global-index/src/main/game_800358F0.c
@@ -223,6 +223,5 @@
     PS1_LAYOUT(Pool32, 0x10C);
-    PL_WORK *players = (PL_WORK *)D_800B51B0;
     s32 p, i;
     for (p = 0; p < 2; ++p) {
-        StgPos at = players[p].pos;
+        StgPos at = ((PL_WORK *)D_800B51B0)[p].pos;
         {
```

### apd-global-index+pad2

Linked figure: 66/3145, 520/552 B.

```diff
--- BASE/src/main/game_800358F0.c
+++ apd-global-index+pad2/src/main/game_800358F0.c
@@ -223,6 +223,6 @@
     PS1_LAYOUT(Pool32, 0x10C);
-    PL_WORK *players = (PL_WORK *)D_800B51B0;
+    s32 pad[2];
     s32 p, i;
     for (p = 0; p < 2; ++p) {
-        StgPos at = players[p].pos;
+        StgPos at = ((PL_WORK *)D_800B51B0)[p].pos;
         {
```

### apd-global-index+pad2+hoist

Linked figure: 65/2710, 524/552 B.

```diff
--- BASE/src/main/game_800358F0.c
+++ apd-global-index+pad2+hoist/src/main/game_800358F0.c
@@ -223,8 +223,9 @@
     PS1_LAYOUT(Pool32, 0x10C);
-    PL_WORK *players = (PL_WORK *)D_800B51B0;
+    s32 pad[2];
     s32 p, i;
+    Pool16 *first = (Pool16 *)D_8009F108;
     for (p = 0; p < 2; ++p) {
-        StgPos at = players[p].pos;
+        StgPos at = ((PL_WORK *)D_800B51B0)[p].pos;
         {
-            Pool16 *next = (Pool16 *)D_8009F108;
+            Pool16 *next = first;
             for (i = 0; i < 16; i++) {
```

## func_8002C8CC (remeasured)

The slot pointer for the first two stores reproduces the first pass (47/2253, 316/324). Its "n*6 index 42/2298 324/324" is not reproduced: the spellings here measure 66/2525 and 67/2631 (carried as a figure only).

### c8cc-slotptr-two

Linked figure: 47/2253, 316/324 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ c8cc-slotptr-two/src/main/game_8002C794.c
@@ -93,5 +93,7 @@
     u32 w56, w16;
+    QueueRec *q;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        q = &D_800ACE00[n];
+        q->f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
@@ -107,3 +109,3 @@
         }
-        D_800ACE02[n * 6] = h;
+        q->f2 = h;
         D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
```

### c8cc-index-n6-top

Linked figure: 67/2631, 308/324 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ c8cc-index-n6-top/src/main/game_8002C794.c
@@ -93,5 +93,6 @@
     u32 w56, w16;
+    u32 idx = n * 6;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        ((u16 *)D_800ACE00)[idx] = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
@@ -107,11 +108,11 @@
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        D_800ACE02[idx] = h;
+        D_800ACE04[idx] = *(u16 *)(actor + 0x18); /* PS1-layout */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
+        D_800ACE08[idx] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
+        D_800ACE06[idx] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        D_800ACE0A[idx] = h - w16;
     }
```

### c8cc-index-n6-s32

Linked figure: 66/2525, 304/324 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ c8cc-index-n6-s32/src/main/game_8002C794.c
@@ -93,5 +93,7 @@
     u32 w56, w16;
+    s32 idx;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        idx = n * 6;
+        ((u16 *)D_800ACE00)[idx] = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
@@ -107,11 +109,11 @@
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        D_800ACE02[idx] = h;
+        D_800ACE04[idx] = *(u16 *)(actor + 0x18); /* PS1-layout */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
+        D_800ACE08[idx] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
+        D_800ACE06[idx] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        D_800ACE0A[idx] = h - w16;
     }
```

### c8cc-typed-all

Linked figure: 61/2137, 312/324 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ c8cc-typed-all/src/main/game_8002C794.c
@@ -95,3 +95,3 @@
     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        D_800ACE00[n].f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
@@ -107,11 +107,11 @@
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        D_800ACE00[n].f2 = h;
+        D_800ACE00[n].f4 = *(u16 *)(actor + 0x18); /* PS1-layout */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
+        D_800ACE00[n].f8 = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
+        D_800ACE00[n].f6 = (w56 & 0xFFF) | ((div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        D_800ACE00[n].fA = h - w16;
     }
```

### c8cc-slotptr

Linked figure: 65/3121, 268/324 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ c8cc-slotptr/src/main/game_8002C794.c
@@ -93,5 +93,7 @@
     u32 w56, w16;
+    QueueRec *q;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        q = &D_800ACE00[n];
+        q->f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
@@ -107,11 +109,11 @@
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        q->f2 = h;
+        q->f4 = *(u16 *)(actor + 0x18); /* PS1-layout */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
+        q->f8 = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
+        q->f6 = (w56 & 0xFFF) | ((div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        q->fA = h - w16;
     }
```

### c8cc-index-n6

Linked figure: 66/2525, 304/324 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ c8cc-index-n6/src/main/game_8002C794.c
@@ -93,5 +93,7 @@
     u32 w56, w16;
+    u32 idx;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        idx = n * 6;
+        ((u16 *)D_800ACE00)[idx] = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
@@ -107,11 +109,11 @@
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        D_800ACE02[idx] = h;
+        D_800ACE04[idx] = *(u16 *)(actor + 0x18); /* PS1-layout */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
+        D_800ACE08[idx] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
+        D_800ACE06[idx] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        D_800ACE0A[idx] = h - w16;
     }
```

## Shadow_queue_actor_unclamped (remeasured)

The first pass wrote "index variable n*6 51/2206 316/312"; the three n*6 spellings rebuilt here measure 64/2625 to 65/2390, so that unsaved form is not reproduced (carried as a figure only).

### sqa-index-n6-top

Linked figure: 64/2625, 300/312 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ sqa-index-n6-top/src/main/game_8002C794.c
@@ -57,5 +57,6 @@
     u32 w56, w116, w16;
+    u32 idx = n * 6;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        ((u16 *)D_800ACE00)[idx] = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
@@ -65,4 +66,4 @@
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        D_800ACE02[idx] = h;
+        D_800ACE04[idx] = *(u16 *)(actor + 0x18); /* PS1-layout */
         /* the original's order of loads and stores (they can overlap when actor lies in the queue or on the count): +0x56 and +0x116 before the store
@@ -71,8 +72,8 @@
         w116 = *(u16 *)(actor + 0x116); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
+        D_800ACE08[idx] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
+        D_800ACE06[idx] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        D_800ACE0A[idx] = h - w16;
     }
```

### sqa-index-n6-s32

Linked figure: 65/2390, 296/312 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ sqa-index-n6-s32/src/main/game_8002C794.c
@@ -57,5 +57,7 @@
     u32 w56, w116, w16;
+    s32 idx;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        idx = n * 6;
+        ((u16 *)D_800ACE00)[idx] = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
@@ -65,4 +67,4 @@
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        D_800ACE02[idx] = h;
+        D_800ACE04[idx] = *(u16 *)(actor + 0x18); /* PS1-layout */
         /* the original's order of loads and stores (they can overlap when actor lies in the queue or on the count): +0x56 and +0x116 before the store
@@ -71,8 +73,8 @@
         w116 = *(u16 *)(actor + 0x116); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
+        D_800ACE08[idx] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
+        D_800ACE06[idx] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        D_800ACE0A[idx] = h - w16;
     }
```

### sqa-typed-first

Linked figure: 64/2170, 304/312 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ sqa-typed-first/src/main/game_8002C794.c
@@ -59,3 +59,3 @@
     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        D_800ACE00[n].f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
```

### sqa-typed-two

Linked figure: 64/2170, 304/312 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ sqa-typed-two/src/main/game_8002C794.c
@@ -59,3 +59,3 @@
     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        D_800ACE00[n].f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
@@ -65,3 +65,3 @@
         }
-        D_800ACE02[n * 6] = h;
+        D_800ACE00[n].f2 = h;
         D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
```

### sqa-typed-all

Linked figure: 64/2170, 304/312 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ sqa-typed-all/src/main/game_8002C794.c
@@ -59,3 +59,3 @@
     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        D_800ACE00[n].f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
@@ -65,4 +65,4 @@
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        D_800ACE00[n].f2 = h;
+        D_800ACE00[n].f4 = *(u16 *)(actor + 0x18); /* PS1-layout */
         /* the original's order of loads and stores (they can overlap when actor lies in the queue or on the count): +0x56 and +0x116 before the store
@@ -71,8 +71,8 @@
         w116 = *(u16 *)(actor + 0x116); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
+        D_800ACE00[n].f8 = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
+        D_800ACE00[n].f6 = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        D_800ACE00[n].fA = h - w16;
     }
```

### sqa-slotptr-two

Linked figure: 51/2001, 308/312 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ sqa-slotptr-two/src/main/game_8002C794.c
@@ -57,5 +57,7 @@
     u32 w56, w116, w16;
+    QueueRec *q;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        q = &D_800ACE00[n];
+        q->f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
@@ -65,3 +67,3 @@
         }
-        D_800ACE02[n * 6] = h;
+        q->f2 = h;
         D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
```

### sqa-index-n6

Linked figure: 65/2390, 296/312 B.

```diff
--- BASE/src/main/game_8002C794.c
+++ sqa-index-n6/src/main/game_8002C794.c
@@ -57,5 +57,7 @@
     u32 w56, w116, w16;
+    u32 idx;

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        idx = n * 6;
+        ((u16 *)D_800ACE00)[idx] = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
@@ -65,4 +67,4 @@
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        D_800ACE02[idx] = h;
+        D_800ACE04[idx] = *(u16 *)(actor + 0x18); /* PS1-layout */
         /* the original's order of loads and stores (they can overlap when actor lies in the queue or on the count): +0x56 and +0x116 before the store
@@ -71,8 +73,8 @@
         w116 = *(u16 *)(actor + 0x116); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
+        D_800ACE08[idx] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
+        D_800ACE06[idx] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        D_800ACE0A[idx] = h - w16;
     }
```

## Effect_scale_step_fade (remeasured)

The tool finding: the promoted FAKEMATCH body (plain build) with `#include "ps1ops.h"` removed; the split macros compile as calls. The link of main.elf fails (undefined PS1_SET_HALF_PAIR_WORD / PS1_SET_MATRIX_PAD_WORD), so this figure compares the object by name.

### esf-promoted-without-ps1ops-include

Linked figure: 145/4437, 1176/1064 B.

```diff
--- BASE/src/main/game_80047318.c
+++ esf-promoted-without-ps1ops-include/src/main/game_80047318.c
@@ -4,3 +4,2 @@
 #include "ps1ptr.h"
-#include "ps1ops.h"
 #include "plwork.h"
```

## Effect_draw_queued_sprites (remeasured)

The far-pointer local reproduces the first pass (44/1110). Its "projection-pointer local 44/923" and "both 51/1285" are not reproduced: the projection spellings here measure 60/965 and 62/740, both together 70/1641 and 72/1260 (carried as figures only).

### eds-proj-first-test

Linked figure: 60/965, 1188/1172 B.

```diff
--- BASE/src/main/game_8002D004.c
+++ eds-proj-first-test/src/main/game_8002D004.c
@@ -237,2 +237,3 @@
     u32 xy, zw;
+    s16 *proj;

@@ -249,2 +250,3 @@
     D_800988FC = 0;
+    proj = sxy;
     gte_ctc2_rt(SPAD(8));
@@ -268,7 +270,7 @@
             gte_rtps();
-            gte_swc2(14, sxy, 0);
-            if ((u16)(sxy[0] + 0x160) > 0x400) {
+            gte_swc2(14, proj, 0);
+            if ((u16)(proj[0] + 0x160) > 0x400) {
                 continue;
             }
-            if ((u16)(sxy[1] + 0x88) > 0x400) {
+            if ((u16)(proj[1] + 0x88) > 0x400) {
                 continue;
```

### eds-far+proj-first-test

Linked figure: 70/1641, 1188/1172 B.

```diff
--- BASE/src/main/game_8002D004.c
+++ eds-far+proj-first-test/src/main/game_8002D004.c
@@ -237,2 +237,4 @@
     u32 xy, zw;
+    s16 *proj;
+    u16 *far;

@@ -249,2 +251,4 @@
     D_800988FC = 0;
+    proj = sxy;
+    far = (u16 *)SPAD(6);
     gte_ctc2_rt(SPAD(8));
@@ -263,3 +267,3 @@
             gte_swc2_mac(mac);
-            if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < 0xC0) {
+            if ((s32)(*far << 2) < mac[2] || mac[2] < 0xC0) {
                 continue;
@@ -268,7 +272,7 @@
             gte_rtps();
-            gte_swc2(14, sxy, 0);
-            if ((u16)(sxy[0] + 0x160) > 0x400) {
+            gte_swc2(14, proj, 0);
+            if ((u16)(proj[0] + 0x160) > 0x400) {
                 continue;
             }
-            if ((u16)(sxy[1] + 0x88) > 0x400) {
+            if ((u16)(proj[1] + 0x88) > 0x400) {
                 continue;
@@ -339,3 +343,3 @@
             gte_swc2(19, mac, 8);
-            if ((s32)(*(u16 *)SPAD(6) << 2) < mac[0] || mac[0] < 0xC0) {
+            if ((s32)(*far << 2) < mac[0] || mac[0] < 0xC0) {
                 continue;
```

### eds-far-local

Linked figure: 44/1110, 1184/1172 B.

```diff
--- BASE/src/main/game_8002D004.c
+++ eds-far-local/src/main/game_8002D004.c
@@ -237,3 +237,5 @@
     u32 xy, zw;
-
+    u16 *far;
+
+    far = (u16 *)SPAD(6);
     n = D_800988FC;
@@ -263,3 +265,3 @@
             gte_swc2_mac(mac);
-            if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < 0xC0) {
+            if ((s32)(*far << 2) < mac[2] || mac[2] < 0xC0) {
                 continue;
@@ -339,3 +341,3 @@
             gte_swc2(19, mac, 8);
-            if ((s32)(*(u16 *)SPAD(6) << 2) < mac[0] || mac[0] < 0xC0) {
+            if ((s32)(*far << 2) < mac[0] || mac[0] < 0xC0) {
                 continue;
```

### eds-proj-local

Linked figure: 62/740, 1180/1172 B.

```diff
--- BASE/src/main/game_8002D004.c
+++ eds-proj-local/src/main/game_8002D004.c
@@ -237,2 +237,3 @@
     u32 xy, zw;
+    s16 *proj;

@@ -249,2 +250,3 @@
     D_800988FC = 0;
+    proj = proj;
     gte_ctc2_rt(SPAD(8));
@@ -268,7 +270,7 @@
             gte_rtps();
-            gte_swc2(14, sxy, 0);
-            if ((u16)(sxy[0] + 0x160) > 0x400) {
+            gte_swc2(14, proj, 0);
+            if ((u16)(proj[0] + 0x160) > 0x400) {
                 continue;
             }
-            if ((u16)(sxy[1] + 0x88) > 0x400) {
+            if ((u16)(proj[1] + 0x88) > 0x400) {
                 continue;
@@ -310,7 +312,7 @@
             gte_swc2(12, rec + 8, 0); /* PS1-layout */
-            gte_swc2(12, sxy, 0);
+            gte_swc2(12, proj, 0);
             gte_swc2(13, rec + 0x20, 0); /* PS1-layout */
             gte_swc2(13, sxy1, 0);
-            *(u32 *)(rec + 0x10) = ((u32)(s32)sxy[1] << 16) | (u16)sxy1[0]; /* PS1-layout */
-            *(u32 *)(rec + 0x18) = ((u32)(s32)sxy1[1] << 16) | (u16)sxy[0]; /* PS1-layout */
+            *(u32 *)(rec + 0x10) = ((u32)(s32)proj[1] << 16) | (u16)sxy1[0]; /* PS1-layout */
+            *(u32 *)(rec + 0x18) = ((u32)(s32)sxy1[1] << 16) | (u16)proj[0]; /* PS1-layout */
             gte_ctc2_rt(SPAD(8));
```

### eds-far+proj

Linked figure: 72/1260, 1180/1172 B.

```diff
--- BASE/src/main/game_8002D004.c
+++ eds-far+proj/src/main/game_8002D004.c
@@ -237,3 +237,6 @@
     u32 xy, zw;
-
+    u16 *far;
+    s16 *proj;
+
+    far = (u16 *)SPAD(6);
     n = D_800988FC;
@@ -249,2 +252,3 @@
     D_800988FC = 0;
+    proj = proj;
     gte_ctc2_rt(SPAD(8));
@@ -263,3 +267,3 @@
             gte_swc2_mac(mac);
-            if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < 0xC0) {
+            if ((s32)(*far << 2) < mac[2] || mac[2] < 0xC0) {
                 continue;
@@ -268,7 +272,7 @@
             gte_rtps();
-            gte_swc2(14, sxy, 0);
-            if ((u16)(sxy[0] + 0x160) > 0x400) {
+            gte_swc2(14, proj, 0);
+            if ((u16)(proj[0] + 0x160) > 0x400) {
                 continue;
             }
-            if ((u16)(sxy[1] + 0x88) > 0x400) {
+            if ((u16)(proj[1] + 0x88) > 0x400) {
                 continue;
@@ -310,7 +314,7 @@
             gte_swc2(12, rec + 8, 0); /* PS1-layout */
-            gte_swc2(12, sxy, 0);
+            gte_swc2(12, proj, 0);
             gte_swc2(13, rec + 0x20, 0); /* PS1-layout */
             gte_swc2(13, sxy1, 0);
-            *(u32 *)(rec + 0x10) = ((u32)(s32)sxy[1] << 16) | (u16)sxy1[0]; /* PS1-layout */
-            *(u32 *)(rec + 0x18) = ((u32)(s32)sxy1[1] << 16) | (u16)sxy[0]; /* PS1-layout */
+            *(u32 *)(rec + 0x10) = ((u32)(s32)proj[1] << 16) | (u16)sxy1[0]; /* PS1-layout */
+            *(u32 *)(rec + 0x18) = ((u32)(s32)sxy1[1] << 16) | (u16)proj[0]; /* PS1-layout */
             gte_ctc2_rt(SPAD(8));
@@ -339,3 +343,3 @@
             gte_swc2(19, mac, 8);
-            if ((s32)(*(u16 *)SPAD(6) << 2) < mac[0] || mac[0] < 0xC0) {
+            if ((s32)(*far << 2) < mac[0] || mac[0] < 0xC0) {
                 continue;
```

## Score_records_init (remeasured)

The 24 orders of the four loop-2 pointer stores on the typed field-pointer form sri-sep-sep (b, c = the pb/pc stores of record 9 + i; B, C = the qb/qc stores of record 12 + i; the plain name is the Part 1 order). The first pass counted 23 orders.

### sri-sep-sep

Linked figure: 49/1665, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-bcCB

Linked figure: 50/1675, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-bcCB/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *qb = Score_default_names_9[i * 2 + 6];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-bBcC

Linked figure: 50/1665, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-bBcC/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-bBCc

Linked figure: 51/1680, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-bBCc/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *pc = Score_default_names_9[i * 2 + 1];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-bCcB

Linked figure: 51/1675, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-bCcB/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qb = Score_default_names_9[i * 2 + 6];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-bCBc

Linked figure: 51/1680, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-bCBc/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pb = Score_default_names_9[i * 2];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *pc = Score_default_names_9[i * 2 + 1];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-cbBC

Linked figure: 50/1685, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-cbBC/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *pb = Score_default_names_9[i * 2];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-cbCB

Linked figure: 50/1690, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-cbCB/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *pb = Score_default_names_9[i * 2];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *qb = Score_default_names_9[i * 2 + 6];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-cBbC

Linked figure: 49/1845, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-cBbC/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *pb = Score_default_names_9[i * 2];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-cBCb

Linked figure: 52/2085, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-cBCb/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *pb = Score_default_names_9[i * 2];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-cCbB

Linked figure: 49/1850, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-cCbB/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *pb = Score_default_names_9[i * 2];
+            *qb = Score_default_names_9[i * 2 + 6];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-cCBb

Linked figure: 52/2085, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-cCBb/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *pb = Score_default_names_9[i * 2];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-BbcC

Linked figure: 50/1680, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-BbcC/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-BbCc

Linked figure: 50/1690, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-BbCc/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *pb = Score_default_names_9[i * 2];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *pc = Score_default_names_9[i * 2 + 1];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-BcbC

Linked figure: 49/1840, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-BcbC/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *pb = Score_default_names_9[i * 2];
+            *qc = Score_default_names_9[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-BcCb

Linked figure: 52/2085, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-BcCb/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *pb = Score_default_names_9[i * 2];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-BCbc

Linked figure: 48/1845, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-BCbc/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-BCcb

Linked figure: 51/2075, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-BCcb/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *pb = Score_default_names_9[i * 2];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-CbcB

Linked figure: 50/1685, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-CbcB/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qb = Score_default_names_9[i * 2 + 6];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-CbBc

Linked figure: 50/1690, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-CbBc/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *pb = Score_default_names_9[i * 2];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *pc = Score_default_names_9[i * 2 + 1];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-CcbB

Linked figure: 49/1845, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-CcbB/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *pb = Score_default_names_9[i * 2];
+            *qb = Score_default_names_9[i * 2 + 6];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-CcBb

Linked figure: 52/2085, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-CcBb/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *pb = Score_default_names_9[i * 2];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-CBbc

Linked figure: 49/1850, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-CBbc/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *pb = Score_default_names_9[i * 2];
+            *pc = Score_default_names_9[i * 2 + 1];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

### sri-sep-sep-order-CBcb

Linked figure: 52/2080, 396/396 B.

```diff
--- BASE/src/main/game_80064060.c
+++ sri-sep-sep-order-CBcb/src/main/game_80064060.c
@@ -1713,7 +1713,4 @@
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qb, *qc;

@@ -1721,6 +1718,7 @@
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[i] + 4);
+            pb = &D_800C1B94[i].b;
+            pc = &D_800C1B94[i].c;
             D_800C1B94[i].a = Score_default_values_0[i];
-            pair->b = Score_default_names_0[i * 2];
-            pair->c = Score_default_names_0[i * 2 + 1];
+            *pb = Score_default_names_0[i * 2];
+            *pc = Score_default_names_0[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -1728,11 +1726,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = Score_default_values_9[i];
-            pair->b = Score_default_names_9[i * 2];
-            pair->c = Score_default_names_9[i * 2 + 1];
+            D_800C1B94[12 + i].a = Score_default_values_12[i];
+            *qc = Score_default_names_9[i * 2 + 7];
+            *qb = Score_default_names_9[i * 2 + 6];
+            *pc = Score_default_names_9[i * 2 + 1];
+            *pb = Score_default_names_9[i * 2];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = Score_default_values_12[i];
-            tail->b = Score_default_names_9[i * 2 + 6];
-            tail->c = Score_default_names_9[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
```

## func_8002EE90 (remeasured)

### ee90-array-alias

Linked figure: 152/1408, 1304/1304 B.

```diff
--- BASE/src/main/game_8002D004.c
+++ ee90-array-alias/src/main/game_8002D004.c
@@ -1073,6 +1073,7 @@
  * Pool_apply_hold_flags; the title records instead get their two flag bits cleared (bit 7) or toggled / set by flags bits 0, 2 and 1, 3. */
+extern u32 D_8009888C_a[] __asm__("D_8009888C");
 void func_8002EE90(s32 pool_mask, s32 flags) {
     if (pool_mask & 1) {
-        POOL_STEP(D_800B51B0, 2, 0x5F4, D_8009888C[0], {
-            D_8009888C[0] &= ~((1u << 31) >> i);
+        POOL_STEP(D_800B51B0, 2, 0x5F4, D_8009888C_a[0], {
+            D_8009888C_a[0] &= ~((1u << 31) >> i);
             rec[0] = 0;
```

## Model_draw_jointed_unflagged (remeasured)

### mdju1-literal-address

Linked figure: 6/130, 1248/1252 B.

```diff
--- BASE/src/main/game_8002D004.c
+++ mdju1-literal-address/src/main/game_8002D004.c
@@ -621,3 +621,3 @@
     }
-    *(u32 *)SPAD(0xE0) = D_800C0DC0[(z / 128) & 0x1F] << 16;
+    *(u32 *)SPAD(0xE0) = ((u8 *)0x800C0DC0)[(z / 128) & 0x1F] << 16;
     /* PS1-layout: obj + 0x80 the address of the model's head, its words +0x70 / +0x74 / +0x78 the near / middle / far block lists */
```
