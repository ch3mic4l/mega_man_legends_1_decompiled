# Main FUNCTIONAL pass 8: measured source changes

Each section compares a candidate to its FUNCTIONAL source at BASE `b95e794ae9caf7d258d5f3038a950725b4f07ba8`. Diffs contain project C only (never asm or game bytes).
The figure gives linked differing lines / score, built / expected bytes. The first part was generated from the saved candidate
bodies. The second part gives hand-written hunks for the scripted variants, whose bodies were not saved; their figures are in
[the main log](hard-m7-fnlmain8.md). Variants named in the log but not shown here are single-token changes of the shown hunks
(a type, an order, a placement), described there.

## Actor_test_pool_room

### atp-E1-swap

Linked figure: 23/1100, 244/244 B.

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

```diff
--- BASE/src/main/game_8002D004.c
+++ pra-arrays/src/main/game_8002D004.c
@@ -12,3 +12,3 @@
     D_800989F0[0] = 0;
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
     D_80098838[0] = 0;
-    D_8009883C = 0;
+    D_8009883C[0] = 0;
     D_800988C8[0] = 0;
-    D_800988CC = 0;
+    D_800988CC[0] = 0;
     for (i = 0; i < 0x40; i++) {
@@ -44,3 +44,3 @@
     D_800987EC[0] = 0;
-    D_80098818 = 0;
+    D_80098818[0] = 0;
     for (i = 0; i < 0x10; i++) {
@@ -50,3 +50,3 @@
     D_800989CC[0] = 0;
-    D_80098A4C = 0;
+    D_80098A4C[0] = 0;
     for (i = 0; i < 0x20; i++) {
```

### pra-tag+arrays+glob

Linked figure: 115/3969, 624/680 B (arrays declared above the function).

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
     D_800989F0[0] = 0;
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
     Memory_range_zero(D_800A3B40, D_800A3B40 + 0x11FC);
     D_80098838[0] = 0;
-    D_8009883C = 0;
+    D_8009883C[0] = 0;
     D_800988C8[0] = 0;
-    D_800988CC = 0;
+    D_800988CC[0] = 0;
     for (i = 0; i < 0x40; i++) {
-        ((PoolSlot48 *)D_800A3B40)[i].slot = 0x80 | i;
+        ((PoolSlot48 *)D_800A3B40)[i].slot = tag | i;
     }
+    tag = 0xC0;
     Memory_range_zero(D_800A2D08, D_800A2D08 + 0x23C);
     D_800987EC[0] = 0;
-    D_80098818 = 0;
+    D_80098818[0] = 0;
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot24 *)D_800A2D08)[i].slot = 0xC0 | i;
+        ((PoolSlot24 *)D_800A2D08)[i].slot = tag | i;
     }
+    tag = 0xE0;
     Memory_range_zero(D_800BF118, D_800BF118 + 0x9FC);
     D_800989CC[0] = 0;
-    D_80098A4C = 0;
+    D_80098A4C[0] = 0;
     for (i = 0; i < 0x20; i++) {
-        ((PoolSlot50 *)D_800BF118)[i].slot = 0xE0 | i;
+        ((PoolSlot50 *)D_800BF118)[i].slot = tag | i;
     }
```

### pra-tag+arrays

Linked figure: 115/3969, 624/680 B (arrays declared above the function).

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
     D_800989F0[0] = 0;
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
     Memory_range_zero(D_800A3B40, D_800A3B40 + 0x11FC);
     D_80098838[0] = 0;
-    D_8009883C = 0;
+    D_8009883C[0] = 0;
     D_800988C8[0] = 0;
-    D_800988CC = 0;
+    D_800988CC[0] = 0;
     for (i = 0; i < 0x40; i++) {
-        ((PoolSlot48 *)D_800A3B40)[i].slot = 0x80 | i;
+        ((PoolSlot48 *)D_800A3B40)[i].slot = tag | i;
     }
+    tag = 0xC0;
     Memory_range_zero(D_800A2D08, D_800A2D08 + 0x23C);
     D_800987EC[0] = 0;
-    D_80098818 = 0;
+    D_80098818[0] = 0;
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot24 *)D_800A2D08)[i].slot = 0xC0 | i;
+        ((PoolSlot24 *)D_800A2D08)[i].slot = tag | i;
     }
+    tag = 0xE0;
     Memory_range_zero(D_800BF118, D_800BF118 + 0x9FC);
     D_800989CC[0] = 0;
-    D_80098A4C = 0;
+    D_80098A4C[0] = 0;
     for (i = 0; i < 0x20; i++) {
-        ((PoolSlot50 *)D_800BF118)[i].slot = 0xE0 | i;
+        ((PoolSlot50 *)D_800BF118)[i].slot = tag | i;
     }
```

### pra-tag-s32+arrays

Linked figure: 115/3969, 624/680 B (arrays declared above the function).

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
     D_800989F0[0] = 0;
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
     Memory_range_zero(D_800A3B40, D_800A3B40 + 0x11FC);
     D_80098838[0] = 0;
-    D_8009883C = 0;
+    D_8009883C[0] = 0;
     D_800988C8[0] = 0;
-    D_800988CC = 0;
+    D_800988CC[0] = 0;
     for (i = 0; i < 0x40; i++) {
-        ((PoolSlot48 *)D_800A3B40)[i].slot = 0x80 | i;
+        ((PoolSlot48 *)D_800A3B40)[i].slot = tag | i;
     }
+    tag = 0xC0;
     Memory_range_zero(D_800A2D08, D_800A2D08 + 0x23C);
     D_800987EC[0] = 0;
-    D_80098818 = 0;
+    D_80098818[0] = 0;
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot24 *)D_800A2D08)[i].slot = 0xC0 | i;
+        ((PoolSlot24 *)D_800A2D08)[i].slot = tag | i;
     }
+    tag = 0xE0;
     Memory_range_zero(D_800BF118, D_800BF118 + 0x9FC);
     D_800989CC[0] = 0;
-    D_80098A4C = 0;
+    D_80098A4C[0] = 0;
     for (i = 0; i < 0x20; i++) {
-        ((PoolSlot50 *)D_800BF118)[i].slot = 0xE0 | i;
+        ((PoolSlot50 *)D_800BF118)[i].slot = tag | i;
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
     Memory_range_zero(D_800A3B40, D_800A3B40 + 0x11FC);
@@ -40,4 +47,5 @@
     for (i = 0; i < 0x40; i++) {
-        ((PoolSlot48 *)D_800A3B40)[i].slot = 0x80 | i;
+        ((PoolSlot48 *)D_800A3B40)[i].slot = tag | i;
     }
+    tag = 0xC0;
     Memory_range_zero(D_800A2D08, D_800A2D08 + 0x23C);
@@ -46,4 +54,5 @@
     for (i = 0; i < 0x10; i++) {
-        ((PoolSlot24 *)D_800A2D08)[i].slot = 0xC0 | i;
+        ((PoolSlot24 *)D_800A2D08)[i].slot = tag | i;
     }
+    tag = 0xE0;
     Memory_range_zero(D_800BF118, D_800BF118 + 0x9FC);
@@ -52,3 +61,3 @@
     for (i = 0; i < 0x20; i++) {
-        ((PoolSlot50 *)D_800BF118)[i].slot = 0xE0 | i;
+        ((PoolSlot50 *)D_800BF118)[i].slot = tag | i;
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
     step = D_80097EFA[count];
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

```diff
--- BASE/src/main/game_80043F34.c
+++ sps-il-tern-a/src/main/game_80043F34.c
@@ -15,9 +15,5 @@
 
-    count = count_a;
-    if (count > 0x10) {
-        count = 0x10;
-    }
+    count = count_a > 0x10 ? 0x10 : count_a;
     step = D_80097EFA[count];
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,12 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
+            D_800C1B94[12 + i].a = D_80098148[i];
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,12 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,12 +14,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
-            D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
-            D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
-            D_800C1B94[12 + i].zero = 0;
+            pb = &D_800C1B94[i + 9].b;
+            pc = &D_800C1B94[i + 9].c;
+            qc = &D_800C1B94[i + 12].c;
+            D_800C1B94[i + 9].a = D_8009813C[i];
+            D_800C1B94[i + 12].a = D_80098148[i];
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            D_800C1B94[i + 12].b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
+            D_800C1B94[i + 9].zero = 0;
+            D_800C1B94[i + 12].zero = 0;
         }
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            D_800C1B94[i].b = D_8008D034[i * 2];
+            D_800C1B94[i].c = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +11,9 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[9 + i].b = D_8008D07C[i * 2];
+            D_800C1B94[9 + i].c = D_8008D07C[i * 2 + 1];
             D_800C1B94[9 + i].zero = 0;
             D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
+            D_800C1B94[12 + i].b = D_8008D07C[i * 2 + 6];
+            D_800C1B94[12 + i].c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +22,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,12 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            pb[12] = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,11 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].b = D_8008D07C[i * 2 + 6];
+            D_800C1B94[12 + i].c = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +27,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,12 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,12 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            *qb = D_8008D07C[i * 2 + 6];
+            D_800C1B94[12 + i].c = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,12 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            qc = &D_800C1B94[12 + i].c;
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
         }
+        rec = &D_800C1B94[9];
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            rec[i + 3].b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +30,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
         }
+        base = &D_800C1B94[9].b;
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            base[(i + 3) * 4] = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +30,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
             D_800C1B94[9 + i].zero = 0;
             D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
+            *qb = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +29,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qb = &D_800C1B94[12 + i].b;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            *qb = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +29,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +14,9 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            D_800C1B94[9 + i].b = D_8008D07C[i * 2];
+            D_800C1B94[9 + i].c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].b = D_8008D07C[i * 2 + 6];
+            D_800C1B94[12 + i].c = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +25,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            D_800C1B94[i].b = D_8008D034[i * 2];
+            D_800C1B94[i].c = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +11,9 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            D_800C1B94[9 + i].b = D_8008D07C[i * 2];
+            D_800C1B94[9 + i].c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].b = D_8008D07C[(i + 3) * 2];
+            D_800C1B94[12 + i].c = D_8008D07C[(i + 3) * 2 + 1];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +22,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            D_800C1B94[i].b = D_8008D034[i * 2];
+            D_800C1B94[i].c = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +11,9 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            D_800C1B94[9 + i].b = D_8008D07C[i * 2];
+            D_800C1B94[9 + i].c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].b = D_8008D07C[i * 2 + 6];
+            D_800C1B94[12 + i].c = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +22,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            w[0] = D_8008D034[i * 2];
+            w[1] = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,11 +12,9 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            D_800C1B94[9 + i].b = D_8008D07C[i * 2];
+            D_800C1B94[9 + i].c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].b = D_8008D07C[i * 2 + 6];
+            D_800C1B94[12 + i].c = D_8008D07C[i * 2 + 7];
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             D_800C1B94[12 + i].zero = 0;
@@ -29,2 +23,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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
             D_800C1B94[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             D_800C1B94[i].zero = 0;
@@ -16,12 +14,13 @@
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&D_800C1B94[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&D_800C1B94[12 + i] + 4);
+            pb = &D_800C1B94[9 + i].b;
+            pc = &D_800C1B94[9 + i].c;
+            qc = &D_800C1B94[12 + i].c;
             D_800C1B94[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].a = D_80098148[i];
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            D_800C1B94[12 + i].b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
+            D_800C1B94[12 + i].zero = 0;
             D_800C1B94[9 + i].zero = 0;
-            D_800C1B94[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
-            D_800C1B94[12 + i].zero = 0;
         }
@@ -29,2 +28,2 @@
         Memory_copy_blocks16(D_800B7AF0, D_800C1B94, 0xF);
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

The Actor_test_pool_room variants also change the declarations above the function (a sized `u8 D_8009856C[16]`, `u8 D_800899E0[][16]`,
a `RoomSlot` type and, for atp-E2/atp-E3 only, the private alias views `extern RoomSlot D_800BFB20_slots[] __asm__("D_800BFB20")` and
`extern u32 D_8009856C_w0 __asm__("D_8009856C"); extern u32 D_80098570, D_80098574, D_80098578;`), and the unit then includes
`ps1ops.h`. The Effect_scale_step_fade tail variants also need `#include "ps1ops.h"` in game_80047318.c.

## Actor_action_aim_target

### one-parameter (promoted, commit 7f44b82fab)

Linked figure: MATCH 712/712 (and the callee). The two-argument spellings (actor copy, mode variable, nested assignment, target in
the condition) all measured 1/200.

```diff
-s32 Actor_manual_aim_requested(u8 *actor, s32 unused);
+s32 Actor_manual_aim_requested(u8 *actor);
@@ Actor_action_aim_target
-    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec, 2) != 0) {
+    if (tgt == 0 || !(D_80098B18[0] & 2) || Actor_manual_aim_requested(rec) != 0) {
```

## Fade_draw_overlay

### frame-pad (s32 pad[6], top)

Linked figure: 21/105, 268/268 (pad[5] and u8 pad[0x18] the same; pad[4] 23/115). The farm permuter job 34duxv5q ran on this body.

```diff
 void Fade_draw_overlay(void) {
+    s32 pad[6];
+
```

## Actor_pools_update_distances

### global-index+pad2+hoist

Linked figure: 65/2710, 524/552 (pad2 alone 66/3145, pad1 58/3075, global-index 58/3075).

```diff
-    PL_WORK *players = (PL_WORK *)D_800B51B0;
+    s32 pad[2];
     s32 p, i;
+    Pool16 *first = (Pool16 *)D_8009F108;
-        StgPos at = players[p].pos;
+        StgPos at = ((PL_WORK *)D_800B51B0)[p].pos;
-    Pool16 *next = (Pool16 *)D_8009F108;
+    Pool16 *next = first;
```

## Actor_aim_turn_step

### register-held / result-no-init-else0

Linked figures: 27/752 (register forms); 23/1037, 188/192 (result assigned in the else arm).

```diff
-    u16 held = *(u16 *)(rec + 0x11C);
+    register u16 held = *(u16 *)(rec + 0x11C);
```

```diff
-    s32 result = 0;
+    s32 result;
         *(u16 *)(rec + 0xB4) = 0;
+        result = 0;
```

## Start_down_menu_step

### s32 choice + u16 pos

Linked figure: 21/118, 1256/1256 (only the s1/s2 tie of pl / list_pos left).

```diff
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

## Camera_scene_step

### svector (and the private MATCH form)

The diff below is the honest-object form: 50/450, 2624/2616. With the first two hunks reverted (the three scalars and the
`PS1_P(PS1_A(&...))` probe input kept), PS1_RESIDUE plus the pair macro gives the private linked MATCH 2616/2616 (R2). It was never
committed.

```diff
@@ -632,7 +632,7 @@
 extern s8 D_800B55FD[];
 extern u8 D_80097D5C[];
 extern s32 D_80097D60[]; /* three words: the vector func_80049C54 takes the cell list for */
-extern s16 D_80098660, D_80098662, D_80098664; /* PS1 small-data names kept for gp-relative stores; access through PS1_P/PS1_A hides their overlapping host extents. */
+extern SVECTOR D_80098660; /* the collision probe's 8-byte input (small data: gp-relative stores): three halfwords and the fourth func_80049C54 also copies */
 void Camera_build_eye(void);
 void Camera_run_queued_command(void);
 void Camera_step_behind_player(void);
@@ -685,7 +685,7 @@
     case 0:
         if (cam->ticks >= 0) {
             if (Scene_work.f00 == 0) {
-                if (*(s32 *)D_800B51C4 != *(s32 *)D_800B51DC || D_800B51C8[0] != D_800B51E0[0]) {
+                if (PS1_GET_HALF_PAIR_WORD(D_800B51C4[0], D_800B51C6[0]) != PS1_GET_HALF_PAIR_WORD(D_800B51DC[0], D_800B51DE[0]) || D_800B51C8[0] != D_800B51E0[0]) {
                     cam->target.w[0] = D_800B51C4[0];
                     cam->target.w[1] = D_800B51C6[0] - cam->height;
                     cam->target.w[2] = D_800B51C8[0];
@@ -757,10 +757,10 @@
                     cam->heading = Camera_yaw_limit(D_800B5206[0] + 0x800, D_80097D28, 0x200);
                 }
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
                         D_80097D2C += 0xA;
                     } else if (D_80097D48 == 0) {
@@ -876,7 +876,7 @@
         vec[0] = px;
         vec[1] = py;
         vec[2] = pz;
-        vec[3] = 0; /* the PS1 leaves it unwritten; 0 here so the native build reads no stray stack (the camera consumer reads D_80098678[3]) */
+        PS1_RESIDUE(vec[3]); /* the PS1 leaves it unwritten (stack garbage reaches D_80098678[3]); 0 on the PC */
         Camera_build_orbit_matrix(vec, dist, yaw, tilt);
         }
         return;
```

## Pool_flush_pending_frees

### scalar alias views (private MATCH, R1; never committed)

Linked figure: MATCH 328/328.

```diff
+extern s32 D_800988C8_w __asm__("D_800988C8");
+extern s32 D_80098838_w __asm__("D_80098838");
@@ Pool_flush_pending_frees
-    u32 pending_48_bank0 = D_800988C8[0], pending_48_bank1 = D_800988CC, pending_24 = D_80098818, pending_50 = D_80098A4C;
+    u32 pending_48_bank0 = D_800988C8_w, pending_48_bank1 = D_800988CC, pending_24 = D_80098818, pending_50 = D_80098A4C;
-    D_800988C8[0] = 0;
+    D_800988C8_w = 0;
-    D_80098838[0] &= ~pending_48_bank0;
+    D_80098838_w &= ~pending_48_bank0;
```

## Camera_build_orbit_matrix

### array alias view + store order (private MATCH, R1; never committed)

Linked figures: a scalar alias for the [0] store 5/175, 876/880 (gp-relative); an incomplete-array alias 2/60, 880/880; plus
this store order: MATCH 880/880.

```diff
+extern s32 D_800A39F0_w[] __asm__("D_800A39F0");
@@ Camera_build_orbit_matrix
     neg[0] = (0u - (u32)p.vx);
-    neg[1] = (0u - (u32)p.vy);
-    D_800A39F0[0] = (s16)(0u - (u32)p.vx);
+    D_800A39F0_w[0] = (s16)(0u - (u32)p.vx);
+    neg[1] = (0u - (u32)p.vy);
     D_800A39F0[1] = (s16)(0u - (u32)p.vy);
```

## Cd_supervise

### two alias views (best, 25/125, 336/336)

```diff
+extern u8 D_80098A98_r[] __asm__("D_80098A98");
+extern u8 D_80098A98_s[] __asm__("D_80098A98");
@@ Cd_supervise
-        Cd_control_b_retry(1, NULL, D_80098A98);
+        Cd_control_b_retry(1, NULL, D_80098A98_r);
-            Cd_control_b_retry(0x11, NULL, D_80098A98);
+            Cd_control_b_retry(0x11, NULL, D_80098A98_s);
```

## Cd_read_buffer_start

### address-of scalar aliases (29/1298, unchanged)

```diff
+extern u8 D_80098814_s __asm__("D_80098814");
+extern u8 D_80098A98_s __asm__("D_80098A98");
-    CdIntToPos(lba, D_80098814);
+    CdIntToPos(lba, &D_80098814_s);
-    Cd_control_b_retry(2, D_80098814, D_80098A98);
+    Cd_control_b_retry(2, &D_80098814_s, &D_80098A98_s);
-    Cd_control_b_retry(6, NULL, D_80098A98);
+    Cd_control_b_retry(6, NULL, &D_80098A98_s);
```

## StgFx_step_effect

### scalar declaration (52/1725, 564/592) and Player_work view (43/1335)

```diff
-extern u32 D_800B5338[];
+extern u32 D_800B5338;
-                    D_800B5338[0] |= 0x10000000;
+                    D_800B5338 |= 0x10000000;
-                    D_800B5338[0] = (D_800B5338[0] & ~0x00FFFFFFu) | ((D_800B5338[0] & 0x00FFFFFFu) + color_or_increment) | 0x01000000;
+                    D_800B5338 = (D_800B5338 & ~0x00FFFFFFu) | ((D_800B5338 & 0x00FFFFFFu) + color_or_increment) | 0x01000000;
```

```diff
+typedef struct { u8 pad[0x188]; u32 f188; u8 pad2[0x46C]; } PwTmp;
+extern PwTmp Pw_tmp __asm__("D_800B51B0");
-                    D_800B5338[0] |= 0x10000000;
+                    Pw_tmp.f188 |= 0x10000000;
```

## Model_draw_jointed_unflagged

### mdju1 literal address (scratch only; 6/130, 1248/1252)

```diff
-    *(u32 *)SPAD(0xE0) = D_800C0DC0[(z / 128) & 0x1F] << 16;
+    *(u32 *)SPAD(0xE0) = ((u8 *)0x800C0DC0)[(z / 128) & 0x1F] << 16;
```

## Start_bar_draw, Sound_init, Camera_scene_reset (parked constants)

Representative hunk (Start_bar_draw "s32 pair first"; the other forms use u16/s16/u32, the other order, or declare the pair after
`DispBuf *ot;`). All measured 20/900:

```diff
+    s32 tpage = 0xC;
+    s32 clut = 0x3E83;
-    prim->tpage = 0xC;
+    prim->tpage = tpage;
-    prim->clut = 0x3E83;
+    prim->clut = clut;
```
