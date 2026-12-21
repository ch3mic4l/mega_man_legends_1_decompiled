# Main FUNCTIONAL pass 6 — measured C variants

Figures give differing lines, score, and built versus expected bytes. The full-unit comparison enables all FUNCTIONAL bodies in the unit. The individual comparison builds only the candidate in C and uses its own linked ELF. An exact image also reproduces the full main binary. Each patch is relative to the working source at the time of the trial.

## Moji_cmd_call_selected

### post-load-return

Keep the post-call script table fetch observable and distinct from return setup.

Full unit 8 / 455 / 116 of 112 B.
Individual link 8 / 455 / 116 of 112 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6768,9 +6768,10 @@
  * Moji_call_index after setting its scene flag. Test: src/pc/functest/Moji_cmd_call_selected.c. */
 s32 Moji_cmd_call_selected(MojiSlot *slot) {
+    u32 flag = Moji_call_index | 0x500;
     u16 depth = slot->hC0++;
     /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
     *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
+    func_8001DA8C(flag);
+    slot->w6C = ((volatile s32 *)D_8008CBA4)[Moji_call_index];
     return 1;
 }
```

### member-stack-origin

Anchor the depth displacement at the declared stack member's translated address, retaining room for unchecked depth.

Full unit 4 / 170 / 116 of 112 B.
Individual link 4 / 170 / 116 of 112 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6768,8 +6768,9 @@
  * Moji_call_index after setting its scene flag. Test: src/pc/functest/Moji_cmd_call_selected.c. */
 s32 Moji_cmd_call_selected(MojiSlot *slot) {
+    u32 flag = Moji_call_index | 0x500;
     u16 depth = slot->hC0++;
     /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
-    *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
-    func_8001DA8C(Moji_call_index | 0x500);
+    *PS1_P(s32, PS1_A(slot->stack2) + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
+    func_8001DA8C(flag);
     slot->w6C = D_8008CBA4[Moji_call_index];
     return 1;
```

### post-store-return

Use the live slot through a volatile qualified destination for the post-call write, allowing return setup before the store.

Full unit 4 / 170 / 116 of 112 B.
Individual link 4 / 170 / 116 of 112 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6768,9 +6768,10 @@
  * Moji_call_index after setting its scene flag. Test: src/pc/functest/Moji_cmd_call_selected.c. */
 s32 Moji_cmd_call_selected(MojiSlot *slot) {
+    u32 flag = Moji_call_index | 0x500;
     u16 depth = slot->hC0++;
     /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
     *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
+    func_8001DA8C(flag);
+    ((volatile MojiSlot *)slot)->w6C = D_8008CBA4[Moji_call_index];
     return 1;
 }
```

### selected-f1-script

Keep the call prototype and isolate the script statement with F1.

Full unit 4 / 170 / 116 of 112 B.
Individual link 4 / 170 / 116 of 112 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6763,9 +6763,10 @@
  * Moji_call_index after setting its scene flag. Test: src/pc/functest/Moji_cmd_call_selected.c. */
 s32 Moji_cmd_call_selected(MojiSlot *slot) {
+    u32 flag = Moji_call_index | 0x500;
     u16 depth = slot->hC0++;
     /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
-    *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
+    *PS1_P(s32, PS1_A(slot->stack2) + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
+    func_8001DA8C(flag);
+    do { slot->w6C = D_8008CBA4[Moji_call_index]; } while (0);
     return 1;
 }
```

### selected-f1-call

Keep the call prototype and isolate the call statement with F1.

Full unit 8 / 350 / 116 of 112 B.
Individual link 8 / 350 / 116 of 112 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6763,8 +6763,9 @@
  * Moji_call_index after setting its scene flag. Test: src/pc/functest/Moji_cmd_call_selected.c. */
 s32 Moji_cmd_call_selected(MojiSlot *slot) {
+    u32 flag = Moji_call_index | 0x500;
     u16 depth = slot->hC0++;
     /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
-    *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
-    func_8001DA8C(Moji_call_index | 0x500);
+    *PS1_P(s32, PS1_A(slot->stack2) + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
+    do { func_8001DA8C(flag); } while (0);
     slot->w6C = D_8008CBA4[Moji_call_index];
     return 1;
```

### selected-script-copy

Represent the post-call script word transfer as a four-byte copy, retaining the unchecked stack address and the post-call selector reload.

Full unit 4 / 170 / 116 of 112 B.
Individual link 4 / 170 / 116 of 112 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6763,9 +6763,10 @@
  * Moji_call_index after setting its scene flag. Test: src/pc/functest/Moji_cmd_call_selected.c. */
 s32 Moji_cmd_call_selected(MojiSlot *slot) {
+    u32 flag = Moji_call_index | 0x500;
     u16 depth = slot->hC0++;
     /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
-    *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
+    *PS1_P(s32, PS1_A(slot->stack2) + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
+    func_8001DA8C(flag);
+    memcpy(&slot->w6C, &D_8008CBA4[Moji_call_index], sizeof(slot->w6C));
     return 1;
 }
```

### selected-script-local

Represent the post-call script word transfer as a four-byte copy, retaining the unchecked stack address and the post-call selector reload.

Full unit 11 / 322 / 120 of 112 B.
Individual link 11 / 322 / 120 of 112 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6763,9 +6763,13 @@
  * Moji_call_index after setting its scene flag. Test: src/pc/functest/Moji_cmd_call_selected.c. */
 s32 Moji_cmd_call_selected(MojiSlot *slot) {
+    u32 flag = Moji_call_index | 0x500;
     u16 depth = slot->hC0++;
     /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
-    *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
+    *PS1_P(s32, PS1_A(slot->stack2) + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
+    func_8001DA8C(flag);
+    {
+        s32 script = D_8008CBA4[Moji_call_index];
+        memcpy(&slot->w6C, &script, sizeof(script));
+    }
     return 1;
 }
```

### selected33-address

Test the post-call table transfer at 0xf490 with a translated PS1 table word address.

Full unit 4 / 170 / 116 of 112 B.
Individual link 4 / 170 / 116 of 112 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6763,9 +6763,10 @@
  * Moji_call_index after setting its scene flag. Test: src/pc/functest/Moji_cmd_call_selected.c. */
 s32 Moji_cmd_call_selected(MojiSlot *slot) {
+    u32 flag = Moji_call_index | 0x500;
     u16 depth = slot->hC0++;
     /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
-    *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
+    *PS1_P(s32, PS1_A(slot->stack2) + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
+    func_8001DA8C(flag);
+    slot->w6C = *PS1_P(s32, PS1_A(D_8008CBA4) + 4u * Moji_call_index);
     return 1;
 }
```

### selected33-pointer

Test the post-call table transfer at 0xf490 with separate source and destination pointers.

Full unit 4 / 170 / 116 of 112 B.
Individual link 4 / 170 / 116 of 112 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6763,9 +6763,14 @@
  * Moji_call_index after setting its scene flag. Test: src/pc/functest/Moji_cmd_call_selected.c. */
 s32 Moji_cmd_call_selected(MojiSlot *slot) {
+    u32 flag = Moji_call_index | 0x500;
     u16 depth = slot->hC0++;
     /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
-    *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
+    *PS1_P(s32, PS1_A(slot->stack2) + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
+    func_8001DA8C(flag);
+    {
+        s32 *position = &slot->w6C;
+        const s32 *entry = &D_8008CBA4[Moji_call_index];
+        *position = *entry;
+    }
     return 1;
 }
```

### selected33-entry

Test the post-call table transfer at 0xf490 with an unsigned native array index.

Full unit 4 / 170 / 116 of 112 B.
Individual link 4 / 170 / 116 of 112 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6763,9 +6763,10 @@
  * Moji_call_index after setting its scene flag. Test: src/pc/functest/Moji_cmd_call_selected.c. */
 s32 Moji_cmd_call_selected(MojiSlot *slot) {
+    u32 flag = Moji_call_index | 0x500;
     u16 depth = slot->hC0++;
     /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
-    *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
+    *PS1_P(s32, PS1_A(slot->stack2) + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
+    func_8001DA8C(flag);
+    slot->w6C = *(D_8008CBA4 + (unsigned int)Moji_call_index);
     return 1;
 }
```

### selected33-copy

Test the post-call table transfer at 0xf490 with a fixed-size word copy.

Full unit 4 / 170 / 116 of 112 B.
Individual link 4 / 170 / 116 of 112 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6763,9 +6763,10 @@
  * Moji_call_index after setting its scene flag. Test: src/pc/functest/Moji_cmd_call_selected.c. */
 s32 Moji_cmd_call_selected(MojiSlot *slot) {
+    u32 flag = Moji_call_index | 0x500;
     u16 depth = slot->hC0++;
     /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
-    *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
+    *PS1_P(s32, PS1_A(slot->stack2) + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
+    func_8001DA8C(flag);
+    __builtin_memcpy(&slot->w6C, &D_8008CBA4[Moji_call_index], sizeof(slot->w6C));
     return 1;
 }
```

## Map_draw_queued_tiles

### queue-lwc-first

Give the GTE a memory operand for the first vector transfer to test address formation and the queue-load delay slot.

Full unit 22 / 999 / 392 of 380 B.
Individual link 18 / 979 / 392 of 380 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -962,5 +962,5 @@
         tile = w & 0xFFFF;
         v.pad = 0;
-        gte_lwc2(0, &v, 0);
+        gte_lwc2_m(0, &v, 0);
         gte_lwc2(1, &v, 4);
         gte_ld_wait();
```

### queue-lwc-both

Give the GTE a memory operand for the both vector transfer to test address formation and the queue-load delay slot.

Full unit 20 / 899 / 388 of 380 B.
Individual link 18 / 889 / 388 of 380 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -962,6 +962,6 @@
         tile = w & 0xFFFF;
         v.pad = 0;
-        gte_lwc2(0, &v, 0);
-        gte_lwc2(1, &v, 4);
+        gte_lwc2_m(0, &v, 0);
+        gte_lwc2_m(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
```

### queue-lwc-z

Give the GTE a memory operand for the z vector transfer to test address formation and the queue-load delay slot.

Full unit 20 / 799 / 392 of 380 B.
Individual link 16 / 779 / 392 of 380 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -963,5 +963,5 @@
         v.pad = 0;
         gte_lwc2(0, &v, 0);
-        gte_lwc2(1, &v, 4);
+        gte_lwc2_m(1, &v, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
```

### queue28-consume

Vary the queue cursor and termination register across the subdivided draw call to test the load delay at 0x1e74. Keep the vector pad initialized on every iteration.

Full unit 37 / 1962 / 388 of 380 B.
Individual link 36 / 1952 / 388 of 380 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -944,10 +944,9 @@
 void Map_draw_queued_tiles(void) {
     u32 n = D_8009886C[0];
-    u32 i;
     u32 *fog = MEMMAP_PTR(SCRATCHPAD(0x130));
     u32 *queue = D_800BBE50;

-    for (i = 0; i < n; i++) {
-        u32 w = queue[i];
+    while (n-- != 0) {
+        u32 w = *queue++;
         SVECTOR v;
         s32 out[3];
```

### queue28-limit

Vary the queue cursor and termination register across the subdivided draw call to test the load delay at 0x1e74. Keep the vector pad initialized on every iteration.

Full unit 37 / 1832 / 380 of 380 B.
Individual link 37 / 1827 / 380 of 380 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -944,10 +944,10 @@
 void Map_draw_queued_tiles(void) {
     u32 n = D_8009886C[0];
-    u32 i;
+    u32 *end;
     u32 *fog = MEMMAP_PTR(SCRATCHPAD(0x130));
     u32 *queue = D_800BBE50;

-    for (i = 0; i < n; i++) {
-        u32 w = queue[i];
+    for (end = queue + n; queue != end; ++queue) {
+        u32 w = *queue;
         SVECTOR v;
         s32 out[3];
```

### queue28-cursor

Vary the queue cursor and termination register across the subdivided draw call to test the load delay at 0x1e74. Keep the vector pad initialized on every iteration.

Full unit 32 / 990 / 392 of 380 B.
Individual link 29 / 825 / 392 of 380 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -949,5 +949,5 @@

     for (i = 0; i < n; i++) {
-        u32 w = queue[i];
+        u32 w = *queue++;
         SVECTOR v;
         s32 out[3];
```

### queue28-outer-vector

Vary the queue cursor and termination register across the subdivided draw call to test the load delay at 0x1e74. Keep the vector pad initialized on every iteration.

Full unit 32 / 990 / 392 of 380 B.
Individual link 29 / 825 / 392 of 380 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -945,10 +945,10 @@
     u32 n = D_8009886C[0];
     u32 i;
+    SVECTOR v;
     u32 *fog = MEMMAP_PTR(SCRATCHPAD(0x130));
     u32 *queue = D_800BBE50;

     for (i = 0; i < n; i++) {
-        u32 w = queue[i];
-        SVECTOR v;
+        u32 w = *queue++;
         s32 out[3];
         u8 *rec;
```

## Map_wall_resolve_diagonal

### dz-numerator

Use the Z square as the first denominator contribution, changing the cross-product lifetime across the second multiply.

Full unit 17 / 100 / 724 of 724 B.
Individual link 7 / 50 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,7 +2978,6 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
+    t = (u32)dz * (u32)dx;
+    den = (u32)dz * (u32)dz + (u32)dx * (u32)dx;
     e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
     e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
```

### sum-squares

Use the Z square as the first denominator contribution, changing the cross-product lifetime across the second multiply.

Full unit 17 / 95 / 724 of 724 B.
Individual link 7 / 45 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2979,6 +2979,5 @@
     }
     t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
+    den = (u32)dz * (u32)dz + (u32)dx * (u32)dx;
     e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
     e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
```

### sqz-first

Use the Z square as the first denominator contribution, changing the cross-product lifetime across the second multiply.

Full unit 15 / 80 / 724 of 724 B.
Individual link 5 / 30 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,7 +2978,7 @@
         return 0;
     }
+    den = (u32)dz * (u32)dz;
     t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
+    den += (u32)dx * (u32)dx;
     e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
     e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
```

### axis-cross-at-join

Compute the cross product directly on each selected corner before the switch edges join.

Full unit 49 / 1141 / 744 of 724 B.
Individual link 49 / 1141 / 744 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2956,4 +2956,5 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        t = (u32)dx * (u32)dz;
         break;
     case 1:
@@ -2962,4 +2963,5 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        t = (u32)dx * (u32)dz;
         break;
     case 2:
@@ -2968,4 +2970,5 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        t = (u32)dx * (u32)dz;
         break;
     case 3:
@@ -2974,9 +2977,9 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        t = (u32)dx * (u32)dz;
         break;
     default:
         return 0;
     }
-    t = (u32)dx * (u32)dz;
     den = (u32)dx * (u32)dx;
     den += (u32)dz * (u32)dz;
```

### axis-square-at-join

Compute the square product directly on each selected corner before the switch edges join.

Full unit 37 / 1065 / 752 of 724 B.
Individual link 37 / 1065 / 752 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2956,4 +2956,5 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        den = (u32)dx * (u32)dx;
         break;
     case 1:
@@ -2962,4 +2963,5 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        den = (u32)dx * (u32)dx;
         break;
     case 2:
@@ -2968,4 +2970,5 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        den = (u32)dx * (u32)dx;
         break;
     case 3:
@@ -2974,4 +2977,5 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        den = (u32)dx * (u32)dx;
         break;
     default:
@@ -2979,5 +2983,4 @@
     }
     t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
     den += (u32)dz * (u32)dz;
     e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
```

### diagonal-f1-square

Use an admitted F1 boundary on the square product to separate the independent multiplies.

Full unit 28 / 165 / 724 of 724 B.
Individual link 18 / 115 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2979,5 +2979,5 @@
     }
     t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
+    do { den = (u32)dx * (u32)dx; } while (0);
     den += (u32)dz * (u32)dz;
     e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
```

### diagonal-f1-cross

Use an admitted F1 boundary on the cross product to separate the independent multiplies.

Full unit 42 / 436 / 724 of 724 B.
Individual link 32 / 386 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,5 +2978,5 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
+    do { t = (u32)dx * (u32)dz; } while (0);
     den = (u32)dx * (u32)dx;
     den += (u32)dz * (u32)dz;
```

### diagonal-f1-sum

Use an admitted F1 boundary on the sum product to separate the independent multiplies.

Full unit 16 / 190 / 724 of 724 B.
Individual link 6 / 140 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2980,5 +2980,5 @@
     t = (u32)dx * (u32)dz;
     den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
+    do { den += (u32)dz * (u32)dz; } while (0);
     e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
     e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
```

### diagonal-square-dx-after

Shorten the live range of the corner delta by assigning the squared value or the projection numerator to its own local.

Full unit 24 / 430 / 720 of 724 B.
Individual link 24 / 430 / 720 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2979,8 +2979,9 @@
     }
     t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
+    px = dx;
+    dx = (u32)dx * (u32)dx;
+    den = (u32)dx + (u32)dz * (u32)dz;
     e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    e[2] = PS1_DIV((s32)((u32)t * (u32)px), den);
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diagonal-numerator-first

Shorten the live range of the corner delta by assigning the squared value or the projection numerator to its own local.

Full unit 30 / 365 / 720 of 724 B.
Individual link 30 / 365 / 720 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2979,8 +2979,9 @@
     }
     t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    px = (u32)t * (u32)dx;
+    pz = (u32)t * (u32)dz;
+    den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+    e[0] = PS1_DIV(pz, den);
+    e[2] = PS1_DIV(px, den);
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diagonal-arms-cross

Compute the common product at the branch definition of the deltas, before the merged square and division sequence.

Full unit 49 / 1141 / 744 of 724 B.
Individual link 49 / 1141 / 744 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2956,4 +2956,5 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        t = (u32)dx * (u32)dz;
         break;
     case 1:
@@ -2962,4 +2963,5 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        t = (u32)dx * (u32)dz;
         break;
     case 2:
@@ -2968,4 +2970,5 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        t = (u32)dx * (u32)dz;
         break;
     case 3:
@@ -2974,9 +2977,9 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        t = (u32)dx * (u32)dz;
         break;
     default:
         return 0;
     }
-    t = (u32)dx * (u32)dz;
     den = (u32)dx * (u32)dx;
     den += (u32)dz * (u32)dz;
```

### diagonal-arms-axis

Compute the common product at the branch definition of the deltas, before the merged square and division sequence.

Full unit 50 / 1241 / 748 of 724 B.
Individual link 50 / 1241 / 748 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2956,4 +2956,6 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        t = (u32)dx * (u32)dz;
+        px = dx;
         break;
     case 1:
@@ -2962,4 +2964,6 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        t = (u32)dx * (u32)dz;
+        px = dx;
         break;
     case 2:
@@ -2968,4 +2972,6 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        t = (u32)dx * (u32)dz;
+        px = dx;
         break;
     case 3:
@@ -2974,10 +2980,11 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        t = (u32)dx * (u32)dz;
+        px = dx;
         break;
     default:
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
+    den = (u32)px * (u32)px;
     den += (u32)dz * (u32)dz;
     e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
```

### diagonal-arms-both

Compute the common product at the branch definition of the deltas, before the merged square and division sequence.

Full unit 41 / 1006 / 748 of 724 B.
Individual link 41 / 1006 / 748 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2956,4 +2956,6 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        t = (u32)dx * (u32)dz;
+        den = (u32)dx * (u32)dx;
         break;
     case 1:
@@ -2962,4 +2964,6 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        t = (u32)dx * (u32)dz;
+        den = (u32)dx * (u32)dx;
         break;
     case 2:
@@ -2968,4 +2972,6 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        t = (u32)dx * (u32)dz;
+        den = (u32)dx * (u32)dx;
         break;
     case 3:
@@ -2974,10 +2980,10 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        t = (u32)dx * (u32)dz;
+        den = (u32)dx * (u32)dx;
         break;
     default:
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
     den += (u32)dz * (u32)dz;
     e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
```

### diagonal-four-cross

Compute cross in each of the four supported mode arms before the shared denominator sum; keep all products unsigned.

Full unit 49 / 1141 / 744 of 724 B.
Individual link 49 / 1141 / 744 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2956,4 +2956,5 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        t = (u32)dx * (u32)dz;
         break;
     case 1:
@@ -2962,4 +2963,5 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        t = (u32)dx * (u32)dz;
         break;
     case 2:
@@ -2968,4 +2970,5 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        t = (u32)dx * (u32)dz;
         break;
     case 3:
@@ -2974,9 +2977,9 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        t = (u32)dx * (u32)dz;
         break;
     default:
         return 0;
     }
-    t = (u32)dx * (u32)dz;
     den = (u32)dx * (u32)dx;
     den += (u32)dz * (u32)dz;
```

### diagonal-four-cross-and-square

Compute cross-and-square in each of the four supported mode arms before the shared denominator sum; keep all products unsigned.

Full unit 41 / 1006 / 748 of 724 B.
Individual link 41 / 1006 / 748 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2956,4 +2956,6 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        t = (u32)dx * (u32)dz;
+        den = (u32)dx * (u32)dx;
         break;
     case 1:
@@ -2962,4 +2964,6 @@
         pz = point->z + 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        t = (u32)dx * (u32)dz;
+        den = (u32)dx * (u32)dx;
         break;
     case 2:
@@ -2968,4 +2972,6 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        t = (u32)dx * (u32)dz;
+        den = (u32)dx * (u32)dx;
         break;
     case 3:
@@ -2974,10 +2980,10 @@
         pz = point->z - 4;
         dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        t = (u32)dx * (u32)dz;
+        den = (u32)dx * (u32)dx;
         break;
     default:
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
     den += (u32)dz * (u32)dz;
     e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
```

### diagonal-factored-second

Change the live consumers of the two independent multiplies at 0x79f8 and 0x7a08 by factoring the unsigned cubic numerators. Keep division operands signed and preserve 32-bit wrapping.

Full unit 20 / 115 / 724 of 724 B.
Individual link 10 / 65 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,11 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 xx = (u32)dx * (u32)dx;
+        t = (u32)dx * (u32)dz;
+        den = xx + (u32)dz * (u32)dz;
+        e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
+        e[2] = PS1_DIV((s32)(xx * (u32)dz), den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diagonal-factored-first

Change the live consumers of the two independent multiplies at 0x79f8 and 0x7a08 by factoring the unsigned cubic numerators. Keep division operands signed and preserve 32-bit wrapping.

Full unit 29 / 505 / 724 of 724 B.
Individual link 19 / 455 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,11 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 zz = (u32)dz * (u32)dz;
+        t = (u32)dx * (u32)dz;
+        den = (u32)dx * (u32)dx + zz;
+        e[0] = PS1_DIV((s32)(zz * (u32)dx), den);
+        e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diagonal-live-numerators

Change the live consumers of the two independent multiplies at 0x79f8 and 0x7a08 by factoring the unsigned cubic numerators. Keep division operands signed and preserve 32-bit wrapping.

Full unit 16 / 85 / 724 of 724 B.
Individual link 6 / 35 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nx = cross * (u32)dz;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        e[0] = PS1_DIV((s32)nx, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diagonal-factored-axes

Change the live consumers of the two independent multiplies at 0x79f8 and 0x7a08 by factoring the unsigned cubic numerators. Keep division operands signed and preserve 32-bit wrapping.

Full unit 24 / 510 / 708 of 724 B.
Individual link 21 / 495 / 708 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,11 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 xx = (u32)dx * (u32)dx;
+        u32 zz = (u32)dz * (u32)dz;
+        den = xx + zz;
+        e[0] = PS1_DIV((s32)(zz * (u32)dx), den);
+        e[2] = PS1_DIV((s32)(xx * (u32)dz), den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag16-signed-operands

Give the first divide its live signed numerator in the former Z-delta variable, or group and type its two numerator operands. The starting comparison differed in six lines involving Z and X-square register ownership.

Full unit 16 / 85 / 724 of 724 B.
Individual link 6 / 35 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        s32 nx = cross * (u32)dz;
+        s32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        e[0] = PS1_DIV((s32)nx, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag16-assign-operands

Give the first divide its live signed numerator in the former Z-delta variable, or group and type its two numerator operands. The starting comparison differed in six lines involving Z and X-square register ownership.

Full unit 15 / 85 / 724 of 724 B.
Individual link 5 / 35 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,14 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+
+
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)(cross * (u32)dz);
+        dx = (s32)(cross * (u32)dx);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV(dx, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag16-use-axis-pair

Give the first divide its live signed numerator in the former Z-delta variable, or group and type its two numerator operands. The starting comparison differed in six lines involving Z and X-square register ownership.

Full unit 45 / 446 / 732 of 724 B.
Individual link 42 / 431 / 732 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,13 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        struct { u32 x, z; } numerator;
+        numerator.x = cross * (u32)dz;
+        numerator.z = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        e[0] = PS1_DIV((s32)numerator.x, den);
+        e[2] = PS1_DIV((s32)numerator.z, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag16-delay-z

Give the first divide its live signed numerator in the former Z-delta variable, or group and type its two numerator operands. The starting comparison differed in six lines involving Z and X-square register ownership.

Full unit 11 / 60 / 724 of 724 B.
Individual link 1 / 10 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)(cross * (u32)dz);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag16-reuse-den

Give the first divide its live signed numerator in the former Z-delta variable, or group and type its two numerator operands. The starting comparison differed in six lines involving Z and X-square register ownership.

Full unit 16 / 85 / 724 of 724 B.
Individual link 6 / 35 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,13 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 xx = (u32)dx * (u32)dx;
+        u32 nx = cross * (u32)dz;
+        u32 nz = cross * (u32)dx;
+        den = xx + (u32)dz * (u32)dz;
+        e[0] = PS1_DIV((s32)nx, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag17-cross

Reverse source operands for the commutative numerator products to target the sole mult operand reversal at 0x7a28.

Full unit 12 / 70 / 724 of 724 B.
Individual link 2 / 20 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dz * (u32)dx;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)(cross * (u32)dz);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag17-x

Reverse source operands for the commutative numerator products to target the sole mult operand reversal at 0x7a28.

Full unit 12 / 70 / 724 of 724 B.
Individual link 2 / 20 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = (u32)dx * cross;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)(cross * (u32)dz);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag17-z

Reverse source operands for the commutative numerator products to target the sole mult operand reversal at 0x7a28.

Full unit 11 / 60 / 724 of 724 B.
Individual link 1 / 10 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)((u32)dz * cross);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag17-both

Reverse source operands for the commutative numerator products to target the sole mult operand reversal at 0x7a28.

Full unit 12 / 70 / 724 of 724 B.
Individual link 2 / 20 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = (u32)dx * cross;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)((u32)dz * cross);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag18-cross-product

Use the cross-product accumulator, a local numerator, or an unsigned Z delta as the dividend, to change which multiply operand cc1 ties to the destination at 0x7a28.

Full unit 50 / 760 / 724 of 724 B.
Individual link 40 / 710 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        cross = cross * (u32)dz;
+        e[0] = PS1_DIV((s32)cross, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag18-scoped-dividend

Use the cross-product accumulator, a local numerator, or an unsigned Z delta as the dividend, to change which multiply operand cc1 ties to the destination at 0x7a28.

Full unit 16 / 85 / 724 of 724 B.
Individual link 6 / 35 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,14 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        {
+            u32 numerator = cross * (u32)dz;
+            e[0] = PS1_DIV((s32)numerator, den);
+        }
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag18-direct-dividend

Use the cross-product accumulator, a local numerator, or an unsigned Z delta as the dividend, to change which multiply operand cc1 ties to the destination at 0x7a28.

Full unit 16 / 85 / 724 of 724 B.
Individual link 6 / 35 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+
+        e[0] = PS1_DIV((s32)(cross * (u32)dz), den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag18-cross-assign

Use the cross-product accumulator, a local numerator, or an unsigned Z delta as the dividend, to change which multiply operand cc1 ties to the destination at 0x7a28.

Full unit 50 / 760 / 724 of 724 B.
Individual link 40 / 710 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        cross *= (u32)dz;
+        e[0] = PS1_DIV((s32)cross, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag18-compound-delta

Use the cross-product accumulator, a local numerator, or an unsigned Z delta as the dividend, to change which multiply operand cc1 ties to the destination at 0x7a28.

Full unit 16 / 90 / 724 of 724 B.
Individual link 6 / 40 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,13 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 z = (u32)dz;
+        u32 cross = (u32)dx * z;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + z * z;
+        z *= cross;
+        e[0] = PS1_DIV((s32)z, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag18-old-accumulator

Use the cross-product accumulator, a local numerator, or an unsigned Z delta as the dividend, to change which multiply operand cc1 ties to the destination at 0x7a28.

Full unit 16 / 85 / 724 of 724 B.
Individual link 6 / 35 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        t = (s32)(cross * (u32)dz);
+        e[0] = PS1_DIV(t, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag32-square-first

Capture the Z square before the cross term so both later uses of dz share its incoming value until the final multiply.

Full unit 17 / 100 / 724 of 724 B.
Individual link 7 / 50 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,13 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 zz = (u32)dz * (u32)dz;
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + zz;
+        dz = (s32)(cross * (u32)dz);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag32-wide-z

Form the final signed product at full precision before truncating it to the low word. Both 32-bit signed factors fit in the 64-bit product.

Full unit 11 / 60 / 724 of 724 B.
Individual link 1 / 10 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)((long long)(s32)cross * dz);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag32-wide-x

Widen the other numerator before truncation, to separate its input lifetime from the following Z numerator.

Full unit 11 / 60 / 724 of 724 B.
Individual link 1 / 10 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = (long long)(s32)cross * dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)(cross * (u32)dz);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag32-wide-both

Form both signed cubic products in widened arithmetic then retain their low words for signed division.

Full unit 11 / 60 / 724 of 724 B.
Individual link 1 / 10 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = (long long)(s32)cross * dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)((long long)(s32)cross * dz);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

### diag32-multiply-cross

Consume the no-longer-needed cross term for the first dividend following formation of the denominator.

Full unit 50 / 760 / 724 of 724 B.
Individual link 40 / 710 / 724 of 724 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2978,9 +2978,12 @@
         return 0;
     }
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        cross *= (u32)dz;
+        e[0] = PS1_DIV((s32)cross, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
     if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
         e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
```

## Model_split_quad

### split-uv-loads

Reverse the independent U/V loads at the first edge to align the two byte live ranges.

Full unit 15 / 200 / 1340 of 1344 B.
Individual link 15 / 200 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1947,6 +1947,6 @@
     u0 = *(u8 *)SPAD(0x188);
     v0 = *(u8 *)SPAD(0x189);
+    v1 = *(u8 *)SPAD(0x18B);
     u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
     u2 = *(u8 *)SPAD(0x18C);
     u3 = *(u8 *)SPAD(0x18E);
```

### split-uv-paired

Reverse the independent U/V paired at the first edge to align the two byte live ranges.

Full unit 44 / 925 / 1340 of 1344 B.
Individual link 44 / 925 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1947,10 +1947,10 @@
     u0 = *(u8 *)SPAD(0x188);
     v0 = *(u8 *)SPAD(0x189);
+    v1 = *(u8 *)SPAD(0x18B);
     u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
     u2 = *(u8 *)SPAD(0x18C);
     u3 = *(u8 *)SPAD(0x18E);
+    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
     *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
     *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
     *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
```

### split-uv-stores

Reverse the independent U/V stores at the first edge to align the two byte live ranges.

Full unit 44 / 925 / 1340 of 1344 B.
Individual link 44 / 925 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1951,6 +1951,6 @@
     u2 = *(u8 *)SPAD(0x18C);
     u3 = *(u8 *)SPAD(0x18E);
+    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
     *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
     *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
     *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
```

### quad-stored-edge

Keep the midpoint alive in the coordinate variable or read its already stored byte for the final centre, changing the endpoint live ranges.

Full unit 15 / 200 / 1340 of 1344 B.
Individual link 15 / 200 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1961,6 +1961,6 @@
     *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
     *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    *(u8 *)SPAD(0x194) = (*(u8 *)SPAD(0x190) + *(u8 *)SPAD(0x198)) >> 1;
+    *(u8 *)SPAD(0x195) = (*(u8 *)SPAD(0x193) + *(u8 *)SPAD(0x197)) >> 1;
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### quad-triangle-cursor

Represent the allocated triangle as a packet pointer first and derive its saved PS1 address when linking.

Full unit 15 / 200 / 1340 of 1344 B.
Individual link 15 / 200 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1999,8 +1999,7 @@
         gte_swc2(24, &mac0, 0);
         if (mac0 > 0) {
-            prim = *(u32 *)SPAD(0x70);
-            last = prim;
+            p = PS1_P(u32, *(u32 *)SPAD(0x70));
+            last = PS1_A(p);
             *(u32 *)SPAD(0x70) = last + 0x20;
-            p = PS1_P(u32, last);
             catPrimLen(p, PS1_P(u32, *(u32 *)SPAD(0x70)), 7);
             p[2] = w->sxy[i0];
```

### quad-consume-v

Keep the midpoint alive in the coordinate variable or read its already stored byte for the final centre, changing the endpoint live ranges.

Full unit 54 / 2070 / 1340 of 1344 B.
Individual link 54 / 2070 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1957,10 +1957,12 @@
     v2 = *(u8 *)SPAD(0x18D);
     v3 = *(u8 *)SPAD(0x18F);
-    *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
-    *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
+    v0 = (v0 + v2) >> 1;
+    *(u8 *)SPAD(0x193) = v0;
+    v1 = (v1 + v3) >> 1;
+    *(u8 *)SPAD(0x197) = v1;
     *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
     *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
     *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    *(u8 *)SPAD(0x195) = (v0 + v1) >> 1;
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### quad-retain-u

Keep the midpoint alive in the coordinate variable or read its already stored byte for the final centre, changing the endpoint live ranges.

Full unit 40 / 1255 / 1344 of 1344 B.
Individual link 40 / 1255 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1945,5 +1945,5 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
+    ax = u0 = *(u8 *)SPAD(0x188);
     v0 = *(u8 *)SPAD(0x189);
     u1 = *(u8 *)SPAD(0x18A);
@@ -1951,7 +1951,8 @@
     u2 = *(u8 *)SPAD(0x18C);
     u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
+    u0 = (u0 + u1) >> 1;
+    *(u8 *)SPAD(0x190) = u0;
     *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+    *(u8 *)SPAD(0x192) = (ax + u2) >> 1;
     *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
     v2 = *(u8 *)SPAD(0x18D);
@@ -1961,5 +1962,5 @@
     *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
     *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+    *(u8 *)SPAD(0x194) = (u0 + ((u2 + u3) >> 1)) >> 1;
     *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
     gte_swc2(12, SPAD(0x178), 0);
```

### Model_split_quad-finish-u

Finish the u interpolation chain before starting the orthogonal axis. The coordinate source bytes and subdivision output bytes occupy distinct offsets.

Full unit 54 / 3085 / 1340 of 1344 B.
Individual link 54 / 3085 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1946,20 +1946,20 @@
     gte_rtpt();
     u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
     u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
     u2 = *(u8 *)SPAD(0x18C);
     u3 = *(u8 *)SPAD(0x18E);
     *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
     *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
     *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
+    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
+    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+    v0 = *(u8 *)SPAD(0x189);
+    v1 = *(u8 *)SPAD(0x18B);
+    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
     v2 = *(u8 *)SPAD(0x18D);
     v3 = *(u8 *)SPAD(0x18F);
     *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
     *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
-    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
     *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
     *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
     gte_swc2(12, SPAD(0x178), 0);
```

### Model_split_quad-edge-pair-u8

Give the two opposite-edge UV averages independent u8 lifetimes before storing the output and using the V average for the center.

Full unit 53 / 2055 / 1340 of 1344 B.
Individual link 53 / 2055 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1945,22 +1945,27 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
-    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
-    v2 = *(u8 *)SPAD(0x18D);
-    v3 = *(u8 *)SPAD(0x18F);
-    *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
-    *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
-    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
-    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    {
+        u8 u1mid, v1mid;
+        u0 = *(u8 *)SPAD(0x188);
+        v0 = *(u8 *)SPAD(0x189);
+        u1 = *(u8 *)SPAD(0x18A);
+        v1 = *(u8 *)SPAD(0x18B);
+        u2 = *(u8 *)SPAD(0x18C);
+        u3 = *(u8 *)SPAD(0x18E);
+        *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
+        *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
+        *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+        u1mid = (u1 + u3) >> 1;
+        *(u8 *)SPAD(0x196) = u1mid;
+        v2 = *(u8 *)SPAD(0x18D);
+        v3 = *(u8 *)SPAD(0x18F);
+        *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
+        v1mid = (v1 + v3) >> 1;
+        *(u8 *)SPAD(0x197) = v1mid;
+        *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
+        *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
+        *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+        *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + v1mid) >> 1;
+    }
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### Model_split_quad-finish-v

Finish the v interpolation chain before starting the orthogonal axis. The coordinate source bytes and subdivision output bytes occupy distinct offsets.

Full unit 51 / 1970 / 1340 of 1344 B.
Individual link 51 / 1970 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1945,22 +1945,22 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
     v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
     v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
     *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
-    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
     v2 = *(u8 *)SPAD(0x18D);
     v3 = *(u8 *)SPAD(0x18F);
     *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
     *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
+    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
+    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    u0 = *(u8 *)SPAD(0x188);
+    u1 = *(u8 *)SPAD(0x18A);
+    u2 = *(u8 *)SPAD(0x18C);
+    u3 = *(u8 *)SPAD(0x18E);
+    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
+    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
     *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
-    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
     *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### Model_split_quad-packet-first

Keep the allocated packet origin distinct from the advanced unsigned cursor on the positive clip-area path. Test the packet-first expression for the missing move.

Full unit 20 / 325 / 1344 of 1344 B.
Individual link 20 / 325 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2000,7 +2000,7 @@
         if (mac0 > 0) {
             prim = *(u32 *)SPAD(0x70);
-            last = prim;
-            *(u32 *)SPAD(0x70) = last + 0x20;
-            p = PS1_P(u32, last);
+            p = PS1_P(u32, prim);
+            *(u32 *)SPAD(0x70) = prim + 0x20;
+            last = PS1_A(p);
             catPrimLen(p, PS1_P(u32, *(u32 *)SPAD(0x70)), 7);
             p[2] = w->sxy[i0];
```

### Model_split_quad-edge-pair-s32

Give the two opposite-edge UV averages independent s32 lifetimes before storing the output and using the V average for the center.

Full unit 15 / 200 / 1340 of 1344 B.
Individual link 15 / 200 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1945,22 +1945,27 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
-    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
-    v2 = *(u8 *)SPAD(0x18D);
-    v3 = *(u8 *)SPAD(0x18F);
-    *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
-    *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
-    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
-    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    {
+        s32 u1mid, v1mid;
+        u0 = *(u8 *)SPAD(0x188);
+        v0 = *(u8 *)SPAD(0x189);
+        u1 = *(u8 *)SPAD(0x18A);
+        v1 = *(u8 *)SPAD(0x18B);
+        u2 = *(u8 *)SPAD(0x18C);
+        u3 = *(u8 *)SPAD(0x18E);
+        *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
+        *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
+        *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+        u1mid = (u1 + u3) >> 1;
+        *(u8 *)SPAD(0x196) = u1mid;
+        v2 = *(u8 *)SPAD(0x18D);
+        v3 = *(u8 *)SPAD(0x18F);
+        *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
+        v1mid = (v1 + v3) >> 1;
+        *(u8 *)SPAD(0x197) = v1mid;
+        *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
+        *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
+        *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+        *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + v1mid) >> 1;
+    }
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### Model_split_quad-postadvance

Keep the allocated packet origin distinct from the advanced unsigned cursor on the positive clip-area path. Test the postadvance expression for the missing move.

Full unit 20 / 325 / 1344 of 1344 B.
Individual link 20 / 325 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1999,8 +1999,7 @@
         gte_swc2(24, &mac0, 0);
         if (mac0 > 0) {
-            prim = *(u32 *)SPAD(0x70);
+            prim = (*(u32 *)SPAD(0x70) += 0x20) - 0x20;
+            p = PS1_P(u32, prim);
             last = prim;
-            *(u32 *)SPAD(0x70) = last + 0x20;
-            p = PS1_P(u32, last);
             catPrimLen(p, PS1_P(u32, *(u32 *)SPAD(0x70)), 7);
             p[2] = w->sxy[i0];
```

### Model_split_quad-uv31-reuse

Test the exchanged U1 and V1 registers at the opening edge loads by reading V1 first or reusing the input coordinates after their last use for the opposite-edge midpoints.

Full unit 47 / 1830 / 1340 of 1344 B.
Individual link 47 / 1830 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1945,22 +1945,28 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
-    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
-    v2 = *(u8 *)SPAD(0x18D);
-    v3 = *(u8 *)SPAD(0x18F);
-    *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
-    *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
-    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
-    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    {
+        s32 top_u;
+        u0 = *(u8 *)SPAD(0x188);
+        v0 = *(u8 *)SPAD(0x189);
+        u1 = *(u8 *)SPAD(0x18A);
+        v1 = *(u8 *)SPAD(0x18B);
+        u2 = *(u8 *)SPAD(0x18C);
+        u3 = *(u8 *)SPAD(0x18E);
+        top_u = (u0 + u1) >> 1;
+        *(u8 *)SPAD(0x190) = top_u;
+        *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
+        *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+        u1 = (u1 + u3) >> 1;
+        *(u8 *)SPAD(0x196) = u1;
+        v2 = *(u8 *)SPAD(0x18D);
+        v3 = *(u8 *)SPAD(0x18F);
+        *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
+        v1 = (v1 + v3) >> 1;
+        *(u8 *)SPAD(0x197) = v1;
+        *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
+        *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
+        *(u8 *)SPAD(0x194) = (top_u + ((u2 + u3) >> 1)) >> 1;
+        *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + v1) >> 1;
+    }
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### Model_split_quad-uv31-v-first

Test the exchanged U1 and V1 registers at the opening edge loads by reading V1 first or reusing the input coordinates after their last use for the opposite-edge midpoints.

Full unit 15 / 200 / 1340 of 1344 B.
Individual link 15 / 200 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1945,22 +1945,27 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
-    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
-    v2 = *(u8 *)SPAD(0x18D);
-    v3 = *(u8 *)SPAD(0x18F);
-    *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
-    *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
-    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
-    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    {
+        s32 u1mid, v1mid;
+        u0 = *(u8 *)SPAD(0x188);
+        v0 = *(u8 *)SPAD(0x189);
+        v1 = *(u8 *)SPAD(0x18B);
+        u1 = *(u8 *)SPAD(0x18A);
+        u2 = *(u8 *)SPAD(0x18C);
+        u3 = *(u8 *)SPAD(0x18E);
+        *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
+        *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
+        *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+        u1mid = (u1 + u3) >> 1;
+        *(u8 *)SPAD(0x196) = u1mid;
+        v2 = *(u8 *)SPAD(0x18D);
+        v3 = *(u8 *)SPAD(0x18F);
+        *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
+        v1mid = (v1 + v3) >> 1;
+        *(u8 *)SPAD(0x197) = v1mid;
+        *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
+        *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
+        *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+        *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + v1mid) >> 1;
+    }
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### Model_split_quad-uv31-v-first-reuse

Test the exchanged U1 and V1 registers at the opening edge loads by reading V1 first or reusing the input coordinates after their last use for the opposite-edge midpoints.

Full unit 47 / 1825 / 1340 of 1344 B.
Individual link 47 / 1825 / 1340 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1945,22 +1945,28 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
-    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
-    v2 = *(u8 *)SPAD(0x18D);
-    v3 = *(u8 *)SPAD(0x18F);
-    *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
-    *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
-    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
-    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    {
+        s32 top_u;
+        u0 = *(u8 *)SPAD(0x188);
+        v0 = *(u8 *)SPAD(0x189);
+        v1 = *(u8 *)SPAD(0x18B);
+        u1 = *(u8 *)SPAD(0x18A);
+        u2 = *(u8 *)SPAD(0x18C);
+        u3 = *(u8 *)SPAD(0x18E);
+        top_u = (u0 + u1) >> 1;
+        *(u8 *)SPAD(0x190) = top_u;
+        *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
+        *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+        u1 = (u1 + u3) >> 1;
+        *(u8 *)SPAD(0x196) = u1;
+        v2 = *(u8 *)SPAD(0x18D);
+        v3 = *(u8 *)SPAD(0x18F);
+        *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
+        v1 = (v1 + v3) >> 1;
+        *(u8 *)SPAD(0x197) = v1;
+        *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
+        *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
+        *(u8 *)SPAD(0x194) = (top_u + ((u2 + u3) >> 1)) >> 1;
+        *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + v1) >> 1;
+    }
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

## Moji_draw_window_background

### background-slot-mode

Bind the translated ordering-table slot for the mode draw-mode packet across both tag accesses.

Full unit 22 / 1215 / 1952 of 1964 B.
Individual link 18 / 1055 / 1952 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8264,6 +8264,10 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    {
+        u32 *ot;
+        db_addr = D_80098934;
+        ot = MOJI_LAYER_WORD(db_addr, r->layer);
+        addPrim(ot, mode);
+    }
 }
 #undef MOJI_LAYER_WORD
```

### background-slot-opaque

Bind the translated ordering-table slot for the opaque draw-mode packet across both tag accesses.

Full unit 25 / 1185 / 1956 of 1964 B.
Individual link 21 / 1025 / 1956 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8248,6 +8248,10 @@
     *prim_ptr = at + 0xC;
     SetDrawMode(opaque, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), opaque);
+    {
+        u32 *ot;
+        db_addr = D_80098934;
+        ot = MOJI_LAYER_WORD(db_addr, r->layer);
+        addPrim(ot, opaque);
+    }
     }
     PS1_P(POLY_F4, r->prim[1])->x0 = r->x + r->quad[0];
```

### background-link-length

Expose the first tag or layer read after SetDrawMode and form each signed layer address in PS1 space. Preserve the second layer read after setting the packet tag.

Full unit 17 / 870 / 1964 of 1964 B.
Individual link 11 / 835 / 1964 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8248,6 +8248,10 @@
     *prim_ptr = at + 0xC;
     SetDrawMode(opaque, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), opaque);
+    {
+        u32 length_bits = (u32)getlen(opaque) << PSX_TAG_LEN_SHIFT;
+        db_addr = D_80098934;
+        PSX_TAG_WORD(opaque) = length_bits | getaddr(MOJI_LAYER_WORD(db_addr, r->layer));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(opaque));
+    }
     }
     PS1_P(POLY_F4, r->prim[1])->x0 = r->x + r->quad[0];
@@ -8264,6 +8268,10 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    {
+        u32 length_bits = (u32)getlen(mode) << PSX_TAG_LEN_SHIFT;
+        db_addr = D_80098934;
+        PSX_TAG_WORD(mode) = length_bits | getaddr(MOJI_LAYER_WORD(db_addr, r->layer));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(mode));
+    }
 }
 #undef MOJI_LAYER_WORD
```

### background-link-word

Expose the first tag or layer read after SetDrawMode and form each signed layer address in PS1 space. Preserve the second layer read after setting the packet tag.

Full unit 15 / 330 / 1964 of 1964 B.
Individual link 9 / 295 / 1964 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8248,6 +8248,10 @@
     *prim_ptr = at + 0xC;
     SetDrawMode(opaque, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), opaque);
+    {
+        u32 length_bits = PSX_TAG_WORD(opaque) & ~PSX_TAG_ADDR_MASK;
+        db_addr = D_80098934;
+        PSX_TAG_WORD(opaque) = length_bits | getaddr(MOJI_LAYER_WORD(db_addr, r->layer));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(opaque));
+    }
     }
     PS1_P(POLY_F4, r->prim[1])->x0 = r->x + r->quad[0];
@@ -8264,6 +8268,10 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    {
+        u32 length_bits = PSX_TAG_WORD(mode) & ~PSX_TAG_ADDR_MASK;
+        db_addr = D_80098934;
+        PSX_TAG_WORD(mode) = length_bits | getaddr(MOJI_LAYER_WORD(db_addr, r->layer));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(mode));
+    }
 }
 #undef MOJI_LAYER_WORD
```

### background-link-index

Expose the first tag or layer read after SetDrawMode and form each signed layer address in PS1 space. Preserve the second layer read after setting the packet tag.

Full unit 16 / 510 / 1964 of 1964 B.
Individual link 11 / 485 / 1964 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8248,6 +8248,10 @@
     *prim_ptr = at + 0xC;
     SetDrawMode(opaque, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), opaque);
+    {
+        s32 byte_offset = r->layer * 4;
+        db_addr = D_80098934;
+        setaddr(opaque, getaddr(PS1_P(u32, db_addr + byte_offset + 0x70)));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(opaque));
+    }
     }
     PS1_P(POLY_F4, r->prim[1])->x0 = r->x + r->quad[0];
@@ -8264,6 +8268,10 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    {
+        s32 byte_offset = r->layer * 4;
+        db_addr = D_80098934;
+        setaddr(mode, getaddr(PS1_P(u32, db_addr + byte_offset + 0x70)));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(mode));
+    }
 }
 #undef MOJI_LAYER_WORD
```

### background-tag-layer

Order the first packet-word and signed-layer reads after each SetDrawMode before loading the display buffer; retain the second layer fetch.

Full unit 17 / 680 / 1972 of 1964 B.
Individual link 11 / 640 / 1972 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8248,6 +8248,11 @@
     *prim_ptr = at + 0xC;
     SetDrawMode(opaque, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), opaque);
+    {
+        u32 length_bits = (*(volatile u32 *)&PSX_TAG_WORD(opaque)) & ~PSX_TAG_ADDR_MASK;
+        s32 layer = *(volatile s8 *)&r->layer;
+        db_addr = D_80098934;
+        PSX_TAG_WORD(opaque) = length_bits | getaddr(MOJI_LAYER_WORD(db_addr, layer));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(opaque));
+    }
     }
     PS1_P(POLY_F4, r->prim[1])->x0 = r->x + r->quad[0];
@@ -8264,6 +8269,11 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    {
+        u32 length_bits = (*(volatile u32 *)&PSX_TAG_WORD(mode)) & ~PSX_TAG_ADDR_MASK;
+        s32 layer = *(volatile s8 *)&r->layer;
+        db_addr = D_80098934;
+        PSX_TAG_WORD(mode) = length_bits | getaddr(MOJI_LAYER_WORD(db_addr, layer));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(mode));
+    }
 }
 #undef MOJI_LAYER_WORD
```

### background-tag-first

Order the first packet-word and signed-layer reads after each SetDrawMode before loading the display buffer; retain the second layer fetch.

Full unit 15 / 330 / 1964 of 1964 B.
Individual link 9 / 295 / 1964 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8248,6 +8248,10 @@
     *prim_ptr = at + 0xC;
     SetDrawMode(opaque, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), opaque);
+    {
+        u32 length_bits = (*(volatile u32 *)&PSX_TAG_WORD(opaque)) & ~PSX_TAG_ADDR_MASK;
+        db_addr = D_80098934;
+        PSX_TAG_WORD(opaque) = length_bits | getaddr(MOJI_LAYER_WORD(db_addr, r->layer));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(opaque));
+    }
     }
     PS1_P(POLY_F4, r->prim[1])->x0 = r->x + r->quad[0];
@@ -8264,6 +8268,10 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    {
+        u32 length_bits = (*(volatile u32 *)&PSX_TAG_WORD(mode)) & ~PSX_TAG_ADDR_MASK;
+        db_addr = D_80098934;
+        PSX_TAG_WORD(mode) = length_bits | getaddr(MOJI_LAYER_WORD(db_addr, r->layer));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(mode));
+    }
 }
 #undef MOJI_LAYER_WORD
```

### background-tag-layer-buffer

Order the first packet-word and signed-layer reads after each SetDrawMode before loading the display buffer; retain the second layer fetch.

Full unit 17 / 680 / 1972 of 1964 B.
Individual link 11 / 640 / 1972 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8248,6 +8248,11 @@
     *prim_ptr = at + 0xC;
     SetDrawMode(opaque, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), opaque);
+    {
+        u32 length_bits = (*(volatile u32 *)&PSX_TAG_WORD(opaque)) & ~PSX_TAG_ADDR_MASK;
+        s32 layer = *(volatile s8 *)&r->layer;
+        db_addr = *(volatile u32 *)&D_80098934;
+        PSX_TAG_WORD(opaque) = length_bits | getaddr(MOJI_LAYER_WORD(db_addr, layer));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(opaque));
+    }
     }
     PS1_P(POLY_F4, r->prim[1])->x0 = r->x + r->quad[0];
@@ -8264,6 +8269,11 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    {
+        u32 length_bits = (*(volatile u32 *)&PSX_TAG_WORD(mode)) & ~PSX_TAG_ADDR_MASK;
+        s32 layer = *(volatile s8 *)&r->layer;
+        db_addr = *(volatile u32 *)&D_80098934;
+        PSX_TAG_WORD(mode) = length_bits | getaddr(MOJI_LAYER_WORD(db_addr, layer));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(mode));
+    }
 }
 #undef MOJI_LAYER_WORD
```

### background-tag-scope

Order the first packet-word and signed-layer reads after each SetDrawMode before loading the display buffer; retain the second layer fetch.

Full unit 15 / 655 / 1972 of 1964 B.
Individual link 7 / 615 / 1972 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8248,6 +8248,12 @@
     *prim_ptr = at + 0xC;
     SetDrawMode(opaque, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), opaque);
+    {
+        u32 length_bits = (*(volatile u32 *)&PSX_TAG_WORD(opaque)) & ~PSX_TAG_ADDR_MASK;
+        s32 layer = *(volatile s8 *)&r->layer;
+        u32 draw_buffer = D_80098934;
+        db_addr = draw_buffer;
+        PSX_TAG_WORD(opaque) = length_bits | getaddr(MOJI_LAYER_WORD(db_addr, layer));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(opaque));
+    }
     }
     PS1_P(POLY_F4, r->prim[1])->x0 = r->x + r->quad[0];
@@ -8264,6 +8270,12 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    {
+        u32 length_bits = (*(volatile u32 *)&PSX_TAG_WORD(mode)) & ~PSX_TAG_ADDR_MASK;
+        s32 layer = *(volatile s8 *)&r->layer;
+        u32 draw_buffer = D_80098934;
+        db_addr = draw_buffer;
+        PSX_TAG_WORD(mode) = length_bits | getaddr(MOJI_LAYER_WORD(db_addr, layer));
+        setaddr(MOJI_LAYER_WORD(db_addr, r->layer), PSX_LINK(mode));
+    }
 }
 #undef MOJI_LAYER_WORD
```

### background-history-offset-last

Separate the frame, opaque and last-buffer lifetimes from the former matching source while resolving every signed layer address in PS1 integer space. offset-last

Full unit 9 / 45 / 1964 of 1964 B.
Individual link 0 / 0 / 1964 of 1964 B. Function and image both identical.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8228,10 +8228,11 @@
     PS1_P(POLY_G4, r->prim[5])->x3 = r->x + r->quad[6] + 1;
     yv = r->y + r->quad[7] + 1;
-    db_addr = D_80098934; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
+    {
+    u32 frame_base = D_80098934; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
     PS1_P(POLY_G4, r->prim[5])->y3 = yv;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[2]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[3]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[4]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[5]));
+    addPrim(PS1_P(u32, (frame_base + (u32)((s32)r->layer * 4)) + 0x70u), PS1_P(POLY_G4, r->prim[2]));
+    addPrim(PS1_P(u32, (frame_base + (u32)((s32)r->layer * 4)) + 0x70u), PS1_P(POLY_G4, r->prim[3]));
+    addPrim(PS1_P(u32, (frame_base + (u32)((s32)r->layer * 4)) + 0x70u), PS1_P(POLY_G4, r->prim[4]));
+    addPrim(PS1_P(u32, (frame_base + (u32)((s32)r->layer * 4)) + 0x70u), PS1_P(POLY_G4, r->prim[5]));
     PS1_P(POLY_F4, r->prim[0])->x0 = r->x + r->quad[0];
     PS1_P(POLY_F4, r->prim[0])->y0 = r->y + r->quad[1];
@@ -8242,5 +8243,6 @@
     PS1_P(POLY_F4, r->prim[0])->x3 = r->x + r->quad[6];
     PS1_P(POLY_F4, r->prim[0])->y3 = r->y + r->quad[7];
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_F4, r->prim[0]));
+    addPrim(PS1_P(u32, (frame_base + (u32)((s32)r->layer * 4)) + 0x70u), PS1_P(POLY_F4, r->prim[0]));
+    }
     {
     u32 at = *prim_ptr; /* this packet's own block: local-alloc then gives it s1, as the asm */
@@ -8249,5 +8251,5 @@
     SetDrawMode(opaque, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
     db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), opaque);
+    addPrim(PS1_P(u32, (db_addr + (u32)((s32)r->layer * 4)) + 0x70u), opaque);
     }
     PS1_P(POLY_F4, r->prim[1])->x0 = r->x + r->quad[0];
@@ -8259,11 +8261,13 @@
     PS1_P(POLY_F4, r->prim[1])->x3 = r->x + r->quad[6];
     PS1_P(POLY_F4, r->prim[1])->y3 = r->y + r->quad[7];
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_F4, r->prim[1]));
+    addPrim(PS1_P(u32, (db_addr + (u32)((s32)r->layer * 4)) + 0x70u), PS1_P(POLY_F4, r->prim[1]));
     pp = *prim_ptr;
     *prim_ptr = pp + 0xC;
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    {
+    u32 last_base = D_80098934;
+    addPrim(PS1_P(u32, (last_base + (u32)((s32)r->layer * 4)) + 0x70u), mode);
+    }
 }
 #undef MOJI_LAYER_WORD
```

### background-history-table-base

Separate the frame, opaque and last-buffer lifetimes from the former matching source while resolving every signed layer address in PS1 integer space. table-base

Full unit 46 / 1465 / 1972 of 1964 B.
Individual link 40 / 1155 / 1972 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8228,10 +8228,11 @@
     PS1_P(POLY_G4, r->prim[5])->x3 = r->x + r->quad[6] + 1;
     yv = r->y + r->quad[7] + 1;
-    db_addr = D_80098934; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
+    {
+    u32 frame_base = D_80098934 + 0x70u; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
     PS1_P(POLY_G4, r->prim[5])->y3 = yv;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[2]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[3]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[4]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[5]));
+    addPrim(PS1_P(u32, frame_base + (u32)((s32)r->layer * 4)), PS1_P(POLY_G4, r->prim[2]));
+    addPrim(PS1_P(u32, frame_base + (u32)((s32)r->layer * 4)), PS1_P(POLY_G4, r->prim[3]));
+    addPrim(PS1_P(u32, frame_base + (u32)((s32)r->layer * 4)), PS1_P(POLY_G4, r->prim[4]));
+    addPrim(PS1_P(u32, frame_base + (u32)((s32)r->layer * 4)), PS1_P(POLY_G4, r->prim[5]));
     PS1_P(POLY_F4, r->prim[0])->x0 = r->x + r->quad[0];
     PS1_P(POLY_F4, r->prim[0])->y0 = r->y + r->quad[1];
@@ -8242,5 +8243,6 @@
     PS1_P(POLY_F4, r->prim[0])->x3 = r->x + r->quad[6];
     PS1_P(POLY_F4, r->prim[0])->y3 = r->y + r->quad[7];
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_F4, r->prim[0]));
+    addPrim(PS1_P(u32, frame_base + (u32)((s32)r->layer * 4)), PS1_P(POLY_F4, r->prim[0]));
+    }
     {
     u32 at = *prim_ptr; /* this packet's own block: local-alloc then gives it s1, as the asm */
@@ -8248,6 +8250,6 @@
     *prim_ptr = at + 0xC;
     SetDrawMode(opaque, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), opaque);
+    db_addr = D_80098934 + 0x70u;
+    addPrim(PS1_P(u32, db_addr + (u32)((s32)r->layer * 4)), opaque);
     }
     PS1_P(POLY_F4, r->prim[1])->x0 = r->x + r->quad[0];
@@ -8259,11 +8261,13 @@
     PS1_P(POLY_F4, r->prim[1])->x3 = r->x + r->quad[6];
     PS1_P(POLY_F4, r->prim[1])->y3 = r->y + r->quad[7];
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_F4, r->prim[1]));
+    addPrim(PS1_P(u32, db_addr + (u32)((s32)r->layer * 4)), PS1_P(POLY_F4, r->prim[1]));
     pp = *prim_ptr;
     *prim_ptr = pp + 0xC;
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    {
+    u32 last_base = D_80098934 + 0x70u;
+    addPrim(PS1_P(u32, last_base + (u32)((s32)r->layer * 4)), mode);
+    }
 }
 #undef MOJI_LAYER_WORD
```

### background-history-scoped

Separate the frame, opaque and last-buffer lifetimes from the former matching source while resolving every signed layer address in PS1 integer space. scoped

Full unit 9 / 45 / 1964 of 1964 B.
Individual link 0 / 0 / 1964 of 1964 B. Function and image both identical.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8228,10 +8228,11 @@
     PS1_P(POLY_G4, r->prim[5])->x3 = r->x + r->quad[6] + 1;
     yv = r->y + r->quad[7] + 1;
-    db_addr = D_80098934; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
+    {
+    u32 frame_base = D_80098934; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
     PS1_P(POLY_G4, r->prim[5])->y3 = yv;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[2]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[3]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[4]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[5]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[2]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[3]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[4]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[5]));
     PS1_P(POLY_F4, r->prim[0])->x0 = r->x + r->quad[0];
     PS1_P(POLY_F4, r->prim[0])->y0 = r->y + r->quad[1];
@@ -8242,5 +8243,6 @@
     PS1_P(POLY_F4, r->prim[0])->x3 = r->x + r->quad[6];
     PS1_P(POLY_F4, r->prim[0])->y3 = r->y + r->quad[7];
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_F4, r->prim[0]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_F4, r->prim[0]));
+    }
     {
     u32 at = *prim_ptr; /* this packet's own block: local-alloc then gives it s1, as the asm */
@@ -8264,6 +8266,8 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    {
+    u32 last_base = D_80098934;
+    addPrim(MOJI_LAYER_WORD(last_base, r->layer), mode);
+    }
 }
 #undef MOJI_LAYER_WORD
```

### window-frame

Use independent draw-buffer snapshots for frame with function-local declarations and the existing signed-address helper.

Full unit 15 / 495 / 1964 of 1964 B.
Individual link 10 / 470 / 1964 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8188,4 +8188,5 @@
 void Moji_draw_window_background(MojiSlot *r) {
     DR_MODE *mode;
+    u32 frame_base;
     u32 db_addr;
     u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
@@ -8228,10 +8229,10 @@
     PS1_P(POLY_G4, r->prim[5])->x3 = r->x + r->quad[6] + 1;
     yv = r->y + r->quad[7] + 1;
-    db_addr = D_80098934; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
+    frame_base = D_80098934; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
     PS1_P(POLY_G4, r->prim[5])->y3 = yv;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[2]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[3]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[4]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[5]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[2]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[3]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[4]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[5]));
     PS1_P(POLY_F4, r->prim[0])->x0 = r->x + r->quad[0];
     PS1_P(POLY_F4, r->prim[0])->y0 = r->y + r->quad[1];
@@ -8242,5 +8243,5 @@
     PS1_P(POLY_F4, r->prim[0])->x3 = r->x + r->quad[6];
     PS1_P(POLY_F4, r->prim[0])->y3 = r->y + r->quad[7];
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_F4, r->prim[0]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_F4, r->prim[0]));
     {
     u32 at = *prim_ptr; /* this packet's own block: local-alloc then gives it s1, as the asm */
```

### window-direct-mode-frame

Use independent draw-buffer snapshots for direct-mode-frame with function-local declarations and the existing signed-address helper.

Full unit 9 / 45 / 1964 of 1964 B.
Individual link 0 / 0 / 1964 of 1964 B. Function and image both identical.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8188,4 +8188,5 @@
 void Moji_draw_window_background(MojiSlot *r) {
     DR_MODE *mode;
+    u32 frame_base;
     u32 db_addr;
     u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
@@ -8228,10 +8229,10 @@
     PS1_P(POLY_G4, r->prim[5])->x3 = r->x + r->quad[6] + 1;
     yv = r->y + r->quad[7] + 1;
-    db_addr = D_80098934; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
+    frame_base = D_80098934; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
     PS1_P(POLY_G4, r->prim[5])->y3 = yv;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[2]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[3]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[4]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[5]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[2]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[3]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[4]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[5]));
     PS1_P(POLY_F4, r->prim[0])->x0 = r->x + r->quad[0];
     PS1_P(POLY_F4, r->prim[0])->y0 = r->y + r->quad[1];
@@ -8242,5 +8243,5 @@
     PS1_P(POLY_F4, r->prim[0])->x3 = r->x + r->quad[6];
     PS1_P(POLY_F4, r->prim[0])->y3 = r->y + r->quad[7];
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_F4, r->prim[0]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_F4, r->prim[0]));
     {
     u32 at = *prim_ptr; /* this packet's own block: local-alloc then gives it s1, as the asm */
@@ -8264,6 +8265,5 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    addPrim(MOJI_LAYER_WORD(D_80098934, r->layer), mode);
 }
 #undef MOJI_LAYER_WORD
```

### window-mode

Use independent draw-buffer snapshots for mode with function-local declarations and the existing signed-address helper.

Full unit 11 / 265 / 1964 of 1964 B.
Individual link 4 / 230 / 1964 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8188,4 +8188,5 @@
 void Moji_draw_window_background(MojiSlot *r) {
     DR_MODE *mode;
+    u32 mode_base;
     u32 db_addr;
     u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
@@ -8264,6 +8265,6 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    mode_base = D_80098934;
+    addPrim(MOJI_LAYER_WORD(mode_base, r->layer), mode);
 }
 #undef MOJI_LAYER_WORD
```

### window-three

Use independent draw-buffer snapshots for three with function-local declarations and the existing signed-address helper.

Full unit 9 / 45 / 1964 of 1964 B.
Individual link 0 / 0 / 1964 of 1964 B. Function and image both identical.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8188,4 +8188,6 @@
 void Moji_draw_window_background(MojiSlot *r) {
     DR_MODE *mode;
+    u32 frame_base;
+    u32 mode_base;
     u32 db_addr;
     u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
@@ -8228,10 +8230,10 @@
     PS1_P(POLY_G4, r->prim[5])->x3 = r->x + r->quad[6] + 1;
     yv = r->y + r->quad[7] + 1;
-    db_addr = D_80098934; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
+    frame_base = D_80098934; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
     PS1_P(POLY_G4, r->prim[5])->y3 = yv;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[2]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[3]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[4]));
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[5]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[2]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[3]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[4]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[5]));
     PS1_P(POLY_F4, r->prim[0])->x0 = r->x + r->quad[0];
     PS1_P(POLY_F4, r->prim[0])->y0 = r->y + r->quad[1];
@@ -8242,5 +8244,5 @@
     PS1_P(POLY_F4, r->prim[0])->x3 = r->x + r->quad[6];
     PS1_P(POLY_F4, r->prim[0])->y3 = r->y + r->quad[7];
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_F4, r->prim[0]));
+    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_F4, r->prim[0]));
     {
     u32 at = *prim_ptr; /* this packet's own block: local-alloc then gives it s1, as the asm */
@@ -8264,6 +8266,6 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    mode_base = D_80098934;
+    addPrim(MOJI_LAYER_WORD(mode_base, r->layer), mode);
 }
 #undef MOJI_LAYER_WORD
```

### window-direct-mode

Use independent draw-buffer snapshots for direct-mode with function-local declarations and the existing signed-address helper.

Full unit 11 / 265 / 1964 of 1964 B.
Individual link 4 / 230 / 1964 of 1964 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8264,6 +8264,5 @@
     mode = PS1_P(DR_MODE, pp);
     SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
-    db_addr = D_80098934;
-    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
+    addPrim(MOJI_LAYER_WORD(D_80098934, r->layer), mode);
 }
 #undef MOJI_LAYER_WORD
```

## Model_split_quad_copy

### splitcopy-uv-stores

Reverse the independent U/V stores at the first edge to align the two byte live ranges.

Full unit 46 / 1030 / 1344 of 1344 B.
Individual link 46 / 1030 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2864,6 +2864,6 @@
     u2 = *(u8 *)SPAD(0x18C);
     u3 = *(u8 *)SPAD(0x18E);
+    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
     *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
     *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
     *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
```

### splitcopy-uv-loads

Reverse the independent U/V loads at the first edge to align the two byte live ranges.

Full unit 17 / 305 / 1344 of 1344 B.
Individual link 17 / 305 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2860,6 +2860,6 @@
     u0 = *(u8 *)SPAD(0x188);
     v0 = *(u8 *)SPAD(0x189);
+    v1 = *(u8 *)SPAD(0x18B);
     u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
     u2 = *(u8 *)SPAD(0x18C);
     u3 = *(u8 *)SPAD(0x18E);
```

### splitcopy-uv-paired

Reverse the independent U/V paired at the first edge to align the two byte live ranges.

Full unit 46 / 1030 / 1344 of 1344 B.
Individual link 46 / 1030 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2860,10 +2860,10 @@
     u0 = *(u8 *)SPAD(0x188);
     v0 = *(u8 *)SPAD(0x189);
+    v1 = *(u8 *)SPAD(0x18B);
     u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
     u2 = *(u8 *)SPAD(0x18C);
     u3 = *(u8 *)SPAD(0x18E);
+    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
     *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
     *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
     *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
```

### quadcopy-consume-v

Keep the midpoint alive in the coordinate variable or read its already stored byte for the final centre, changing the endpoint live ranges.

Full unit 56 / 2175 / 1344 of 1344 B.
Individual link 56 / 2175 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2870,10 +2870,12 @@
     v2 = *(u8 *)SPAD(0x18D);
     v3 = *(u8 *)SPAD(0x18F);
-    *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
-    *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
+    v0 = (v0 + v2) >> 1;
+    *(u8 *)SPAD(0x193) = v0;
+    v1 = (v1 + v3) >> 1;
+    *(u8 *)SPAD(0x197) = v1;
     *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
     *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
     *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    *(u8 *)SPAD(0x195) = (v0 + v1) >> 1;
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### quadcopy-triangle-cursor

Represent the allocated triangle as a packet pointer first and derive its saved PS1 address when linking.

Full unit 17 / 305 / 1344 of 1344 B.
Individual link 17 / 305 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2911,8 +2911,7 @@
         gte_swc2(24, &clip_area, 0);
         if (clip_area > 0) {
-            prim_address = *(u32 *)SPAD(0x70);
-            last_prim = prim_address;
+            prim = PS1_P(u32, *(u32 *)SPAD(0x70));
+            last_prim = PS1_A(prim);
             *(u32 *)SPAD(0x70) = last_prim + 0x20;
-            prim = PS1_P(u32, last_prim);
             catPrimLen(prim, PS1_P(u32, *(u32 *)SPAD(0x70)), 7);
             prim[2] = work->sxy[index0];
```

### quadcopy-stored-edge

Keep the midpoint alive in the coordinate variable or read its already stored byte for the final centre, changing the endpoint live ranges.

Full unit 17 / 305 / 1344 of 1344 B.
Individual link 17 / 305 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2874,6 +2874,6 @@
     *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
     *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    *(u8 *)SPAD(0x194) = (*(u8 *)SPAD(0x190) + *(u8 *)SPAD(0x198)) >> 1;
+    *(u8 *)SPAD(0x195) = (*(u8 *)SPAD(0x193) + *(u8 *)SPAD(0x197)) >> 1;
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### quadcopy-retain-u

Keep the midpoint alive in the coordinate variable or read its already stored byte for the final centre, changing the endpoint live ranges.

Full unit 42 / 1360 / 1348 of 1344 B.
Individual link 42 / 1360 / 1348 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2800,5 +2800,5 @@
     s32 corner_ax, corner_ay, corner_az, corner_bx, corner_by, corner_bz, corner_cx, corner_cy, corner_cz, corner_dx, corner_dy, corner_dz;
     s32 left_x, left_y, left_z, right_x, right_y, right_z;
-    s32 u0, v0, u1, v1, u2, v2, u3, v3;
+    s32 corner_u, u0, v0, u1, v1, u2, v2, u3, v3;
     u32 clut_fog, prim_address, last_quad, last_prim;
     u8 *indices;
@@ -2858,5 +2858,5 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
+    corner_u = u0 = *(u8 *)SPAD(0x188);
     v0 = *(u8 *)SPAD(0x189);
     u1 = *(u8 *)SPAD(0x18A);
@@ -2864,7 +2864,8 @@
     u2 = *(u8 *)SPAD(0x18C);
     u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
+    u0 = (u0 + u1) >> 1;
+    *(u8 *)SPAD(0x190) = u0;
     *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+    *(u8 *)SPAD(0x192) = (corner_u + u2) >> 1;
     *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
     v2 = *(u8 *)SPAD(0x18D);
@@ -2874,5 +2875,5 @@
     *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
     *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+    *(u8 *)SPAD(0x194) = (u0 + ((u2 + u3) >> 1)) >> 1;
     *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
     gte_swc2(12, SPAD(0x178), 0);
```

### Model_split_quad_copy-edge-pair-u8

Give the two opposite-edge UV averages independent u8 lifetimes before storing the output and using the V average for the center.

Full unit 55 / 2160 / 1344 of 1344 B.
Individual link 55 / 2160 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2858,22 +2858,27 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
-    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
-    v2 = *(u8 *)SPAD(0x18D);
-    v3 = *(u8 *)SPAD(0x18F);
-    *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
-    *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
-    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
-    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    {
+        u8 u1mid, v1mid;
+        u0 = *(u8 *)SPAD(0x188);
+        v0 = *(u8 *)SPAD(0x189);
+        u1 = *(u8 *)SPAD(0x18A);
+        v1 = *(u8 *)SPAD(0x18B);
+        u2 = *(u8 *)SPAD(0x18C);
+        u3 = *(u8 *)SPAD(0x18E);
+        *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
+        *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
+        *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+        u1mid = (u1 + u3) >> 1;
+        *(u8 *)SPAD(0x196) = u1mid;
+        v2 = *(u8 *)SPAD(0x18D);
+        v3 = *(u8 *)SPAD(0x18F);
+        *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
+        v1mid = (v1 + v3) >> 1;
+        *(u8 *)SPAD(0x197) = v1mid;
+        *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
+        *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
+        *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+        *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + v1mid) >> 1;
+    }
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### Model_split_quad_copy-packet-first

Keep the allocated packet origin distinct from the advanced unsigned cursor on the positive clip-area path. Test the packet-first expression for the missing move.

Full unit 20 / 420 / 1348 of 1344 B.
Individual link 20 / 420 / 1348 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2912,7 +2912,7 @@
         if (clip_area > 0) {
             prim_address = *(u32 *)SPAD(0x70);
-            last_prim = prim_address;
-            *(u32 *)SPAD(0x70) = last_prim + 0x20;
-            prim = PS1_P(u32, last_prim);
+            prim = PS1_P(u32, prim_address);
+            *(u32 *)SPAD(0x70) = prim_address + 0x20;
+            last_prim = PS1_A(prim);
             catPrimLen(prim, PS1_P(u32, *(u32 *)SPAD(0x70)), 7);
             prim[2] = work->sxy[index0];
```

### Model_split_quad_copy-edge-pair-s32

Give the two opposite-edge UV averages independent s32 lifetimes before storing the output and using the V average for the center.

Full unit 17 / 305 / 1344 of 1344 B.
Individual link 17 / 305 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2858,22 +2858,27 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
-    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
-    v2 = *(u8 *)SPAD(0x18D);
-    v3 = *(u8 *)SPAD(0x18F);
-    *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
-    *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
-    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
-    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    {
+        s32 u1mid, v1mid;
+        u0 = *(u8 *)SPAD(0x188);
+        v0 = *(u8 *)SPAD(0x189);
+        u1 = *(u8 *)SPAD(0x18A);
+        v1 = *(u8 *)SPAD(0x18B);
+        u2 = *(u8 *)SPAD(0x18C);
+        u3 = *(u8 *)SPAD(0x18E);
+        *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
+        *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
+        *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+        u1mid = (u1 + u3) >> 1;
+        *(u8 *)SPAD(0x196) = u1mid;
+        v2 = *(u8 *)SPAD(0x18D);
+        v3 = *(u8 *)SPAD(0x18F);
+        *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
+        v1mid = (v1 + v3) >> 1;
+        *(u8 *)SPAD(0x197) = v1mid;
+        *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
+        *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
+        *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+        *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + v1mid) >> 1;
+    }
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### Model_split_quad_copy-postadvance

Keep the allocated packet origin distinct from the advanced unsigned cursor on the positive clip-area path. Test the postadvance expression for the missing move.

Full unit 20 / 420 / 1348 of 1344 B.
Individual link 20 / 420 / 1348 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2911,8 +2911,7 @@
         gte_swc2(24, &clip_area, 0);
         if (clip_area > 0) {
-            prim_address = *(u32 *)SPAD(0x70);
+            prim_address = (*(u32 *)SPAD(0x70) += 0x20) - 0x20;
+            prim = PS1_P(u32, prim_address);
             last_prim = prim_address;
-            *(u32 *)SPAD(0x70) = last_prim + 0x20;
-            prim = PS1_P(u32, last_prim);
             catPrimLen(prim, PS1_P(u32, *(u32 *)SPAD(0x70)), 7);
             prim[2] = work->sxy[index0];
```

### Model_split_quad_copy-finish-u

Finish the u interpolation chain before starting the orthogonal axis. The coordinate source bytes and subdivision output bytes occupy distinct offsets.

Full unit 56 / 3190 / 1344 of 1344 B.
Individual link 56 / 3190 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2859,20 +2859,20 @@
     gte_rtpt();
     u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
     u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
     u2 = *(u8 *)SPAD(0x18C);
     u3 = *(u8 *)SPAD(0x18E);
     *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
     *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
     *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
+    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
+    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+    v0 = *(u8 *)SPAD(0x189);
+    v1 = *(u8 *)SPAD(0x18B);
+    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
     v2 = *(u8 *)SPAD(0x18D);
     v3 = *(u8 *)SPAD(0x18F);
     *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
     *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
-    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
     *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
     *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
     gte_swc2(12, SPAD(0x178), 0);
```

### Model_split_quad_copy-finish-v

Finish the v interpolation chain before starting the orthogonal axis. The coordinate source bytes and subdivision output bytes occupy distinct offsets.

Full unit 53 / 2075 / 1344 of 1344 B.
Individual link 53 / 2075 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2858,22 +2858,22 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
     v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
     v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
     *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
-    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
     v2 = *(u8 *)SPAD(0x18D);
     v3 = *(u8 *)SPAD(0x18F);
     *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
     *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
+    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
+    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    u0 = *(u8 *)SPAD(0x188);
+    u1 = *(u8 *)SPAD(0x18A);
+    u2 = *(u8 *)SPAD(0x18C);
+    u3 = *(u8 *)SPAD(0x18E);
+    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
+    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
     *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
-    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
     *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### Model_split_quad_copy-uv31-v-first-reuse

Test the exchanged U1 and V1 registers at the opening edge loads by reading V1 first or reusing the input coordinates after their last use for the opposite-edge midpoints.

Full unit 49 / 1930 / 1344 of 1344 B.
Individual link 49 / 1930 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2858,22 +2858,28 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
-    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
-    v2 = *(u8 *)SPAD(0x18D);
-    v3 = *(u8 *)SPAD(0x18F);
-    *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
-    *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
-    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
-    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    {
+        s32 top_u;
+        u0 = *(u8 *)SPAD(0x188);
+        v0 = *(u8 *)SPAD(0x189);
+        v1 = *(u8 *)SPAD(0x18B);
+        u1 = *(u8 *)SPAD(0x18A);
+        u2 = *(u8 *)SPAD(0x18C);
+        u3 = *(u8 *)SPAD(0x18E);
+        top_u = (u0 + u1) >> 1;
+        *(u8 *)SPAD(0x190) = top_u;
+        *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
+        *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+        u1 = (u1 + u3) >> 1;
+        *(u8 *)SPAD(0x196) = u1;
+        v2 = *(u8 *)SPAD(0x18D);
+        v3 = *(u8 *)SPAD(0x18F);
+        *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
+        v1 = (v1 + v3) >> 1;
+        *(u8 *)SPAD(0x197) = v1;
+        *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
+        *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
+        *(u8 *)SPAD(0x194) = (top_u + ((u2 + u3) >> 1)) >> 1;
+        *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + v1) >> 1;
+    }
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### Model_split_quad_copy-uv31-reuse

Test the exchanged U1 and V1 registers at the opening edge loads by reading V1 first or reusing the input coordinates after their last use for the opposite-edge midpoints.

Full unit 49 / 1935 / 1344 of 1344 B.
Individual link 49 / 1935 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2858,22 +2858,28 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
-    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
-    v2 = *(u8 *)SPAD(0x18D);
-    v3 = *(u8 *)SPAD(0x18F);
-    *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
-    *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
-    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
-    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    {
+        s32 top_u;
+        u0 = *(u8 *)SPAD(0x188);
+        v0 = *(u8 *)SPAD(0x189);
+        u1 = *(u8 *)SPAD(0x18A);
+        v1 = *(u8 *)SPAD(0x18B);
+        u2 = *(u8 *)SPAD(0x18C);
+        u3 = *(u8 *)SPAD(0x18E);
+        top_u = (u0 + u1) >> 1;
+        *(u8 *)SPAD(0x190) = top_u;
+        *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
+        *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+        u1 = (u1 + u3) >> 1;
+        *(u8 *)SPAD(0x196) = u1;
+        v2 = *(u8 *)SPAD(0x18D);
+        v3 = *(u8 *)SPAD(0x18F);
+        *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
+        v1 = (v1 + v3) >> 1;
+        *(u8 *)SPAD(0x197) = v1;
+        *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
+        *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
+        *(u8 *)SPAD(0x194) = (top_u + ((u2 + u3) >> 1)) >> 1;
+        *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + v1) >> 1;
+    }
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

### Model_split_quad_copy-uv31-v-first

Test the exchanged U1 and V1 registers at the opening edge loads by reading V1 first or reusing the input coordinates after their last use for the opposite-edge midpoints.

Full unit 17 / 305 / 1344 of 1344 B.
Individual link 17 / 305 / 1344 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2858,22 +2858,27 @@
     gte_ld_wait();
     gte_rtpt();
-    u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
-    *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
-    *(u8 *)SPAD(0x196) = (u1 + u3) >> 1;
-    v2 = *(u8 *)SPAD(0x18D);
-    v3 = *(u8 *)SPAD(0x18F);
-    *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
-    *(u8 *)SPAD(0x197) = (v1 + v3) >> 1;
-    *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
-    *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
-    *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1;
+    {
+        s32 u1mid, v1mid;
+        u0 = *(u8 *)SPAD(0x188);
+        v0 = *(u8 *)SPAD(0x189);
+        v1 = *(u8 *)SPAD(0x18B);
+        u1 = *(u8 *)SPAD(0x18A);
+        u2 = *(u8 *)SPAD(0x18C);
+        u3 = *(u8 *)SPAD(0x18E);
+        *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
+        *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
+        *(u8 *)SPAD(0x192) = (u0 + u2) >> 1;
+        u1mid = (u1 + u3) >> 1;
+        *(u8 *)SPAD(0x196) = u1mid;
+        v2 = *(u8 *)SPAD(0x18D);
+        v3 = *(u8 *)SPAD(0x18F);
+        *(u8 *)SPAD(0x193) = (v0 + v2) >> 1;
+        v1mid = (v1 + v3) >> 1;
+        *(u8 *)SPAD(0x197) = v1mid;
+        *(u8 *)SPAD(0x198) = (u2 + u3) >> 1; /* the texture bytes of DC: over the low byte of A.x */
+        *(u8 *)SPAD(0x199) = (v2 + v3) >> 1;
+        *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+        *(u8 *)SPAD(0x195) = (((v0 + v2) >> 1) + v1mid) >> 1;
+    }
     gte_swc2(12, SPAD(0x178), 0);
     gte_swc2(13, SPAD(0x180), 0);
```

## func_8005382C

### slot-mask-shift

Use the PS1 variable-shift operation on the slot argument at its final use, keeping the signed arithmetic shift and five-bit count.

Full unit 18 / 98 / 476 of 476 B.
Individual link 11 / 63 / 476 of 476 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4715,4 +4715,5 @@
     MojiSlot *record;
     s32 entry_byte;
+    u32 cd_mask;

     if ((D_80098A58 & 0x400000) || Frame_skip_scene_draw[0] != 0) {
@@ -4720,9 +4721,10 @@
     }
     record = &Moji_work[slot];
-    if (record->flags & 0x40000) {
+    cd_mask = 1u << 18;
+    if (record->flags & cd_mask) {
         Cd_enqueue_2(0, 1, 0);
     }
     if (slot != 4) {
-        if (Moji_work[4].flags & 0x40000) {
+        if (Moji_work[4].flags & cd_mask) {
             Cd_enqueue_2(0, 1, 0);
         }
@@ -4768,5 +4770,5 @@
     record->hBC = 0;
     record->draw = record->w6C;
-    D_80098A58 |= (1u << 31) | (0x08000000 >> slot);
+    D_80098A58 |= (1u << 31) | PS1_SRAV(0x08000000, slot);
     return 1;
 }
```

### slot-record-sentinel

Use identity of the selected window for the slot-four guard and keep the numeric slot solely for the final status bit.

Full unit 41 / 810 / 476 of 476 B.
Individual link 40 / 810 / 476 of 476 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4715,4 +4715,5 @@
     MojiSlot *record;
     s32 entry_byte;
+    u32 cd_mask;

     if ((D_80098A58 & 0x400000) || Frame_skip_scene_draw[0] != 0) {
@@ -4720,9 +4721,10 @@
     }
     record = &Moji_work[slot];
-    if (record->flags & 0x40000) {
+    cd_mask = 1u << 18;
+    if (record->flags & cd_mask) {
         Cd_enqueue_2(0, 1, 0);
     }
-    if (slot != 4) {
-        if (Moji_work[4].flags & 0x40000) {
+    if (record != &Moji_work[4]) {
+        if (Moji_work[4].flags & cd_mask) {
             Cd_enqueue_2(0, 1, 0);
         }
```

### entry-early-byte

Keep the masked entry across both CD calls, with original full-width parameter and identical low-byte uses.

Full unit 27 / 1063 / 468 of 476 B.
Individual link 28 / 1068 / 468 of 476 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4715,14 +4715,17 @@
     MojiSlot *record;
     s32 entry_byte;
+    u32 cd_mask;

     if ((D_80098A58 & 0x400000) || Frame_skip_scene_draw[0] != 0) {
         return 0;
     }
+    entry_byte = entry & 0xFF;
     record = &Moji_work[slot];
-    if (record->flags & 0x40000) {
+    cd_mask = 1u << 18;
+    if (record->flags & cd_mask) {
         Cd_enqueue_2(0, 1, 0);
     }
     if (slot != 4) {
-        if (Moji_work[4].flags & 0x40000) {
+        if (Moji_work[4].flags & cd_mask) {
             Cd_enqueue_2(0, 1, 0);
         }
@@ -4733,5 +4736,5 @@
     record->speed = 1;
     record->color = 0;
-    record->sC2 = (u8)entry;
+    record->sC2 = entry_byte;
     record->cnt = 0;
     record->x = 0;
@@ -4740,5 +4743,4 @@
     record->wE = 0;
     record->colorSet = record->color;
-    entry_byte = entry & 0xFF;
     if (entry_byte != 0xFF) {
         u32 text_pos = text + PS1_P(u16, text)[entry_byte];
```

### slot4-cd-arm

Duplicate slot 4 reset stores at the existing CD flag branch.

Full unit 7 / 35 / 476 of 476 B.
Individual link 0 / 0 / 476 of 476 B. Function and image both identical.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4715,4 +4715,5 @@
     MojiSlot *record;
     s32 entry_byte;
+    u32 cd_mask;

     if ((D_80098A58 & 0x400000) || Frame_skip_scene_draw[0] != 0) {
@@ -4720,13 +4721,17 @@
     }
     record = &Moji_work[slot];
-    if (record->flags & 0x40000) {
+    cd_mask = 1u << 18;
+    if (record->flags & cd_mask) {
         Cd_enqueue_2(0, 1, 0);
     }
     if (slot != 4) {
-        if (Moji_work[4].flags & 0x40000) {
+        if (Moji_work[4].flags & cd_mask) {
             Cd_enqueue_2(0, 1, 0);
-        }
-        Moji_work[4].flags = 0;
-        Moji_work[4].sC2 = 0xFF;
+            Moji_work[4].flags = 0;
+            Moji_work[4].sC2 = 0xFF;
+        } else {
+            Moji_work[4].flags = 0;
+            Moji_work[4].sC2 = 0xFF;
+        }
     }
     record->flags = 1u << 31;
@@ -4768,5 +4773,5 @@
     record->hBC = 0;
     record->draw = record->w6C;
-    D_80098A58 |= (1u << 31) | (0x08000000 >> slot);
+    D_80098A58 |= (1u << 31) | PS1_SRAV(0x08000000, slot);
     return 1;
 }
```

### farm-30

Duplicate slot 4 reset stores at the farm candidate predicate.

Full unit 7 / 35 / 476 of 476 B.
Individual link 0 / 0 / 476 of 476 B. Function and image both identical.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4715,4 +4715,5 @@
     MojiSlot *record;
     s32 entry_byte;
+    u32 cd_mask;

     if ((D_80098A58 & 0x400000) || Frame_skip_scene_draw[0] != 0) {
@@ -4720,13 +4721,19 @@
     }
     record = &Moji_work[slot];
-    if (record->flags & 0x40000) {
+    cd_mask = 1u << 18;
+    if (record->flags & cd_mask) {
         Cd_enqueue_2(0, 1, 0);
     }
     if (slot != 4) {
-        if (Moji_work[4].flags & 0x40000) {
+        if (Moji_work[4].flags & cd_mask) {
             Cd_enqueue_2(0, 1, 0);
         }
-        Moji_work[4].flags = 0;
-        Moji_work[4].sC2 = 0xFF;
+        if (record || text) {
+            Moji_work[4].flags = 0;
+            Moji_work[4].sC2 = 0xFF;
+        } else {
+            Moji_work[4].flags = 0;
+            Moji_work[4].sC2 = 0xFF;
+        }
     }
     record->flags = 1u << 31;
@@ -4768,5 +4775,5 @@
     record->hBC = 0;
     record->draw = record->w6C;
-    D_80098A58 |= (1u << 31) | (0x08000000 >> slot);
+    D_80098A58 |= (1u << 31) | PS1_SRAV(0x08000000, slot);
     return 1;
 }
```

### slot4-reset-cursor

Address both resets through the same slot record.

Full unit 18 / 98 / 476 of 476 B.
Individual link 11 / 63 / 476 of 476 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4715,4 +4715,5 @@
     MojiSlot *record;
     s32 entry_byte;
+    u32 cd_mask;

     if ((D_80098A58 & 0x400000) || Frame_skip_scene_draw[0] != 0) {
@@ -4720,13 +4721,15 @@
     }
     record = &Moji_work[slot];
-    if (record->flags & 0x40000) {
+    cd_mask = 1u << 18;
+    if (record->flags & cd_mask) {
         Cd_enqueue_2(0, 1, 0);
     }
     if (slot != 4) {
-        if (Moji_work[4].flags & 0x40000) {
+        MojiSlot *last = &Moji_work[4];
+        if (last->flags & cd_mask) {
             Cd_enqueue_2(0, 1, 0);
         }
-        Moji_work[4].flags = 0;
-        Moji_work[4].sC2 = 0xFF;
+        last->flags = 0;
+        last->sC2 = 0xFF;
     }
     record->flags = 1u << 31;
@@ -4768,5 +4771,5 @@
     record->hBC = 0;
     record->draw = record->w6C;
-    D_80098A58 |= (1u << 31) | (0x08000000 >> slot);
+    D_80098A58 |= (1u << 31) | PS1_SRAV(0x08000000, slot);
     return 1;
 }
```

### slot4-outer

Separate the one-slot and two-slot CD paths.

Full unit 32 / 1568 / 516 of 476 B.
Individual link 33 / 1573 / 516 of 476 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4715,4 +4715,5 @@
     MojiSlot *record;
     s32 entry_byte;
+    u32 cd_mask;

     if ((D_80098A58 & 0x400000) || Frame_skip_scene_draw[0] != 0) {
@@ -4720,9 +4721,14 @@
     }
     record = &Moji_work[slot];
-    if (record->flags & 0x40000) {
-        Cd_enqueue_2(0, 1, 0);
-    }
-    if (slot != 4) {
-        if (Moji_work[4].flags & 0x40000) {
+    cd_mask = 1u << 18;
+    if (slot == 4) {
+        if (record->flags & cd_mask) {
+            Cd_enqueue_2(0, 1, 0);
+        }
+    } else {
+        if (record->flags & cd_mask) {
+            Cd_enqueue_2(0, 1, 0);
+        }
+        if (Moji_work[4].flags & cd_mask) {
             Cd_enqueue_2(0, 1, 0);
         }
@@ -4768,5 +4774,5 @@
     record->hBC = 0;
     record->draw = record->w6C;
-    D_80098A58 |= (1u << 31) | (0x08000000 >> slot);
+    D_80098A58 |= (1u << 31) | PS1_SRAV(0x08000000, slot);
     return 1;
 }
```

### slot4-short-circuit

Test the CD-stop condition together before clearing slot 4.

Full unit 18 / 98 / 476 of 476 B.
Individual link 11 / 63 / 476 of 476 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4715,4 +4715,5 @@
     MojiSlot *record;
     s32 entry_byte;
+    u32 cd_mask;

     if ((D_80098A58 & 0x400000) || Frame_skip_scene_draw[0] != 0) {
@@ -4720,11 +4721,12 @@
     }
     record = &Moji_work[slot];
-    if (record->flags & 0x40000) {
+    cd_mask = 1u << 18;
+    if (record->flags & cd_mask) {
         Cd_enqueue_2(0, 1, 0);
     }
+    if (slot != 4 && (Moji_work[4].flags & cd_mask)) {
+        Cd_enqueue_2(0, 1, 0);
+    }
     if (slot != 4) {
-        if (Moji_work[4].flags & 0x40000) {
-            Cd_enqueue_2(0, 1, 0);
-        }
         Moji_work[4].flags = 0;
         Moji_work[4].sC2 = 0xFF;
@@ -4768,5 +4770,5 @@
     record->hBC = 0;
     record->draw = record->w6C;
-    D_80098A58 |= (1u << 31) | (0x08000000 >> slot);
+    D_80098A58 |= (1u << 31) | PS1_SRAV(0x08000000, slot);
     return 1;
 }
```

### slot4-cd-bypass

Make the no-CD branch enter the common slot reset directly.

Full unit 18 / 98 / 476 of 476 B.
Individual link 11 / 63 / 476 of 476 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4715,4 +4715,5 @@
     MojiSlot *record;
     s32 entry_byte;
+    u32 cd_mask;

     if ((D_80098A58 & 0x400000) || Frame_skip_scene_draw[0] != 0) {
@@ -4720,11 +4721,12 @@
     }
     record = &Moji_work[slot];
-    if (record->flags & 0x40000) {
+    cd_mask = 1u << 18;
+    if (record->flags & cd_mask) {
         Cd_enqueue_2(0, 1, 0);
     }
     if (slot != 4) {
-        if (Moji_work[4].flags & 0x40000) {
-            Cd_enqueue_2(0, 1, 0);
-        }
+        if (!(Moji_work[4].flags & cd_mask)) goto clear_last;
+        Cd_enqueue_2(0, 1, 0);
+clear_last:
         Moji_work[4].flags = 0;
         Moji_work[4].sC2 = 0xFF;
@@ -4768,5 +4770,5 @@
     record->hBC = 0;
     record->draw = record->w6C;
-    D_80098A58 |= (1u << 31) | (0x08000000 >> slot);
+    D_80098A58 |= (1u << 31) | PS1_SRAV(0x08000000, slot);
     return 1;
 }
```

### slot4-bypass

Give the active slot initialization a common entry for both paths.

Full unit 18 / 98 / 476 of 476 B.
Individual link 11 / 63 / 476 of 476 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4715,4 +4715,5 @@
     MojiSlot *record;
     s32 entry_byte;
+    u32 cd_mask;

     if ((D_80098A58 & 0x400000) || Frame_skip_scene_draw[0] != 0) {
@@ -4720,9 +4721,11 @@
     }
     record = &Moji_work[slot];
-    if (record->flags & 0x40000) {
+    cd_mask = 1u << 18;
+    if (record->flags & cd_mask) {
         Cd_enqueue_2(0, 1, 0);
     }
-    if (slot != 4) {
-        if (Moji_work[4].flags & 0x40000) {
+    if (slot == 4) goto start_slot;
+    {
+        if (Moji_work[4].flags & cd_mask) {
             Cd_enqueue_2(0, 1, 0);
         }
@@ -4730,4 +4733,5 @@
         Moji_work[4].sC2 = 0xFF;
     }
+start_slot:
     record->flags = 1u << 31;
     record->speed = 1;
@@ -4768,5 +4772,5 @@
     record->hBC = 0;
     record->draw = record->w6C;
-    D_80098A58 |= (1u << 31) | (0x08000000 >> slot);
+    D_80098A58 |= (1u << 31) | PS1_SRAV(0x08000000, slot);
     return 1;
 }
```

### slot4-const

Give the CD flag a single const declaration.

Full unit 7 / 35 / 476 of 476 B.
Individual link 0 / 0 / 476 of 476 B. Function and image both identical.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4715,4 +4715,5 @@
     MojiSlot *record;
     s32 entry_byte;
+    const u32 cd_mask = 1u << 18;

     if ((D_80098A58 & 0x400000) || Frame_skip_scene_draw[0] != 0) {
@@ -4720,13 +4721,16 @@
     }
     record = &Moji_work[slot];
-    if (record->flags & 0x40000) {
+    if (record->flags & cd_mask) {
         Cd_enqueue_2(0, 1, 0);
     }
     if (slot != 4) {
-        if (Moji_work[4].flags & 0x40000) {
+        if (Moji_work[4].flags & cd_mask) {
             Cd_enqueue_2(0, 1, 0);
-        }
-        Moji_work[4].flags = 0;
-        Moji_work[4].sC2 = 0xFF;
+            Moji_work[4].flags = 0;
+            Moji_work[4].sC2 = 0xFF;
+        } else {
+            Moji_work[4].flags = 0;
+            Moji_work[4].sC2 = 0xFF;
+        }
     }
     record->flags = 1u << 31;
@@ -4768,5 +4772,5 @@
     record->hBC = 0;
     record->draw = record->w6C;
-    D_80098A58 |= (1u << 31) | (0x08000000 >> slot);
+    D_80098A58 |= (1u << 31) | PS1_SRAV(0x08000000, slot);
     return 1;
 }
```

### slot4-literal

Use the CD flag directly on both real CD paths.

Full unit 7 / 35 / 476 of 476 B.
Individual link 0 / 0 / 476 of 476 B. Function and image both identical.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4726,7 +4726,10 @@
         if (Moji_work[4].flags & 0x40000) {
             Cd_enqueue_2(0, 1, 0);
-        }
-        Moji_work[4].flags = 0;
-        Moji_work[4].sC2 = 0xFF;
+            Moji_work[4].flags = 0;
+            Moji_work[4].sC2 = 0xFF;
+        } else {
+            Moji_work[4].flags = 0;
+            Moji_work[4].sC2 = 0xFF;
+        }
     }
     record->flags = 1u << 31;
@@ -4768,5 +4771,5 @@
     record->hBC = 0;
     record->draw = record->w6C;
-    D_80098A58 |= (1u << 31) | (0x08000000 >> slot);
+    D_80098A58 |= (1u << 31) | PS1_SRAV(0x08000000, slot);
     return 1;
 }
```

### slot4-literal-orig

Remove the explicit mask and use the original bounded slot shift.

Full unit 7 / 35 / 476 of 476 B.
Individual link 0 / 0 / 476 of 476 B. Function and image both identical.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4726,7 +4726,10 @@
         if (Moji_work[4].flags & 0x40000) {
             Cd_enqueue_2(0, 1, 0);
-        }
-        Moji_work[4].flags = 0;
-        Moji_work[4].sC2 = 0xFF;
+            Moji_work[4].flags = 0;
+            Moji_work[4].sC2 = 0xFF;
+        } else {
+            Moji_work[4].flags = 0;
+            Moji_work[4].sC2 = 0xFF;
+        }
     }
     record->flags = 1u << 31;
```

## Map_edge_move_nearer

### edges-short

Compare the Y displacement to each horizontal displacement independently at the Y-axis branch.

Full unit 42 / 1897 / 980 of 1032 B.
Individual link 35 / 1862 / 980 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3110,5 +3110,5 @@
     }
     if (flags & 1) {
-        if (ABS(edge_delta[1]) < MIN(ABS(edge_delta[0]), ABS(edge_delta[2])) && !(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0x30)) {
+        if (ABS(edge_delta[1]) < ABS(edge_delta[0]) && ABS(edge_delta[1]) < ABS(edge_delta[2]) && !(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0x30)) {
             pos[1] += edge_delta[1];
             pos2[1] += edge_delta[1];
```

### edge-shared-x-label

Enter the shared X update from the zero low contact bits or from the final magnitude comparison, leaving Z at fallthrough.

Full unit 22 / 685 / 1016 of 1032 B.
Individual link 11 / 630 / 1016 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3117,10 +3117,13 @@
         }
     }
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3))) goto move_x;
+    if (ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) {
+        if (ABS(edge_delta[0]) < ABS(edge_delta[2])) {
+move_x:
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
         Map_record_move_x(edge_delta);
         return 0;
+        }
     }
     pos[2] += edge_delta[2];
```

### edge-middle-sign-split

Distribute only the second X/Z comparison across the sign of the Z halfword at 0x8134, preserving the original flag reads and third comparison.

Full unit 28 / 1519 / 1032 of 1032 B.
Individual link 12 / 1439 / 1032 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3118,5 +3118,5 @@
     }
     if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+        (((edge_delta[2] < 0 ? ABS(edge_delta[0]) < -edge_delta[2] : ABS(edge_delta[0]) < edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
```

### edge-middle-magnitude-negative

Distribute only the second X/Z comparison across the sign of the Z halfword at 0x8134, preserving the original flag reads and third comparison.

Full unit 34 / 1543 / 1056 of 1032 B.
Individual link 24 / 1493 / 1056 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3118,5 +3118,5 @@
     }
     if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+        (((edge_delta[2] < 0 ? -ABS(edge_delta[0]) > edge_delta[2] : ABS(edge_delta[0]) < edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
```

### edge-middle-positive-first

Distribute only the second X/Z comparison across the sign of the Z halfword at 0x8134, preserving the original flag reads and third comparison.

Full unit 29 / 1769 / 1032 of 1032 B.
Individual link 13 / 1689 / 1032 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3118,5 +3118,5 @@
     }
     if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+        (((edge_delta[2] >= 0 ? ABS(edge_delta[0]) < edge_delta[2] : ABS(edge_delta[0]) < -edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
```

### edge-split-fallthrough

Split the two flag gates from the final axis decision and have both losing tests converge on the Z update.

Full unit 26 / 1280 / 1000 of 1032 B.
Individual link 16 / 1230 / 1000 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3117,6 +3117,9 @@
         }
     }
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    if (ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) {
+        if (!(ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC))) goto move_z;
+        if (!(ABS(edge_delta[0]) < ABS(edge_delta[2]))) goto move_z;
+    }
+    {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
@@ -3124,4 +3127,5 @@
         return 0;
     }
+move_z:
     pos[2] += edge_delta[2];
     pos2[2] += edge_delta[2];
```

### edge-middle-comparison-bit

Distribute only the second X/Z comparison across the sign of the Z halfword at 0x8134, preserving the original flag reads and third comparison.

Full unit 22 / 685 / 1016 of 1032 B.
Individual link 11 / 630 / 1016 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3118,5 +3118,5 @@
     }
     if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+        (((ABS(edge_delta[0]) < (edge_delta[2] < 0 ? -(s32)edge_delta[2] : (s32)edge_delta[2])) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
```

### edge-join-flags-in-arms

Give the nonnegative Z comparison its own branch to the flag test or the third magnitude comparison at 0x80050718. Preserve the short-circuit scratch read.

Full unit 39 / 1463 / 1048 of 1032 B.
Individual link 29 / 1413 / 1048 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3117,6 +3117,11 @@
         }
     }
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3))) goto move_x;
+    if (edge_delta[2] >= 0) {
+        if (!(ABS(edge_delta[0]) < edge_delta[2]) && !(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) goto move_z;
+    } else if (!(ABS(edge_delta[0]) < -edge_delta[2]) && !(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) goto move_z;
+    if (!(ABS(edge_delta[0]) < ABS(edge_delta[2]))) goto move_z;
+move_x:
+    {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
@@ -3124,4 +3129,5 @@
         return 0;
     }
+move_z:
     pos[2] += edge_delta[2];
     pos2[2] += edge_delta[2];
```

### edge-join-sign-branches

Give the nonnegative Z comparison its own branch to the flag test or the third magnitude comparison at 0x80050718. Preserve the short-circuit scratch read.

Full unit 33 / 2084 / 1016 of 1032 B.
Individual link 23 / 2034 / 1016 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3117,6 +3117,13 @@
         }
     }
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3))) goto move_x;
+    if (edge_delta[2] >= 0) {
+        if (ABS(edge_delta[0]) < edge_delta[2]) goto compare_again;
+    } else if (ABS(edge_delta[0]) < -edge_delta[2]) goto compare_again;
+    if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) goto move_z;
+compare_again:
+    if (!(ABS(edge_delta[0]) < ABS(edge_delta[2]))) goto move_z;
+move_x:
+    {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
@@ -3124,4 +3131,5 @@
         return 0;
     }
+move_z:
     pos[2] += edge_delta[2];
     pos2[2] += edge_delta[2];
```

### edge-join-two-joins

Give the nonnegative Z comparison its own branch to the flag test or the third magnitude comparison at 0x80050718. Preserve the short-circuit scratch read.

Full unit 39 / 1558 / 1044 of 1032 B.
Individual link 29 / 1508 / 1044 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3117,6 +3117,16 @@
         }
     }
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3))) goto move_x;
+    if (edge_delta[2] < 0) goto negative_z;
+    if (!(ABS(edge_delta[0]) < edge_delta[2])) goto consult_flags;
+    goto compare_again;
+negative_z:
+    if (ABS(edge_delta[0]) < -edge_delta[2]) goto compare_again;
+consult_flags:
+    if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) goto move_z;
+compare_again:
+    if (!(ABS(edge_delta[0]) < ABS(edge_delta[2]))) goto move_z;
+move_x:
+    {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
@@ -3124,4 +3134,5 @@
         return 0;
     }
+move_z:
     pos[2] += edge_delta[2];
     pos2[2] += edge_delta[2];
```

### edge-join-positive-exit

Give the nonnegative Z comparison its own branch to the flag test or the third magnitude comparison at 0x80050718. Preserve the short-circuit scratch read.

Full unit 45 / 2458 / 1064 of 1032 B.
Individual link 35 / 2408 / 1064 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3117,6 +3117,12 @@
         }
     }
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3))) goto move_x;
+    if (edge_delta[2] >= 0 && ABS(edge_delta[0]) < edge_delta[2]) goto compare_again;
+    if (edge_delta[2] < 0 && ABS(edge_delta[0]) < -edge_delta[2]) goto compare_again;
+    if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) goto move_z;
+compare_again:
+    if (!(ABS(edge_delta[0]) < ABS(edge_delta[2]))) goto move_z;
+move_x:
+    {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
@@ -3124,4 +3130,5 @@
         return 0;
     }
+move_z:
     pos[2] += edge_delta[2];
     pos2[2] += edge_delta[2];
```

### edge34-negative-distance

Compare the negative Z displacement to the negative absolute X on its sign-specific path. Target 0x8134 branches over the nonnegative test.

Full unit 39 / 1553 / 1044 of 1032 B.
Individual link 29 / 1503 / 1044 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3117,6 +3117,16 @@
         }
     }
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3))) goto move_x;
+    if (edge_delta[2] < 0) goto negative_z;
+    if (!(ABS(edge_delta[0]) < edge_delta[2])) goto consult_flags;
+    goto compare_again;
+negative_z:
+    if (edge_delta[2] < -ABS(edge_delta[0])) goto compare_again;
+consult_flags:
+    if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) goto move_z;
+compare_again:
+    if (!(ABS(edge_delta[0]) < ABS(edge_delta[2]))) goto move_z;
+move_x:
+    {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
@@ -3124,4 +3134,5 @@
         return 0;
     }
+move_z:
     pos[2] += edge_delta[2];
     pos2[2] += edge_delta[2];
```

### edge34-positive-unsigned

Use an unsigned magnitude comparison on the nonnegative Z path so cc1 can retain its own branch. Target 0x8134 branches over the nonnegative test.

Full unit 38 / 1748 / 1044 of 1032 B.
Individual link 28 / 1698 / 1044 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3117,6 +3117,16 @@
         }
     }
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3))) goto move_x;
+    if (edge_delta[2] < 0) goto negative_z;
+    if (!((unsigned)ABS(edge_delta[0]) < (unsigned)edge_delta[2])) goto consult_flags;
+    goto compare_again;
+negative_z:
+    if (ABS(edge_delta[0]) < -edge_delta[2]) goto compare_again;
+consult_flags:
+    if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) goto move_z;
+compare_again:
+    if (!(ABS(edge_delta[0]) < ABS(edge_delta[2]))) goto move_z;
+move_x:
+    {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
@@ -3124,4 +3134,5 @@
         return 0;
     }
+move_z:
     pos[2] += edge_delta[2];
     pos2[2] += edge_delta[2];
```

### edge34-negative-unsigned

Keep the nonnegative test signed and compare the absolute negative Z as an unsigned magnitude. Target 0x8134 branches over the nonnegative test.

Full unit 39 / 1748 / 1044 of 1032 B.
Individual link 29 / 1698 / 1044 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3117,6 +3117,16 @@
         }
     }
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3))) goto move_x;
+    if (edge_delta[2] < 0) goto negative_z;
+    if (!(ABS(edge_delta[0]) < edge_delta[2])) goto consult_flags;
+    goto compare_again;
+negative_z:
+    if ((unsigned)ABS(edge_delta[0]) < (unsigned)-edge_delta[2]) goto compare_again;
+consult_flags:
+    if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) goto move_z;
+compare_again:
+    if (!(ABS(edge_delta[0]) < ABS(edge_delta[2]))) goto move_z;
+move_x:
+    {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
@@ -3124,4 +3134,5 @@
         return 0;
     }
+move_z:
     pos[2] += edge_delta[2];
     pos2[2] += edge_delta[2];
```

### edge34-positive-distance

Test the positive Z excess distance before joining the flag check. Both input halfwords promote to int. Target 0x8134 branches over the nonnegative test.

Full unit 42 / 2639 / 1056 of 1032 B.
Individual link 31 / 2584 / 1056 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3117,6 +3117,16 @@
         }
     }
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3))) goto move_x;
+    if (edge_delta[2] < 0) goto negative_z;
+    if (!(edge_delta[2] - ABS(edge_delta[0]) > 0)) goto consult_flags;
+    goto compare_again;
+negative_z:
+    if (ABS(edge_delta[0]) < -edge_delta[2]) goto compare_again;
+consult_flags:
+    if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) goto move_z;
+compare_again:
+    if (!(ABS(edge_delta[0]) < ABS(edge_delta[2]))) goto move_z;
+move_x:
+    {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
@@ -3124,4 +3134,5 @@
         return 0;
     }
+move_z:
     pos[2] += edge_delta[2];
     pos2[2] += edge_delta[2];
```

### edge41-flag-fallback

Distribute the scratch flag fallback into the positive and negative distance arms, or express the two out-of-range cases as a signed interval. At 0x8134 the target branches out of the nonnegative arm before joining the second flag test.

Full unit 50 / 2843 / 1124 of 1032 B.
Individual link 40 / 2793 / 1124 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3118,5 +3118,5 @@
     }
     if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+        ((edge_delta[2] >= 0 ? (ABS(edge_delta[0]) >= edge_delta[2] ? (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC) : 1) : (ABS(edge_delta[0]) >= -edge_delta[2] ? (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC) : 1)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
```

### edge41-flag-in-arms-positive

Distribute the scratch flag fallback into the positive and negative distance arms, or express the two out-of-range cases as a signed interval. At 0x8134 the target branches out of the nonnegative arm before joining the second flag test.

Full unit 41 / 2043 / 1084 of 1032 B.
Individual link 31 / 1993 / 1084 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3118,5 +3118,5 @@
     }
     if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+        ((edge_delta[2] >= 0 ? (ABS(edge_delta[0]) < edge_delta[2] || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) : (ABS(edge_delta[0]) < -edge_delta[2] || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC))) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
```

### edge41-nonnegative-interval

Distribute the scratch flag fallback into the positive and negative distance arms, or express the two out-of-range cases as a signed interval. At 0x8134 the target branches out of the nonnegative arm before joining the second flag test.

Full unit 28 / 1015 / 1036 of 1032 B.
Individual link 17 / 960 / 1036 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3118,5 +3118,5 @@
     }
     if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+        (((edge_delta[2] > ABS(edge_delta[0]) || edge_delta[2] < -ABS(edge_delta[0])) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
```

### edge41-flag-in-arms

Distribute the scratch flag fallback into the positive and negative distance arms, or express the two out-of-range cases as a signed interval. At 0x8134 the target branches out of the nonnegative arm before joining the second flag test.

Full unit 41 / 2043 / 1084 of 1032 B.
Individual link 31 / 1993 / 1084 of 1032 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3118,5 +3118,5 @@
     }
     if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+        ((edge_delta[2] < 0 ? (ABS(edge_delta[0]) < -edge_delta[2] || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) : (ABS(edge_delta[0]) < edge_delta[2] || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC))) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
         pos[0] += edge_delta[0];
         pos2[0] += edge_delta[0];
```

## Map_walk_models_mode01

### walk01-dispatch-base

Index the mode table at dispatch from the four-word row number to expose the entry mask and pointer independently.

Full unit 47 / 1970 / 428 of 416 B.
Individual link 45 / 1960 / 428 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2037,5 +2037,5 @@
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
     Record *end = rec + 2048;
-    u32 *fns = &D_80089890[mode * 4];
+    u32 first_handler = (u32)mode * 4;

     bits[0] &= 0x7FFFFFFF;
@@ -2073,5 +2073,5 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, D_80089890[first_handler + (packed >> 31)])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
                 }
                 word = (u32)word << 1;
```

### walk01-shared-mask

Make the address mask a single loop-local invariant for both model and callback arguments.

Full unit 22 / 678 / 416 of 416 B.
Individual link 20 / 668 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2038,4 +2038,5 @@
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
+    u32 address_mask = PSX_TAG_ADDR_MASK;

     bits[0] &= 0x7FFFFFFF;
@@ -2050,5 +2051,5 @@
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2073,5 +2074,5 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
                 }
                 word = (u32)word << 1;
```

### walk01-clear-first

Place the mode-row initialization after the visibility clear, shortening its live range against the address mask.

Full unit 20 / 1139 / 416 of 416 B.
Individual link 18 / 1129 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2037,7 +2037,8 @@
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
     Record *end = rec + 2048;
-    u32 *fns = &D_80089890[mode * 4];
+    u32 *fns;

     bits[0] &= 0x7FFFFFFF;
+    fns = &D_80089890[mode * 4];
     do {
         s32 word = bits[0];
```

### walk01-load-branch

Preserve the packed word until the indirect call by splitting the actual near/far camera dispatch path.

Full unit 29 / 1235 / 424 of 416 B.
Individual link 28 / 1090 / 424 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2038,4 +2038,5 @@
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
+    u32 address_mask = PSX_TAG_ADDR_MASK;

     bits[0] &= 0x7FFFFFFF;
@@ -2050,5 +2051,5 @@
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2070,8 +2071,9 @@
                     }
                     if (((u16 *)spad)[0x23] == 0) {
-                        p += 3;
+                        packed = p[3];
+                    } else {
+                        packed = p[0];
                     }
-                    packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
                 }
                 word = (u32)word << 1;
```

### walk01-mask-first

Start the real invariant mask lifetime before selecting the group dispatch table.

Full unit 20 / 1139 / 416 of 416 B.
Individual link 18 / 1129 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2037,7 +2037,9 @@
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
     Record *end = rec + 2048;
-    u32 *fns = &D_80089890[mode * 4];
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
+    u32 *fns;

     bits[0] &= 0x7FFFFFFF;
+    fns = &D_80089890[mode * 4];
     do {
         s32 word = bits[0];
@@ -2050,5 +2052,5 @@
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2073,5 +2075,5 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
                 }
                 word = (u32)word << 1;
```

### walk01-group-record-entry

Use a typed outer group and split the indirect call operands to check whether the two live-range changes interact.

Full unit 69 / 2245 / 428 of 416 B.
Individual link 69 / 2105 / 428 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2031,10 +2031,13 @@
     typedef struct {u32 v1, model;} Tail;
     typedef struct {u32 v0; Tail tail;} Record;
+    typedef struct {Record entries[32];} Group;
+    PS1_LAYOUT(Group, 384);
     PS1_LAYOUT(Tail, 8);
     PS1_LAYOUT(Record, 12);
     u32 *spad = MEMMAP_PTR(SCRATCHPAD(0x100)); /* the vector at 0x140 (words 0x10, 0x11), its pad halfword 0x146 */
     u32 *bits = block;
-    Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
-    Record *end = rec + 2048;
+    Group *group = PS1_P(Group, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
+    Group *end = group + 64;
     u32 *fns = &D_80089890[mode * 4];

@@ -2044,4 +2047,5 @@

         if (word != 0) {
+            Record *rec = group->entries;
             Record *group_end = rec + 32;

@@ -2050,5 +2054,5 @@
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2073,14 +2077,17 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    {
+                        u32 entry = fns[packed >> 31];
+                        u8 *data = PS1_KUSEG_P(u8, packed & address_mask);
+                        PS1_FN(ModelFn, entry)(data, out[2]);
+                    }
                 }
                 word = (u32)word << 1;
                 rec++;
             } while (rec < group_end);
-        } else {
-            rec += 32;
-        }
+        }
+        group++;
         bits++;
-    } while (rec < end);
+    } while (group < end);
 }
 #else
```

### walk01-group-entry

Give the dispatch row the same iteration scope as the common group boundary, then separate function-word and data-address loads.

Full unit 17 / 1174 / 416 of 416 B.
Individual link 15 / 1164 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2036,4 +2036,5 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
@@ -2041,14 +2042,14 @@
     bits[0] &= 0x7FFFFFFF;
     do {
+        Record *group_end = rec + 32;
+        const u32 *dispatch = fns;
         s32 word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2073,5 +2074,9 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    {
+                        u32 entry = dispatch[packed >> 31];
+                        u8 *data = PS1_KUSEG_P(u8, packed & address_mask);
+                        PS1_FN(ModelFn, entry)(data, out[2]);
+                    }
                 }
                 word = (u32)word << 1;
@@ -2079,5 +2084,5 @@
             } while (rec < group_end);
         } else {
-            rec += 32;
+            rec = group_end;
         }
         bits++;
```

### walk01-common-entry

Load the selected function word before building the masked argument. Keep the packed LOD word independent of a0 at the indirect call.

Full unit 24 / 1059 / 416 of 416 B.
Individual link 22 / 1049 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2036,4 +2036,5 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
@@ -2041,14 +2042,13 @@
     bits[0] &= 0x7FFFFFFF;
     do {
+        Record *group_end = rec + 32;
         s32 word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2073,5 +2073,9 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    {
+                        u32 entry = fns[packed >> 31];
+                        u8 *data = PS1_KUSEG_P(u8, packed & address_mask);
+                        PS1_FN(ModelFn, entry)(data, out[2]);
+                    }
                 }
                 word = (u32)word << 1;
@@ -2079,5 +2083,5 @@
             } while (rec < group_end);
         } else {
-            rec += 32;
+            rec = group_end;
         }
         bits++;
```

### walk01-common-end

Compute the next 32-record boundary before reading the mask word. Use it for both the empty-group advance and the active-group termination at 0x4880 (mode01).

Full unit 24 / 1059 / 416 of 416 B.
Individual link 22 / 1049 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2036,4 +2036,5 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
@@ -2041,14 +2042,13 @@
     bits[0] &= 0x7FFFFFFF;
     do {
+        Record *group_end = rec + 32;
         s32 word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2073,5 +2073,5 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
                 }
                 word = (u32)word << 1;
@@ -2079,5 +2079,5 @@
             } while (rec < group_end);
         } else {
-            rec += 32;
+            rec = group_end;
         }
         bits++;
```

### walk01-group-record

Walk the outer table as 64 groups of 32 records, giving the inner cursor a lifetime confined to active bits. The callback still observes the cleared bit word.

Full unit 69 / 2245 / 428 of 416 B.
Individual link 69 / 2105 / 428 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2031,10 +2031,13 @@
     typedef struct {u32 v1, model;} Tail;
     typedef struct {u32 v0; Tail tail;} Record;
+    typedef struct {Record entries[32];} Group;
+    PS1_LAYOUT(Group, 384);
     PS1_LAYOUT(Tail, 8);
     PS1_LAYOUT(Record, 12);
     u32 *spad = MEMMAP_PTR(SCRATCHPAD(0x100)); /* the vector at 0x140 (words 0x10, 0x11), its pad halfword 0x146 */
     u32 *bits = block;
-    Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
-    Record *end = rec + 2048;
+    Group *group = PS1_P(Group, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
+    Group *end = group + 64;
     u32 *fns = &D_80089890[mode * 4];

@@ -2044,4 +2047,5 @@

         if (word != 0) {
+            Record *rec = group->entries;
             Record *group_end = rec + 32;

@@ -2050,5 +2054,5 @@
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2073,14 +2077,13 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
                 }
                 word = (u32)word << 1;
                 rec++;
             } while (rec < group_end);
-        } else {
-            rec += 32;
-        }
+        }
+        group++;
         bits++;
-    } while (rec < end);
+    } while (group < end);
 }
 #else
```

### walk01-next-group

Advance an independent group cursor in steps of 32. Keep the active entry and group boundary live across the indirect call.

Full unit 34 / 1222 / 420 of 416 B.
Individual link 34 / 1082 / 420 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2036,19 +2036,21 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
+    Record *group_end = rec;
     u32 *fns = &D_80089890[mode * 4];

     bits[0] &= 0x7FFFFFFF;
     do {
-        s32 word = bits[0];
+        s32 word;
+        group_end += 32;
+        word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2073,5 +2075,5 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
                 }
                 word = (u32)word << 1;
@@ -2079,5 +2081,5 @@
             } while (rec < group_end);
         } else {
-            rec += 32;
+            rec = group_end;
         }
         bits++;
```

### walk0140-selector-address

Use the sign as a dispatch-table offset, separating the address of the selected callback from the masked data argument. At mode01 +0x11c the loaded packet word outlives the selector.

Full unit 19 / 1879 / 416 of 416 B.
Individual link 17 / 1869 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2036,4 +2036,5 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
@@ -2041,14 +2042,14 @@
     bits[0] &= 0x7FFFFFFF;
     do {
+        Record *group_end = rec + 32;
+        const u32 *dispatch = fns;
         s32 word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2073,5 +2074,9 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    {
+                        const u32 *entry = dispatch + ((s32)packed < 0);
+                        u8 *data = PS1_KUSEG_P(u8, packed & address_mask);
+                        PS1_FN(ModelFn, *entry)(data, out[2]);
+                    }
                 }
                 word = (u32)word << 1;
@@ -2079,5 +2084,5 @@
             } while (rec < group_end);
         } else {
-            rec += 32;
+            rec = group_end;
         }
         bits++;
```

### walk0140-saved-address

Keep the selector in a separate local and consume the packed address in the callback. Target mode01 +0x13c masks the original word in the call delay slot.

Full unit 17 / 1174 / 416 of 416 B.
Individual link 15 / 1164 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2036,4 +2036,5 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
@@ -2041,14 +2042,14 @@
     bits[0] &= 0x7FFFFFFF;
     do {
+        Record *group_end = rec + 32;
+        const u32 *dispatch = fns;
         s32 word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2073,5 +2074,9 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    {
+                        u32 selector = packed >> 31;
+                        packed &= address_mask;
+                        PS1_FN(ModelFn, dispatch[selector])(PS1_KUSEG_P(u8, packed), out[2]);
+                    }
                 }
                 word = (u32)word << 1;
@@ -2079,5 +2084,5 @@
             } while (rec < group_end);
         } else {
-            rec += 32;
+            rec = group_end;
         }
         bits++;
```

### walk0140-empty-advance

Advance the cursor from its current group on the empty arm. Target mode01 +0x15c adds 32 records directly while the prior group-entry form copies the saved end.

Full unit 17 / 1174 / 416 of 416 B.
Individual link 15 / 1164 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2036,4 +2036,5 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
@@ -2041,14 +2042,14 @@
     bits[0] &= 0x7FFFFFFF;
     do {
+        Record *group_end = rec + 32;
+        const u32 *dispatch = fns;
         s32 word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2073,5 +2074,9 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    {
+                        u32 entry = dispatch[packed >> 31];
+                        u8 *data = PS1_KUSEG_P(u8, packed & address_mask);
+                        PS1_FN(ModelFn, entry)(data, out[2]);
+                    }
                 }
                 word = (u32)word << 1;
```

## Map_walk_models_mode23

### walk23-dispatch-base

Index the mode table at dispatch from the four-word row number to expose the entry mask and pointer independently.

Full unit 47 / 1970 / 428 of 416 B.
Individual link 45 / 1960 / 428 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2956,5 +2956,5 @@
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
     Record *end = rec + 2048;
-    u32 *fns = &D_80089890[mode * 4];
+    u32 first_handler = (u32)mode * 4;

     bits[0] &= 0x7FFFFFFF;
@@ -2992,5 +2992,5 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, D_80089890[first_handler + (packed >> 31)])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
                 }
                 word = (u32)word << 1;
```

### walk23-shared-mask

Make the address mask a single loop-local invariant for both model and callback arguments.

Full unit 22 / 678 / 416 of 416 B.
Individual link 20 / 668 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2957,4 +2957,5 @@
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
+    u32 address_mask = PSX_TAG_ADDR_MASK;

     bits[0] &= 0x7FFFFFFF;
@@ -2969,5 +2970,5 @@
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2992,5 +2993,5 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
                 }
                 word = (u32)word << 1;
```

### walk23-clear-first

Place the mode-row initialization after the visibility clear, shortening its live range against the address mask.

Full unit 20 / 1139 / 416 of 416 B.
Individual link 18 / 1129 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2956,7 +2956,8 @@
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
     Record *end = rec + 2048;
-    u32 *fns = &D_80089890[mode * 4];
+    u32 *fns;

     bits[0] &= 0x7FFFFFFF;
+    fns = &D_80089890[mode * 4];
     do {
         s32 word = bits[0];
```

### walk23-load-branch

Preserve the packed word until the indirect call by splitting the actual near/far camera dispatch path.

Full unit 29 / 1235 / 424 of 416 B.
Individual link 28 / 1090 / 424 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2957,4 +2957,5 @@
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
+    u32 address_mask = PSX_TAG_ADDR_MASK;

     bits[0] &= 0x7FFFFFFF;
@@ -2969,5 +2970,5 @@
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2989,8 +2990,9 @@
                     }
                     if (((u16 *)spad)[0x23] == 0) {
-                        p += 3;
+                        packed = p[3];
+                    } else {
+                        packed = p[0];
                     }
-                    packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
                 }
                 word = (u32)word << 1;
```

### walk23-mask-first

Start the real invariant mask lifetime before selecting the group dispatch table.

Full unit 20 / 1139 / 416 of 416 B.
Individual link 18 / 1129 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2956,7 +2956,9 @@
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
     Record *end = rec + 2048;
-    u32 *fns = &D_80089890[mode * 4];
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
+    u32 *fns;

     bits[0] &= 0x7FFFFFFF;
+    fns = &D_80089890[mode * 4];
     do {
         s32 word = bits[0];
@@ -2969,5 +2971,5 @@
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2992,5 +2994,5 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
                 }
                 word = (u32)word << 1;
```

### walk23-group-record

Walk the outer table as 64 groups of 32 records, giving the inner cursor a lifetime confined to active bits. The callback still observes the cleared bit word.

Full unit 69 / 2245 / 428 of 416 B.
Individual link 69 / 2105 / 428 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2950,10 +2950,13 @@
     typedef struct {u32 v1, model;} Tail;
     typedef struct {u32 v0; Tail tail;} Record;
+    typedef struct {Record entries[32];} Group;
+    PS1_LAYOUT(Group, 384);
     PS1_LAYOUT(Tail, 8);
     PS1_LAYOUT(Record, 12);
     u32 *spad = MEMMAP_PTR(SCRATCHPAD(0x100)); /* the vector at 0x140 (words 0x10, 0x11), its pad halfword 0x146 */
     u32 *bits = block;
-    Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
-    Record *end = rec + 2048;
+    Group *group = PS1_P(Group, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
+    Group *end = group + 64;
     u32 *fns = &D_80089890[mode * 4];

@@ -2963,4 +2966,5 @@

         if (word != 0) {
+            Record *rec = group->entries;
             Record *group_end = rec + 32;

@@ -2969,5 +2973,5 @@
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2992,14 +2996,13 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
                 }
                 word = (u32)word << 1;
                 rec++;
             } while (rec < group_end);
-        } else {
-            rec += 32;
-        }
+        }
+        group++;
         bits++;
-    } while (rec < end);
+    } while (group < end);
 }
 #else
```

### walk23-common-end

Compute the next 32-record boundary before reading the mask word. Use it for both the empty-group advance and the active-group termination at 0x4880 (mode01).

Full unit 24 / 1059 / 416 of 416 B.
Individual link 22 / 1049 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2955,4 +2955,5 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
@@ -2960,14 +2961,13 @@
     bits[0] &= 0x7FFFFFFF;
     do {
+        Record *group_end = rec + 32;
         s32 word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2992,5 +2992,5 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
                 }
                 word = (u32)word << 1;
@@ -2998,5 +2998,5 @@
             } while (rec < group_end);
         } else {
-            rec += 32;
+            rec = group_end;
         }
         bits++;
```

### walk23-common-entry

Load the selected function word before building the masked argument. Keep the packed LOD word independent of a0 at the indirect call.

Full unit 24 / 1059 / 416 of 416 B.
Individual link 22 / 1049 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2955,4 +2955,5 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
@@ -2960,14 +2961,13 @@
     bits[0] &= 0x7FFFFFFF;
     do {
+        Record *group_end = rec + 32;
         s32 word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2992,5 +2992,9 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    {
+                        u32 entry = fns[packed >> 31];
+                        u8 *data = PS1_KUSEG_P(u8, packed & address_mask);
+                        PS1_FN(ModelFn, entry)(data, out[2]);
+                    }
                 }
                 word = (u32)word << 1;
@@ -2998,5 +3002,5 @@
             } while (rec < group_end);
         } else {
-            rec += 32;
+            rec = group_end;
         }
         bits++;
```

### walk23-group-entry

Give the dispatch row the same iteration scope as the common group boundary, then separate function-word and data-address loads.

Full unit 17 / 1174 / 416 of 416 B.
Individual link 15 / 1164 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2955,4 +2955,5 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
@@ -2960,14 +2961,14 @@
     bits[0] &= 0x7FFFFFFF;
     do {
+        Record *group_end = rec + 32;
+        const u32 *dispatch = fns;
         s32 word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2992,5 +2993,9 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    {
+                        u32 entry = dispatch[packed >> 31];
+                        u8 *data = PS1_KUSEG_P(u8, packed & address_mask);
+                        PS1_FN(ModelFn, entry)(data, out[2]);
+                    }
                 }
                 word = (u32)word << 1;
@@ -2998,5 +3003,5 @@
             } while (rec < group_end);
         } else {
-            rec += 32;
+            rec = group_end;
         }
         bits++;
```

### walk23-group-record-entry

Use a typed outer group and split the indirect call operands to check whether the two live-range changes interact.

Full unit 69 / 2245 / 428 of 416 B.
Individual link 69 / 2105 / 428 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2950,10 +2950,13 @@
     typedef struct {u32 v1, model;} Tail;
     typedef struct {u32 v0; Tail tail;} Record;
+    typedef struct {Record entries[32];} Group;
+    PS1_LAYOUT(Group, 384);
     PS1_LAYOUT(Tail, 8);
     PS1_LAYOUT(Record, 12);
     u32 *spad = MEMMAP_PTR(SCRATCHPAD(0x100)); /* the vector at 0x140 (words 0x10, 0x11), its pad halfword 0x146 */
     u32 *bits = block;
-    Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
-    Record *end = rec + 2048;
+    Group *group = PS1_P(Group, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
+    Group *end = group + 64;
     u32 *fns = &D_80089890[mode * 4];

@@ -2963,4 +2966,5 @@

         if (word != 0) {
+            Record *rec = group->entries;
             Record *group_end = rec + 32;

@@ -2969,5 +2973,5 @@
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2992,14 +2996,17 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    {
+                        u32 entry = fns[packed >> 31];
+                        u8 *data = PS1_KUSEG_P(u8, packed & address_mask);
+                        PS1_FN(ModelFn, entry)(data, out[2]);
+                    }
                 }
                 word = (u32)word << 1;
                 rec++;
             } while (rec < group_end);
-        } else {
-            rec += 32;
-        }
+        }
+        group++;
         bits++;
-    } while (rec < end);
+    } while (group < end);
 }
 #else
```

### walk23-next-group

Advance an independent group cursor in steps of 32. Keep the active entry and group boundary live across the indirect call.

Full unit 34 / 1222 / 420 of 416 B.
Individual link 34 / 1082 / 420 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2955,19 +2955,21 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
+    Record *group_end = rec;
     u32 *fns = &D_80089890[mode * 4];

     bits[0] &= 0x7FFFFFFF;
     do {
-        s32 word = bits[0];
+        s32 word;
+        group_end += 32;
+        word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2992,5 +2994,5 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
                 }
                 word = (u32)word << 1;
@@ -2998,5 +3000,5 @@
             } while (rec < group_end);
         } else {
-            rec += 32;
+            rec = group_end;
         }
         bits++;
```

### walk2340-empty-advance

Advance the cursor from its current group on the empty arm. Target mode01 +0x15c adds 32 records directly while the prior group-entry form copies the saved end.

Full unit 17 / 1174 / 416 of 416 B.
Individual link 15 / 1164 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2955,4 +2955,5 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
@@ -2960,14 +2961,14 @@
     bits[0] &= 0x7FFFFFFF;
     do {
+        Record *group_end = rec + 32;
+        const u32 *dispatch = fns;
         s32 word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2992,5 +2993,9 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    {
+                        u32 entry = dispatch[packed >> 31];
+                        u8 *data = PS1_KUSEG_P(u8, packed & address_mask);
+                        PS1_FN(ModelFn, entry)(data, out[2]);
+                    }
                 }
                 word = (u32)word << 1;
```

### walk2340-saved-address

Keep the selector in a separate local and consume the packed address in the callback. Target mode01 +0x13c masks the original word in the call delay slot.

Full unit 17 / 1174 / 416 of 416 B.
Individual link 15 / 1164 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2955,4 +2955,5 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
@@ -2960,14 +2961,14 @@
     bits[0] &= 0x7FFFFFFF;
     do {
+        Record *group_end = rec + 32;
+        const u32 *dispatch = fns;
         s32 word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2992,5 +2993,9 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    {
+                        u32 selector = packed >> 31;
+                        packed &= address_mask;
+                        PS1_FN(ModelFn, dispatch[selector])(PS1_KUSEG_P(u8, packed), out[2]);
+                    }
                 }
                 word = (u32)word << 1;
@@ -2998,5 +3003,5 @@
             } while (rec < group_end);
         } else {
-            rec += 32;
+            rec = group_end;
         }
         bits++;
```

### walk2340-selector-address

Use the sign as a dispatch-table offset, separating the address of the selected callback from the masked data argument. At mode01 +0x11c the loaded packet word outlives the selector.

Full unit 19 / 1879 / 416 of 416 B.
Individual link 17 / 1869 / 416 of 416 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2955,4 +2955,5 @@
     u32 *bits = block;
     Record *rec = PS1_P(Record, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)));
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
     Record *end = rec + 2048;
     u32 *fns = &D_80089890[mode * 4];
@@ -2960,14 +2961,14 @@
     bits[0] &= 0x7FFFFFFF;
     do {
+        Record *group_end = rec + 32;
+        const u32 *dispatch = fns;
         s32 word = bits[0];

         if (word != 0) {
-            Record *group_end = rec + 32;
-
             bits[0] = 0;
             do {
                 if (word < 0) {
                     Tail *tail = &rec->tail;
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
                     s32 out[3];
                     u32 *p;
@@ -2992,5 +2993,9 @@
                     }
                     packed = *p;
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    {
+                        const u32 *entry = dispatch + ((s32)packed < 0);
+                        u8 *data = PS1_KUSEG_P(u8, packed & address_mask);
+                        PS1_FN(ModelFn, *entry)(data, out[2]);
+                    }
                 }
                 word = (u32)word << 1;
@@ -2998,5 +3003,5 @@
             } while (rec < group_end);
         } else {
-            rec += 32;
+            rec = group_end;
         }
         bits++;
```

## Tile_draw_by_depth

### depth-lwc-z

Give the GTE a memory operand for the z vector transfer to test address formation and the queue-load delay slot.

Full unit 25 / 830 / 420 of 424 B.
Individual link 19 / 795 / 420 of 424 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -675,5 +675,5 @@
     v.pad = 0;
     gte_lwc2(0, &v, 0);
-    gte_lwc2(1, &v, 4);
+    gte_lwc2_m(1, &v, 4);
     fog = MEMMAP_PTR(SCRATCHPAD(0x130)); /* the original's two instructions of load delay (no gte_ld_wait) */
     gte_mvmva(1, 0, 0, 0, 0);
```

### depth-lwc-first

Give the GTE a memory operand for the first vector transfer to test address formation and the queue-load delay slot.

Full unit 27 / 1140 / 420 of 424 B.
Individual link 21 / 1105 / 420 of 424 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -674,5 +674,5 @@
     v.vy = -((u32)(tile & 0x1F00) >> 1);
     v.pad = 0;
-    gte_lwc2(0, &v, 0);
+    gte_lwc2_m(0, &v, 0);
     gte_lwc2(1, &v, 4);
     fog = MEMMAP_PTR(SCRATCHPAD(0x130)); /* the original's two instructions of load delay (no gte_ld_wait) */
```

### depth-lwc-both

Give the GTE a memory operand for the both vector transfer to test address formation and the queue-load delay slot.

Full unit 23 / 835 / 416 of 424 B.
Individual link 24 / 975 / 416 of 424 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -674,6 +674,6 @@
     v.vy = -((u32)(tile & 0x1F00) >> 1);
     v.pad = 0;
-    gte_lwc2(0, &v, 0);
-    gte_lwc2(1, &v, 4);
+    gte_lwc2_m(0, &v, 0);
+    gte_lwc2_m(1, &v, 4);
     fog = MEMMAP_PTR(SCRATCHPAD(0x130)); /* the original's two instructions of load delay (no gte_ld_wait) */
     gte_mvmva(1, 0, 0, 0, 0);
```

### depth22-flag

Separate the unsigned draw ID at entry from the table-selection input. The original keeps its copy through the depth branches at 0x1614 and 0x166c. Check the sign test and queued low half independently.

Full unit 28 / 1280 / 420 of 424 B.
Individual link 22 / 1245 / 420 of 424 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -678,5 +678,5 @@
     fog = MEMMAP_PTR(SCRATCHPAD(0x130)); /* the original's two instructions of load delay (no gte_ld_wait) */
     gte_mvmva(1, 0, 0, 0, 0);
-    if ((s8)tile < 0) {
+    if (tile & 0x80) {
         tab = PS1_P(u8, D_80139F04[(((u32)tile << 1) & 0xF8) >> 2]);
     } else {
```

### depth22-half

Separate the unsigned draw ID at entry from the table-selection input. The original keeps its copy through the depth branches at 0x1614 and 0x166c. Check the sign test and queued low half independently.

Full unit 19 / 690 / 424 of 424 B.
Individual link 14 / 525 / 424 of 424 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -669,4 +669,5 @@
     s32 depth;
     u32 *fog;
+    u16 drawTile = (u16)tile;

     v.vx = (x * 0x200) - 0x7F00;
@@ -689,13 +690,13 @@
     if (depth >= 0x1C21) {
         p = *(u32 *)(tab + 0x20);
-        tile &= 0x7FFF;
+        drawTile &= 0x7FFF;
     } else if (depth >= 0xAF1) {
         p = *(u32 *)(tab + 0x1C);
-        tile &= 0x7FFF;
+        drawTile &= 0x7FFF;
     } else if (depth < 0x401) {
         u32 n = D_8009886C[0];

         if (n < 0x80) {
-            D_800BBE50[n] = ((u32)x << 24) | ((u32)y << 16) | (tile & 0xFFFF);
+            D_800BBE50[n] = ((u32)x << 24) | ((u32)y << 16) | (drawTile & 0xFFFF);
             D_8009886C[0] = n + 1;
         }
@@ -706,5 +707,5 @@
     fog[2] = Fog_depth_factors[(mac[2] / 512) & 0x1F] << 16; /* the fog word, scratchpad 0x138 */
     gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x1C)));
-    Tile_draw(PS1_P(u8, p) + 8, &v, tile & 0xFFFF);
+    Tile_draw(PS1_P(u8, p) + 8, &v, drawTile & 0xFFFF);
     gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x30)));
 }
```

### depth22-queue-flag

Separate the unsigned draw ID at entry from the table-selection input. The original keeps its copy through the depth branches at 0x1614 and 0x166c. Check the sign test and queued low half independently.

Full unit 28 / 1280 / 420 of 424 B.
Individual link 22 / 1245 / 420 of 424 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -669,4 +669,5 @@
     s32 depth;
     u32 *fog;
+    u32 drawTile = (u32)tile;

     v.vx = (x * 0x200) - 0x7F00;
@@ -678,5 +679,5 @@
     fog = MEMMAP_PTR(SCRATCHPAD(0x130)); /* the original's two instructions of load delay (no gte_ld_wait) */
     gte_mvmva(1, 0, 0, 0, 0);
-    if ((s8)tile < 0) {
+    if (tile & 0x80) {
         tab = PS1_P(u8, D_80139F04[(((u32)tile << 1) & 0xF8) >> 2]);
     } else {
@@ -689,13 +690,13 @@
     if (depth >= 0x1C21) {
         p = *(u32 *)(tab + 0x20);
-        tile &= 0x7FFF;
+        drawTile &= 0x7FFF;
     } else if (depth >= 0xAF1) {
         p = *(u32 *)(tab + 0x1C);
-        tile &= 0x7FFF;
+        drawTile &= 0x7FFF;
     } else if (depth < 0x401) {
         u32 n = D_8009886C[0];

         if (n < 0x80) {
-            D_800BBE50[n] = ((u32)x << 24) | ((u32)y << 16) | (tile & 0xFFFF);
+            D_800BBE50[n] = ((u32)x << 24) | ((u32)y << 16) | (drawTile & 0xFFFF);
             D_8009886C[0] = n + 1;
         }
@@ -706,5 +707,5 @@
     fog[2] = Fog_depth_factors[(mac[2] / 512) & 0x1F] << 16; /* the fog word, scratchpad 0x138 */
     gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x1C)));
-    Tile_draw(PS1_P(u8, p) + 8, &v, tile & 0xFFFF);
+    Tile_draw(PS1_P(u8, p) + 8, &v, drawTile & 0xFFFF);
     gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x30)));
 }
```

### depth22-half-flag

Separate the unsigned draw ID at entry from the table-selection input. The original keeps its copy through the depth branches at 0x1614 and 0x166c. Check the sign test and queued low half independently.

Full unit 21 / 1140 / 424 of 424 B.
Individual link 15 / 970 / 424 of 424 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -669,4 +669,5 @@
     s32 depth;
     u32 *fog;
+    u16 drawTile = (u16)tile;

     v.vx = (x * 0x200) - 0x7F00;
@@ -678,5 +679,5 @@
     fog = MEMMAP_PTR(SCRATCHPAD(0x130)); /* the original's two instructions of load delay (no gte_ld_wait) */
     gte_mvmva(1, 0, 0, 0, 0);
-    if ((s8)tile < 0) {
+    if (tile & 0x80) {
         tab = PS1_P(u8, D_80139F04[(((u32)tile << 1) & 0xF8) >> 2]);
     } else {
@@ -689,13 +690,13 @@
     if (depth >= 0x1C21) {
         p = *(u32 *)(tab + 0x20);
-        tile &= 0x7FFF;
+        drawTile &= 0x7FFF;
     } else if (depth >= 0xAF1) {
         p = *(u32 *)(tab + 0x1C);
-        tile &= 0x7FFF;
+        drawTile &= 0x7FFF;
     } else if (depth < 0x401) {
         u32 n = D_8009886C[0];

         if (n < 0x80) {
-            D_800BBE50[n] = ((u32)x << 24) | ((u32)y << 16) | (tile & 0xFFFF);
+            D_800BBE50[n] = ((u32)x << 24) | ((u32)y << 16) | (drawTile & 0xFFFF);
             D_8009886C[0] = n + 1;
         }
@@ -706,5 +707,5 @@
     fog[2] = Fog_depth_factors[(mac[2] / 512) & 0x1F] << 16; /* the fog word, scratchpad 0x138 */
     gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x1C)));
-    Tile_draw(PS1_P(u8, p) + 8, &v, tile & 0xFFFF);
+    Tile_draw(PS1_P(u8, p) + 8, &v, drawTile & 0xFFFF);
     gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x30)));
 }
```

### depth22-unsigned

Separate the unsigned draw ID at entry from the table-selection input. The original keeps its copy through the depth branches at 0x1614 and 0x166c. Check the sign test and queued low half independently.

Full unit 31 / 945 / 424 of 424 B.
Individual link 26 / 780 / 424 of 424 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -669,4 +669,5 @@
     s32 depth;
     u32 *fog;
+    u32 drawTile = (u32)tile;

     v.vx = (x * 0x200) - 0x7F00;
@@ -689,8 +690,8 @@
     if (depth >= 0x1C21) {
         p = *(u32 *)(tab + 0x20);
-        tile &= 0x7FFF;
+        drawTile &= 0x7FFF;
     } else if (depth >= 0xAF1) {
         p = *(u32 *)(tab + 0x1C);
-        tile &= 0x7FFF;
+        drawTile &= 0x7FFF;
     } else if (depth < 0x401) {
         u32 n = D_8009886C[0];
@@ -706,5 +707,5 @@
     fog[2] = Fog_depth_factors[(mac[2] / 512) & 0x1F] << 16; /* the fog word, scratchpad 0x138 */
     gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x1C)));
-    Tile_draw(PS1_P(u8, p) + 8, &v, tile & 0xFFFF);
+    Tile_draw(PS1_P(u8, p) + 8, &v, drawTile & 0xFFFF);
     gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x30)));
 }
```

### depth22-queue

Separate the unsigned draw ID at entry from the table-selection input. The original keeps its copy through the depth branches at 0x1614 and 0x166c. Check the sign test and queued low half independently.

Full unit 24 / 820 / 420 of 424 B.
Individual link 18 / 785 / 420 of 424 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -669,4 +669,5 @@
     s32 depth;
     u32 *fog;
+    u32 drawTile = (u32)tile;

     v.vx = (x * 0x200) - 0x7F00;
@@ -689,13 +690,13 @@
     if (depth >= 0x1C21) {
         p = *(u32 *)(tab + 0x20);
-        tile &= 0x7FFF;
+        drawTile &= 0x7FFF;
     } else if (depth >= 0xAF1) {
         p = *(u32 *)(tab + 0x1C);
-        tile &= 0x7FFF;
+        drawTile &= 0x7FFF;
     } else if (depth < 0x401) {
         u32 n = D_8009886C[0];

         if (n < 0x80) {
-            D_800BBE50[n] = ((u32)x << 24) | ((u32)y << 16) | (tile & 0xFFFF);
+            D_800BBE50[n] = ((u32)x << 24) | ((u32)y << 16) | (drawTile & 0xFFFF);
             D_8009886C[0] = n + 1;
         }
@@ -706,5 +707,5 @@
     fog[2] = Fog_depth_factors[(mac[2] / 512) & 0x1F] << 16; /* the fog word, scratchpad 0x138 */
     gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x1C)));
-    Tile_draw(PS1_P(u8, p) + 8, &v, tile & 0xFFFF);
+    Tile_draw(PS1_P(u8, p) + 8, &v, drawTile & 0xFFFF);
     gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x30)));
 }
```

## func_8004B414

### fixed-multiply

Change the signed reload/scale of each corrected coordinate and its lifetime through the preceding halfword store.

Full unit 24 / 1635 / 408 of 440 B.
Individual link 23 / 1630 / 408 of 440 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1432,13 +1432,13 @@
         if (r & 0x300) {
             *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) * 65536;
         }
         if (r & 0xC00) {
             *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) * 65536;
         }
         if (r & 0x3000) {
             *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) * 65536;
         }
         if (*(s8 *)(rec + 0x74) != 2) {
```

### fixed-snapshot

Change the signed reload/scale of each corrected coordinate and its lifetime through the preceding halfword store.

Full unit 24 / 1635 / 408 of 440 B.
Individual link 23 / 1630 / 408 of 440 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1432,13 +1432,13 @@
         if (r & 0x300) {
             *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            *(s32 *)(rec + 0x1C) = (u32)*(u16 *)(rec + 0x14) << 16;
         }
         if (r & 0xC00) {
             *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            *(s32 *)(rec + 0x24) = (u32)*(u16 *)(rec + 0x18) << 16;
         }
         if (r & 0x3000) {
             *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            *(s32 *)(rec + 0x20) = (u32)*(u16 *)(rec + 0x16) << 16;
         }
         if (*(s8 *)(rec + 0x74) != 2) {
```

### fixed-unsigned

Change the signed reload/scale of each corrected coordinate and its lifetime through the preceding halfword store.

Full unit 24 / 1635 / 408 of 440 B.
Individual link 23 / 1630 / 408 of 440 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1432,13 +1432,13 @@
         if (r & 0x300) {
             *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            *(s32 *)(rec + 0x1C) = (u32)SPAD16(0xC0) << 16;
         }
         if (r & 0xC00) {
             *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            *(s32 *)(rec + 0x24) = (u32)SPAD16(0xC4) << 16;
         }
         if (r & 0x3000) {
             *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            *(s32 *)(rec + 0x20) = (u32)SPAD16(0xC2) << 16;
         }
         if (*(s8 *)(rec + 0x74) != 2) {
```

### collision-positive-first-copy

Combine the positive-first branch and halfword copies to check the load after the actor store at 0x2ea8.

Full unit 36 / 3675 / 444 of 440 B.
Individual link 35 / 3670 / 444 of 440 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1426,23 +1426,23 @@
     /* PS1-layout: the actor record's position +0x14, target +0x2C and mode byte +0x74 */
     r = Map_collide_move((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag);
-    if (r == 0) {
-        return r;
-    }
     if (r > 0) {
         if (r & 0x300) {
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            __builtin_memcpy(rec + 0x14, MEMMAP_PTR(SCRATCHPAD(0xC0)), sizeof(s16));
+            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) * 65536;
         }
         if (r & 0xC00) {
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            __builtin_memcpy(rec + 0x18, MEMMAP_PTR(SCRATCHPAD(0xC4)), sizeof(s16));
+            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) * 65536;
         }
         if (r & 0x3000) {
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            __builtin_memcpy(rec + 0x16, MEMMAP_PTR(SCRATCHPAD(0xC2)), sizeof(s16));
+            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) * 65536;
         }
         if (*(s8 *)(rec + 0x74) != 2) {
             rec[0x74] = SPAD8(0xF6);
         }
+        return r;
+    }
+    if (r == 0) {
         return r;
     }
```

### collision-negative-first

Place the rollback before the positive corrections, sharing the final zero return. Compare the result register and zero-exit delay at 0x2e80.

Full unit 86 / 6580 / 408 of 440 B.
Individual link 85 / 6575 / 408 of 440 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1426,19 +1426,41 @@
     /* PS1-layout: the actor record's position +0x14, target +0x2C and mode byte +0x74 */
     r = Map_collide_move((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag);
-    if (r == 0) {
-        return r;
-    }
-    if (r > 0) {
+    if (r < 0) {
+        if (flag != 0) {
+            s32 mode = *(s8 *)(rec + 0x74);
+            s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
+            u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);
+
+            *(u16 *)(rec + 0x48) = 0;
+            *(u16 *)(rec + 0x44) = 0;
+            *(u16 *)(rec + 0x14) = h2C;
+            *(u16 *)(rec + 0x18) = h30;
+            *(s32 *)(rec + 0x1C) = w34;
+            *(s32 *)(rec + 0x24) = w3C;
+            if (mode != 0) {
+                rec[0x74] = 0;
+                *(u16 *)(rec + 0x46) = 0;
+                *(u16 *)(rec + 0x16) = *(u16 *)(rec + 0x2E);
+                *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38);
+            }
+        } else {
+            *(SVECTOR *)(rec + 0x14) = *(SVECTOR *)(rec + 0x2C);
+            *(s32 *)(rec + 0x1C) = *(s32 *)(rec + 0x34);
+            *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38);
+            *(s32 *)(rec + 0x24) = *(s32 *)(rec + 0x3C);
+            *(s32 *)(rec + 0x28) = *(s32 *)(rec + 0x40);
+        }
+    } else if (r > 0) {
         if (r & 0x300) {
             *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) * 65536;
         }
         if (r & 0xC00) {
             *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) * 65536;
         }
         if (r & 0x3000) {
             *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) * 65536;
         }
         if (*(s8 *)(rec + 0x74) != 2) {
@@ -1446,28 +1468,4 @@
         }
         return r;
-    }
-    if (flag != 0) {
-        s32 mode = *(s8 *)(rec + 0x74);
-        s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
-        u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);
-
-        *(u16 *)(rec + 0x48) = 0;
-        *(u16 *)(rec + 0x44) = 0;
-        *(u16 *)(rec + 0x14) = h2C;
-        *(u16 *)(rec + 0x18) = h30;
-        *(s32 *)(rec + 0x1C) = w34;
-        *(s32 *)(rec + 0x24) = w3C;
-        if (mode != 0) {
-            rec[0x74] = 0;
-            *(u16 *)(rec + 0x46) = 0;
-            *(u16 *)(rec + 0x16) = *(u16 *)(rec + 0x2E);
-            *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38);
-        }
-    } else {
-        *(SVECTOR *)(rec + 0x14) = *(SVECTOR *)(rec + 0x2C);
-        *(s32 *)(rec + 0x1C) = *(s32 *)(rec + 0x34);
-        *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38);
-        *(s32 *)(rec + 0x24) = *(s32 *)(rec + 0x3C);
-        *(s32 *)(rec + 0x28) = *(s32 *)(rec + 0x40);
     }
     return r;
```

### collision-copy-axis

Copy each corrected halfword by value before reading its 16.16 source, exposing the alias relationship at 0x2ea8.

Full unit 33 / 3470 / 444 of 440 B.
Individual link 32 / 3465 / 444 of 440 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1431,14 +1431,14 @@
     if (r > 0) {
         if (r & 0x300) {
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            __builtin_memcpy(rec + 0x14, MEMMAP_PTR(SCRATCHPAD(0xC0)), sizeof(s16));
+            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) * 65536;
         }
         if (r & 0xC00) {
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            __builtin_memcpy(rec + 0x18, MEMMAP_PTR(SCRATCHPAD(0xC4)), sizeof(s16));
+            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) * 65536;
         }
         if (r & 0x3000) {
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            __builtin_memcpy(rec + 0x16, MEMMAP_PTR(SCRATCHPAD(0xC2)), sizeof(s16));
+            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) * 65536;
         }
         if (*(s8 *)(rec + 0x74) != 2) {
```

### collision-positive-first

Give the positive axis updates first fallthrough and sink the zero exit ahead of rollback; examine the branch delay at 0x2e84.

Full unit 27 / 1840 / 408 of 440 B.
Individual link 26 / 1835 / 408 of 440 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1426,23 +1426,23 @@
     /* PS1-layout: the actor record's position +0x14, target +0x2C and mode byte +0x74 */
     r = Map_collide_move((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag);
-    if (r == 0) {
-        return r;
-    }
     if (r > 0) {
         if (r & 0x300) {
             *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) * 65536;
         }
         if (r & 0xC00) {
             *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) * 65536;
         }
         if (r & 0x3000) {
             *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) * 65536;
         }
         if (*(s8 *)(rec + 0x74) != 2) {
             rec[0x74] = SPAD8(0xF6);
         }
+        return r;
+    }
+    if (r == 0) {
         return r;
     }
```

### collision-copy-fixed

Copy both halfword and scaled word by value to test if the signed reload survives at 0x2ea8.

Full unit 59 / 4686 / 504 of 440 B.
Individual link 58 / 4681 / 504 of 440 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1431,14 +1431,23 @@
     if (r > 0) {
         if (r & 0x300) {
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            __builtin_memcpy(rec + 0x14, MEMMAP_PTR(SCRATCHPAD(0xC0)), sizeof(s16));
+            {
+                s32 fixed = SPAD16S(0xC0) * 65536;
+                __builtin_memcpy(rec + 0x1C, &fixed, sizeof(fixed));
+            }
         }
         if (r & 0xC00) {
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            __builtin_memcpy(rec + 0x18, MEMMAP_PTR(SCRATCHPAD(0xC4)), sizeof(s16));
+            {
+                s32 fixed = SPAD16S(0xC4) * 65536;
+                __builtin_memcpy(rec + 0x24, &fixed, sizeof(fixed));
+            }
         }
         if (r & 0x3000) {
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            __builtin_memcpy(rec + 0x16, MEMMAP_PTR(SCRATCHPAD(0xC2)), sizeof(s16));
+            {
+                s32 fixed = SPAD16S(0xC2) * 65536;
+                __builtin_memcpy(rec + 0x20, &fixed, sizeof(fixed));
+            }
         }
         if (*(s8 *)(rec + 0x74) != 2) {
```

### collision-position-fields

Use the declared SVECTOR axes for actor and scratch positions to test the displacement-zero load at 0x2e9c.

Full unit 25 / 2065 / 424 of 440 B.
Individual link 24 / 2060 / 424 of 440 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1431,14 +1431,14 @@
     if (r > 0) {
         if (r & 0x300) {
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            ((SVECTOR *)(rec + 0x14))->vx = ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vx;
+            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) * 65536;
         }
         if (r & 0xC00) {
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            ((SVECTOR *)(rec + 0x14))->vz = ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vz;
+            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) * 65536;
         }
         if (r & 0x3000) {
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            ((SVECTOR *)(rec + 0x14))->vy = ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->vy;
+            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) * 65536;
         }
         if (*(s8 *)(rec + 0x74) != 2) {
```

## Moji_frame_step

### phase-dispatch-read

Qualify the dispatch byte alone to separate its load from the opening-path increment.

Full unit 28 / 1920 / 300 of 304 B.
Individual link 28 / 1920 / 300 of 304 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8370,5 +8370,5 @@
 #ifdef NON_MATCHING
 void Moji_frame_step(MojiSlot *slot) {
-    switch (slot->b7D) {
+    switch (((volatile MojiSlot *)slot)->b7D) {
     case 0: {
         u32 t, gp;
```

### phase-byte-reload

Use a qualified byte lvalue to model the second observed load at 132a0, without changing the dispatch read.

Full unit 26 / 1815 / 296 of 304 B.
Individual link 26 / 1815 / 296 of 304 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8375,5 +8375,5 @@
         s32 hw0, hh0, hw1, hh1, hw2, hh2, hw3, hh3, wc0, hc0, wc1, hc1;

-        slot->b7D += 2;
+        ((volatile MojiSlot *)slot)->b7D += 2;
         slot->flags |= 0x06000000;
         PS1_ORDER();
```

### frame19-staged-script

Load the script after the phase increment, store the height first and derive width from it; observe the halfword reload at 0x132dc.

Full unit 17 / 1445 / 300 of 304 B.
Individual link 17 / 1445 / 300 of 304 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8371,27 +8371,20 @@
         s32 hw0, hh0, hw1, hh1, hw2, hh2, hw3, hh3, wc0, hc0, wc1, hc1;

+        u32 flags = slot->flags;
+        u32 script;
         slot->b7D += 2;
-        slot->flags |= 0x06000000;
-        PS1_ORDER();
-        t = PS1_P(u8, slot->w6C)[2];
-        PS1_ORDER();
+        script = slot->w6C;
+        slot->flags = flags | 0x06000000;
+        t = PS1_P(u8, script)[2];
         slot->w6C += 3;
-        PS1_ORDER();
         gp = D_80098A58;
-        PS1_ORDER();
         slot->hB6 = t;
-        slot->hB4 = t;
-        PS1_ORDER();
-        hw0 = slot->hB4;
-        PS1_ORDER();
+        slot->hB4 = slot->hB6;
+        hw0 = -slot->hB4;
         D_80098A58 = gp | 0x200000;
-        PS1_ORDER();
-        hh0 = slot->hB6;
+        hh0 = -slot->hB6;
         wc0 = slot->wcells;
-        PS1_ORDER();
-        slot->quad[0] = -hw0;
-        PS1_ORDER();
-        slot->quad[1] = -hh0;
-        PS1_ORDER();
+        slot->quad[0] = hw0;
+        slot->quad[1] = hh0;
         hw1 = slot->hB4;
         hh1 = slot->hB6;
```

### frame19-phase-flags

Model the independent phase and flag loads before the opening stores at 0x132a0 through 0x132b8.

Full unit 14 / 1240 / 292 of 304 B.
Individual link 14 / 1240 / 292 of 304 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8371,27 +8371,22 @@
         s32 hw0, hh0, hw1, hh1, hw2, hh2, hw3, hh3, wc0, hc0, wc1, hc1;

-        slot->b7D += 2;
-        slot->flags |= 0x06000000;
-        PS1_ORDER();
-        t = PS1_P(u8, slot->w6C)[2];
-        PS1_ORDER();
+        u32 flags;
+        u32 phase = slot->b7D;
+        u32 script;
+        flags = slot->flags;
+        slot->b7D = phase + 2;
+        script = slot->w6C;
+        slot->flags = flags | 0x06000000;
+        t = PS1_P(u8, script)[2];
         slot->w6C += 3;
-        PS1_ORDER();
         gp = D_80098A58;
-        PS1_ORDER();
         slot->hB6 = t;
-        slot->hB4 = t;
-        PS1_ORDER();
-        hw0 = slot->hB4;
-        PS1_ORDER();
+        slot->hB4 = slot->hB6;
+        hw0 = -slot->hB4;
         D_80098A58 = gp | 0x200000;
-        PS1_ORDER();
-        hh0 = slot->hB6;
+        hh0 = -slot->hB6;
         wc0 = slot->wcells;
-        PS1_ORDER();
-        slot->quad[0] = -hw0;
-        PS1_ORDER();
-        slot->quad[1] = -hh0;
-        PS1_ORDER();
+        slot->quad[0] = hw0;
+        slot->quad[1] = hh0;
         hw1 = slot->hB4;
         hh1 = slot->hB6;
```

### frame19-plain

Test the same opening with ordinary field accesses throughout the rest of the corner calculation.

Full unit 44 / 1585 / 304 of 304 B.
Individual link 42 / 1575 / 304 of 304 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8371,52 +8371,32 @@
         s32 hw0, hh0, hw1, hh1, hw2, hh2, hw3, hh3, wc0, hc0, wc1, hc1;

+        u32 flags = slot->flags;
+        u32 script = slot->w6C;
         slot->b7D += 2;
-        slot->flags |= 0x06000000;
-        PS1_ORDER();
-        t = PS1_P(u8, slot->w6C)[2];
-        PS1_ORDER();
+        slot->flags = flags | 0x06000000;
+        t = PS1_P(u8, script)[2];
         slot->w6C += 3;
-        PS1_ORDER();
         gp = D_80098A58;
-        PS1_ORDER();
-        slot->hB6 = t;
-        slot->hB4 = t;
-        PS1_ORDER();
-        hw0 = slot->hB4;
-        PS1_ORDER();
+        slot->hB6 = slot->hB4 = t;
+        hw0 = -slot->hB4;
         D_80098A58 = gp | 0x200000;
-        PS1_ORDER();
-        hh0 = slot->hB6;
+        hh0 = -slot->hB6;
         wc0 = slot->wcells;
-        PS1_ORDER();
-        slot->quad[0] = -hw0;
-        PS1_ORDER();
-        slot->quad[1] = -hh0;
-        PS1_ORDER();
+        slot->quad[0] = hw0;
+        slot->quad[1] = hh0;
         hw1 = slot->hB4;
         hh1 = slot->hB6;
-        PS1_ORDER();
         slot->quad[2] = hw1 + wc0 * 0xC;
-        PS1_ORDER();
         hw2 = slot->hB4;
-        PS1_ORDER();
         slot->quad[3] = -hh1;
-        PS1_ORDER();
         hc0 = slot->hcells;
-        PS1_ORDER();
         slot->quad[4] = -hw2;
-        PS1_ORDER();
         hh2 = slot->hB6;
         wc1 = slot->wcells;
-        PS1_ORDER();
         slot->quad[5] = hh2 + hc0 * 0xC;
-        PS1_ORDER();
         hw3 = slot->hB4;
         hc1 = slot->hcells;
-        PS1_ORDER();
         slot->quad[6] = hw3 + wc1 * 0xC;
-        PS1_ORDER();
         hh3 = slot->hB6;
-        PS1_ORDER();
         slot->quad[7] = hh3 + hc1 * 0xC;
         return;
```

### frame19-script-cursor

Separate advance of the script cursor from its byte read using the saved pre-advance address. Private scheduling control.

Full unit 52 / 2675 / 300 of 304 B.
Individual link 52 / 2675 / 300 of 304 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8371,27 +8371,20 @@
         s32 hw0, hh0, hw1, hh1, hw2, hh2, hw3, hh3, wc0, hc0, wc1, hc1;

+        u32 flags = slot->flags;
+        u32 script;
         slot->b7D += 2;
-        slot->flags |= 0x06000000;
-        PS1_ORDER();
-        t = PS1_P(u8, slot->w6C)[2];
-        PS1_ORDER();
+        script = slot->w6C;
+        slot->flags = flags | 0x06000000;
         slot->w6C += 3;
-        PS1_ORDER();
+        t = PS1_P(u8, script)[2];
         gp = D_80098A58;
-        PS1_ORDER();
         slot->hB6 = t;
-        slot->hB4 = t;
-        PS1_ORDER();
-        hw0 = slot->hB4;
-        PS1_ORDER();
+        slot->hB4 = slot->hB6;
+        hw0 = -slot->hB4;
         D_80098A58 = gp | 0x200000;
-        PS1_ORDER();
-        hh0 = slot->hB6;
+        hh0 = -slot->hB6;
         wc0 = slot->wcells;
-        PS1_ORDER();
-        slot->quad[0] = -hw0;
-        PS1_ORDER();
-        slot->quad[1] = -hh0;
-        PS1_ORDER();
+        slot->quad[0] = hw0;
+        slot->quad[1] = hh0;
         hw1 = slot->hB4;
         hh1 = slot->hB6;
```

### frame19-snapshots

Snapshot flags and the script pointer before the opening writes. Stage signed edge values before writing the first corner at 0x132f8.

Full unit 44 / 1585 / 304 of 304 B.
Individual link 42 / 1575 / 304 of 304 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8371,27 +8371,18 @@
         s32 hw0, hh0, hw1, hh1, hw2, hh2, hw3, hh3, wc0, hc0, wc1, hc1;

+        u32 flags = slot->flags;
+        u32 script = slot->w6C;
         slot->b7D += 2;
-        slot->flags |= 0x06000000;
-        PS1_ORDER();
-        t = PS1_P(u8, slot->w6C)[2];
-        PS1_ORDER();
+        slot->flags = flags | 0x06000000;
+        t = PS1_P(u8, script)[2];
         slot->w6C += 3;
-        PS1_ORDER();
         gp = D_80098A58;
-        PS1_ORDER();
-        slot->hB6 = t;
-        slot->hB4 = t;
-        PS1_ORDER();
-        hw0 = slot->hB4;
-        PS1_ORDER();
+        slot->hB6 = slot->hB4 = t;
+        hw0 = -slot->hB4;
         D_80098A58 = gp | 0x200000;
-        PS1_ORDER();
-        hh0 = slot->hB6;
+        hh0 = -slot->hB6;
         wc0 = slot->wcells;
-        PS1_ORDER();
-        slot->quad[0] = -hw0;
-        PS1_ORDER();
-        slot->quad[1] = -hh0;
-        PS1_ORDER();
+        slot->quad[0] = hw0;
+        slot->quad[1] = hh0;
         hw1 = slot->hB4;
         hh1 = slot->hB6;
```

## Mesh_draw_gouraud_quads

### mesh-quads-halfwords

Use memory-constrained vector transfers for the first vertex of the inner projection, separating its address from the record cursor.

Full unit 31 / 1360 / 464 of 484 B.
Individual link 31 / 1360 / 464 of 484 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3643,6 +3643,6 @@
                     SVECTOR *b_ = vt + ((w & 0xFF00) >> 8);
                     SVECTOR *c_ = vt + ((w >> 16) & 0xFF);
-                    gte_lwc2(0, a_, 0);
-                    gte_lwc2(1, a_, 4);
+                    gte_lwc2_m(0, a_, 0);
+                    gte_lwc2_m(1, a_, 4);
                     gte_lwc2(2, b_, 0);
                     gte_lwc2(3, b_, 4);
```

### mesh-quads-header-first

Load the buffer and face count before translating the face stream, freeing the incoming mesh argument at its final reference.

Full unit 31 / 1360 / 464 of 484 B.
Individual link 31 / 1360 / 464 of 484 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3617,7 +3617,7 @@
  * or'ed in (the quad code). */
 void Mesh_draw_gouraud_quads(MeshHdr *mesh, u32 *ot, u32 *verts) {
+    s32 buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
+    s32 n = mesh->nquad;
     MeshQuadRec *rec = PS1_KUSEG_P(MeshQuadRec, mesh->quads);
-    s32 n = mesh->nquad;
-    s32 buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
     SVECTOR *vt = PS1_KUSEG_P(SVECTOR, *verts);
     MeshQuad *p;
```

### mesh20-quads-all-bias-copy

Keep the selected colour word as a PS1 address across record advances (quad +4 origin at 0x7a88, triangle at 0x78d8). Advance the packet and packed-index addresses independently by the verified record size. Copy the signed bias again after writing the tag.

Full unit 39 / 2310 / 488 of 484 B.
Individual link 39 / 2310 / 488 of 484 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3626,4 +3626,8 @@
     u32 w;
     s32 t[2];
+    u32 colour_addr = PS1_A(&rec->prim[buf].rgb0);
+
+    u32 index_addr = PS1_A(&rec->idx);
+    u32 packet_addr = PS1_A(&rec->prim[buf]);

     w = rec->idx;
@@ -3637,6 +3641,6 @@
         if (n != 0) {
             do {
-                p = &rec->prim[buf];
-                w = rec->idx;
+                p = PS1_P(MeshQuad, packet_addr);
+                w = *PS1_P(u32, index_addr);
                 { /* MESH_RTPT3 written out: the macro's do-while inside the loop changes cc1's register allocation */
                     SVECTOR *a_ = vt + (w & 0xFF);
@@ -3668,12 +3672,18 @@
                     gte_ld_wait();
                     gte_avsz4();
-                    p->rgb1 = (p->rgb1 & 0xFFF8FFFF) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+                    *PS1_P(u32, colour_addr + 8) = (*PS1_P(u32, colour_addr + 8) & 0xFFF8FFFF) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
                     gte_swc2(7, &t[1], 0);
                     p->tag = tag_len | ot[t[1] - Draw_ot_bias];
                     PS1_ORDER(); /* the asm loads the bias again after the tag store: p can lie on Draw_ot_bias in ps1ram, the host compiler must not reuse the first load */
-                    ot[t[1] - Draw_ot_bias] = PS1_A(p) & addr_mask;
-                    p->rgb0 = col;
+                    {
+                        s32 bias;
+                        memcpy(&bias, &Draw_ot_bias, sizeof(bias));
+                        ot[t[1] - bias] = PS1_A(p) & addr_mask;
+                    }
+                    *PS1_P(u32, colour_addr) = col;
                 }
-                rec++;
+                colour_addr += sizeof(*rec);
+                index_addr += sizeof(*rec);
+                packet_addr += sizeof(*rec);
             } while (n != 0);
         }
```

### mesh20-quads-separate-colour

Keep the selected colour word as a PS1 address across record advances (quad +4 origin at 0x7a88, triangle at 0x78d8).

Full unit 31 / 875 / 480 of 484 B.
Individual link 31 / 875 / 480 of 484 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3626,4 +3626,5 @@
     u32 w;
     s32 t[2];
+    u32 colour_addr = PS1_A(&rec->prim[buf].rgb0);

     w = rec->idx;
@@ -3668,11 +3669,12 @@
                     gte_ld_wait();
                     gte_avsz4();
-                    p->rgb1 = (p->rgb1 & 0xFFF8FFFF) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+                    *PS1_P(u32, colour_addr + 8) = (*PS1_P(u32, colour_addr + 8) & 0xFFF8FFFF) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
                     gte_swc2(7, &t[1], 0);
                     p->tag = tag_len | ot[t[1] - Draw_ot_bias];
                     PS1_ORDER(); /* the asm loads the bias again after the tag store: p can lie on Draw_ot_bias in ps1ram, the host compiler must not reuse the first load */
                     ot[t[1] - Draw_ot_bias] = PS1_A(p) & addr_mask;
-                    p->rgb0 = col;
+                    *PS1_P(u32, colour_addr) = col;
                 }
+                colour_addr += sizeof(*rec);
                 rec++;
             } while (n != 0);
```

### mesh20-quads-all-addresses

Keep the selected colour word as a PS1 address across record advances (quad +4 origin at 0x7a88, triangle at 0x78d8). Advance the packet and packed-index addresses independently by the verified record size.

Full unit 36 / 2100 / 488 of 484 B.
Individual link 36 / 2100 / 488 of 484 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3626,4 +3626,8 @@
     u32 w;
     s32 t[2];
+    u32 colour_addr = PS1_A(&rec->prim[buf].rgb0);
+
+    u32 index_addr = PS1_A(&rec->idx);
+    u32 packet_addr = PS1_A(&rec->prim[buf]);

     w = rec->idx;
@@ -3637,6 +3641,6 @@
         if (n != 0) {
             do {
-                p = &rec->prim[buf];
-                w = rec->idx;
+                p = PS1_P(MeshQuad, packet_addr);
+                w = *PS1_P(u32, index_addr);
                 { /* MESH_RTPT3 written out: the macro's do-while inside the loop changes cc1's register allocation */
                     SVECTOR *a_ = vt + (w & 0xFF);
@@ -3668,12 +3672,14 @@
                     gte_ld_wait();
                     gte_avsz4();
-                    p->rgb1 = (p->rgb1 & 0xFFF8FFFF) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+                    *PS1_P(u32, colour_addr + 8) = (*PS1_P(u32, colour_addr + 8) & 0xFFF8FFFF) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
                     gte_swc2(7, &t[1], 0);
                     p->tag = tag_len | ot[t[1] - Draw_ot_bias];
                     PS1_ORDER(); /* the asm loads the bias again after the tag store: p can lie on Draw_ot_bias in ps1ram, the host compiler must not reuse the first load */
                     ot[t[1] - Draw_ot_bias] = PS1_A(p) & addr_mask;
-                    p->rgb0 = col;
+                    *PS1_P(u32, colour_addr) = col;
                 }
-                rec++;
+                colour_addr += sizeof(*rec);
+                index_addr += sizeof(*rec);
+                packet_addr += sizeof(*rec);
             } while (n != 0);
         }
```

### mesh20-quads-signed-bias-copy

Keep the selected colour word as a PS1 address across record advances (quad +4 origin at 0x7a88, triangle at 0x78d8). Copy the signed bias again after writing the tag.

Full unit 34 / 1085 / 480 of 484 B.
Individual link 34 / 1085 / 480 of 484 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3626,4 +3626,5 @@
     u32 w;
     s32 t[2];
+    u32 colour_addr = PS1_A(&rec->prim[buf].rgb0);

     w = rec->idx;
@@ -3668,11 +3669,16 @@
                     gte_ld_wait();
                     gte_avsz4();
-                    p->rgb1 = (p->rgb1 & 0xFFF8FFFF) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+                    *PS1_P(u32, colour_addr + 8) = (*PS1_P(u32, colour_addr + 8) & 0xFFF8FFFF) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
                     gte_swc2(7, &t[1], 0);
                     p->tag = tag_len | ot[t[1] - Draw_ot_bias];
                     PS1_ORDER(); /* the asm loads the bias again after the tag store: p can lie on Draw_ot_bias in ps1ram, the host compiler must not reuse the first load */
-                    ot[t[1] - Draw_ot_bias] = PS1_A(p) & addr_mask;
-                    p->rgb0 = col;
+                    {
+                        s32 bias;
+                        memcpy(&bias, &Draw_ot_bias, sizeof(bias));
+                        ot[t[1] - bias] = PS1_A(p) & addr_mask;
+                    }
+                    *PS1_P(u32, colour_addr) = col;
                 }
+                colour_addr += sizeof(*rec);
                 rec++;
             } while (n != 0);
```

## Moji_cmd_E4_answer_swap

### answer-pair

Model the two command operands as adjacent byte pairs to change the second pair's lifetime over the first dispatch.

Full unit 69 / 2265 / 632 of 636 B.
Individual link 60 / 2210 / 632 of 636 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -7687,6 +7687,6 @@
 s32 Moji_cmd_E4_answer_swap(MojiSlot *slot) {
     u32 text;
-    u8 a;
-    u8 b;
+    typedef struct { u8 id, arg; } Reply;
+    Reply next;
     u8 *entry;
     u8 old;
@@ -7722,9 +7722,8 @@
             slot->flags &= 0xFEFFFFFF;
             D_80098A58 &= 0xFFFD7FFF;
-            b = PS1_P(u8, slot->w6C)[4];
-            a = PS1_P(u8, slot->w6C)[3];
-            slot->sC2 = b;
+            next = *(Reply *)(PS1_P(u8, slot->w6C) + 3);
+            slot->sC2 = next.arg;
             func_8005382C(PS1_P(u8, slot->w6C)[1], text, PS1_P(u8, slot->w6C)[2]);
-            func_8005382C(a, text, b);
+            func_8005382C(next.id, text, next.arg);
             return 0;
         }
```

### answer21-cmd-cursor

At 0x11458 the shared answer tail owns the text address in s3 before the flag reload. Test incoming arm-local text snapshots, a common command cursor for the two saved reply bytes, widened reply locals, or a separate shared answer block.

Full unit 33 / 557 / 628 of 636 B.
Individual link 22 / 502 / 628 of 636 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -7685,4 +7685,5 @@
     u8 b;
     u8 *entry;
+    u8 *cmd;
     u8 old;
     s32 pad_low;
@@ -7717,6 +7718,7 @@
             slot->flags &= 0xFEFFFFFF;
             D_80098A58 &= 0xFFFD7FFF;
-            b = PS1_P(u8, slot->w6C)[4];
-            a = PS1_P(u8, slot->w6C)[3];
+            cmd = PS1_P(u8, slot->w6C);
+            b = cmd[4];
+            a = cmd[3];
             slot->sC2 = b;
             func_8005382C(PS1_P(u8, slot->w6C)[1], text, PS1_P(u8, slot->w6C)[2]);
```

### answer21-shared-jump

At 0x11458 the shared answer tail owns the text address in s3 before the flag reload. Test incoming arm-local text snapshots, a common command cursor for the two saved reply bytes, widened reply locals, or a separate shared answer block.

Full unit 33 / 557 / 628 of 636 B.
Individual link 22 / 502 / 628 of 636 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -7712,4 +7712,8 @@
             D_800B5600[((u8 *)&D_80098B2C)[1]] = old;
             Buster_levels_rebuild();
+        } else {
+            goto idle;
+        }
+        {
         answered:
             text = slot->w44;
@@ -7724,4 +7728,5 @@
             return 0;
         }
+    idle:
         if (D_8009899C != 0 && D_8009899C < D_800989D4) {
             Screen_fx_start(0, 0x20018);
```

### answer21-arm-text

At 0x11458 the shared answer tail owns the text address in s3 before the flag reload. Test incoming arm-local text snapshots, a common command cursor for the two saved reply bytes, widened reply locals, or a separate shared answer block.

Full unit 52 / 681 / 636 of 636 B.
Individual link 34 / 581 / 636 of 636 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -7703,4 +7703,5 @@
         if (slot->pad.w & 0x10080000) {
             Sound_queue_command(0x83, 1, 0);
+            text = slot->w44;
             goto answered;
         }
@@ -7712,6 +7713,6 @@
             D_800B5600[((u8 *)&D_80098B2C)[1]] = old;
             Buster_levels_rebuild();
+            text = slot->w44;
         answered:
-            text = slot->w44;
             slot->b79 = slot->b71;
             slot->flags &= 0xFEFFFFFF;
```

### answer21-arm-text-cmd

At 0x11458 the shared answer tail owns the text address in s3 before the flag reload. Test incoming arm-local text snapshots, a common command cursor for the two saved reply bytes, widened reply locals, or a separate shared answer block.

Full unit 52 / 681 / 636 of 636 B.
Individual link 34 / 581 / 636 of 636 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -7685,4 +7685,5 @@
     u8 b;
     u8 *entry;
+    u8 *cmd;
     u8 old;
     s32 pad_low;
@@ -7703,4 +7704,5 @@
         if (slot->pad.w & 0x10080000) {
             Sound_queue_command(0x83, 1, 0);
+            text = slot->w44;
             goto answered;
         }
@@ -7712,11 +7714,12 @@
             D_800B5600[((u8 *)&D_80098B2C)[1]] = old;
             Buster_levels_rebuild();
+            text = slot->w44;
         answered:
-            text = slot->w44;
             slot->b79 = slot->b71;
             slot->flags &= 0xFEFFFFFF;
             D_80098A58 &= 0xFFFD7FFF;
-            b = PS1_P(u8, slot->w6C)[4];
-            a = PS1_P(u8, slot->w6C)[3];
+            cmd = PS1_P(u8, slot->w6C);
+            b = cmd[4];
+            a = cmd[3];
             slot->sC2 = b;
             func_8005382C(PS1_P(u8, slot->w6C)[1], text, PS1_P(u8, slot->w6C)[2]);
```

### answer21-wide-reply

At 0x11458 the shared answer tail owns the text address in s3 before the flag reload. Test incoming arm-local text snapshots, a common command cursor for the two saved reply bytes, widened reply locals, or a separate shared answer block.

Full unit 52 / 681 / 636 of 636 B.
Individual link 34 / 581 / 636 of 636 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -7682,6 +7682,6 @@
 s32 Moji_cmd_E4_answer_swap(MojiSlot *slot) {
     u32 text;
-    u8 a;
-    u8 b;
+    u32 a;
+    u32 b;
     u8 *entry;
     u8 old;
@@ -7703,4 +7703,5 @@
         if (slot->pad.w & 0x10080000) {
             Sound_queue_command(0x83, 1, 0);
+            text = slot->w44;
             goto answered;
         }
@@ -7712,6 +7713,6 @@
             D_800B5600[((u8 *)&D_80098B2C)[1]] = old;
             Buster_levels_rebuild();
+            text = slot->w44;
         answered:
-            text = slot->w44;
             slot->b79 = slot->b71;
             slot->flags &= 0xFEFFFFFF;
```

## Map_trigger_lookup

### trigger-rot-first

Use the registered five-word rotation initializer and the three declared translation words; schedule the rot-first group first.

Full unit 52 / 1098 / 1144 of 1140 B.
Individual link 47 / 1073 / 1144 of 1140 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3658,5 +3658,4 @@
     SVECTOR rot;
     MATRIX m;
-    u32 *mw = (u32 *)&m; /* PS1-layout: the identity is set a word at a time, as the asm does (the pad halfword after m[2][2] cleared with it) */
     s32 n;

@@ -3664,12 +3663,6 @@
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
+    PS1_SET_MATRIX_ROT_WORDS(m, 0x1000, 0, 0x1000, 0, 0x1000);
+    m.t[0] = m.t[1] = m.t[2] = 0;
     RotMatrixY(*(s16 *)(rec + 0x56), &m); /* PS1-layout */
     fwd.vx = 0;
```

### trigger-trans-first

Use the registered five-word rotation initializer and the three declared translation words; schedule the trans-first group first.

Full unit 52 / 1167 / 1144 of 1140 B.
Individual link 47 / 1142 / 1144 of 1140 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3658,5 +3658,4 @@
     SVECTOR rot;
     MATRIX m;
-    u32 *mw = (u32 *)&m; /* PS1-layout: the identity is set a word at a time, as the asm does (the pad halfword after m[2][2] cleared with it) */
     s32 n;

@@ -3664,12 +3663,6 @@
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
+    m.t[0] = m.t[1] = m.t[2] = 0;
+    PS1_SET_MATRIX_ROT_WORDS(m, 0x1000, 0, 0x1000, 0, 0x1000);
     RotMatrixY(*(s16 *)(rec + 0x56), &m); /* PS1-layout */
     fwd.vx = 0;
```

### trigger36-source

Choose the position source before copying it to the probe to test the redundant box address in the 0x924c delay slot.

Full unit 60 / 2295 / 1100 of 1140 B.
Individual link 55 / 2270 / 1100 of 1140 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3723,9 +3723,6 @@
             part = PS1_P(u8, *(u32 *)(ent + 8)); /* PS1-layout */
             if (*(u16 *)(part + 4) >= 0x100) { /* PS1-layout */
-                if (*(u16 *)(part + 6) & 0x8000) { /* PS1-layout */
-                    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = mov;
-                } else {
-                    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = pos;
-                }
+                SVECTOR *point = (*(u16 *)(part + 6) & 0x8000) ? &mov : &pos; /* PS1-layout */
+                *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = *point;
                 if (PS1_FN(BoxTestFn, Map_box_tests[(*(u16 *)(part + 4) & 0xF0) >> 4])(box, SCRATCHPAD(0xC0)) != 0) { /* PS1-layout */
                     cnt = *(s32 *)(ent + 0xC); /* PS1-layout */
```

### trigger36-probe

Name the common probe destination before the branch to retain its address through the box test at 0x9298.

Full unit 60 / 1280 / 1128 of 1140 B.
Individual link 55 / 1255 / 1128 of 1140 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3723,8 +3723,9 @@
             part = PS1_P(u8, *(u32 *)(ent + 8)); /* PS1-layout */
             if (*(u16 *)(part + 4) >= 0x100) { /* PS1-layout */
+                SVECTOR *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
                 if (*(u16 *)(part + 6) & 0x8000) { /* PS1-layout */
-                    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = mov;
+                    *probe = mov;
                 } else {
-                    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = pos;
+                    *probe = pos;
                 }
                 if (PS1_FN(BoxTestFn, Map_box_tests[(*(u16 *)(part + 4) & 0xF0) >> 4])(box, SCRATCHPAD(0xC0)) != 0) { /* PS1-layout */
```

### trigger36-entry

Advance the entry pointer word and box base separately at 0x9330 and 0x9340 to test their exchanged saved registers.

Full unit 82 / 1626 / 1156 of 1140 B.
Individual link 78 / 1606 / 1156 of 1140 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3693,5 +3693,5 @@
     while (n-- != 0) {
         s32 tile;
-        u8 *cell, *list, *ent;
+        u8 *cell, *list, *ent, *entry_part;

         tile = Map_tile_by_index(((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[n]);
@@ -3709,5 +3709,6 @@
         org[1] = *(u16 *)(cell + 2); /* PS1-layout */
         org[2] = *(u16 *)(cell + 4); /* PS1-layout */
-        if (*(u32 *)(ent + 8) == 0) { /* PS1-layout */
+        entry_part = ent + 8; /* PS1-layout */
+        if (*(u32 *)entry_part == 0) { /* PS1-layout */
             continue;
         }
@@ -3721,5 +3722,5 @@
             box[2] = org[2] + *(u16 *)(ent + 4); /* PS1-layout */
             box[3] = org[2] + *(u16 *)(ent + 6); /* PS1-layout */
-            part = PS1_P(u8, *(u32 *)(ent + 8)); /* PS1-layout */
+            part = PS1_P(u8, *(u32 *)entry_part); /* PS1-layout */
             if (*(u16 *)(part + 4) >= 0x100) { /* PS1-layout */
                 if (*(u16 *)(part + 6) & 0x8000) { /* PS1-layout */
@@ -3729,5 +3730,5 @@
                 }
                 if (PS1_FN(BoxTestFn, Map_box_tests[(*(u16 *)(part + 4) & 0xF0) >> 4])(box, SCRATCHPAD(0xC0)) != 0) { /* PS1-layout */
-                    cnt = *(s32 *)(ent + 0xC); /* PS1-layout */
+                    cnt = *(s32 *)(entry_part + 4); /* PS1-layout */
                     q = part + 4; /* PS1-layout */
                     do {
@@ -3752,6 +3753,7 @@
                 }
             }
+            entry_part += 0x10; /* PS1-layout */
             ent += 0x10; /* PS1-layout */
-        } while (*(u32 *)(ent + 8) != 0); /* PS1-layout */
+        } while (*(u32 *)entry_part != 0); /* PS1-layout */
     }
     out->type = 0;
```

### trigger36-entry-source

Keep separate entry and part-word cursors and select the position source before the probe copy.

Full unit 97 / 3016 / 1112 of 1140 B.
Individual link 93 / 2996 / 1112 of 1140 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3693,5 +3693,5 @@
     while (n-- != 0) {
         s32 tile;
-        u8 *cell, *list, *ent;
+        u8 *cell, *list, *ent, *entry_part;

         tile = Map_tile_by_index(((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[n]);
@@ -3709,5 +3709,6 @@
         org[1] = *(u16 *)(cell + 2); /* PS1-layout */
         org[2] = *(u16 *)(cell + 4); /* PS1-layout */
-        if (*(u32 *)(ent + 8) == 0) { /* PS1-layout */
+        entry_part = ent + 8; /* PS1-layout */
+        if (*(u32 *)entry_part == 0) { /* PS1-layout */
             continue;
         }
@@ -3721,13 +3722,10 @@
             box[2] = org[2] + *(u16 *)(ent + 4); /* PS1-layout */
             box[3] = org[2] + *(u16 *)(ent + 6); /* PS1-layout */
-            part = PS1_P(u8, *(u32 *)(ent + 8)); /* PS1-layout */
+            part = PS1_P(u8, *(u32 *)entry_part); /* PS1-layout */
             if (*(u16 *)(part + 4) >= 0x100) { /* PS1-layout */
-                if (*(u16 *)(part + 6) & 0x8000) { /* PS1-layout */
-                    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = mov;
-                } else {
-                    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = pos;
-                }
+                SVECTOR *point = (*(u16 *)(part + 6) & 0x8000) ? &mov : &pos; /* PS1-layout */
+                *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = *point;
                 if (PS1_FN(BoxTestFn, Map_box_tests[(*(u16 *)(part + 4) & 0xF0) >> 4])(box, SCRATCHPAD(0xC0)) != 0) { /* PS1-layout */
-                    cnt = *(s32 *)(ent + 0xC); /* PS1-layout */
+                    cnt = *(s32 *)(entry_part + 4); /* PS1-layout */
                     q = part + 4; /* PS1-layout */
                     do {
@@ -3752,6 +3750,7 @@
                 }
             }
+            entry_part += 0x10; /* PS1-layout */
             ent += 0x10; /* PS1-layout */
-        } while (*(u32 *)(ent + 8) != 0); /* PS1-layout */
+        } while (*(u32 *)entry_part != 0); /* PS1-layout */
     }
     out->type = 0;
```

## Moji_cmd_CE_name_entry

### name-entry-signed-cursor

Use a signed loop index for the signed entry count and preserve the stored halfword.

Full unit 136 / 5744 / 1256 of 1316 B.
Individual link 132 / 5719 / 1256 of 1316 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6985,5 +6985,5 @@
 s32 Moji_cmd_CE_name_entry(MojiSlot *slot) {
     u32 buttons;
-    u16 i;
+    s32 i;
     s32 ret;
     u8 cur;
```

### name-entry-initial-flags

Reuse the initial flags word for the opening transition before any writes to the slot.

Full unit 48 / 868 / 1308 of 1316 B.
Individual link 41 / 833 / 1308 of 1316 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6985,4 +6985,5 @@
 s32 Moji_cmd_CE_name_entry(MojiSlot *slot) {
     u32 buttons;
+    u32 initial_flags = slot->flags;
     u16 i;
     s32 ret;
@@ -6991,8 +6992,8 @@
 #define NAME_CELL(k) PS1_P(u8, slot->w6C - ((s8)slot->b72 - (k)) * 3)
     ret = 0;
-    if (!(slot->flags & 0x1000000)) {
+    if (!(initial_flags & 0x1000000)) {
         u8 len;

-        slot->flags |= 0x1000000;
+        slot->flags = initial_flags | 0x1000000;
         slot->hBC = 0;
         slot->h86 = 0;
```

### name29-active-index-late

Test the zero entry predicate as the initial column at 0xfa78, the return value lifetime at 0xfad0, or the signed current-column test in the back-button path at 0xfc0c. active-index-late

Full unit 48 / 1355 / 1316 of 1316 B.
Individual link 33 / 1280 / 1316 of 1316 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6990,6 +6990,6 @@

 #define NAME_CELL(k) PS1_P(u8, slot->w6C - ((s8)slot->b72 - (k)) * 3)
-    ret = 0;
-    if (!(slot->flags & 0x1000000)) {
+    u32 active = slot->flags & 0x1000000;
+    if (!active) {
         u8 len;

@@ -7003,7 +7003,8 @@
         D_800986E0 = 0x60;
         D_800986E4 = 2;
-        for (i = 0; i < (s8)slot->b72; i++)
+        for (i = active; i < (s8)slot->b72; i++)
             NAME_CELL(i)[2] = D_8008D0AC[0];
     }
+    ret = 0;
     cur = slot->b71;
     buttons = slot->pad.w; /* the pad word (MojiSlot +0xB8/+0xBA union, user ruling 2026-11-18 (d)) */
```

### name29-signed-cursor

Test the zero entry predicate as the initial column at 0xfa78, the return value lifetime at 0xfad0, or the signed current-column test in the back-button path at 0xfc0c. signed-cursor

Full unit 48 / 868 / 1308 of 1316 B.
Individual link 41 / 833 / 1308 of 1316 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -7027,5 +7027,5 @@
         Sound_queue_command(0x82, 1, 0);
     } else if (buttons & 0x10800000) {
-        if (cur != 0)
+        if ((s8)cur != 0)
             slot->b71 = cur - 1;
         Sound_queue_command(0x83, 1, 0);
```

### name29-active-index-signed

Test the zero entry predicate as the initial column at 0xfa78, the return value lifetime at 0xfad0, or the signed current-column test in the back-button path at 0xfc0c. active-index-signed

Full unit 48 / 868 / 1308 of 1316 B.
Individual link 41 / 833 / 1308 of 1316 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6990,6 +6990,7 @@

 #define NAME_CELL(k) PS1_P(u8, slot->w6C - ((s8)slot->b72 - (k)) * 3)
+    u32 active = slot->flags & 0x1000000;
     ret = 0;
-    if (!(slot->flags & 0x1000000)) {
+    if (!active) {
         u8 len;

@@ -7003,5 +7004,5 @@
         D_800986E0 = 0x60;
         D_800986E4 = 2;
-        for (i = 0; i < (s8)slot->b72; i++)
+        for (i = active; i < (s8)slot->b72; i++)
             NAME_CELL(i)[2] = D_8008D0AC[0];
     }
@@ -7027,5 +7028,5 @@
         Sound_queue_command(0x82, 1, 0);
     } else if (buttons & 0x10800000) {
-        if (cur != 0)
+        if ((s8)cur != 0)
             slot->b71 = cur - 1;
         Sound_queue_command(0x83, 1, 0);
```

### name29-late-result

Test the zero entry predicate as the initial column at 0xfa78, the return value lifetime at 0xfad0, or the signed current-column test in the back-button path at 0xfc0c. late-result

Full unit 48 / 1355 / 1316 of 1316 B.
Individual link 33 / 1280 / 1316 of 1316 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6990,5 +6990,4 @@

 #define NAME_CELL(k) PS1_P(u8, slot->w6C - ((s8)slot->b72 - (k)) * 3)
-    ret = 0;
     if (!(slot->flags & 0x1000000)) {
         u8 len;
@@ -7006,4 +7005,5 @@
             NAME_CELL(i)[2] = D_8008D0AC[0];
     }
+    ret = 0;
     cur = slot->b71;
     buttons = slot->pad.w; /* the pad word (MojiSlot +0xB8/+0xBA union, user ruling 2026-11-18 (d)) */
```

### name29-active-index

Test the zero entry predicate as the initial column at 0xfa78, the return value lifetime at 0xfad0, or the signed current-column test in the back-button path at 0xfc0c. active-index

Full unit 48 / 868 / 1308 of 1316 B.
Individual link 41 / 833 / 1308 of 1316 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6990,6 +6990,7 @@

 #define NAME_CELL(k) PS1_P(u8, slot->w6C - ((s8)slot->b72 - (k)) * 3)
+    u32 active = slot->flags & 0x1000000;
     ret = 0;
-    if (!(slot->flags & 0x1000000)) {
+    if (!active) {
         u8 len;

@@ -7003,5 +7004,5 @@
         D_800986E0 = 0x60;
         D_800986E4 = 2;
-        for (i = 0; i < (s8)slot->b72; i++)
+        for (i = active; i < (s8)slot->b72; i++)
             NAME_CELL(i)[2] = D_8008D0AC[0];
     }
```

### name38-guarded-walk

Separate the first name-cell loop from the return-value lifetime at 0xfa78 and 0xfad0. Make the signed positive-length guard explicit before the first cell store.

Full unit 61 / 1781 / 1296 of 1316 B.
Individual link 54 / 1746 / 1296 of 1316 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -7003,6 +7003,11 @@
         D_800986E0 = 0x60;
         D_800986E4 = 2;
-        for (i = 0; i < (s8)slot->b72; i++)
-            NAME_CELL(i)[2] = D_8008D0AC[0];
+        i = 0;
+        if ((s8)slot->b72 > 0) {
+            do {
+                NAME_CELL(i)[2] = D_8008D0AC[0];
+                i++;
+            } while (i < (s8)slot->b72);
+        }
     }
     cur = slot->b71;
```

### name38-late-ret

Separate the first name-cell loop from the return-value lifetime at 0xfa78 and 0xfad0. Initialize the result after the optional initialization block.

Full unit 48 / 1355 / 1316 of 1316 B.
Individual link 33 / 1280 / 1316 of 1316 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6990,5 +6990,4 @@

 #define NAME_CELL(k) PS1_P(u8, slot->w6C - ((s8)slot->b72 - (k)) * 3)
-    ret = 0;
     if (!(slot->flags & 0x1000000)) {
         u8 len;
@@ -7006,4 +7005,5 @@
             NAME_CELL(i)[2] = D_8008D0AC[0];
     }
+    ret = 0;
     cur = slot->b71;
     buttons = slot->pad.w; /* the pad word (MojiSlot +0xB8/+0xBA union, user ruling 2026-11-18 (d)) */
```

### name38-local-cell

Separate the first name-cell loop from the return-value lifetime at 0xfa78 and 0xfad0. Give initialization its own signed word-sized cell index.

Full unit 61 / 1328 / 1300 of 1316 B.
Individual link 55 / 1293 / 1300 of 1316 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6993,4 +6993,5 @@
     if (!(slot->flags & 0x1000000)) {
         u8 len;
+        s32 cell;

         slot->flags |= 0x1000000;
@@ -7003,6 +7004,6 @@
         D_800986E0 = 0x60;
         D_800986E4 = 2;
-        for (i = 0; i < (s8)slot->b72; i++)
-            NAME_CELL(i)[2] = D_8008D0AC[0];
+        for (cell = 0; cell < (s8)slot->b72; cell++)
+            NAME_CELL(cell)[2] = D_8008D0AC[0];
     }
     cur = slot->b71;
```

## Mesh_draw_gouraud_tris

### mesh-tris-header-first

Load the buffer and face count before translating the face stream, freeing the incoming mesh argument at its final reference.

Full unit 49 / 1440 / 416 of 436 B.
Individual link 49 / 1440 / 416 of 436 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3547,7 +3547,7 @@
  * old entry's word in the tag, becomes the entry, and its first colour word is the colour word at scratchpad 0xE4. */
 void Mesh_draw_gouraud_tris(MeshHdr *mesh, u32 *ot, u32 *verts) {
+    s32 buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
+    s32 n = mesh->ntri;
     MeshTriRec *rec = PS1_KUSEG_P(MeshTriRec, mesh->tris);
-    s32 n = mesh->ntri;
-    s32 buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
     SVECTOR *vt = PS1_KUSEG_P(SVECTOR, *verts);
     MeshTri *p;
```

### mesh-tris-halfwords

Use memory-constrained vector transfers for the first vertex of the inner projection, separating its address from the record cursor.

Full unit 49 / 1440 / 416 of 436 B.
Individual link 49 / 1440 / 416 of 436 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3575,6 +3575,6 @@
                     SVECTOR *b_ = vt + ((w & 0xFF00) >> 8);
                     SVECTOR *c_ = vt + ((w & byte2_mask) >> 16);
-                    gte_lwc2(0, a_, 0);
-                    gte_lwc2(1, a_, 4);
+                    gte_lwc2_m(0, a_, 0);
+                    gte_lwc2_m(1, a_, 4);
                     gte_lwc2(2, b_, 0);
                     gte_lwc2(3, b_, 4);
```

### mesh20-tris-all-bias-copy

Keep the selected colour word as a PS1 address across record advances (quad +4 origin at 0x7a88, triangle at 0x78d8). Advance the packet and packed-index addresses independently by the verified record size. Copy the signed bias again after writing the tag.

Full unit 49 / 2225 / 456 of 436 B.
Individual link 49 / 2225 / 456 of 436 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3555,4 +3555,8 @@
     u32 w;
     s32 t[2];
+    u32 colour_addr = PS1_A(&rec->prim[buf].rgb0);
+
+    u32 index_addr = PS1_A(&rec->idx);
+    u32 packet_addr = PS1_A(&rec->prim[buf]);

     w = rec->idx;
@@ -3569,6 +3573,6 @@

             do {
-                p = &rec->prim[buf];
-                w = rec->idx;
+                p = PS1_P(MeshTri, packet_addr);
+                w = *PS1_P(u32, index_addr);
                 { /* MESH_RTPT3M written out: the macro's do-while inside the loop changes cc1's register allocation */
                     SVECTOR *a_ = vt + (w & 0xFF);
@@ -3594,12 +3598,18 @@
                     gte_ld_wait();
                     gte_avsz3();
-                    p->rgb1 = (p->rgb1 & fog_mask) | *fog;
+                    *PS1_P(u32, colour_addr + 8) = (*PS1_P(u32, colour_addr + 8) & fog_mask) | *fog;
                     gte_swc2(7, &t[1], 0);
                     p->tag = tag_len | ot[t[1] - Draw_ot_bias];
                     PS1_ORDER(); /* the asm loads the bias again after the tag store: p can lie on Draw_ot_bias in ps1ram, the host compiler must not reuse the first load */
-                    ot[t[1] - Draw_ot_bias] = PS1_A(p) & addr_mask;
-                    p->rgb0 = col;
+                    {
+                        s32 bias;
+                        memcpy(&bias, &Draw_ot_bias, sizeof(bias));
+                        ot[t[1] - bias] = PS1_A(p) & addr_mask;
+                    }
+                    *PS1_P(u32, colour_addr) = col;
                 }
-                rec++;
+                colour_addr += sizeof(*rec);
+                index_addr += sizeof(*rec);
+                packet_addr += sizeof(*rec);
             } while (n != 0);
         }
```

### mesh20-tris-all-addresses

Keep the selected colour word as a PS1 address across record advances (quad +4 origin at 0x7a88, triangle at 0x78d8). Advance the packet and packed-index addresses independently by the verified record size.

Full unit 53 / 2425 / 464 of 436 B.
Individual link 53 / 2425 / 464 of 436 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3555,4 +3555,8 @@
     u32 w;
     s32 t[2];
+    u32 colour_addr = PS1_A(&rec->prim[buf].rgb0);
+
+    u32 index_addr = PS1_A(&rec->idx);
+    u32 packet_addr = PS1_A(&rec->prim[buf]);

     w = rec->idx;
@@ -3569,6 +3573,6 @@

             do {
-                p = &rec->prim[buf];
-                w = rec->idx;
+                p = PS1_P(MeshTri, packet_addr);
+                w = *PS1_P(u32, index_addr);
                 { /* MESH_RTPT3M written out: the macro's do-while inside the loop changes cc1's register allocation */
                     SVECTOR *a_ = vt + (w & 0xFF);
@@ -3594,12 +3598,14 @@
                     gte_ld_wait();
                     gte_avsz3();
-                    p->rgb1 = (p->rgb1 & fog_mask) | *fog;
+                    *PS1_P(u32, colour_addr + 8) = (*PS1_P(u32, colour_addr + 8) & fog_mask) | *fog;
                     gte_swc2(7, &t[1], 0);
                     p->tag = tag_len | ot[t[1] - Draw_ot_bias];
                     PS1_ORDER(); /* the asm loads the bias again after the tag store: p can lie on Draw_ot_bias in ps1ram, the host compiler must not reuse the first load */
                     ot[t[1] - Draw_ot_bias] = PS1_A(p) & addr_mask;
-                    p->rgb0 = col;
+                    *PS1_P(u32, colour_addr) = col;
                 }
-                rec++;
+                colour_addr += sizeof(*rec);
+                index_addr += sizeof(*rec);
+                packet_addr += sizeof(*rec);
             } while (n != 0);
         }
```

### mesh20-tris-separate-colour

Keep the selected colour word as a PS1 address across record advances (quad +4 origin at 0x7a88, triangle at 0x78d8).

Full unit 43 / 1415 / 440 of 436 B.
Individual link 43 / 1415 / 440 of 436 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3555,4 +3555,5 @@
     u32 w;
     s32 t[2];
+    u32 colour_addr = PS1_A(&rec->prim[buf].rgb0);

     w = rec->idx;
@@ -3594,11 +3595,12 @@
                     gte_ld_wait();
                     gte_avsz3();
-                    p->rgb1 = (p->rgb1 & fog_mask) | *fog;
+                    *PS1_P(u32, colour_addr + 8) = (*PS1_P(u32, colour_addr + 8) & fog_mask) | *fog;
                     gte_swc2(7, &t[1], 0);
                     p->tag = tag_len | ot[t[1] - Draw_ot_bias];
                     PS1_ORDER(); /* the asm loads the bias again after the tag store: p can lie on Draw_ot_bias in ps1ram, the host compiler must not reuse the first load */
                     ot[t[1] - Draw_ot_bias] = PS1_A(p) & addr_mask;
-                    p->rgb0 = col;
+                    *PS1_P(u32, colour_addr) = col;
                 }
+                colour_addr += sizeof(*rec);
                 rec++;
             } while (n != 0);
```

### mesh20-tris-signed-bias-copy

Keep the selected colour word as a PS1 address across record advances (quad +4 origin at 0x7a88, triangle at 0x78d8). Copy the signed bias again after writing the tag.

Full unit 49 / 2175 / 448 of 436 B.
Individual link 49 / 2175 / 448 of 436 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3555,4 +3555,5 @@
     u32 w;
     s32 t[2];
+    u32 colour_addr = PS1_A(&rec->prim[buf].rgb0);

     w = rec->idx;
@@ -3594,11 +3595,16 @@
                     gte_ld_wait();
                     gte_avsz3();
-                    p->rgb1 = (p->rgb1 & fog_mask) | *fog;
+                    *PS1_P(u32, colour_addr + 8) = (*PS1_P(u32, colour_addr + 8) & fog_mask) | *fog;
                     gte_swc2(7, &t[1], 0);
                     p->tag = tag_len | ot[t[1] - Draw_ot_bias];
                     PS1_ORDER(); /* the asm loads the bias again after the tag store: p can lie on Draw_ot_bias in ps1ram, the host compiler must not reuse the first load */
-                    ot[t[1] - Draw_ot_bias] = PS1_A(p) & addr_mask;
-                    p->rgb0 = col;
+                    {
+                        s32 bias;
+                        memcpy(&bias, &Draw_ot_bias, sizeof(bias));
+                        ot[t[1] - bias] = PS1_A(p) & addr_mask;
+                    }
+                    *PS1_P(u32, colour_addr) = col;
                 }
+                colour_addr += sizeof(*rec);
                 rec++;
             } while (n != 0);
```

## Moji_build_window_prims

### moji-flat-cursor

Advance the flat-packet cursor between publication of the two slot addresses.

Full unit 55 / 2875 / 556 of 556 B.
Individual link 53 / 2865 / 556 of 556 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8545,6 +8545,7 @@
     *MOJI_PRIM_PTR = p + 0x18;
     slot->prim[0] = p;
-    *MOJI_PRIM_PTR = p + 0x30;
-    slot->prim[1] = p + 0x18;
+    p += 0x18;
+    *MOJI_PRIM_PTR = p + 0x18;
+    slot->prim[1] = p;
     MOJI_PB(slot->prim[0], 3) = 5;
     MOJI_PB(slot->prim[0], 7) = 0x28;
```

### moji-gradient-cursor

Walk the four gradient records directly, retaining the primitive index.

Full unit 88 / 3935 / 540 of 556 B.
Individual link 87 / 3930 / 540 of 556 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8559,5 +8559,5 @@
     MOJI_PB(slot->prim[1], 5) = D_80097F6C[colour * 6 + 4];
     MOJI_PB(slot->prim[1], 6) = D_80097F6C[colour * 6 + 5];
-    for (i = 0; i < 4; i++) {
+    for (i = 0; i < 4; i++, gradient++) {
         p = *MOJI_PRIM_PTR;
         *MOJI_PRIM_PTR = p + 0x24;
@@ -8565,16 +8565,16 @@
         MOJI_PB(p, 3) = 8; /* the allocated pointer, kept for this store */
         MOJI_PB(slot->prim[2 + i], 7) = 0x38;
-        MOJI_PB(slot->prim[2 + i], 4) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 5) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 6) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 0xC) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0xD) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0xE) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0x14) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x15) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x16) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x1C) = gradient[i].d;
-        MOJI_PB(slot->prim[2 + i], 0x1D) = gradient[i].d;
-        MOJI_PB(slot->prim[2 + i], 0x1E) = gradient[i].d;
+        MOJI_PB(slot->prim[2 + i], 4) = gradient->a;
+        MOJI_PB(slot->prim[2 + i], 5) = gradient->a;
+        MOJI_PB(slot->prim[2 + i], 6) = gradient->a;
+        MOJI_PB(slot->prim[2 + i], 0xC) = gradient->b;
+        MOJI_PB(slot->prim[2 + i], 0xD) = gradient->b;
+        MOJI_PB(slot->prim[2 + i], 0xE) = gradient->b;
+        MOJI_PB(slot->prim[2 + i], 0x14) = gradient->c;
+        MOJI_PB(slot->prim[2 + i], 0x15) = gradient->c;
+        MOJI_PB(slot->prim[2 + i], 0x16) = gradient->c;
+        MOJI_PB(slot->prim[2 + i], 0x1C) = gradient->d;
+        MOJI_PB(slot->prim[2 + i], 0x1D) = gradient->d;
+        MOJI_PB(slot->prim[2 + i], 0x1E) = gradient->d;
     }
 }
```

### prim25-offset

Separate the four gradient column bases read at 0x13858, 0x13888 and following stores. Test offset induction for colour bytes and packet destinations.

Full unit 85 / 3585 / 540 of 556 B.
Individual link 84 / 3580 / 540 of 556 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8532,8 +8532,8 @@
 void Moji_build_window_prims(MojiSlot *slot, s32 colour) {
     u32 p;
-    typedef struct { u8 a, b, c, d; } Gradient;
-    PS1_LAYOUT(Gradient, 4);
-    Gradient *gradient = (Gradient *)(D_80097F6C + 12); /* four gradient records follow the two RGB pairs */
-
+    u8 *shade0 = D_80097F6C + 12;
+    u8 *shade1 = D_80097F6C + 13;
+    u8 *shade2 = D_80097F6C + 14;
+    u8 *shade3 = D_80097F6C + 15;
     s32 i;

@@ -8561,16 +8561,16 @@
         MOJI_PB(p, 3) = 8; /* the allocated pointer, kept for this store */
         MOJI_PB(slot->prim[2 + i], 7) = 0x38;
-        MOJI_PB(slot->prim[2 + i], 4) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 5) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 6) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 0xC) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0xD) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0xE) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0x14) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x15) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x16) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x1C) = gradient[i].d;
-        MOJI_PB(slot->prim[2 + i], 0x1D) = gradient[i].d;
-        MOJI_PB(slot->prim[2 + i], 0x1E) = gradient[i].d;
+        MOJI_PB(slot->prim[2 + i], 4) = shade0[i * 4];
+        MOJI_PB(slot->prim[2 + i], 5) = shade0[i * 4];
+        MOJI_PB(slot->prim[2 + i], 6) = shade0[i * 4];
+        MOJI_PB(slot->prim[2 + i], 0xC) = shade1[i * 4];
+        MOJI_PB(slot->prim[2 + i], 0xD) = shade1[i * 4];
+        MOJI_PB(slot->prim[2 + i], 0xE) = shade1[i * 4];
+        MOJI_PB(slot->prim[2 + i], 0x14) = shade2[i * 4];
+        MOJI_PB(slot->prim[2 + i], 0x15) = shade2[i * 4];
+        MOJI_PB(slot->prim[2 + i], 0x16) = shade2[i * 4];
+        MOJI_PB(slot->prim[2 + i], 0x1C) = shade3[i * 4];
+        MOJI_PB(slot->prim[2 + i], 0x1D) = shade3[i * 4];
+        MOJI_PB(slot->prim[2 + i], 0x1E) = shade3[i * 4];
     }
 }
```

### prim25-split-end

Separate the four gradient column bases read at 0x13858, 0x13888 and following stores. Test split-end induction for colour bytes and packet destinations.

Full unit 98 / 4470 / 544 of 556 B.
Individual link 97 / 4465 / 544 of 556 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8532,8 +8532,9 @@
 void Moji_build_window_prims(MojiSlot *slot, s32 colour) {
     u32 p;
-    typedef struct { u8 a, b, c, d; } Gradient;
-    PS1_LAYOUT(Gradient, 4);
-    Gradient *gradient = (Gradient *)(D_80097F6C + 12); /* four gradient records follow the two RGB pairs */
-
+    u8 *shade0 = D_80097F6C + 12;
+    u8 *shade1 = D_80097F6C + 13;
+    u8 *shade2 = D_80097F6C + 14;
+    u8 *shade3 = D_80097F6C + 15;
+    u32 *packet = slot->prim + 2;
     s32 i;

@@ -8555,22 +8556,22 @@
     MOJI_PB(slot->prim[1], 5) = D_80097F6C[colour * 6 + 4];
     MOJI_PB(slot->prim[1], 6) = D_80097F6C[colour * 6 + 5];
-    for (i = 0; i < 4; i++) {
+    for (i = 0; i < 16; i += 4, packet++) {
         p = *MOJI_PRIM_PTR;
         *MOJI_PRIM_PTR = p + 0x24;
-        slot->prim[2 + i] = p;
+        *packet = p;
         MOJI_PB(p, 3) = 8; /* the allocated pointer, kept for this store */
-        MOJI_PB(slot->prim[2 + i], 7) = 0x38;
-        MOJI_PB(slot->prim[2 + i], 4) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 5) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 6) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 0xC) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0xD) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0xE) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0x14) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x15) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x16) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x1C) = gradient[i].d;
-        MOJI_PB(slot->prim[2 + i], 0x1D) = gradient[i].d;
-        MOJI_PB(slot->prim[2 + i], 0x1E) = gradient[i].d;
+        MOJI_PB(*packet, 7) = 0x38;
+        MOJI_PB(*packet, 4) = shade0[i];
+        MOJI_PB(*packet, 5) = shade0[i];
+        MOJI_PB(*packet, 6) = shade0[i];
+        MOJI_PB(*packet, 0xC) = shade1[i];
+        MOJI_PB(*packet, 0xD) = shade1[i];
+        MOJI_PB(*packet, 0xE) = shade1[i];
+        MOJI_PB(*packet, 0x14) = shade2[i];
+        MOJI_PB(*packet, 0x15) = shade2[i];
+        MOJI_PB(*packet, 0x16) = shade2[i];
+        MOJI_PB(*packet, 0x1C) = shade3[i];
+        MOJI_PB(*packet, 0x1D) = shade3[i];
+        MOJI_PB(*packet, 0x1E) = shade3[i];
     }
 }
```

### prim25-cursor

Separate the four gradient column bases read at 0x13858, 0x13888 and following stores. Test cursor induction for colour bytes and packet destinations.

Full unit 98 / 5805 / 512 of 556 B.
Individual link 98 / 5805 / 512 of 556 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8532,8 +8532,8 @@
 void Moji_build_window_prims(MojiSlot *slot, s32 colour) {
     u32 p;
-    typedef struct { u8 a, b, c, d; } Gradient;
-    PS1_LAYOUT(Gradient, 4);
-    Gradient *gradient = (Gradient *)(D_80097F6C + 12); /* four gradient records follow the two RGB pairs */
-
+    u8 *shade0 = D_80097F6C + 12;
+    u8 *shade1 = D_80097F6C + 13;
+    u8 *shade2 = D_80097F6C + 14;
+    u8 *shade3 = D_80097F6C + 15;
     s32 i;

@@ -8555,5 +8555,5 @@
     MOJI_PB(slot->prim[1], 5) = D_80097F6C[colour * 6 + 4];
     MOJI_PB(slot->prim[1], 6) = D_80097F6C[colour * 6 + 5];
-    for (i = 0; i < 4; i++) {
+    for (i = 0; i < 4; i++, shade0 += 4, shade1 += 4, shade2 += 4, shade3 += 4) {
         p = *MOJI_PRIM_PTR;
         *MOJI_PRIM_PTR = p + 0x24;
@@ -8561,16 +8561,16 @@
         MOJI_PB(p, 3) = 8; /* the allocated pointer, kept for this store */
         MOJI_PB(slot->prim[2 + i], 7) = 0x38;
-        MOJI_PB(slot->prim[2 + i], 4) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 5) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 6) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 0xC) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0xD) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0xE) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0x14) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x15) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x16) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x1C) = gradient[i].d;
-        MOJI_PB(slot->prim[2 + i], 0x1D) = gradient[i].d;
-        MOJI_PB(slot->prim[2 + i], 0x1E) = gradient[i].d;
+        MOJI_PB(slot->prim[2 + i], 4) = shade0[0];
+        MOJI_PB(slot->prim[2 + i], 5) = shade0[0];
+        MOJI_PB(slot->prim[2 + i], 6) = shade0[0];
+        MOJI_PB(slot->prim[2 + i], 0xC) = shade1[0];
+        MOJI_PB(slot->prim[2 + i], 0xD) = shade1[0];
+        MOJI_PB(slot->prim[2 + i], 0xE) = shade1[0];
+        MOJI_PB(slot->prim[2 + i], 0x14) = shade2[0];
+        MOJI_PB(slot->prim[2 + i], 0x15) = shade2[0];
+        MOJI_PB(slot->prim[2 + i], 0x16) = shade2[0];
+        MOJI_PB(slot->prim[2 + i], 0x1C) = shade3[0];
+        MOJI_PB(slot->prim[2 + i], 0x1D) = shade3[0];
+        MOJI_PB(slot->prim[2 + i], 0x1E) = shade3[0];
     }
 }
```

### prim25-record-columns

Separate the four gradient column bases read at 0x13858, 0x13888 and following stores. Test record-columns induction for colour bytes and packet destinations.

Full unit 98 / 3450 / 544 of 556 B.
Individual link 97 / 3445 / 544 of 556 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8532,8 +8532,9 @@
 void Moji_build_window_prims(MojiSlot *slot, s32 colour) {
     u32 p;
-    typedef struct { u8 a, b, c, d; } Gradient;
-    PS1_LAYOUT(Gradient, 4);
-    Gradient *gradient = (Gradient *)(D_80097F6C + 12); /* four gradient records follow the two RGB pairs */
-
+    u8 *shade0 = D_80097F6C + 12;
+    u8 *shade1 = D_80097F6C + 13;
+    u8 *shade2 = D_80097F6C + 14;
+    u8 *shade3 = D_80097F6C + 15;
+    u32 *packet = slot->prim + 2;
     s32 i;

@@ -8555,22 +8556,22 @@
     MOJI_PB(slot->prim[1], 5) = D_80097F6C[colour * 6 + 4];
     MOJI_PB(slot->prim[1], 6) = D_80097F6C[colour * 6 + 5];
-    for (i = 0; i < 4; i++) {
+    for (i = 0; i < 4; i++, packet++) {
         p = *MOJI_PRIM_PTR;
         *MOJI_PRIM_PTR = p + 0x24;
-        slot->prim[2 + i] = p;
+        *packet = p;
         MOJI_PB(p, 3) = 8; /* the allocated pointer, kept for this store */
-        MOJI_PB(slot->prim[2 + i], 7) = 0x38;
-        MOJI_PB(slot->prim[2 + i], 4) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 5) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 6) = gradient[i].a;
-        MOJI_PB(slot->prim[2 + i], 0xC) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0xD) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0xE) = gradient[i].b;
-        MOJI_PB(slot->prim[2 + i], 0x14) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x15) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x16) = gradient[i].c;
-        MOJI_PB(slot->prim[2 + i], 0x1C) = gradient[i].d;
-        MOJI_PB(slot->prim[2 + i], 0x1D) = gradient[i].d;
-        MOJI_PB(slot->prim[2 + i], 0x1E) = gradient[i].d;
+        MOJI_PB(*packet, 7) = 0x38;
+        MOJI_PB(*packet, 4) = shade0[i * 4];
+        MOJI_PB(*packet, 5) = shade0[i * 4];
+        MOJI_PB(*packet, 6) = shade0[i * 4];
+        MOJI_PB(*packet, 0xC) = shade1[i * 4];
+        MOJI_PB(*packet, 0xD) = shade1[i * 4];
+        MOJI_PB(*packet, 0xE) = shade1[i * 4];
+        MOJI_PB(*packet, 0x14) = shade2[i * 4];
+        MOJI_PB(*packet, 0x15) = shade2[i * 4];
+        MOJI_PB(*packet, 0x16) = shade2[i * 4];
+        MOJI_PB(*packet, 0x1C) = shade3[i * 4];
+        MOJI_PB(*packet, 0x1D) = shade3[i * 4];
+        MOJI_PB(*packet, 0x1E) = shade3[i * 4];
     }
 }
```

## Map_probe_trigger_part

### snapshot-words

Preserve partial overlap and source alignment while changing how the eight input bytes reach the two destination words.

Full unit 54 / 1852 / 720 of 696 B.
Individual link 49 / 1827 / 720 of 696 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1262,8 +1262,9 @@
     u16 org[3];
     s32 n;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    u32 lo, hi;
+    __builtin_memcpy(&lo, pos, sizeof(lo));
+    __builtin_memcpy(&hi, (const u8 *)pos + 4, sizeof(hi));
+    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = lo;
+    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xC4)) = hi;
     n = Map_cells_around_point((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
```

### snapshot-pair

Preserve partial overlap and source alignment while changing how the eight input bytes reach the two destination words.

Full unit 48 / 1077 / 712 of 696 B.
Individual link 43 / 1052 / 712 of 696 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1262,8 +1262,8 @@
     u16 org[3];
     s32 n;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    struct { u32 low, high; } point;
+    __builtin_memcpy(&point, pos, sizeof(point));
+    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point.low;
+    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xC4)) = point.high;
     n = Map_cells_around_point((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
```

### snapshot-wide

Preserve partial overlap and source alignment while changing how the eight input bytes reach the two destination words.

Full unit 54 / 1112 / 728 of 696 B.
Individual link 49 / 1087 / 728 of 696 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1262,8 +1262,7 @@
     u16 org[3];
     s32 n;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    unsigned long long point;
+    __builtin_memcpy(&point, pos, sizeof(point));
+    __builtin_memcpy(MEMMAP_PTR(SCRATCHPAD(0xC0)), &point, sizeof(point));
     n = Map_cells_around_point((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
```

### snapshot-move

Preserve partial overlap and source alignment while changing how the eight input bytes reach the two destination words.

Full unit 40 / 1869 / 676 of 696 B.
Individual link failed with an unresolved reference to `__builtin_memmove`.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1262,8 +1262,5 @@
     u16 org[3];
     s32 n;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    __builtin_memmove(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos, 8);
     n = Map_cells_around_point((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
```

### trigger-snapshot-bytewords

Read both four-byte halves before writing either, allowing the destination to be unaligned in the source representation. Try bytewords storage.

Full unit 59 / 2224 / 752 of 696 B.
Individual link 55 / 2204 / 752 of 696 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1262,8 +1262,11 @@
     u16 org[3];
     s32 n;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    typedef struct { u8 b[4]; } FourBytes;
+    FourBytes low, high;
+    u8 *dst = MEMMAP_PTR(SCRATCHPAD(0xC0));
+    __builtin_memcpy(&low, pos, 4);
+    __builtin_memcpy(&high, (const u8 *)pos + 4, 4);
+    __builtin_memcpy(dst, &low, 4);
+    __builtin_memcpy(dst + 4, &high, 4);
     n = Map_cells_around_point((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
```

### trigger-snapshot-builtins

Read both four-byte halves before writing either, allowing the destination to be unaligned in the source representation. Try builtins storage.

Full unit 59 / 2112 / 752 of 696 B.
Individual link 55 / 2092 / 752 of 696 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1262,8 +1262,10 @@
     u16 org[3];
     s32 n;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    u32 low, high;
+    u8 *dst = MEMMAP_PTR(SCRATCHPAD(0xC0));
+    __builtin_memcpy(&low, pos, 4);
+    __builtin_memcpy(&high, (const u8 *)pos + 4, 4);
+    __builtin_memcpy(dst, &low, 4);
+    __builtin_memcpy(dst + 4, &high, 4);
     n = Map_cells_around_point((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
```

### trigger-snapshot-packed

Read both four-byte halves before writing either, allowing the destination to be unaligned in the source representation. Try packed storage.

Full unit 64 / 5280 / 828 of 696 B.
Individual link 60 / 5260 / 828 of 696 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1262,8 +1262,11 @@
     u16 org[3];
     s32 n;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    typedef struct { u32 w; } __attribute__((packed)) UnalignedWord;
+    const UnalignedWord *src = (const UnalignedWord *)pos;
+    UnalignedWord *dst = (UnalignedWord *)MEMMAP_PTR(SCRATCHPAD(0xC0));
+    u32 low = src[0].w;
+    u32 high = src[1].w;
+    dst[0].w = low;
+    dst[1].w = high;
     n = Map_cells_around_point((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
```

### trigger-snapshot-union

Read both four-byte halves before writing either, allowing the destination to be unaligned in the source representation. Try union storage.

Full unit 57 / 1922 / 744 of 696 B.
Individual link 53 / 1902 / 744 of 696 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1262,8 +1262,8 @@
     u16 org[3];
     s32 n;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    union { Bytes8 bytes; u32 w[2]; } point;
+    __builtin_memcpy(&point.bytes, pos, 8);
+    __builtin_memcpy(MEMMAP_PTR(SCRATCHPAD(0xC0)), &point.w[0], 4);
+    __builtin_memcpy(MEMMAP_PTR(SCRATCHPAD(0xC4)), &point.w[1], 4);
     n = Map_cells_around_point((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
```

## Map_edge_move

### edge-probe-ternaries

Assign each axis result at one join to shorten branch-local result lifetimes.

Full unit 57 / 888 / 1136 of 1136 B.
Individual link 33 / 768 / 1136 of 1136 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2733,14 +2733,6 @@
         edge_delta[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
     }
-    if (flags & 0x10) {
-        probe_x = Map_wall_probe_side_x(edge_delta);
-    } else {
-        probe_x = Map_wall_probe_step_x(edge_delta);
-    }
-    if (flags & 0x20) {
-        probe_z = Map_wall_probe_side_z(edge_delta);
-    } else {
-        probe_z = Map_wall_probe_step_z(edge_delta);
-    }
+    probe_x = (flags & 0x10) ? Map_wall_probe_side_x(edge_delta) : Map_wall_probe_step_x(edge_delta);
+    probe_z = (flags & 0x20) ? Map_wall_probe_side_z(edge_delta) : Map_wall_probe_step_z(edge_delta);
     if (flags & 0x40) {
         probe_y = Map_wall_has_y_move(edge_delta);
```

### edge23-x-and-z

Combine the zero-X fallback with a local single-X return to test saved-register ownership and the missing scratch store tail together.

Full unit 57 / 1178 / 1140 of 1136 B.
Individual link 51 / 1148 / 1140 of 1136 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2748,8 +2748,8 @@
         probe_y = Map_wall_probe_step_y(edge_delta) & flags;
     }
-    if (probe_x == 0 && probe_z == 0 && probe_y == 0) {
-        return Map_edge_move_nearer(pos, pos2, flags);
-    }
     if (probe_x == 0) {
+        if (probe_z == 0 && probe_y == 0) {
+            return Map_edge_move_nearer(pos, pos2, flags);
+        }
         if (probe_z != 0 && (probe_y == 0 || ABS(edge_delta[1]) > ABS(edge_delta[2]))) {
             pos[2] += edge_delta[2];
@@ -2764,5 +2764,7 @@
         if (probe_y == 0 || ABS(edge_delta[1]) > ABS(edge_delta[0])) {
             pos[0] += edge_delta[0];
-            goto move_x_tail;
+            *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x10C)) = -(u16)edge_delta[0];
+            Map_record_move_x(edge_delta);
+            return 0;
         }
     }
@@ -2781,5 +2783,4 @@
         pos[0] += edge_delta[0];
         *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x100)) = -(u16)edge_delta[0];
-move_x_tail:
         *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x10C)) = -(u16)edge_delta[0];
         Map_record_move_x(edge_delta);
```

### edge23-both-first

Test the two nonzero horizontal probes at their common entry to shorten the live X result before the position update.

Full unit 65 / 1368 / 1144 of 1136 B.
Individual link 59 / 1338 / 1144 of 1136 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2751,4 +2751,7 @@
         return Map_edge_move_nearer(pos, pos2, flags);
     }
+    if (probe_x != 0 && probe_z != 0) {
+        goto both;
+    }
     if (probe_x == 0) {
         if (probe_z != 0 && (probe_y == 0 || ABS(edge_delta[1]) > ABS(edge_delta[2]))) {
@@ -2759,7 +2762,4 @@
         }
     } else {
-        if (probe_z != 0) {
-            goto both;
-        }
         if (probe_y == 0 || ABS(edge_delta[1]) > ABS(edge_delta[0])) {
             pos[0] += edge_delta[0];
```

### edge23-x-arm

Finish the single-X branch locally to recover the halfword reload at 0x70cc before Map_record_move_x.

Full unit 57 / 933 / 1156 of 1136 B.
Individual link 49 / 893 / 1156 of 1136 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2764,5 +2764,7 @@
         if (probe_y == 0 || ABS(edge_delta[1]) > ABS(edge_delta[0])) {
             pos[0] += edge_delta[0];
-            goto move_x_tail;
+            *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x10C)) = -(u16)edge_delta[0];
+            Map_record_move_x(edge_delta);
+            return 0;
         }
     }
@@ -2781,5 +2783,4 @@
         pos[0] += edge_delta[0];
         *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x100)) = -(u16)edge_delta[0];
-move_x_tail:
         *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x10C)) = -(u16)edge_delta[0];
         Map_record_move_x(edge_delta);
```

### edge23-z-arm

Dispatch the no-contact fallback inside the zero-X arm to change the saved X-probe and position lifetimes at 0x6fc8.

Full unit 58 / 998 / 1120 of 1136 B.
Individual link 52 / 968 / 1120 of 1136 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2748,8 +2748,8 @@
         probe_y = Map_wall_probe_step_y(edge_delta) & flags;
     }
-    if (probe_x == 0 && probe_z == 0 && probe_y == 0) {
-        return Map_edge_move_nearer(pos, pos2, flags);
-    }
     if (probe_x == 0) {
+        if (probe_z == 0 && probe_y == 0) {
+            return Map_edge_move_nearer(pos, pos2, flags);
+        }
         if (probe_z != 0 && (probe_y == 0 || ABS(edge_delta[1]) > ABS(edge_delta[2]))) {
             pos[2] += edge_delta[2];
```

## Map_ground_height

### ground-late-best

Initialize the signed minimum only once the early tile return is past.

Full unit 59 / 2072 / 588 of 572 B.
Individual link 57 / 2062 / 588 of 572 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -526,5 +526,5 @@
     s16 box[6]; /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callees read all six) */
     u16 org[3]; /* the cell record's position */
-    s32 best = 0x7FFF;
+    s32 best;
     s32 tile;
     Cell *rec;
@@ -555,4 +555,5 @@
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0;
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = 0;
+    best = 0x7FFF;
     entry = (Box *)ent;
     if (entry->parts != 0) {
```

### ground-min-half

The minimum always comes from a signed box halfword. Keep it that width through the callback loop.

Full unit 60 / 2829 / 604 of 572 B.
Individual link 58 / 2819 / 604 of 572 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -526,5 +526,5 @@
     s16 box[6]; /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callees read all six) */
     u16 org[3]; /* the cell record's position */
-    s32 best = 0x7FFF;
+    s16 best = 0x7FFF;
     s32 tile;
     Cell *rec;
```

### ground26-two-words-cursor

Carry the pre-store position snapshot in 2 independent unsigned scalars at 0xc74. Select the typed box cursor directly on both branches at 0xcd8.

Full unit 65 / 2087 / 616 of 572 B.
Individual link 63 / 2077 / 616 of 572 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -529,7 +529,6 @@
     s32 tile;
     Cell *rec;
-    u8 *ent;
     Box *entry;
-    StgPos point;
+    u32 part0, part1;

     tile = Map_cell_tile(pos);
@@ -537,14 +536,16 @@
         return ~((tile & 0x1F00) >> 1);
     }
-    point = *(StgPos *)pos; /* snapshot before the potentially overlapping destination stores */
+    __builtin_memcpy(&part0, (const u8 *)pos + 0, sizeof(part0));
+    __builtin_memcpy(&part1, (const u8 *)pos + 4, sizeof(part1));
     PS1_ORDER();
-    *(StgPos *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    __builtin_memcpy((u8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) + 0, &part0, sizeof(part0));
+    __builtin_memcpy((u8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) + 4, &part1, sizeof(part1));
     rec = PS1_P(Cell, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile;
     {
         Chain *chain = PS1_KUSEG_P(Chain, rec->chain & PSX_TAG_ADDR_MASK);
         if (rec->flags & 0xFFF) {
-            ent = PS1_P(u8, chain->normal);
+            entry = PS1_P(Box, chain->normal);
         } else {
-            ent = PS1_P(u8, chain->alternate);
+            entry = PS1_P(Box, chain->alternate);
         }
     }
@@ -555,5 +556,4 @@
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0;
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = 0;
-    entry = (Box *)ent;
     if (entry->parts != 0) {
         do {
```

### ground26-four-halfwords-snapshot

Carry the pre-store position snapshot in 4 independent unsigned scalars at 0xc74. Preserve the original chain cursor.

Full unit 86 / 5267 / 660 of 572 B.
Individual link 84 / 5257 / 660 of 572 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -531,5 +531,5 @@
     u8 *ent;
     Box *entry;
-    StgPos point;
+    u16 part0, part1, part2, part3;

     tile = Map_cell_tile(pos);
@@ -537,7 +537,13 @@
         return ~((tile & 0x1F00) >> 1);
     }
-    point = *(StgPos *)pos; /* snapshot before the potentially overlapping destination stores */
+    __builtin_memcpy(&part0, (const u8 *)pos + 0, sizeof(part0));
+    __builtin_memcpy(&part1, (const u8 *)pos + 2, sizeof(part1));
+    __builtin_memcpy(&part2, (const u8 *)pos + 4, sizeof(part2));
+    __builtin_memcpy(&part3, (const u8 *)pos + 6, sizeof(part3));
     PS1_ORDER();
-    *(StgPos *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    __builtin_memcpy((u8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) + 0, &part0, sizeof(part0));
+    __builtin_memcpy((u8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) + 2, &part1, sizeof(part1));
+    __builtin_memcpy((u8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) + 4, &part2, sizeof(part2));
+    __builtin_memcpy((u8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) + 6, &part3, sizeof(part3));
     rec = PS1_P(Cell, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile;
     {
```

### ground26-four-halfwords-cursor

Carry the pre-store position snapshot in 4 independent unsigned scalars at 0xc74. Select the typed box cursor directly on both branches at 0xcd8.

Full unit 83 / 5057 / 660 of 572 B.
Individual link 81 / 5047 / 660 of 572 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -529,7 +529,6 @@
     s32 tile;
     Cell *rec;
-    u8 *ent;
     Box *entry;
-    StgPos point;
+    u16 part0, part1, part2, part3;

     tile = Map_cell_tile(pos);
@@ -537,14 +536,20 @@
         return ~((tile & 0x1F00) >> 1);
     }
-    point = *(StgPos *)pos; /* snapshot before the potentially overlapping destination stores */
+    __builtin_memcpy(&part0, (const u8 *)pos + 0, sizeof(part0));
+    __builtin_memcpy(&part1, (const u8 *)pos + 2, sizeof(part1));
+    __builtin_memcpy(&part2, (const u8 *)pos + 4, sizeof(part2));
+    __builtin_memcpy(&part3, (const u8 *)pos + 6, sizeof(part3));
     PS1_ORDER();
-    *(StgPos *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    __builtin_memcpy((u8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) + 0, &part0, sizeof(part0));
+    __builtin_memcpy((u8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) + 2, &part1, sizeof(part1));
+    __builtin_memcpy((u8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) + 4, &part2, sizeof(part2));
+    __builtin_memcpy((u8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) + 6, &part3, sizeof(part3));
     rec = PS1_P(Cell, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile;
     {
         Chain *chain = PS1_KUSEG_P(Chain, rec->chain & PSX_TAG_ADDR_MASK);
         if (rec->flags & 0xFFF) {
-            ent = PS1_P(u8, chain->normal);
+            entry = PS1_P(Box, chain->normal);
         } else {
-            ent = PS1_P(u8, chain->alternate);
+            entry = PS1_P(Box, chain->alternate);
         }
     }
@@ -555,5 +560,4 @@
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0;
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = 0;
-    entry = (Box *)ent;
     if (entry->parts != 0) {
         do {
```

### ground26-two-words-snapshot

Carry the pre-store position snapshot in 2 independent unsigned scalars at 0xc74. Preserve the original chain cursor.

Full unit 68 / 2157 / 616 of 572 B.
Individual link 66 / 2147 / 616 of 572 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -531,5 +531,5 @@
     u8 *ent;
     Box *entry;
-    StgPos point;
+    u32 part0, part1;

     tile = Map_cell_tile(pos);
@@ -537,7 +537,9 @@
         return ~((tile & 0x1F00) >> 1);
     }
-    point = *(StgPos *)pos; /* snapshot before the potentially overlapping destination stores */
+    __builtin_memcpy(&part0, (const u8 *)pos + 0, sizeof(part0));
+    __builtin_memcpy(&part1, (const u8 *)pos + 4, sizeof(part1));
     PS1_ORDER();
-    *(StgPos *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    __builtin_memcpy((u8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) + 0, &part0, sizeof(part0));
+    __builtin_memcpy((u8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) + 4, &part1, sizeof(part1));
     rec = PS1_P(Cell, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile;
     {
```

### ground37-scalars

Change the lifetimes of the three cell-origin halfwords or the part-loop bound across the indirect box test at 0xd6c, retaining the original point snapshot.

Full unit 78 / 3728 / 588 of 572 B.
Individual link 76 / 3718 / 588 of 572 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -525,5 +525,5 @@
     PS1_LAYOUT(Part, 8);
     s16 box[6]; /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callees read all six) */
-    u16 org[3]; /* the cell record's position */
+    u16 origin_x, origin_y, origin_z; /* the cell record's position */
     s32 best = 0x7FFF;
     s32 tile;
@@ -549,7 +549,7 @@
         }
     }
-    org[0] = rec->x;
-    org[1] = rec->y;
-    org[2] = rec->z;
+    origin_x = rec->x;
+    origin_y = rec->y;
+    origin_z = rec->z;
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0;
@@ -562,14 +562,14 @@
             s32 cnt;

-            box[0] = org[0] + entry->x0;
-            box[1] = org[0] + entry->x1;
-            box[2] = org[2] + entry->z0;
-            box[3] = org[2] + entry->z1;
+            box[0] = origin_x + entry->x0;
+            box[1] = origin_x + entry->x1;
+            box[2] = origin_z + entry->z0;
+            box[3] = origin_z + entry->z1;
             if (PS1_FN(BoxTestFn, Map_box_tests[(type & 0xF0) >> 4])(box, type) != 0) {

                 cnt = entry->count;
                 do {
-                    box[4] = org[1] + part->y0;
-                    box[5] = org[1] + part->y1;
+                    box[4] = origin_y + part->y0;
+                    box[5] = origin_y + part->y1;
                     Map_part_slope_height(box, part->type);
                     if (box[4] < best && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) < box[5]) {
```

### ground37-typed-scalars

Change the lifetimes of the three cell-origin halfwords or the part-loop bound across the indirect box test at 0xd6c, retaining the original point snapshot.

Full unit 76 / 3318 / 580 of 572 B.
Individual link 74 / 3308 / 580 of 572 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -525,9 +525,8 @@
     PS1_LAYOUT(Part, 8);
     s16 box[6]; /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callees read all six) */
-    u16 org[3]; /* the cell record's position */
+    u16 origin_x, origin_y, origin_z; /* the cell record's position */
     s32 best = 0x7FFF;
     s32 tile;
     Cell *rec;
-    u8 *ent;
     Box *entry;
     StgPos point;
@@ -544,16 +543,15 @@
         Chain *chain = PS1_KUSEG_P(Chain, rec->chain & PSX_TAG_ADDR_MASK);
         if (rec->flags & 0xFFF) {
-            ent = PS1_P(u8, chain->normal);
+            entry = PS1_P(Box, chain->normal);
         } else {
-            ent = PS1_P(u8, chain->alternate);
-        }
-    }
-    org[0] = rec->x;
-    org[1] = rec->y;
-    org[2] = rec->z;
+            entry = PS1_P(Box, chain->alternate);
+        }
+    }
+    origin_x = rec->x;
+    origin_y = rec->y;
+    origin_z = rec->z;
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0;
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = 0;
-    entry = (Box *)ent;
     if (entry->parts != 0) {
         do {
@@ -562,14 +560,14 @@
             s32 cnt;

-            box[0] = org[0] + entry->x0;
-            box[1] = org[0] + entry->x1;
-            box[2] = org[2] + entry->z0;
-            box[3] = org[2] + entry->z1;
+            box[0] = origin_x + entry->x0;
+            box[1] = origin_x + entry->x1;
+            box[2] = origin_z + entry->z0;
+            box[3] = origin_z + entry->z1;
             if (PS1_FN(BoxTestFn, Map_box_tests[(type & 0xF0) >> 4])(box, type) != 0) {

                 cnt = entry->count;
                 do {
-                    box[4] = org[1] + part->y0;
-                    box[5] = org[1] + part->y1;
+                    box[4] = origin_y + part->y0;
+                    box[5] = origin_y + part->y1;
                     Map_part_slope_height(box, part->type);
                     if (box[4] < best && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) < box[5]) {
```

### ground37-end

Change the lifetimes of the three cell-origin halfwords or the part-loop bound across the indirect box test at 0xd6c, retaining the original point snapshot.

Full unit 63 / 2612 / 596 of 572 B.
Individual link 61 / 2602 / 596 of 572 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -560,5 +560,5 @@
             Part *part = PS1_P(Part, entry->parts);
             u16 type = part->type;
-            s32 cnt;
+            Part *end;

             box[0] = org[0] + entry->x0;
@@ -568,5 +568,5 @@
             if (PS1_FN(BoxTestFn, Map_box_tests[(type & 0xF0) >> 4])(box, type) != 0) {

-                cnt = entry->count;
+                end = part + entry->count;
                 do {
                     box[4] = org[1] + part->y0;
@@ -576,7 +576,6 @@
                         best = box[4];
                     }
-                    cnt--;
                     part++;
-                } while (cnt != 0);
+                } while (part != end);
             }
             entry++;
```

### ground37-scalars-end

Change the lifetimes of the three cell-origin halfwords or the part-loop bound across the indirect box test at 0xd6c, retaining the original point snapshot.

Full unit 81 / 4208 / 592 of 572 B.
Individual link 79 / 4198 / 592 of 572 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -525,5 +525,5 @@
     PS1_LAYOUT(Part, 8);
     s16 box[6]; /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callees read all six) */
-    u16 org[3]; /* the cell record's position */
+    u16 origin_x, origin_y, origin_z; /* the cell record's position */
     s32 best = 0x7FFF;
     s32 tile;
@@ -549,7 +549,7 @@
         }
     }
-    org[0] = rec->x;
-    org[1] = rec->y;
-    org[2] = rec->z;
+    origin_x = rec->x;
+    origin_y = rec->y;
+    origin_z = rec->z;
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
     *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0;
@@ -560,23 +560,22 @@
             Part *part = PS1_P(Part, entry->parts);
             u16 type = part->type;
-            s32 cnt;
-
-            box[0] = org[0] + entry->x0;
-            box[1] = org[0] + entry->x1;
-            box[2] = org[2] + entry->z0;
-            box[3] = org[2] + entry->z1;
+            Part *end;
+
+            box[0] = origin_x + entry->x0;
+            box[1] = origin_x + entry->x1;
+            box[2] = origin_z + entry->z0;
+            box[3] = origin_z + entry->z1;
             if (PS1_FN(BoxTestFn, Map_box_tests[(type & 0xF0) >> 4])(box, type) != 0) {

-                cnt = entry->count;
+                end = part + entry->count;
                 do {
-                    box[4] = org[1] + part->y0;
-                    box[5] = org[1] + part->y1;
+                    box[4] = origin_y + part->y0;
+                    box[5] = origin_y + part->y1;
                     Map_part_slope_height(box, part->type);
                     if (box[4] < best && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) < box[5]) {
                         best = box[4];
                     }
-                    cnt--;
                     part++;
-                } while (cnt != 0);
+                } while (part != end);
             }
             entry++;
```

## Hud_draw_weapon_gauge

### gauge-signed-shift

Express both variable PS1 shifts using the low five bits of the count and unsigned left shift.

Full unit 63 / 1733 / 504 of 520 B.
Individual link 49 / 1663 / 504 of 520 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -9140,9 +9140,9 @@
     sh = D_80089A8C[i * 12];
     t = *(s16 *)(p + 0x4FA) - 1;
-    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
+    r = PS1_SRAV((u32)(t + (PS1_SLLV(1, sh) >> 16)) << 16, sh);
     if (v == 0x7FFF) {
         Hud_draw_sprite(D_8008D674, x2, (s16)(y + h), 0);
     } else {
-        v = (s32)((u32)v << 16) >> sh;
+        v = PS1_SRAV((u32)v << 16, sh);
         if (r != 0) {
             top = (y + h) - r;
```

### gauge24-inner-x-table

Preserve signed variable shifts at 0x14808 and the rounding bias, then test a signed halfword copy of the inner sprite X or a PS1 table address for the separate base at 0x14798. inner-x-table

Full unit 40 / 908 / 516 of 520 B.
Individual link 26 / 838 / 516 of 520 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -9110,5 +9110,6 @@
     s32 unused[2]; /* Original sibling: Start_weapon_charge_draw (same file, the same 0x38 frame) leaves exactly sp+0x10..0x17 unused,
                     * this function's slot; the twin Hud_draw_life_gauge leaves it unused too. */
-    s32 x, y, h, v, x2;
+    s32 x, y, h, v;
+    s16 x2;
     s32 i, r, t, sh;
     u8 *p;
@@ -9133,12 +9134,12 @@
     i = pl->f170;
     p = (u8 *)pl + i * 8; /* PS1-layout: per-player bytes 8 apart */
-    v = PS1_P(s16, Weapon_slot_stat_tables[i])[(s8)p[0x4F5] * 4 + 1];
+    v = PS1_P(s16, *PS1_P(u32, PS1_A(Weapon_slot_stat_tables) + (u32)i * 4))[(s8)p[0x4F5] * 4 + 1];
     sh = D_80089A8C[i * 12];
     t = *(s16 *)(p + 0x4FA) - 1;
-    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
+    r = PS1_SRAV((s32)((u32)(t + (PS1_SRAV((s32)PS1_SLLV(1u, sh), 16))) << 16), sh);
     if (v == 0x7FFF) {
         Hud_draw_sprite(D_8008D674, x2, (s16)(y + h), 0);
     } else {
-        v = (s32)((u32)v << 16) >> sh;
+        v = PS1_SRAV((s32)((u32)v << 16), sh);
         if (r != 0) {
             top = (y + h) - r;
```

### gauge24-table-origin

Preserve signed variable shifts at 0x14808 and the rounding bias, then test a signed halfword copy of the inner sprite X or a PS1 table address for the separate base at 0x14798. table-origin

Full unit 62 / 1338 / 504 of 520 B.
Individual link 48 / 1268 / 504 of 520 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -9133,12 +9133,12 @@
     i = pl->f170;
     p = (u8 *)pl + i * 8; /* PS1-layout: per-player bytes 8 apart */
-    v = PS1_P(s16, Weapon_slot_stat_tables[i])[(s8)p[0x4F5] * 4 + 1];
+    v = PS1_P(s16, *PS1_P(u32, PS1_A(Weapon_slot_stat_tables) + (u32)i * 4))[(s8)p[0x4F5] * 4 + 1];
     sh = D_80089A8C[i * 12];
     t = *(s16 *)(p + 0x4FA) - 1;
-    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
+    r = PS1_SRAV((s32)((u32)(t + (PS1_SRAV((s32)PS1_SLLV(1u, sh), 16))) << 16), sh);
     if (v == 0x7FFF) {
         Hud_draw_sprite(D_8008D674, x2, (s16)(y + h), 0);
     } else {
-        v = (s32)((u32)v << 16) >> sh;
+        v = PS1_SRAV((s32)((u32)v << 16), sh);
         if (r != 0) {
             top = (y + h) - r;
```

### gauge24-arithmetic

Preserve signed variable shifts at 0x14808 and the rounding bias, then test a signed halfword copy of the inner sprite X or a PS1 table address for the separate base at 0x14798. arithmetic

Full unit 62 / 1338 / 504 of 520 B.
Individual link 48 / 1268 / 504 of 520 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -9136,9 +9136,9 @@
     sh = D_80089A8C[i * 12];
     t = *(s16 *)(p + 0x4FA) - 1;
-    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
+    r = PS1_SRAV((s32)((u32)(t + (PS1_SRAV((s32)PS1_SLLV(1u, sh), 16))) << 16), sh);
     if (v == 0x7FFF) {
         Hud_draw_sprite(D_8008D674, x2, (s16)(y + h), 0);
     } else {
-        v = (s32)((u32)v << 16) >> sh;
+        v = PS1_SRAV((s32)((u32)v << 16), sh);
         if (r != 0) {
             top = (y + h) - r;
```

### gauge24-inner-x

Preserve signed variable shifts at 0x14808 and the rounding bias, then test a signed halfword copy of the inner sprite X or a PS1 table address for the separate base at 0x14798. inner-x

Full unit 40 / 908 / 516 of 520 B.
Individual link 26 / 838 / 516 of 520 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -9110,5 +9110,6 @@
     s32 unused[2]; /* Original sibling: Start_weapon_charge_draw (same file, the same 0x38 frame) leaves exactly sp+0x10..0x17 unused,
                     * this function's slot; the twin Hud_draw_life_gauge leaves it unused too. */
-    s32 x, y, h, v, x2;
+    s32 x, y, h, v;
+    s16 x2;
     s32 i, r, t, sh;
     u8 *p;
@@ -9136,9 +9137,9 @@
     sh = D_80089A8C[i * 12];
     t = *(s16 *)(p + 0x4FA) - 1;
-    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
+    r = PS1_SRAV((s32)((u32)(t + (PS1_SRAV((s32)PS1_SLLV(1u, sh), 16))) << 16), sh);
     if (v == 0x7FFF) {
         Hud_draw_sprite(D_8008D674, x2, (s16)(y + h), 0);
     } else {
-        v = (s32)((u32)v << 16) >> sh;
+        v = PS1_SRAV((s32)((u32)v << 16), sh);
         if (r != 0) {
             top = (y + h) - r;
```

## Contact_test_object

### contact-target-addresses

Carry original PS1 addresses across calls instead of converting translated pointers back to the ABI representation.

Full unit 66 / 939 / 1568 of 1568 B.
Individual link 47 / 844 / 1568 of 1568 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4085,5 +4085,5 @@
     s32 result;

-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
     vec = *(u32 *)(target_rec + 0x78); /* PS1-layout */
     Map_set_probe_vector(vec != 0 ? PS1_P(Vec3i, vec) : NULL);
@@ -4142,6 +4142,6 @@
     SPAD8(0xF6) = target_rec[0x74]; /* PS1-layout */
     SPAD8(0xF7) = target_rec[0x76]; /* PS1-layout */
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
     if (result > 0) {
         if (HIT_AXIS(gap[0], rel[0]) || HIT_AXIS(gap[1], rel[1]) || HIT_AXIS(gap[2], rel[2])) {
```

### contact-gap-vectors

Give the measured displacement vectors their full VECTOR storage and use the real xyz members, looking for the missing 8 bytes of frame without a padding local.

Full unit 84 / 1338 / 1568 of 1568 B.
Individual link 65 / 1243 / 1568 of 1568 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4076,5 +4076,6 @@
     MATRIX rot_matrix;
     VECTOR cur, sav; /* copies of the target's two position vectors (+0x1C, +0x34), as blocks */
-    s32 gap[3], object_pos[4], object_prev[4], rel[3];
+    VECTOR gap, rel;
+    s32 object_pos[4], object_prev[4];
     VECTOR move, zero;
     SVECTOR rot;
@@ -4134,10 +4135,10 @@
     cur = *(VECTOR *)(target_rec + 0x1C); /* PS1-layout */
     sav = *(VECTOR *)(target_rec + 0x34); /* PS1-layout */
-    gap[0] = (u32)cur.vx - (u32)sav.vx;
-    gap[1] = (u32)cur.vy - (u32)sav.vy;
-    gap[2] = (u32)cur.vz - (u32)sav.vz;
-    rel[0] = (u32)object_pos[0] - (u32)object_prev[0];
-    rel[1] = (u32)object_pos[1] - (u32)object_prev[1];
-    rel[2] = (u32)object_pos[2] - (u32)object_prev[2];
+    gap.vx = (u32)cur.vx - (u32)sav.vx;
+    gap.vy = (u32)cur.vy - (u32)sav.vy;
+    gap.vz = (u32)cur.vz - (u32)sav.vz;
+    rel.vx = (u32)object_pos[0] - (u32)object_prev[0];
+    rel.vy = (u32)object_pos[1] - (u32)object_prev[1];
+    rel.vz = (u32)object_pos[2] - (u32)object_prev[2];
     SPAD8(0xF6) = target_rec[0x74]; /* PS1-layout */
     SPAD8(0xF7) = target_rec[0x76]; /* PS1-layout */
@@ -4145,5 +4146,5 @@
     result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
     if (result > 0) {
-        if (HIT_AXIS(gap[0], rel[0]) || HIT_AXIS(gap[1], rel[1]) || HIT_AXIS(gap[2], rel[2])) {
+        if (HIT_AXIS(gap.vx, rel.vx) || HIT_AXIS(gap.vy, rel.vy) || HIT_AXIS(gap.vz, rel.vz)) {
             if (target_rec[1] == 0 && *(s8 *)MEMMAP_PTR(SCRATCHPAD(0xF7)) == 0) { /* PS1-layout */
                 *(u32 *)(target_rec + 0x188) = (*(u32 *)(target_rec + 0x188) + (val & 0xFF)) | (val & ~0xFFu); /* PS1-layout */
```

### contact30-height-arms

At 0x9b08 split the release-height correction from its unsigned sum or store it in each arm. At 0x9e38 sample the saved contact byte before publishing the owner, retaining the mode, owner, contact store order. height-arms.

Full unit 62 / 1209 / 1580 of 1568 B.
Individual link 58 / 1189 / 1580 of 1568 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4085,5 +4085,5 @@
     s32 result;

-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
     vec = *(u32 *)(target_rec + 0x78); /* PS1-layout */
     Map_set_probe_vector(vec != 0 ? PS1_P(Vec3i, vec) : NULL);
@@ -4123,9 +4123,8 @@
         *(u16 *)(target_rec + 0x48) = *(u16 *)(target_rec + 0x48) + move.vz; /* PS1-layout */
         if (*(s8 *)(target_rec + 0x74) != 0) { /* PS1-layout */
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            *(u16 *)(target_rec + 0x46) += (u32)move.vy;
         } else {
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
-        }
-        *(u16 *)(target_rec + 0x46) = new_height; /* PS1-layout */
+            *(u16 *)(target_rec + 0x46) = (*(u16 *)(target_rec + 0x46) - 0x200u) + (u32)move.vy;
+        }
         *(s8 *)(target_rec + 0x76) = 0; /* PS1-layout */
         *(u32 *)(target_rec + 0xC0) = 0; /* PS1-layout */
@@ -4142,6 +4141,6 @@
     SPAD8(0xF6) = target_rec[0x74]; /* PS1-layout */
     SPAD8(0xF7) = target_rec[0x76]; /* PS1-layout */
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
     if (result > 0) {
         if (HIT_AXIS(gap[0], rel[0]) || HIT_AXIS(gap[1], rel[1]) || HIT_AXIS(gap[2], rel[2])) {
```

### contact30-arms-contact

At 0x9b08 split the release-height correction from its unsigned sum or store it in each arm. At 0x9e38 sample the saved contact byte before publishing the owner, retaining the mode, owner, contact store order. arms-contact.

Full unit 54 / 1109 / 1580 of 1568 B.
Individual link 50 / 1089 / 1580 of 1568 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4085,5 +4085,5 @@
     s32 result;

-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
     vec = *(u32 *)(target_rec + 0x78); /* PS1-layout */
     Map_set_probe_vector(vec != 0 ? PS1_P(Vec3i, vec) : NULL);
@@ -4123,9 +4123,8 @@
         *(u16 *)(target_rec + 0x48) = *(u16 *)(target_rec + 0x48) + move.vz; /* PS1-layout */
         if (*(s8 *)(target_rec + 0x74) != 0) { /* PS1-layout */
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            *(u16 *)(target_rec + 0x46) += (u32)move.vy;
         } else {
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
-        }
-        *(u16 *)(target_rec + 0x46) = new_height; /* PS1-layout */
+            *(u16 *)(target_rec + 0x46) = (*(u16 *)(target_rec + 0x46) - 0x200u) + (u32)move.vy;
+        }
         *(s8 *)(target_rec + 0x76) = 0; /* PS1-layout */
         *(u32 *)(target_rec + 0xC0) = 0; /* PS1-layout */
@@ -4142,6 +4141,6 @@
     SPAD8(0xF6) = target_rec[0x74]; /* PS1-layout */
     SPAD8(0xF7) = target_rec[0x76]; /* PS1-layout */
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
     if (result > 0) {
         if (HIT_AXIS(gap[0], rel[0]) || HIT_AXIS(gap[1], rel[1]) || HIT_AXIS(gap[2], rel[2])) {
@@ -4153,6 +4152,9 @@
         if (*(s8 *)MEMMAP_PTR(SCRATCHPAD(0xF6)) == 0 && *(s8 *)MEMMAP_PTR(SCRATCHPAD(0xF7)) != 0) {
             target_rec[0x74] = SPAD8(0xF6); /* PS1-layout: the saved mode byte, 0 here */
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
         }
     } else if (result < 0) {
```

### contact30-height-first

At 0x9b08 split the release-height correction from its unsigned sum or store it in each arm. At 0x9e38 sample the saved contact byte before publishing the owner, retaining the mode, owner, contact store order. height-first.

Full unit 67 / 1914 / 1548 of 1568 B.
Individual link 63 / 1894 / 1548 of 1568 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4085,5 +4085,5 @@
     s32 result;

-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
     vec = *(u32 *)(target_rec + 0x78); /* PS1-layout */
     Map_set_probe_vector(vec != 0 ? PS1_P(Vec3i, vec) : NULL);
@@ -4122,10 +4122,9 @@
         *(u16 *)(target_rec + 0x44) = *(u16 *)(target_rec + 0x44) + move.vx; /* PS1-layout */
         *(u16 *)(target_rec + 0x48) = *(u16 *)(target_rec + 0x48) + move.vz; /* PS1-layout */
-        if (*(s8 *)(target_rec + 0x74) != 0) { /* PS1-layout */
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
-        } else {
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
-        }
-        *(u16 *)(target_rec + 0x46) = new_height; /* PS1-layout */
+        new_height = *(u16 *)(target_rec + 0x46); /* PS1-layout */
+        if (*(s8 *)(target_rec + 0x74) == 0) {
+            new_height -= 0x200;
+        }
+        *(u16 *)(target_rec + 0x46) = (u32)new_height + (u32)move.vy; /* PS1-layout */
         *(s8 *)(target_rec + 0x76) = 0; /* PS1-layout */
         *(u32 *)(target_rec + 0xC0) = 0; /* PS1-layout */
@@ -4142,6 +4141,6 @@
     SPAD8(0xF6) = target_rec[0x74]; /* PS1-layout */
     SPAD8(0xF7) = target_rec[0x76]; /* PS1-layout */
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
     if (result > 0) {
         if (HIT_AXIS(gap[0], rel[0]) || HIT_AXIS(gap[1], rel[1]) || HIT_AXIS(gap[2], rel[2])) {
```

### contact30-saved-contact

At 0x9b08 split the release-height correction from its unsigned sum or store it in each arm. At 0x9e38 sample the saved contact byte before publishing the owner, retaining the mode, owner, contact store order. saved-contact.

Full unit 58 / 844 / 1568 of 1568 B.
Individual link 39 / 749 / 1568 of 1568 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4085,5 +4085,5 @@
     s32 result;

-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
     vec = *(u32 *)(target_rec + 0x78); /* PS1-layout */
     Map_set_probe_vector(vec != 0 ? PS1_P(Vec3i, vec) : NULL);
@@ -4142,6 +4142,6 @@
     SPAD8(0xF6) = target_rec[0x74]; /* PS1-layout */
     SPAD8(0xF7) = target_rec[0x76]; /* PS1-layout */
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
     if (result > 0) {
         if (HIT_AXIS(gap[0], rel[0]) || HIT_AXIS(gap[1], rel[1]) || HIT_AXIS(gap[2], rel[2])) {
@@ -4153,6 +4153,9 @@
         if (*(s8 *)MEMMAP_PTR(SCRATCHPAD(0xF6)) == 0 && *(s8 *)MEMMAP_PTR(SCRATCHPAD(0xF7)) != 0) {
             target_rec[0x74] = SPAD8(0xF6); /* PS1-layout: the saved mode byte, 0 here */
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
         }
     } else if (result < 0) {
```

## func_80048EA4

### ground-part-byte-snapshot

Use byte copies on either side of the existing memory-order point to preserve odd-address and overlap behavior.

Full unit 66 / 1207 / 904 of 872 B.
Individual link 64 / 1197 / 904 of 872 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -423,7 +423,7 @@
     Bytes8 point;

-    point = *(Bytes8 *)pos; /* snapshot before either potentially overlapping store */
+    __builtin_memcpy(&point, pos, sizeof(point));
     PS1_ORDER();
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    __builtin_memcpy(MEMMAP_PTR(SCRATCHPAD(0xC0)), &point, sizeof(point));
     n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     Map_set_probe_vector((Vec3i *)vec);
```

### point42-wide-snapshot

Snapshot the two potentially unaligned source words into scalar storage before either destination write. Test whether the frontend can eliminate the extra eight-byte aggregate spill at 0x08fc without losing overlap safety.

Full unit 66 / 1207 / 904 of 872 B.
Individual link 64 / 1197 / 904 of 872 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -421,9 +421,9 @@
     s32 best = 0x7FFF;
     s32 prev, n, k, flip;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot before either potentially overlapping store */
-    PS1_ORDER();
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    unsigned long long value;
+    u8 *dst = MEMMAP_PTR(SCRATCHPAD(0xC0));
+
+    __builtin_memcpy(&value, pos, 8);
+    __builtin_memcpy(dst, &value, 8);
     n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     Map_set_probe_vector((Vec3i *)vec);
```

### point42-wide-ordered

Snapshot the two potentially unaligned source words into scalar storage before either destination write. Test whether the frontend can eliminate the extra eight-byte aggregate spill at 0x08fc without losing overlap safety.

Full unit 66 / 1207 / 904 of 872 B.
Individual link 64 / 1197 / 904 of 872 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -421,9 +421,10 @@
     s32 best = 0x7FFF;
     s32 prev, n, k, flip;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot before either potentially overlapping store */
+    unsigned long long value;
+    u8 *dst = MEMMAP_PTR(SCRATCHPAD(0xC0));
+
+    __builtin_memcpy(&value, pos, 8);
     PS1_ORDER();
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    __builtin_memcpy(dst, &value, 8);
     n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     Map_set_probe_vector((Vec3i *)vec);
```

### point42-word-pair-snapshot

Snapshot the two potentially unaligned source words into scalar storage before either destination write. Test whether the frontend can eliminate the extra eight-byte aggregate spill at 0x08fc without losing overlap safety.

Full unit 72 / 2212 / 928 of 872 B.
Individual link 70 / 2202 / 928 of 872 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -421,9 +421,11 @@
     s32 best = 0x7FFF;
     s32 prev, n, k, flip;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot before either potentially overlapping store */
-    PS1_ORDER();
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    u32 lo, hi;
+    u8 *dst = MEMMAP_PTR(SCRATCHPAD(0xC0));
+
+    __builtin_memcpy(&lo, pos, 4);
+    __builtin_memcpy(&hi, pos + 4, 4);
+    __builtin_memcpy(dst, &lo, 4);
+    __builtin_memcpy(dst + 4, &hi, 4);
     n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     Map_set_probe_vector((Vec3i *)vec);
```

### point42-word-pair-ordered

Snapshot the two potentially unaligned source words into scalar storage before either destination write. Test whether the frontend can eliminate the extra eight-byte aggregate spill at 0x08fc without losing overlap safety.

Full unit 72 / 2212 / 928 of 872 B.
Individual link 70 / 2202 / 928 of 872 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -421,9 +421,12 @@
     s32 best = 0x7FFF;
     s32 prev, n, k, flip;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot before either potentially overlapping store */
+    u32 lo, hi;
+    u8 *dst = MEMMAP_PTR(SCRATCHPAD(0xC0));
+
+    __builtin_memcpy(&lo, pos, 4);
+    __builtin_memcpy(&hi, pos + 4, 4);
     PS1_ORDER();
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    __builtin_memcpy(dst, &lo, 4);
+    __builtin_memcpy(dst + 4, &hi, 4);
     n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     Map_set_probe_vector((Vec3i *)vec);
```

## Moji_run_windows

### windows-slot-mask

Combine the two flag ORs before publishing them, deriving the current slot bit with the admitted PS1 variable shift.

Full unit 73 / 2305 / 1976 of 1980 B.
Individual link 45 / 2165 / 1976 of 1980 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4857,6 +4857,5 @@
     for (r = Moji_work; r < Moji_work + 5; r++) {
         if ((s32)r->flags < 0) {
-            D_80098A58 |= 1u << 31;
-            D_80098A58 |= 0x8000000 >> (r - Moji_work);
+            D_80098A58 |= 0x80000000u | (u32)PS1_SRAV(0x08000000u, r - Moji_work);
             if ((D_80098A58 & 0x40000) == 0 && (D_80098A58 & (0x10000 >> r->idx)) == 0) {
                 r->pad.h.hB8 = D_800C0C26[0];
```

### windows-independent-index

Carry a real slot number through the five active-slot iterations to avoid a pointer-difference division during flag publication.

Full unit 143 / 5632 / 1912 of 1980 B.
Individual link 123 / 5392 / 1912 of 1980 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4849,4 +4849,5 @@
     u32 *next; /* the scratchpad word of the next free primitive */
     u8 cmd;
+    s32 index;

     if ((D_80098A58 & 0x400000) != 0 || Frame_skip_scene_draw[0] != 0) {
@@ -4855,8 +4856,8 @@
     D_80098A58 &= 0x3043FFFF;
     D_80098B2C = 0;
-    for (r = Moji_work; r < Moji_work + 5; r++) {
+    for (index = 0, r = Moji_work; index < 5; index++, r++) {
         if ((s32)r->flags < 0) {
             D_80098A58 |= 1u << 31;
-            D_80098A58 |= 0x8000000 >> (r - Moji_work);
+            D_80098A58 |= 0x8000000 >> index;
             if ((D_80098A58 & 0x40000) == 0 && (D_80098A58 & (0x10000 >> r->idx)) == 0) {
                 r->pad.h.hB8 = D_800C0C26[0];
@@ -4957,5 +4958,5 @@
         }
         if (r != &Moji_work[4]) {
-            D_80098B2C |= (u32)(s32)r->b71 << ((r - Moji_work) * 8);
+            D_80098B2C |= (u32)(s32)r->b71 << (index * 8);
         }
         r->flags &= 0xAF7FFFFF;
```

## Moji_cmd_B8_answer_list_build

### answer-affine-flags

Keep the table base as one PS1 address and add the independently computed byte offsets only on each flag read.

Full unit 79 / 3370 / 912 of 928 B.
Individual link 73 / 3060 / 912 of 928 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6367,6 +6367,6 @@
     Moji_list_count = 0;
     D_8009899C = D_800988F4;
-    seen = PS1_A(Sce_flag) + (first >> 3);
-    known = PS1_A(Sce_flag) + ((s32)(first - 0x80) >> 3);
+    seen = first >> 3;
+    known = (s32)(first - 0x80) >> 3;
     h = (s16)Player_life_max[0];
     if (h >= 0xA0) {
@@ -6384,5 +6384,5 @@
     for (i = 0; i < D_80097F68[D_80098850]; i++) {
         if (Sce_flag_test(0x2EE) == 0) {
-            if (((*PS1_P(u8, known + (i >> 3)) | ~*PS1_P(u8, seen + (i >> 3))) & (0x80 >> (i & 7))) != 0) { /* PS1-layout */
+            if (((*PS1_P(u8, PS1_A(Sce_flag) + known + (i >> 3)) | ~*PS1_P(u8, PS1_A(Sce_flag) + seen + (i >> 3))) & (0x80 >> (i & 7))) != 0) { /* PS1-layout */
                 if (D_80098850 != 1) {
                     continue;
@@ -6397,5 +6397,5 @@
             }
         } else {
-            if ((*PS1_P(u8, known + (i >> 3)) & *PS1_P(u8, seen + (i >> 3)) & (0x80 >> (i & 7))) == 0) { /* PS1-layout */
+            if ((*PS1_P(u8, PS1_A(Sce_flag) + known + (i >> 3)) & *PS1_P(u8, PS1_A(Sce_flag) + seen + (i >> 3)) & (0x80 >> (i & 7))) == 0) { /* PS1-layout */
                 continue;
             }
```

### b835-shared-entry

Target 0xe9ec computes the seven-byte skip before the cursor store at 0xe9f4. Test the shared-entry form of the two entry paths.

Full unit 96 / 3803 / 860 of 928 B.
Individual link 90 / 3763 / 860 of 928 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6414,47 +6414,29 @@
     }
     cnt = Moji_list_count;
-    if (cnt != 0) {
-        if ((u32)cnt < 5) {
-            pos = slot->w6C;
-            entry = PS1_P(u8, pos - cnt)[7];
-            if (entry == 0xFF) {
-                slot->w6C = pos + 7;
-            } else {
-                text_base = slot->w44;
-                slot->sC2 = entry;
-                if (text_base != 0) {
-                    text_pos = text_base + *PS1_P(u16, text_base + entry * 2);
-                } else {
-                    text_pos = D_8008CACC[entry];
-                }
-                slot->w48 = text_pos;
-                slot->w6C = text_pos;
-                slot->color = 0;
-                slot->colorSet = 0;
-                slot->b72 = 0;
-            }
-        } else {
-            slot->w6C += 7;
-        }
-    } else {
-        pos = slot->w6C;
+    pos = slot->w6C;
+    if (cnt == 0) {
         entry = PS1_P(u8, pos)[2];
-        if (entry == 0xFF) {
-            slot->w6C = pos + 7;
-        } else {
-            text_base = slot->w44;
-            slot->sC2 = entry;
-            if (text_base != 0) {
-                text_pos = text_base + *PS1_P(u16, text_base + entry * 2);
-            } else {
-                text_pos = D_8008CACC[entry];
-            }
-            slot->w48 = text_pos;
-            slot->w6C = text_pos;
-            slot->color = 0;
-            slot->colorSet = 0;
-            slot->b72 = 0;
-        }
-    }
+    } else if ((u32)cnt < 5) {
+        entry = PS1_P(u8, (u32)pos - cnt)[7];
+    } else {
+        slot->w6C = (u32)pos + 7;
+        return 1;
+    }
+    if (entry == 0xff) {
+        slot->w6C = (u32)pos + 7;
+        return 1;
+    }
+    text_base = slot->w44;
+    slot->sC2 = entry;
+    if (text_base != 0) {
+        text_pos = (u32)text_base + *PS1_P(u16, (u32)text_base + entry * 2);
+    } else {
+        text_pos = D_8008CACC[entry];
+    }
+    slot->w48 = text_pos;
+    slot->w6C = text_pos;
+    slot->color = 0;
+    slot->colorSet = 0;
+    slot->b72 = 0;
     return 1;
 }
```

### b835-return-arm

Target 0xe9ec computes the seven-byte skip before the cursor store at 0xe9f4. Test the return-arm form of the two entry paths.

Full unit 74 / 2538 / 928 of 928 B.
Individual link 69 / 2518 / 928 of 928 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6419,5 +6419,6 @@
             entry = PS1_P(u8, pos - cnt)[7];
             if (entry == 0xFF) {
-                slot->w6C = pos + 7;
+                slot->w6C = (u32)pos + 7;
+                return 1;
             } else {
                 text_base = slot->w44;
```

### b835-unsigned-cursor

Target 0xe9ec computes the seven-byte skip before the cursor store at 0xe9f4. Test the unsigned-cursor form of the two entry paths.

Full unit 74 / 2538 / 928 of 928 B.
Individual link 69 / 2518 / 928 of 928 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -6363,5 +6363,5 @@
     u8 entry;
     s32 text_base, text_pos;
-    s32 pos;
+    u32 pos;

     Moji_list_count = 0;
@@ -6416,8 +6416,8 @@
     if (cnt != 0) {
         if ((u32)cnt < 5) {
-            pos = slot->w6C;
-            entry = PS1_P(u8, pos - cnt)[7];
+            pos = (u32)slot->w6C;
+            entry = PS1_P(u8, (u32)pos - cnt)[7];
             if (entry == 0xFF) {
-                slot->w6C = pos + 7;
+                slot->w6C = (u32)pos + 7;
             } else {
                 text_base = slot->w44;
@@ -6438,8 +6438,8 @@
         }
     } else {
-        pos = slot->w6C;
+        pos = (u32)slot->w6C;
         entry = PS1_P(u8, pos)[2];
         if (entry == 0xFF) {
-            slot->w6C = pos + 7;
+            slot->w6C = (u32)pos + 7;
         } else {
             text_base = slot->w44;
```

## Contact_push_out

### contact-pass-mask

Form the bit used in the part filter once on entry, after declaring the pass counter; use the boolean complement of the input mode bit.

Full unit 109 / 2263 / 1624 of 1620 B.
Individual link 106 / 2248 / 1624 of 1620 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4396,4 +4396,5 @@
     s32 hit = 0;
     s32 pass = 0;
+    u16 reject = (mode ^ 0x8000) & 0x8000;
     s32 dx, dy, dz, ret;

@@ -4451,5 +4452,5 @@

                     do {
-                        if (!((*(u16 *)(q + 2) & (mode ^ 0x8000)) & 0x8000)) {
+                        if (!(*(u16 *)(q + 2) & reject)) {
                             box[4] = SPAD16(0xE2) + *(u16 *)(part + 0);
                             box[5] = SPAD16(0xE2) + *(u16 *)(part + 2); /* PS1-layout */
```

### contact-part-members

Advance one typed part cursor through its two endpoints, type and flags, in place of two byte cursors.

Full unit 77 / 1401 / 1624 of 1620 B.
Individual link 74 / 1386 / 1624 of 1620 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -4447,18 +4447,19 @@
                     hit = 0;
                 } else {
-                    u8 *q = part + 4; /* PS1-layout: the eight-byte part records are walked by byte stride */
+                    typedef struct {u16 low, high, type, flags;} Part;
+                    PS1_LAYOUT(Part, 8);
+                    Part *piece = (Part *)part;
                     s32 cnt = *(s32 *)(ent + 0xC);

                     do {
-                        if (!((*(u16 *)(q + 2) & (mode ^ 0x8000)) & 0x8000)) {
-                            box[4] = SPAD16(0xE2) + *(u16 *)(part + 0);
-                            box[5] = SPAD16(0xE2) + *(u16 *)(part + 2); /* PS1-layout */
-                            hit = Map_part_collide(box, *(u16 *)q, res);
+                        if (!((piece->flags & (mode ^ 0x8000)) & 0x8000)) {
+                            box[4] = SPAD16(0xE2) + piece->low;
+                            box[5] = SPAD16(0xE2) + piece->high; /* PS1-layout */
+                            hit = Map_part_collide(box, piece->type, res);
                             if (hit != 0) {
                                 goto adjust;
                             }
                         }
-                        part += 8; /* PS1-layout */
-                        q += 8; /* PS1-layout */
+                        piece++;
                     } while (--cnt != 0);
                 }
```

## Model_draw_jointed_pools

### joint-pools-count

Walk backward from the one-past address, decrementing before either read. Retain an independent item count.

Full unit 81 / 6842 / 384 of 432 B.
Individual link 78 / 6547 / 384 of 432 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3992,6 +3992,7 @@
     }
     Draw_timer_last[0] = VSync(1);
-    for (i = 3; i >= 0; i--) {
-        obj = D_800C3580 + i * 0x5A4;
+    obj = D_800C3580 + 4 * 0x5A4;
+    for (i = 4; i != 0; --i) {
+        obj -= 0x5A4;
         if ((obj[0] & obj[6] & 2) != 0) {
             if (Game_stage[0] == STAGE_AIR_BATTLE) {
@@ -4004,6 +4005,7 @@
     Draw_elapsed_jointed_5A4[0] = (VSync(1) - Draw_timer_last[0]) & 0xFFFF;
     Draw_timer_last[0] = VSync(1);
-    for (i = 15; i >= 0; i--) {
-        obj = D_8009F108 + i * 0x3C0;
+    obj = D_8009F108 + 16 * 0x3C0;
+    for (i = 16; i != 0; --i) {
+        obj -= 0x3C0;
         if ((obj[0] & obj[6] & 2) != 0) {
             if (Game_stage[0] == STAGE_AIR_BATTLE) {
```

### joint-pools-end

Walk backward from the one-past address, decrementing before either read. Test the base for termination.

Full unit 66 / 6695 / 384 of 432 B.
Individual link 62 / 6395 / 384 of 432 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3985,5 +3985,4 @@
  * low 16 bits) go to Draw_elapsed_jointed_5A4 and Draw_elapsed_jointed_3C0, Draw_timer_last holds the last reading. */
 void Model_draw_jointed_pools(void) {
-    s32 i;
     u8 *obj;

@@ -3992,6 +3991,7 @@
     }
     Draw_timer_last[0] = VSync(1);
-    for (i = 3; i >= 0; i--) {
-        obj = D_800C3580 + i * 0x5A4;
+    obj = D_800C3580 + 4 * 0x5A4;
+    while (obj != D_800C3580) {
+        obj -= 0x5A4;
         if ((obj[0] & obj[6] & 2) != 0) {
             if (Game_stage[0] == STAGE_AIR_BATTLE) {
@@ -4004,6 +4004,7 @@
     Draw_elapsed_jointed_5A4[0] = (VSync(1) - Draw_timer_last[0]) & 0xFFFF;
     Draw_timer_last[0] = VSync(1);
-    for (i = 15; i >= 0; i--) {
-        obj = D_8009F108 + i * 0x3C0;
+    obj = D_8009F108 + 16 * 0x3C0;
+    while (obj != D_8009F108) {
+        obj -= 0x3C0;
         if ((obj[0] & obj[6] & 2) != 0) {
             if (Game_stage[0] == STAGE_AIR_BATTLE) {
```

### joint43-stage-first

Test the stage before the flags in both loops. Target 0x8a80–0x8ac4 selects the stage first and repeats the signed flag-byte read in each arm. The count and offset forms also distinguish the trip count from the descending object index.

Full unit 50 / 2800 / 436 of 432 B.
Individual link 34 / 2720 / 436 of 432 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3994,10 +3994,10 @@
     for (i = 3; i >= 0; i--) {
         obj = D_800C3580 + i * 0x5A4;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if ((obj[0] & obj[6] & 2) != 0) {
                 Model_draw_jointed_st17(obj);
-            } else {
-                Model_draw_jointed(obj);
-            }
+            }
+        } else if ((obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
         }
     }
@@ -4006,10 +4006,10 @@
     for (i = 15; i >= 0; i--) {
         obj = D_8009F108 + i * 0x3C0;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if ((obj[0] & obj[6] & 2) != 0) {
                 Model_draw_jointed_st17(obj);
-            } else {
-                Model_draw_jointed(obj);
-            }
+            }
+        } else if ((obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
         }
     }
```

### joint43-count-signed

Test the stage before the flags in both loops. Target 0x8a80–0x8ac4 selects the stage first and repeats the signed flag-byte read in each arm. The count and offset forms also distinguish the trip count from the descending object index.

Full unit 51 / 2050 / 436 of 432 B.
Individual link 35 / 1970 / 436 of 432 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3992,24 +3992,26 @@
     }
     Draw_timer_last[0] = VSync(1);
-    for (i = 3; i >= 0; i--) {
+    i = 4;
+    while (i-- != 0) {
         obj = D_800C3580 + i * 0x5A4;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
                 Model_draw_jointed_st17(obj);
-            } else {
-                Model_draw_jointed(obj);
-            }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
         }
     }
     Draw_elapsed_jointed_5A4[0] = (VSync(1) - Draw_timer_last[0]) & 0xFFFF;
     Draw_timer_last[0] = VSync(1);
-    for (i = 15; i >= 0; i--) {
+    i = 16;
+    while (i-- != 0) {
         obj = D_8009F108 + i * 0x3C0;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
                 Model_draw_jointed_st17(obj);
-            } else {
-                Model_draw_jointed(obj);
-            }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
         }
     }
```

### joint43-offset-signed

Test the stage before the flags in both loops. Target 0x8a80–0x8ac4 selects the stage first and repeats the signed flag-byte read in each arm. The count and offset forms also distinguish the trip count from the descending object index.

Full unit 47 / 2490 / 436 of 432 B.
Individual link 31 / 2410 / 436 of 432 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3985,5 +3985,5 @@
  * low 16 bits) go to Draw_elapsed_jointed_5A4 and Draw_elapsed_jointed_3C0, Draw_timer_last holds the last reading. */
 void Model_draw_jointed_pools(void) {
-    s32 i;
+    s32 i, offset;
     u8 *obj;

@@ -3992,24 +3992,30 @@
     }
     Draw_timer_last[0] = VSync(1);
-    for (i = 3; i >= 0; i--) {
-        obj = D_800C3580 + i * 0x5A4;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    i = 4;
+    offset = 4 * 0x5A4;
+    while (i-- != 0) {
+        offset -= 0x5A4;
+        obj = D_800C3580 + offset;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
                 Model_draw_jointed_st17(obj);
-            } else {
-                Model_draw_jointed(obj);
-            }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
         }
     }
     Draw_elapsed_jointed_5A4[0] = (VSync(1) - Draw_timer_last[0]) & 0xFFFF;
     Draw_timer_last[0] = VSync(1);
-    for (i = 15; i >= 0; i--) {
-        obj = D_8009F108 + i * 0x3C0;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    i = 16;
+    offset = 16 * 0x3C0;
+    while (i-- != 0) {
+        offset -= 0x3C0;
+        obj = D_8009F108 + offset;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
                 Model_draw_jointed_st17(obj);
-            } else {
-                Model_draw_jointed(obj);
-            }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
         }
     }
```

## func_80049C54

### copy-through-temp-swept

Retain read-before-write and odd-address behavior with two bytewise library-free transfers via the local snapshot.

Full unit 80 / 2541 / 1100 of 1036 B.
Individual link 78 / 2531 / 1100 of 1036 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -856,8 +856,8 @@
     /* Each point through a snapshot, read just before its own store as the asm does: the test passes scratchpad 0xBC (overlapping 0xC0) for pos and
      * 0xC0 or 0xC4 for pos2 (pos2 then reads the first copy; 0xC4 also overlaps 0xC8). */
-    point = *(Bytes8 *)pos;
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
-    point = *(Bytes8 *)pos2;
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC8)) = point;
+    __builtin_memcpy(&point, pos, sizeof(point));
+    __builtin_memcpy(MEMMAP_PTR(SCRATCHPAD(0xC0)), &point, sizeof(point));
+    __builtin_memcpy(&point, pos2, sizeof(point));
+    __builtin_memcpy(MEMMAP_PTR(SCRATCHPAD(0xC8)), &point, sizeof(point));
     if ((SPU16(0xC0) ^ SPU16(0xC8)) & 0x8000) {
         if (abs((s16)SPU16(0xC0)) > 0x4000) {
```

## Map_clip_diamond

### diamond-input-snapshot

Read the four input bounds through one value snapshot before the first potentially aliasing write; retain the signed halfword narrowing on each adjustment.

Full unit 81 / 5585 / 460 of 448 B.
Individual link 81 / 5585 / 460 of 448 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2549,8 +2549,9 @@
     s32 dx, dy, m, d, cx, cy, xl, xr, yt, yb;

-    x0 = bounds->x0;
-    x1 = bounds->x1;
-    y0 = bounds->y0;
-    y1 = bounds->y1;
+    Bounds input = *bounds;
+    x0 = input.x0;
+    x1 = input.x1;
+    y0 = input.y0;
+    y1 = input.y1;
     bounds->x0 = x0 = x0 - work->x0;
     bounds->x1 = x1 = x1 - work->x1;
```

### diamond27-origin-first

Test the first scratch origin load between input halfwords and/or take the narrowed signed coordinate from its output assignment at the four stores. Configuration origin-first.

Full unit 87 / 4895 / 428 of 448 B.
Individual link 87 / 4895 / 428 of 448 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2549,9 +2549,11 @@
     s32 dx, dy, m, d, cx, cy, xl, xr, yt, yb;

+    u16 origin;
     x0 = bounds->x0;
+    origin = work->x0;
     x1 = bounds->x1;
     y0 = bounds->y0;
     y1 = bounds->y1;
-    bounds->x0 = x0 = x0 - work->x0;
+    bounds->x0 = x0 = x0 - origin;
     bounds->x1 = x1 = x1 - work->x1;
     bounds->y0 = y0 = y0 - work->y0;
```

### diamond27-both

Test the first scratch origin load between input halfwords and/or take the narrowed signed coordinate from its output assignment at the four stores. Configuration both.

Full unit 83 / 4855 / 428 of 448 B.
Individual link 83 / 4855 / 428 of 448 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2549,12 +2549,14 @@
     s32 dx, dy, m, d, cx, cy, xl, xr, yt, yb;

+    u16 origin;
     x0 = bounds->x0;
+    origin = work->x0;
     x1 = bounds->x1;
     y0 = bounds->y0;
     y1 = bounds->y1;
-    bounds->x0 = x0 = x0 - work->x0;
-    bounds->x1 = x1 = x1 - work->x1;
-    bounds->y0 = y0 = y0 - work->y0;
-    bounds->y1 = y1 = y1 - work->y1;
+    x0 = (bounds->x0 = x0 - origin);
+    x1 = (bounds->x1 = x1 - work->x1);
+    y0 = (bounds->y0 = y0 - work->y0);
+    y1 = (bounds->y1 = y1 - work->y1);
     dy = y1 - y0;
     py = work->py;
```

### diamond27-store-result

Test the first scratch origin load between input halfwords and/or take the narrowed signed coordinate from its output assignment at the four stores. Configuration store-result.

Full unit 83 / 4855 / 428 of 448 B.
Individual link 83 / 4855 / 428 of 448 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2553,8 +2553,8 @@
     y0 = bounds->y0;
     y1 = bounds->y1;
-    bounds->x0 = x0 = x0 - work->x0;
-    bounds->x1 = x1 = x1 - work->x1;
-    bounds->y0 = y0 = y0 - work->y0;
-    bounds->y1 = y1 = y1 - work->y1;
+    x0 = (bounds->x0 = x0 - work->x0);
+    x1 = (bounds->x1 = x1 - work->x1);
+    y0 = (bounds->y0 = y0 - work->y0);
+    y1 = (bounds->y1 = y1 - work->y1);
     dy = y1 - y0;
     py = work->py;
```

## Hud_step

### hud-timer-symbols

Use the two existing named countdown-array symbols at +0x1c and +0x1e, retaining the signed tests and update order.

Full unit 106 / 2390 / 1132 of 1128 B.
Individual link 160 / 2675 / 1132 of 1128 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -8790,11 +8790,12 @@
     s32 offset;
     u32 i;
+    extern s16 Player_invulnerability_timer[], Player_camouflage_timer[];

     Hud_weapon_charge_dispatch(D_800BBD9C);
-    if (Hud_work[0].rec[0].count0 > 0) {
-        Hud_work[0].rec[0].count0 -= 1;
-    }
-    if (Hud_work[0].rec[0].count1 > 0) {
-        Hud_work[0].rec[0].count1 -= 1;
+    if (Player_invulnerability_timer[0] > 0) {
+        Player_invulnerability_timer[0] -= 1;
+    }
+    if (Player_camouflage_timer[0] > 0) {
+        Player_camouflage_timer[0] -= 1;
     }
     D_80098B18 = 0;
```

## Map_probe_ceiling

### copy-through-temp-ceiling

Retain read-before-write and odd-address behavior with two bytewise library-free transfers via the local snapshot.

Full unit 106 / 3627 / 768 of 764 B.
Individual link 104 / 3617 / 768 of 764 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -619,6 +619,6 @@
     Bytes8 point;

-    point = *(Bytes8 *)pos; /* snapshot first: the caller may pass scratchpad 0xBC, which overlaps 0xC0 by four bytes */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    __builtin_memcpy(&point, pos, sizeof(point));
+    __builtin_memcpy(MEMMAP_PTR(SCRATCHPAD(0xC0)), &point, sizeof(point));
     k = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     Map_set_probe_vector((Vec3i *)vec);
```

## Scene_draw_step

### scene-projection-source

Point GTE loads at the actor position itself rather than copying the SVECTOR through the frame before projection.

Full unit 110 / 4793 / 768 of 852 B.
Individual link 102 / 4753 / 768 of 852 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1462,7 +1462,7 @@
     for (i = 0; i < 0x20; i++, p += 0x10C) { /* PS1-layout */
         if (p[2] == 0x33 && (p[0] & 1) != 0 && p[3] == 0xFE) {
-            v = *(SVECTOR *)(p + 0xAC);
-            gte_lwc2(0, &v, 0);
-            gte_lwc2(1, &v, 4);
+            const SVECTOR *actor_pos = (const SVECTOR *)(p + 0xAC);
+            gte_lwc2(0, actor_pos, 0);
+            gte_lwc2(1, actor_pos, 4);
             gte_ld_wait();
             gte_rtps();
```

## Map_draw_tiles

### tiles-window-table

Select the table pointer by the mode test and index once with the signedness of the scratch byte preserved.

Full unit 132 / 3487 / 1688 of 1700 B.
Individual link 127 / 3442 / 1688 of 1700 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -341,9 +341,5 @@
     D_8009886C[0] = 0;
     gte_ctc2_tv(MEMMAP_PTR(SCRATCHPAD(0x30)));
-    if ((SP_U8(0x78) & 4) && SP_U8(0x74) < 3) {
-        k = D_80097C84[SP_U8(0x74)];
-    } else {
-        k = D_80097C78[SP_U8(0x74)];
-    }
+    k = ((SP_U8(0x78) & 4) && SP_U8(0x74) < 3 ? D_80097C84 : D_80097C78)[SP_U8(0x74)];
     SP_S16(0x76) = k;
     yaw_sin = rsin(Camera_view_yaw[0]);
```

## Player_draw_prepare

### player-colour-accumulate

Accumulate the replicated colour in the scratch word from red through blue to adjust the live range of the command constant.

Full unit 110 / 4860 / 860 of 932 B.
Individual link 106 / 4830 / 860 of 932 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3724,5 +3724,5 @@
             if (r0 != 0) {
                 c = (D_800BBCF8[(*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 0x1F) * 2] >> 6) + 0xBF;
-                *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE4)) = ((u32)c << 8) | 0x24000000 | c | ((u32)c << 16);
+                *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE4)) = (0x24000000u | (u32)c) | ((u32)c << 8) | ((u32)c << 16);
             }
             if (r1 != 0) {
```

### player-index-even

Derive the two even bucket bounds with a bit mask and keep the rounded lower bound in its own variable.

Full unit 118 / 5595 / 856 of 932 B.
Individual link 114 / 5565 / 856 of 932 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3740,6 +3740,6 @@
     }
     t0 = z - 0x100;
-    t1 = ((t0 >> 1) * 2) + 2;
-    t2 = ((z + 0xFF) >> 1) * 2;
+    t1 = (t0 & ~1) + 2;
+    t2 = (z + 0xFF) & ~1;
     t6 = t2 + 2;
     Draw_ot_bias = t0;
```

## Map_wall_probe

### copy-through-temp-wall

Retain read-before-write and odd-address behavior with two bytewise library-free transfers via the local snapshot.

Full unit 120 / 2096 / 1152 of 1112 B.
Individual link 120 / 2096 / 1152 of 1112 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -732,6 +732,6 @@
     Bytes8 point;

-    point = *(Bytes8 *)pos; /* snapshot first: the test passes scratchpad 0xBC, which overlaps 0xC0 by four bytes */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    __builtin_memcpy(&point, pos, sizeof(point));
+    __builtin_memcpy(MEMMAP_PTR(SCRATCHPAD(0xC0)), &point, sizeof(point));
     n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
     Map_set_probe_vector((Vec3i *)vec);
```

## Map_collide_move

### collide-cell-cursor

Anchor the reverse cell walk at the first list address and use the decreasing index only for the actual cell load.

Full unit 149 / 3800 / 1820 of 1820 B.
Individual link 145 / 3780 / 1820 of 1820 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1577,5 +1577,5 @@
         {
             {
-                s16 *cell_slot = &((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[k];
+                s16 *cell_list = MEMMAP_PTR(SCRATCHPAD(0x118));
                 s32 cell, tile;

@@ -1587,5 +1587,5 @@
                 correction[1] = current->vy - target->vy;
                 correction[2] = current->vz - target->vz;
-                cell = *cell_slot;
+                cell = cell_list[k];
                 tile = Map_tile_by_index(cell);
                 if (tile <= 0) {
```

## Model_draw_block_bounded

### model_draw_block_bounded-projection-cursors

Track SXY and SZ output cursors independently across each RTPT group, then retain the original bases for face indexing.

Full unit 136 / 6558 / 1088 of 1088 B.
Individual link 136 / 6558 / 1088 of 1088 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3881,4 +3881,6 @@
     u8 *face;

+    u32 *projected = screen_xy;
+    u16 *projected_depth = depths;
     for (i = 0; i < vertex_count; i += 3) {
         s32 group_depth[3];
@@ -3892,14 +3894,16 @@
         gte_ld_wait();
         gte_rtpt();
-        gte_swc2(12, &screen_xy[i], 0);
-        gte_swc2(13, &screen_xy[i], 4);
-        gte_swc2(14, &screen_xy[i], 8);
+        gte_swc2(12, projected, 0);
+        gte_swc2(13, projected, 4);
+        gte_swc2(14, projected, 8);
         gte_swc2(17, group_depth, 0);
         gte_swc2(18, group_depth, 4);
         gte_swc2(19, group_depth, 8);
-        depths[i] = group_depth[0];
-        depths[i + 1] = group_depth[1];
-        depths[i + 2] = group_depth[2];
+        projected_depth[0] = group_depth[0];
+        projected_depth[1] = group_depth[1];
+        projected_depth[2] = group_depth[2];
         vertices += 0x18;
+        projected += 3;
+        projected_depth += 3;
     }
     colour_code = *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE4)) | 0x24000000; /* the colour word and the POLY_FT3 code */
```

## Mesh_draw_textured

### mesh_draw_textured-vertex-stream

Keep the global stream as an SVECTOR table and index it with the unsigned face bytes, isolating the input base from the scratch write cursor.

Full unit 137 / 3561 / 1128 of 1152 B.
Individual link 137 / 3561 / 1128 of 1152 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -4594,5 +4594,5 @@
     u16 *uv = PS1_P(u16, *(u32 *)(mesh + 4)); /* PS1-layout */
     u32 w = *(u32 *)(mesh + 0xC); /* PS1-layout */
-    u8 *vtab = PS1_P(u8, *(u32 *)(mesh + 0x10)); /* PS1-layout */
+    SVECTOR *vertices = PS1_P(SVECTOR, *(u32 *)(mesh + 0x10)); /* PS1-layout */
     SVECTOR *sv = SPAD(0x100);
     u32 col;  /* in memory: the GTE loads and stores it there (lwc2 / swc2) */
@@ -4607,7 +4607,7 @@
         u8 *idx = (u8 *)uv + 8;

-        sv[0] = *(SVECTOR *)(vtab + idx[0] * 8); /* PS1-layout: 8-byte vertex records */
-        sv[1] = *(SVECTOR *)(vtab + idx[1] * 8);
-        sv[2] = *(SVECTOR *)(vtab + idx[2] * 8);
+        sv[0] = vertices[idx[0]]; /* PS1-layout: 8-byte vertex records */
+        sv[1] = vertices[idx[1]];
+        sv[2] = vertices[idx[2]];
         gte_lwc2(0, sv, 0);
         gte_lwc2(1, sv, 4);
@@ -4657,8 +4657,8 @@
         u8 *idx = (u8 *)uv + 8;

-        sv[0] = *(SVECTOR *)(vtab + idx[0] * 8); /* PS1-layout: 8-byte vertex records */
-        sv[1] = *(SVECTOR *)(vtab + idx[1] * 8);
-        sv[2] = *(SVECTOR *)(vtab + idx[2] * 8);
-        sv[3] = *(SVECTOR *)(vtab + idx[3] * 8);
+        sv[0] = vertices[idx[0]]; /* PS1-layout: 8-byte vertex records */
+        sv[1] = vertices[idx[1]];
+        sv[2] = vertices[idx[2]];
+        sv[3] = vertices[idx[3]];
         gte_lwc2(0, sv, 0);
         gte_lwc2(1, sv, 4);
```

## Map_clip_octagon

### octagon-input-snapshot

Take one snapshot of the input bounds before any translated output stores while retaining signed halfword conversions.

Full unit 149 / 6980 / 740 of 764 B.
Individual link 149 / 6980 / 740 of 764 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2617,8 +2617,9 @@
     s32 dx, dy, m, d, cx, cy, xl, xr, yt, yb, ix, iy;

-    x0 = bounds->x0;
-    x1 = bounds->x1;
-    y0 = bounds->y0;
-    y1 = bounds->y1;
+    OctagonBox input = *bounds;
+    x0 = input.x0;
+    x1 = input.x1;
+    y0 = input.y0;
+    y1 = input.y1;
     x0 -= work->x0;
     box[0] = x0;
```

### octagon27-origin-first

Test the first scratch origin load between input halfwords and/or take the narrowed signed coordinate from its output assignment at the four stores. Configuration origin-first.

Full unit 138 / 5965 / 700 of 764 B.
Individual link 138 / 5965 / 700 of 764 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2617,9 +2617,11 @@
     s32 dx, dy, m, d, cx, cy, xl, xr, yt, yb, ix, iy;

+    u16 origin;
     x0 = bounds->x0;
+    origin = work->x0;
     x1 = bounds->x1;
     y0 = bounds->y0;
     y1 = bounds->y1;
-    x0 -= work->x0;
+    x0 -= origin;
     box[0] = x0;
     x0 = (s16)x0;
```

### octagon27-store-result

Test the first scratch origin load between input halfwords and/or take the narrowed signed coordinate from its output assignment at the four stores. Configuration store-result.

Full unit 129 / 4880 / 704 of 764 B.
Individual link 129 / 4880 / 704 of 764 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2621,16 +2621,8 @@
     y0 = bounds->y0;
     y1 = bounds->y1;
-    x0 -= work->x0;
-    box[0] = x0;
-    x0 = (s16)x0;
-    x1 -= work->x1;
-    box[1] = x1;
-    x1 = (s16)x1;
-    y0 -= work->y0;
-    box[2] = y0;
-    y0 = (s16)y0;
-    y1 -= work->y1;
-    box[3] = y1;
-    y1 = (s16)y1;
+    x0 = (box[0] = x0 - work->x0);
+    x1 = (box[1] = x1 - work->x1);
+    y0 = (box[2] = y0 - work->y0);
+    y1 = (box[3] = y1 - work->y1);
     px = work->px;
     if (x0 < px && px < x1) {
```

### octagon27-both

Test the first scratch origin load between input halfwords and/or take the narrowed signed coordinate from its output assignment at the four stores. Configuration both.

Full unit 129 / 4880 / 704 of 764 B.
Individual link 129 / 4880 / 704 of 764 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2617,20 +2617,14 @@
     s32 dx, dy, m, d, cx, cy, xl, xr, yt, yb, ix, iy;

+    u16 origin;
     x0 = bounds->x0;
+    origin = work->x0;
     x1 = bounds->x1;
     y0 = bounds->y0;
     y1 = bounds->y1;
-    x0 -= work->x0;
-    box[0] = x0;
-    x0 = (s16)x0;
-    x1 -= work->x1;
-    box[1] = x1;
-    x1 = (s16)x1;
-    y0 -= work->y0;
-    box[2] = y0;
-    y0 = (s16)y0;
-    y1 -= work->y1;
-    box[3] = y1;
-    y1 = (s16)y1;
+    x0 = (box[0] = x0 - origin);
+    x1 = (box[1] = x1 - work->x1);
+    y0 = (box[2] = y0 - work->y0);
+    y1 = (box[3] = y1 - work->y1);
     px = work->px;
     if (x0 < px && px < x1) {
```

## Effect_draw_radial_mesh

### radial-packet-cursor

Advance the native packet cursor by one POLY_FT4 before translating back to the PS1 cursor word.

Full unit 140 / 6110 / 908 of 936 B.
Individual link 137 / 6085 / 908 of 936 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3311,5 +3311,5 @@
             u8 *packet = PS1_P(u8, address);
             u32 uv, offset;
-            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = address + 40;
+            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A((POLY_FT4 *)packet + 1);
             *(u32 *)packet = 0x09000000;
             /* PS1-layout: model header: counts +0/+1, lists +4/+8, vertex table +10; 40-byte quad: command +4, XY +8/+10/+18/+20. */
```

## Model_draw_jointed_block

### model_draw_jointed_block-projection-cursors

Track SXY and SZ output cursors independently across each RTPT group, then retain the original bases for face indexing.

Full unit 151 / 4742 / 1064 of 1072 B.
Individual link 151 / 4742 / 1064 of 1072 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -4130,4 +4130,6 @@
     u8 *rec;

+    u32 *projected = sxy;
+    u16 *projected_depth = sz;
     for (i = 0; i < nvert; i += 3) {
         s32 z[3];
@@ -4141,14 +4143,16 @@
         gte_ld_wait();
         gte_rtpt();
-        gte_swc2(12, &sxy[i], 0);
-        gte_swc2(13, &sxy[i], 4);
-        gte_swc2(14, &sxy[i], 8);
+        gte_swc2(12, projected, 0);
+        gte_swc2(13, projected, 4);
+        gte_swc2(14, projected, 8);
         gte_swc2(17, z, 0);
         gte_swc2(18, z, 4);
         gte_swc2(19, z, 8);
-        sz[i] = z[0];
-        sz[i + 1] = z[1];
-        sz[i + 2] = z[2];
+        projected_depth[0] = z[0];
+        projected_depth[1] = z[1];
+        projected_depth[2] = z[2];
         vtx += 0x18;
+        projected += 3;
+        projected_depth += 3;
     }
     rgbc = *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE4)) | 0x24000000; /* the colour word and the POLY_FT3 code */
```

## Mesh_draw_colour_attributes

### colour-attribute-vectors

Index the header vertex table as 8-byte vectors, retaining memcpy for potentially unaligned model input.

Full unit 151 / 3201 / 996 of 996 B.
Individual link 151 / 3201 / 996 of 996 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -4796,5 +4796,6 @@
     u32 colour, address;
     s32 n;
-    u8 *rec, *table;
+    u8 *rec;
+    SVECTOR *table;
     u32 *cursor, *otp, *packet, *slot, *aw;

@@ -4803,5 +4804,5 @@
     rec = PS1_P(u8, *(u32 *)(head + 4));
     colour = 0x30000000;
-    table = PS1_P(u8, *(u32 *)(head + 0x10));
+    table = PS1_P(SVECTOR, *(u32 *)(head + 0x10));
     gte_lwc2(6, &colour, 0);
     {
@@ -4814,7 +4815,7 @@
             do {
                 /* PS1-layout: the scratchpad vertex buffer holds 8-byte SVECTORs at +0x00..+0x18, the face record its vertex indices at +8..+11 */
-                memcpy(vtx + 0x00, table + rec[8] * 8, 8);
-                memcpy(vtx + 0x08, table + rec[9] * 8, 8);
-                memcpy(vtx + 0x10, table + rec[10] * 8, 8);
+                memcpy(vtx + 0x00, &table[rec[8]], 8);
+                memcpy(vtx + 0x08, &table[rec[9]], 8);
+                memcpy(vtx + 0x10, &table[rec[10]], 8);
                 gte_lwc2(0, vtx, 0x00);
                 gte_lwc2(1, vtx, 0x04);
@@ -4862,8 +4863,8 @@
             do {
                 /* PS1-layout: the scratchpad vertex buffer holds 8-byte SVECTORs at +0x00..+0x18, the face record its vertex indices at +8..+11 */
-                memcpy(vtx + 0x00, table + rec[8] * 8, 8);
-                memcpy(vtx + 0x08, table + rec[9] * 8, 8);
-                memcpy(vtx + 0x10, table + rec[10] * 8, 8);
-                memcpy(vtx + 0x18, table + rec[11] * 8, 8);
+                memcpy(vtx + 0x00, &table[rec[8]], 8);
+                memcpy(vtx + 0x08, &table[rec[9]], 8);
+                memcpy(vtx + 0x10, &table[rec[10]], 8);
+                memcpy(vtx + 0x18, &table[rec[11]], 8);
                 gte_lwc2(0, vtx, 0x00);
                 gte_lwc2(1, vtx, 0x04);
```

## Model_draw_entry_mode1

### mode1-face-origin

Anchor the advancing face stream at its flag word, indexing vertex words relative to the actual record origin to vary the GTE address lifetime.

Full unit 166 / 5510 / 2072 of 2072 B.
Individual link 161 / 5345 / 2072 of 2072 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2187,5 +2187,5 @@
     u32 colw = pair[0];
     u32 nfaces = facew >> 24;
-    s32 *rec = PS1_KUSEG_P(s32, facew & PSX_TAG_ADDR_MASK) + 1;
+    s32 *rec = PS1_KUSEG_P(s32, facew & PSX_TAG_ADDR_MASK);
     u32 *col = PS1_KUSEG_P(u32, colw & PSX_TAG_ADDR_MASK);
     u32 clutw = SW(0x1C8 + ((colw >> 22) & 0x3C));
@@ -2208,20 +2208,20 @@
     oz = SHL(*(s16 *)SPAD(0x144), scale);
     while (nfaces != 0) {
-        fl = rec[-1];
+        fl = rec[0];
         nfaces--;
         if (FL_BIT(fl, 28) && head == 0) {
             goto next;
         }
-        z1 = rec[0];
+        z1 = rec[1];
         wk->v[0][0] = SHL(SB(z1, 0), sh) + ox;
         wk->v[0][1] = oy - SHL(UB(z1, 1), sh);
         wk->v[0][2] = SHL(SB(z1, 2), sh) + oz;
         wk->v[1][0] = SHL(SB(z1, 3), sh) + ox;
-        z1 = rec[1];
+        z1 = rec[2];
         wk->v[1][1] = oy - SHL((u8)z1, sh);
         wk->v[1][2] = SHL(SB(z1, 1), sh) + oz;
         wk->v[2][0] = SHL(SB(z1, 2), sh) + ox;
         wk->v[2][1] = oy - SHL(UB(z1, 3), sh);
-        z1 = rec[2];
+        z1 = rec[3];
         wk->v[2][2] = SHL(SB(z1, 0), sh) + oz;
         gte_lwc2_m(0, wk->v[0], 0);
```

## Moji_cmd_E9_number_entry

### number-initial-flags

Carry the initial flags load into the setup write while preserving subsequent reads after the digit fills.

Full unit 162 / 5238 / 1824 of 1828 B.
Individual link 151 / 5163 / 1824 of 1828 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -7846,7 +7846,8 @@

 #define DIGIT_CELL(k) PS1_P(u8, slot->w6C - ((s8)slot->b72 - (k)) * 3)
+    u32 initial_flags = slot->flags;
     ret = 0;
-    if (!(slot->flags & 0x1000000)) {
-        slot->flags |= 0x1000000;
+    if (!(initial_flags & 0x1000000)) {
+        slot->flags = initial_flags | 0x1000000;
         slot->hBC = 0;
         slot->h86 = 0;
```

## Model_draw_entry_mode2

### mode2-face-origin

Anchor the advancing face stream at its flag word, indexing vertex words relative to the actual record origin to vary the GTE address lifetime.

Full unit 170 / 5500 / 2424 of 2412 B.
Individual link 169 / 5495 / 2424 of 2412 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -2524,5 +2524,5 @@
     u32 colw = ((u32 *)pair)[0];
     u32 nfaces = facew >> 24;
-    s32 *rec = PS1_KUSEG_P(s32, facew & PSX_TAG_ADDR_MASK) + 1;
+    s32 *rec = PS1_KUSEG_P(s32, facew & PSX_TAG_ADDR_MASK);
     u32 *col = PS1_KUSEG_P(u32, colw & PSX_TAG_ADDR_MASK);
     u32 clutw = ((u32 *)SPAD(0x1C8))[(colw >> 24) & 0xF];
@@ -2545,20 +2545,20 @@
     oz = SHL(*(s16 *)SPAD(0x144), scale);
     while (nfaces != 0) {
-        fl = rec[-1];
+        fl = rec[0];
         nfaces--;
         if (FL_BIT(fl, 28) && head == 0) {
             goto next;
         }
-        z1 = rec[0];
+        z1 = rec[1];
         wk->v[0][0] = SHL(SB(z1, 0), sh & 31) + ox;
         wk->v[0][1] = oy - SHL(UB(z1, 1), sh & 31);
         wk->v[0][2] = SHL(SB(z1, 2), sh & 31) + oz;
         wk->v[1][0] = SHL(SB(z1, 3), sh & 31) + ox;
-        z1 = rec[1];
+        z1 = rec[2];
         wk->v[1][1] = oy - SHL((u8)z1, sh & 31);
         wk->v[1][2] = SHL(SB(z1, 1), sh & 31) + oz;
         wk->v[2][0] = SHL(SB(z1, 2), sh & 31) + ox;
         wk->v[2][1] = oy - SHL(UB(z1, 3), sh & 31);
-        z1 = rec[2];
+        z1 = rec[3];
         wk->v[2][2] = SHL(SB(z1, 0), sh & 31) + oz;
         gte_lwc2_m(0, &wk->v, 0);
```

## Backdrop_draw_layers

### backdrop-square-wrap

Group the XZ deltas as unsigned low-word products before the signed square-root argument; avoid signed overflow in the sum.

Full unit 174 / 4310 / 1316 of 1320 B.
Individual link 165 / 4225 / 1316 of 1320 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1235,5 +1235,5 @@
     dx = D_800A39F0[0] - D_800A3A00[0];
     dz = D_800A39F0[2] - D_800A3A00[2];
-    sq = dx * dx + dz * dz;
+    sq = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
     pp = PS1_P(u8, CURSOR);
     chain = pp;
```

## Model_draw_entry_mode0

### mode0-face-origin

Anchor the advancing face stream at its flag word, indexing vertex words relative to the actual record origin to vary the GTE address lifetime.

Full unit 183 / 5351 / 1988 of 1988 B.
Individual link 179 / 5331 / 1988 of 1988 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1665,5 +1665,5 @@
     u32 colw = ((u32 *)pair)[0];
     u32 nfaces = facew >> 24;
-    s32 *rec = PS1_KUSEG_P(s32, facew & PSX_TAG_ADDR_MASK) + 1;
+    s32 *rec = PS1_KUSEG_P(s32, facew & PSX_TAG_ADDR_MASK);
     u32 *col = PS1_KUSEG_P(u32, colw & PSX_TAG_ADDR_MASK);
     u32 clutw = SW(0x1C8 + ((colw >> 22) & 0x3C));
@@ -1685,20 +1685,20 @@
     oz = SHL(*(s16 *)SPAD(0x144), scale);
     while (nfaces != 0) {
-        fl = rec[-1];
+        fl = rec[0];
         nfaces--;
         if (FL_BIT(fl, 28) && head == 0) {
             goto next;
         }
-        z1 = rec[0];
+        z1 = rec[1];
         wk->v[0][0] = SHL(SB(z1, 0), sh) + ox;
         wk->v[0][1] = oy - SHL(UB(z1, 1), sh);
         wk->v[0][2] = SHL(SB(z1, 2), sh) + oz;
         wk->v[1][0] = SHL(SB(z1, 3), sh) + ox;
-        z1 = rec[1];
+        z1 = rec[2];
         wk->v[1][1] = oy - SHL((u8)z1, sh);
         wk->v[1][2] = SHL(SB(z1, 1), sh) + oz;
         wk->v[2][0] = SHL(SB(z1, 2), sh) + ox;
         wk->v[2][1] = oy - SHL(UB(z1, 3), sh);
-        z1 = rec[2];
+        z1 = rec[3];
         wk->v[2][2] = SHL(SB(z1, 0), sh) + oz;
         gte_lwc2_m(0, wk->v[0], 0);
```

## Model_draw_entry_mode3

### mode3-face-origin

Anchor the advancing face stream at its flag word, indexing vertex words relative to the actual record origin to vary the GTE address lifetime.

Full unit 199 / 7207 / 1996 of 1988 B.
Individual link 197 / 7197 / 1996 of 1988 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -3081,5 +3081,5 @@
     u32 uv_word = ((u32 *)pair)[0];
     u32 faces_left = face_word >> 24;
-    s32 *face = PS1_KUSEG_P(s32, face_word & PSX_TAG_ADDR_MASK) + 1;
+    s32 *face = PS1_KUSEG_P(s32, face_word & PSX_TAG_ADDR_MASK);
     u32 *uv_words = PS1_KUSEG_P(u32, uv_word & PSX_TAG_ADDR_MASK);
     u32 texture_page = SW(0x1C8 + ((uv_word >> 22) & 0x3C));
@@ -3101,20 +3101,20 @@
     origin_z = SHL(*(s16 *)SPAD(0x144), cell_shift);
     while (faces_left != 0) {
-        flags = face[-1];
+        flags = face[0];
         faces_left--;
         if (FL_BIT(flags, 28) && chain_head == 0) {
             goto next;
         }
-        corner_or_sz1 = face[0];
+        corner_or_sz1 = face[1];
         work->v[0][0] = SHL(SB(corner_or_sz1, 0), vertex_shift) + origin_x;
         work->v[0][1] = origin_y - SHL(UB(corner_or_sz1, 1), vertex_shift);
         work->v[0][2] = SHL(SB(corner_or_sz1, 2), vertex_shift) + origin_z;
         work->v[1][0] = SHL(SB(corner_or_sz1, 3), vertex_shift) + origin_x;
-        corner_or_sz1 = face[1];
+        corner_or_sz1 = face[2];
         work->v[1][1] = origin_y - SHL((u8)corner_or_sz1, vertex_shift);
         work->v[1][2] = SHL(SB(corner_or_sz1, 1), vertex_shift) + origin_z;
         work->v[2][0] = SHL(SB(corner_or_sz1, 2), vertex_shift) + origin_x;
         work->v[2][1] = origin_y - SHL(UB(corner_or_sz1, 3), vertex_shift);
-        corner_or_sz1 = face[2];
+        corner_or_sz1 = face[3];
         work->v[2][2] = SHL(SB(corner_or_sz1, 0), vertex_shift) + origin_z;
         gte_lwc2_m(0, work->v[0], 0);
```

## Stage_trigger_test

### trigger-gate-byte

Use the incoming record for the initial blocking-byte read and create the live gate only on the passing path.

Full unit 207 / 1540 / 2248 of 2256 B.
Individual link 190 / 1455 / 2248 of 2256 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -3401,8 +3401,8 @@
     gate = NULL;
     if ((rec[1] & 0xF0) == 0) {
+        if (*(s8 *)(rec + 0xBD) != 0) {
+            return 0;
+        }
         gate = rec;
-        if (*(s8 *)(gate + 0xBD) != 0) {
-            return 0;
-        }
     }
     type = h.type;
```

## Model_draw_billboard

### billboard-rotation-control

Load the same rotation and translation rows through the shared GTE control macros to vary the live rotation base at the shift branch.

Full unit 176 / 9030 / 1320 of 1344 B.
Individual link 170 / 9000 / 1320 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -4330,12 +4330,6 @@
     shift = *(u8 *)SPAD(0x74);
     if (shift == 0) {
-        gte_ctc2(0, ((u32 *)SPAD(8))[0]);
-        gte_ctc2(1, ((u32 *)SPAD(8))[1]);
-        gte_ctc2(2, ((u32 *)SPAD(8))[2]);
-        gte_ctc2(3, ((u32 *)SPAD(8))[3]);
-        gte_ctc2(4, ((u32 *)SPAD(8))[4]);
-        gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
-        gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
-        gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
+        gte_ctc2_rt(SPAD(8));
+        gte_ctc2_tv(SPAD(0x30));
         gte_lwc2(0, rec, 8);
         gte_lwc2(1, rec, 12);
@@ -4350,12 +4344,6 @@
         size = *(u16 *)(rec + 0x10);
     } else {
-        gte_ctc2(0, ((u32 *)SPAD(8))[0]);
-        gte_ctc2(1, ((u32 *)SPAD(8))[1]);
-        gte_ctc2(2, ((u32 *)SPAD(8))[2]);
-        gte_ctc2(3, ((u32 *)SPAD(8))[3]);
-        gte_ctc2(4, ((u32 *)SPAD(8))[4]);
-        gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
-        gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
-        gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
+        gte_ctc2_rt(SPAD(8));
+        gte_ctc2_tv(SPAD(0x30));
         gte_lwc2(0, rec, 8);
         gte_lwc2(1, rec, 12);
```

### bill39-translation-origin

Transfer the three translation controls together from the matrix translation at scratch +0x1c before the scaled transform at 0x99fc.

Full unit 169 / 8135 / 1300 of 1344 B.
Individual link 163 / 8105 / 1300 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -4330,12 +4330,6 @@
     shift = *(u8 *)SPAD(0x74);
     if (shift == 0) {
-        gte_ctc2(0, ((u32 *)SPAD(8))[0]);
-        gte_ctc2(1, ((u32 *)SPAD(8))[1]);
-        gte_ctc2(2, ((u32 *)SPAD(8))[2]);
-        gte_ctc2(3, ((u32 *)SPAD(8))[3]);
-        gte_ctc2(4, ((u32 *)SPAD(8))[4]);
-        gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
-        gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
-        gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
+        gte_ctc2_rt(SPAD(8));
+        gte_ctc2_tv(SPAD(0x30));
         gte_lwc2(0, rec, 8);
         gte_lwc2(1, rec, 12);
@@ -4350,12 +4344,6 @@
         size = *(u16 *)(rec + 0x10);
     } else {
-        gte_ctc2(0, ((u32 *)SPAD(8))[0]);
-        gte_ctc2(1, ((u32 *)SPAD(8))[1]);
-        gte_ctc2(2, ((u32 *)SPAD(8))[2]);
-        gte_ctc2(3, ((u32 *)SPAD(8))[3]);
-        gte_ctc2(4, ((u32 *)SPAD(8))[4]);
-        gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
-        gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
-        gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
+        gte_ctc2_rt(SPAD(8));
+        gte_ctc2_tv(SPAD(0x30));
         gte_lwc2(0, rec, 8);
         gte_lwc2(1, rec, 12);
@@ -4368,7 +4356,5 @@
             return;
         }
-        gte_ctc2(5, ((u32 *)SPAD(8))[5]);
-        gte_ctc2(6, ((u32 *)SPAD(8))[6]);
-        gte_ctc2(7, ((u32 *)SPAD(8))[7]);
+        gte_ctc2_tv(SPAD(0x1C));
         /* PS1-layout: record XYZ at +0x08, +0x0A and +0x0C. */
         vh[0] = (u32)(s32)*(s16 *)(rec + 8) << shift;
```

### bill39-shift-reload

Read the scale in the scaled branch after the first transform, separating it from the entry predicate at 0x9888.

Full unit 173 / 9115 / 1324 of 1344 B.
Individual link 167 / 9085 / 1324 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -4328,14 +4328,7 @@
     u32 clut, w0;

-    shift = *(u8 *)SPAD(0x74);
-    if (shift == 0) {
-        gte_ctc2(0, ((u32 *)SPAD(8))[0]);
-        gte_ctc2(1, ((u32 *)SPAD(8))[1]);
-        gte_ctc2(2, ((u32 *)SPAD(8))[2]);
-        gte_ctc2(3, ((u32 *)SPAD(8))[3]);
-        gte_ctc2(4, ((u32 *)SPAD(8))[4]);
-        gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
-        gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
-        gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
+    if (*(u8 *)SPAD(0x74) == 0) {
+        gte_ctc2_rt(SPAD(8));
+        gte_ctc2_tv(SPAD(0x30));
         gte_lwc2(0, rec, 8);
         gte_lwc2(1, rec, 12);
@@ -4350,12 +4343,6 @@
         size = *(u16 *)(rec + 0x10);
     } else {
-        gte_ctc2(0, ((u32 *)SPAD(8))[0]);
-        gte_ctc2(1, ((u32 *)SPAD(8))[1]);
-        gte_ctc2(2, ((u32 *)SPAD(8))[2]);
-        gte_ctc2(3, ((u32 *)SPAD(8))[3]);
-        gte_ctc2(4, ((u32 *)SPAD(8))[4]);
-        gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
-        gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
-        gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
+        gte_ctc2_rt(SPAD(8));
+        gte_ctc2_tv(SPAD(0x30));
         gte_lwc2(0, rec, 8);
         gte_lwc2(1, rec, 12);
@@ -4365,4 +4352,5 @@
         gte_swc2(26, mac, 4);
         gte_swc2(27, mac, 8);
+        shift = *(u8 *)SPAD(0x74);
         if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < (0xC0 >> shift)) {
             return;
```

### bill39-vector-origin

Base both GTE input loads at the record position (+8), matching the address calculation at 0x98e0.

Full unit 170 / 8790 / 1328 of 1344 B.
Individual link 164 / 8760 / 1328 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -4330,14 +4330,8 @@
     shift = *(u8 *)SPAD(0x74);
     if (shift == 0) {
-        gte_ctc2(0, ((u32 *)SPAD(8))[0]);
-        gte_ctc2(1, ((u32 *)SPAD(8))[1]);
-        gte_ctc2(2, ((u32 *)SPAD(8))[2]);
-        gte_ctc2(3, ((u32 *)SPAD(8))[3]);
-        gte_ctc2(4, ((u32 *)SPAD(8))[4]);
-        gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
-        gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
-        gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
-        gte_lwc2(0, rec, 8);
-        gte_lwc2(1, rec, 12);
+        gte_ctc2_rt(SPAD(8));
+        gte_ctc2_tv(SPAD(0x30));
+        gte_lwc2(0, rec + 8, 0);
+        gte_lwc2(1, rec + 8, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
@@ -4350,14 +4344,8 @@
         size = *(u16 *)(rec + 0x10);
     } else {
-        gte_ctc2(0, ((u32 *)SPAD(8))[0]);
-        gte_ctc2(1, ((u32 *)SPAD(8))[1]);
-        gte_ctc2(2, ((u32 *)SPAD(8))[2]);
-        gte_ctc2(3, ((u32 *)SPAD(8))[3]);
-        gte_ctc2(4, ((u32 *)SPAD(8))[4]);
-        gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
-        gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
-        gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
-        gte_lwc2(0, rec, 8);
-        gte_lwc2(1, rec, 12);
+        gte_ctc2_rt(SPAD(8));
+        gte_ctc2_tv(SPAD(0x30));
+        gte_lwc2(0, rec + 8, 0);
+        gte_lwc2(1, rec + 8, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
```

### bill39-combined

Combine the record-position address, scaled-branch scale read and grouped second translation transfer.

Full unit 163 / 7995 / 1312 of 1344 B.
Individual link 157 / 7965 / 1312 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -4328,16 +4328,9 @@
     u32 clut, w0;

-    shift = *(u8 *)SPAD(0x74);
-    if (shift == 0) {
-        gte_ctc2(0, ((u32 *)SPAD(8))[0]);
-        gte_ctc2(1, ((u32 *)SPAD(8))[1]);
-        gte_ctc2(2, ((u32 *)SPAD(8))[2]);
-        gte_ctc2(3, ((u32 *)SPAD(8))[3]);
-        gte_ctc2(4, ((u32 *)SPAD(8))[4]);
-        gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
-        gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
-        gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
-        gte_lwc2(0, rec, 8);
-        gte_lwc2(1, rec, 12);
+    if (*(u8 *)SPAD(0x74) == 0) {
+        gte_ctc2_rt(SPAD(8));
+        gte_ctc2_tv(SPAD(0x30));
+        gte_lwc2(0, rec + 8, 0);
+        gte_lwc2(1, rec + 8, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
@@ -4350,14 +4343,8 @@
         size = *(u16 *)(rec + 0x10);
     } else {
-        gte_ctc2(0, ((u32 *)SPAD(8))[0]);
-        gte_ctc2(1, ((u32 *)SPAD(8))[1]);
-        gte_ctc2(2, ((u32 *)SPAD(8))[2]);
-        gte_ctc2(3, ((u32 *)SPAD(8))[3]);
-        gte_ctc2(4, ((u32 *)SPAD(8))[4]);
-        gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
-        gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
-        gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
-        gte_lwc2(0, rec, 8);
-        gte_lwc2(1, rec, 12);
+        gte_ctc2_rt(SPAD(8));
+        gte_ctc2_tv(SPAD(0x30));
+        gte_lwc2(0, rec + 8, 0);
+        gte_lwc2(1, rec + 8, 4);
         gte_ld_wait();
         gte_mvmva(1, 0, 0, 0, 0);
@@ -4365,10 +4352,9 @@
         gte_swc2(26, mac, 4);
         gte_swc2(27, mac, 8);
+        shift = *(u8 *)SPAD(0x74);
         if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < (0xC0 >> shift)) {
             return;
         }
-        gte_ctc2(5, ((u32 *)SPAD(8))[5]);
-        gte_ctc2(6, ((u32 *)SPAD(8))[6]);
-        gte_ctc2(7, ((u32 *)SPAD(8))[7]);
+        gte_ctc2_tv(SPAD(0x1C));
         /* PS1-layout: record XYZ at +0x08, +0x0A and +0x0C. */
         vh[0] = (u32)(s32)*(s16 *)(rec + 8) << shift;
```

## Mesh_draw_sequential_colours

### mesh_draw_sequential_colours-vertex-stream

Keep the global stream as an SVECTOR table and index it with the unsigned face bytes, isolating the input base from the scratch write cursor.

Full unit 279 / 7960 / 1656 of 1744 B.
Individual link 279 / 7960 / 1656 of 1744 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -5172,5 +5172,5 @@
     u8 *head = PS1_P(u8, list);
     u32 *ctab = PS1_P(u32, colour_table);
-    u8 *vtab = PS1_P(u8, *(u32 *)(head + 0x10)); /* PS1-layout: 8-byte vertex records, indexed by byte in the loops below */
+    SVECTOR *vertices = PS1_P(SVECTOR, *(u32 *)(head + 0x10)); /* PS1-layout: 8-byte vertex records, indexed by byte in the loops below */
     u32 w = *(u32 *)(head + 0xC); /* PS1-layout: the list header: counts at +0 (triangles) and +1 (quads), record pointers at +4 (triangles) and +8 (quads), the head word at +0xC, the vertex pointer at +0x10 */
     u32 rs = (u32)shade & 0xFF;
@@ -5193,7 +5193,7 @@
         i1 = idx[1]; /* PS1-layout: index byte +1 */
         i2 = idx[2]; /* PS1-layout: index byte +2 */
-        sv[0] = *(SVECTOR *)(vtab + i0 * 8); /* PS1-layout: 8-byte vertex records */
-        sv[1] = *(SVECTOR *)(vtab + i1 * 8); /* PS1-layout: as the line above */
-        sv[2] = *(SVECTOR *)(vtab + i2 * 8); /* PS1-layout: as the line above */
+        sv[0] = vertices[i0]; /* PS1-layout: 8-byte vertex records */
+        sv[1] = vertices[i1]; /* PS1-layout: as the line above */
+        sv[2] = vertices[i2]; /* PS1-layout: as the line above */
         gte_lwc2(0, sv, 0);
         gte_lwc2(1, sv, 4);
@@ -5236,8 +5236,8 @@
         i2 = idx[2]; /* PS1-layout: index byte +2 */
         i3 = idx[3]; /* PS1-layout: index byte +3 */
-        sv[0] = *(SVECTOR *)(vtab + i0 * 8); /* PS1-layout: 8-byte vertex records */
-        sv[1] = *(SVECTOR *)(vtab + i1 * 8); /* PS1-layout: as the line above */
-        sv[2] = *(SVECTOR *)(vtab + i2 * 8); /* PS1-layout: as the line above */
-        sv[3] = *(SVECTOR *)(vtab + i3 * 8); /* PS1-layout: as the line above */
+        sv[0] = vertices[i0]; /* PS1-layout: 8-byte vertex records */
+        sv[1] = vertices[i1]; /* PS1-layout: as the line above */
+        sv[2] = vertices[i2]; /* PS1-layout: as the line above */
+        sv[3] = vertices[i3]; /* PS1-layout: as the line above */
         gte_lwc2(0, sv, 0);
         gte_lwc2(1, sv, 4);
```

## Tile_split_quad

### tile-split-four-records

Count four records in each index list and advance the quad packet address from its saved cursor.

Full unit 279 / 17621 / 1508 of 1344 B.
Individual link 279 / 17621 / 1508 of 1344 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -1018,4 +1018,5 @@
     u32 *screen_xy = SPAD(0x150);
     u8 *idx;
+    u32 remaining;
     u32 *prim, *first_quad, *last_prim, *link_word;
     u32 clut_fog, fourth_quad;
@@ -1071,9 +1072,9 @@
     clut_fog = SW(0x1C0) | SW(0x138);
     first_quad = 0;
-    for (idx = SPAD(0x1D0); idx < (u8 *)SPAD(0x1E0); idx += 4) { /* PS1-layout: four-byte index records of the scratchpad */
+    for (remaining = 4, idx = SPAD(0x1D0); remaining; --remaining, idx += 4) { /* PS1-layout: four-byte index records of the scratchpad */
         fourth_quad = SW(0x70);
         prim = PS1_P(u32, fourth_quad);
         last_prim = prim;
-        SW(0x70) += 0x28;
+        SW(0x70) = fourth_quad + 0x28;
         if (first_quad == 0) {
             first_quad = prim;
@@ -1091,5 +1092,5 @@
         prim[9] = uv_pair[idx[3]];
     }
-    for (idx = SPAD(0x1E0); idx < (u8 *)SPAD(0x1EC); idx += 3) { /* PS1-layout: three-byte index records of the scratchpad */
+    for (remaining = 4, idx = SPAD(0x1E0); remaining; --remaining, idx += 3) { /* PS1-layout: three-byte index records of the scratchpad */
         u32 sxy_a = screen_xy[idx[0]], sxy_b = screen_xy[idx[1]], sxy_c = screen_xy[idx[2]];
```

## Map_part_slope_height

### slope-store-destination

Choose the destination height by the documented ramp subtype at the common store; keep the original full argument and low-byte switch.

Full unit 321 / 6355 / 3140 of 3116 B.
Individual link 321 / 6355 / 3140 of 3116 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -1011,5 +1011,6 @@
         RAMP(x_lo, x_hi, SPH(0x126) - SPH(0x124), x_hi - SPH(0xC0), 4);
     store_ramp:
-        box[4 + ((part_type >> 4) & 1)] = height;
+        if (type & 0x10) box[5] = height;
+        else box[4] = height;
         break;
     case 0xC:
```

## Mesh_draw_indexed_colours

### mesh_draw_indexed_colours-vertex-stream

Keep the global stream as an SVECTOR table and index it with the unsigned face bytes, isolating the input base from the scratch write cursor.

Full unit 324 / 8743 / 1728 of 1796 B.
Individual link 324 / 8743 / 1728 of 1796 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -4989,5 +4989,5 @@
     u8 *head = PS1_P(u8, list);
     u32 *ctab = PS1_P(u32, colour_table);
-    u8 *vtab = PS1_P(u8, *(u32 *)(head + 0x10)); /* PS1-layout: 8-byte vertex records (SVECTOR), indexed by byte in the loops below */
+    SVECTOR *vertices = PS1_P(SVECTOR, *(u32 *)(head + 0x10)); /* PS1-layout: 8-byte vertex records (SVECTOR), indexed by byte in the loops below */
     u32 w = *(u32 *)(head + 0xC) & ~0x60u;
     u32 rs = (u32)shade & 0xFF;
@@ -5012,7 +5012,7 @@
         i1 = idx[1]; /* PS1-layout: index byte +1 */
         i2 = idx[2]; /* PS1-layout: index byte +2 */
-        sv[0] = *(SVECTOR *)(vtab + i0 * 8); /* PS1-layout: 8-byte vertex records */
-        sv[1] = *(SVECTOR *)(vtab + i1 * 8);
-        sv[2] = *(SVECTOR *)(vtab + i2 * 8);
+        sv[0] = vertices[i0]; /* PS1-layout: 8-byte vertex records */
+        sv[1] = vertices[i1];
+        sv[2] = vertices[i2];
         gte_lwc2(0, sv, 0);
         gte_lwc2(1, sv, 4);
@@ -5056,8 +5056,8 @@
         i2 = idx[2]; /* PS1-layout: index byte +2 */
         i3 = idx[3]; /* PS1-layout: index byte +3 */
-        sv[0] = *(SVECTOR *)(vtab + i0 * 8); /* PS1-layout: 8-byte vertex records */
-        sv[1] = *(SVECTOR *)(vtab + i1 * 8);
-        sv[2] = *(SVECTOR *)(vtab + i2 * 8);
-        sv[3] = *(SVECTOR *)(vtab + i3 * 8);
+        sv[0] = vertices[i0]; /* PS1-layout: 8-byte vertex records */
+        sv[1] = vertices[i1];
+        sv[2] = vertices[i2];
+        sv[3] = vertices[i3];
         gte_lwc2(0, sv, 0);
         gte_lwc2(1, sv, 4);
```

## Tile_draw

### tile_draw-corner-cursors

Walk packed 3-byte input corners and 8-byte output vectors in lockstep through the rotation, keeping the signed deltas and unsigned wrap.

Full unit 429 / 39091 / 1420 of 1740 B.
Individual link 429 / 39086 / 1420 of 1740 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -921,5 +921,187 @@
 /* Draws the tile at src at pos with Tile_faces, without the subdivision variant (Tile_draw_subdivided is the one with it). */
 void Tile_draw(u8 *src, SVECTOR *pos, u32 flags) {
-    Tile_faces(src, pos, flags, 0);
+    extern u32 D_800BADB0[];
+    TileHeader *tile = (TileHeader *)(src - 4);
+    u32 w0 = tile->uvList;
+    u32 w1 = tile->faceList;
+    TileFace *rec = PS1_P(TileFace, (w1 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
+    TileUV *col = PS1_P(TileUV, (w0 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
+    u32 n = w1 >> 24;
+    u32 scale = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74));
+    u32 sh = ((w0 >> 28) + scale) & 31;
+    u32 x, y, z;
+    u32 uv_cell = 0;
+    TilePacket *head = 0;
+    SVECTOR *V = MEMMAP_PTR(SCRATCHPAD(0x1A0));
+    u32 (*projected)[4] = 0 ? MEMMAP_PTR(SCRATCHPAD(0x150)) : NULL;
+
+    if (flags & 0x80) {
+        (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) = tile->clutPage;
+    } else {
+        u32 k = ((flags << 1) & 0xF8) >> 2;
+
+        uv_cell = D_800BADB0[k] & 0xFF;
+        (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) = (D_800BADB0[k] & 0xFFFF0000) | 0x1D;
+        (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x180))) = D_800BADB0[k + 1];
+    }
+    (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C0))) = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) & 0xFFFF0000;
+    (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C4))) = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) << 16;
+    /* Unsigned products preserve SLLV wrap and its count modulo 32. */
+    x = (u32)(s32)pos->vx * (1u << (scale & 31));
+    y = (u32)(s32)pos->vy * (1u << (scale & 31));
+    z = (u32)(s32)pos->vz * (1u << (scale & 31));
+    while (n != 0) {
+        u32 face_flags;
+        TilePacket *p;
+        u32 *slot;
+        u32 len;
+        s32 mac0, maxz, zs[4], i;
+        u32 ta, tb;
+
+        n--;
+        {
+            TileCorner *input = rec->corner;
+            SVECTOR *out = V;
+            for (i = 0; i < 4; i++, input++, out++) {
+            u32 dx = (u32)(s32)input->x * (1u << sh);
+            u32 dz = (u32)(s32)input->z * (1u << sh);
+
+            if (flags & 1) {
+                u32 tmp = dx;
+                dx = dz;
+                dz = 0u - tmp;
+            }
+            out->vx = (flags & 2) ? x - dx : x + dx;
+            out->vy = y;
+            out->vz = (flags & 2) ? z - dz : z + dz;
+        }
+        }
+        gte_lwc2(0, V, 0);
+        gte_lwc2(1, V, 4);
+        gte_lwc2(2, V, 8);
+        gte_lwc2(3, V, 12);
+        gte_lwc2(4, V, 16);
+        gte_lwc2(5, V, 20);
+        gte_ld_wait();
+        gte_rtpt();
+        gte_ld_wait();
+        gte_nclip();
+        face_flags = rec->flags;
+        mac0 = gte_mfc2(24);
+        if (mac0 <= 0 && !(face_flags & 0x40000000)) {
+            if (0 && !(face_flags & 0x20000000)) {
+                return; /* Tile_draw_subdivided: a culled one-sided quad ends the whole list (Tile_draw goes on) */
+            }
+            if (!(face_flags & 0x10000000)) {
+                head = 0;
+            }
+        } else if ((face_flags & 0x10000000) && head == 0) {
+            /* a chained face with no head: dropped */
+        } else {
+            p = PS1_P(TilePacket, (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))));
+            gte_swc2(12, p, 8);
+            gte_swc2(13, p, 0x10);
+            gte_swc2(14, p, 0x18);
+            if (0) {
+                gte_swc2(12, projected, 0);
+                gte_swc2(13, projected, 4);
+                gte_swc2(14, projected, 8);
+            }
+            if (face_flags & 0x20000000) {
+                len = 7;
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))) = (face_flags & 0x3FFFFFF) | 0x24000000;
+                zs[0] = gte_mfc2(17);
+                zs[1] = gte_mfc2(18);
+                zs[2] = gte_mfc2(19);
+                zs[3] = zs[2];
+            } else {
+                len = 9;
+                gte_lwc2(0, V, 24);
+                gte_lwc2(1, V, 28);
+                gte_ld_wait();
+                gte_rtps();
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))) = (face_flags & 0x3FFFFFF) | 0x2C000000;
+                gte_swc2(14, p, 0x20);
+                if (0) {
+                    gte_swc2(14, projected, 12);
+                }
+                zs[0] = gte_mfc2(16);
+                zs[1] = gte_mfc2(17);
+                zs[2] = gte_mfc2(18);
+                zs[3] = gte_mfc2(19);
+            }
+            gte_mtc2(6, (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))));
+            slot = 0;
+            if (!(face_flags & 0x10000000)) {
+                u32 slotaddr;
+
+                maxz = zs[0] < zs[1] ? zs[1] : zs[0];
+                maxz = maxz < (zs[2] < zs[3] ? zs[3] : zs[2]) ? (zs[2] < zs[3] ? zs[3] : zs[2]) : maxz;
+                if ((*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x78)) & 1) && (s32)y >= 0) {
+                    slotaddr = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + 0x1F40;
+                } else {
+                    slotaddr = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + ((maxz >> 3) << 2);
+                }
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x178))) = slotaddr;
+                slot = PS1_P(u32, slotaddr);
+            } else {
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x178))) = PS1_A(head);
+            }
+            gte_ld_wait();
+            gte_dpcs();
+            if (flags & 0x80) {
+                ta = col->first;
+                tb = col->last;
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x180))) = ta;
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x184))) = tb;
+                if (0) {
+                    /* the subdividing draw takes the face from scratchpad, links it and moves the write pointer itself */
+                    TilePacket *last = PS1_P(TilePacket, Tile_split_quad());
+
+                    if (!(face_flags & 0x10000000)) {
+                        head = last;
+                    }
+                    rec++;
+                    col++;
+                    continue;
+                }
+            } else {
+                u32 sel, cell_u, cell_v, off;
+
+                if (flags & 0x8000) {
+                    ta = col->first;
+                    tb = col->last;
+                    sel = n < 4 ? uv_cell : *((u8 *)MEMMAP_PTR(SCRATCHPAD(0x180)) + 7 - n);
+                } else {
+                    ta = 0x1F0000;
+                    tb = 0x1F1F1F00;
+                    sel = uv_cell;
+                }
+                cell_u = sel & 7;
+                cell_v = sel >> 3;
+                off = (cell_u << 5) | (cell_v << 13) | (cell_u << 21) | (cell_v << 29);
+                ta += off;
+                tb += off;
+            }
+            p->uv0 = (ta & 0xFFFF) | (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C0))) | (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x138)));
+            p->uv1 = (ta >> 16) | (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C4)));
+            p->uv2 = tb & 0xFFFF;
+            if (len == 9) {
+                p->uv3 = tb >> 16;
+            }
+            if (face_flags & 0x10000000) {
+                p->tag = (len << 24) | head->tag;
+                head->tag = (len << 24) | (PS1_A(p) & PSX_TAG_ADDR_MASK);
+            } else {
+                p->tag = (len << 24) | slot[0];
+                slot[0] = PS1_A(p) & PSX_TAG_ADDR_MASK;
+                head = p;
+            }
+            gte_swc2(22, p, 4);
+            (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))) += 0x28;
+        }
+        rec++;
+        col++;
+    }
 }
 #else
```

### tile_draw-rotation-loops

Separate rotated and straight corner walks, selecting the sign of each axis in unsigned arithmetic before the GTE transfers.

Full unit 424 / 39270 / 1464 of 1740 B.
Individual link 424 / 39265 / 1464 of 1740 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -921,5 +921,189 @@
 /* Draws the tile at src at pos with Tile_faces, without the subdivision variant (Tile_draw_subdivided is the one with it). */
 void Tile_draw(u8 *src, SVECTOR *pos, u32 flags) {
-    Tile_faces(src, pos, flags, 0);
+    extern u32 D_800BADB0[];
+    TileHeader *tile = (TileHeader *)(src - 4);
+    u32 w0 = tile->uvList;
+    u32 w1 = tile->faceList;
+    TileFace *rec = PS1_P(TileFace, (w1 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
+    TileUV *col = PS1_P(TileUV, (w0 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
+    u32 n = w1 >> 24;
+    u32 scale = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74));
+    u32 sh = ((w0 >> 28) + scale) & 31;
+    u32 x, y, z;
+    u32 uv_cell = 0;
+    TilePacket *head = 0;
+    SVECTOR *V = MEMMAP_PTR(SCRATCHPAD(0x1A0));
+    u32 (*projected)[4] = 0 ? MEMMAP_PTR(SCRATCHPAD(0x150)) : NULL;
+
+    if (flags & 0x80) {
+        (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) = tile->clutPage;
+    } else {
+        u32 k = ((flags << 1) & 0xF8) >> 2;
+
+        uv_cell = D_800BADB0[k] & 0xFF;
+        (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) = (D_800BADB0[k] & 0xFFFF0000) | 0x1D;
+        (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x180))) = D_800BADB0[k + 1];
+    }
+    (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C0))) = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) & 0xFFFF0000;
+    (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C4))) = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) << 16;
+    /* Unsigned products preserve SLLV wrap and its count modulo 32. */
+    x = (u32)(s32)pos->vx * (1u << (scale & 31));
+    y = (u32)(s32)pos->vy * (1u << (scale & 31));
+    z = (u32)(s32)pos->vz * (1u << (scale & 31));
+    while (n != 0) {
+        u32 face_flags;
+        TilePacket *p;
+        u32 *slot;
+        u32 len;
+        s32 mac0, maxz, zs[4], i;
+        u32 ta, tb;
+
+        n--;
+        if (flags & 1) {
+        for (i = 0; i < 4; i++) {
+            u32 dx = (u32)(s32)rec->corner[i].x * (1u << sh);
+            u32 dz = (u32)(s32)rec->corner[i].z * (1u << sh);
+
+            V[i].vx = (flags & 2) ? x - dz : x + dz;
+            V[i].vy = y;
+            V[i].vz = (flags & 2) ? z + dx : z - dx;
+        }
+        } else {
+        for (i = 0; i < 4; i++) {
+            u32 dx = (u32)(s32)rec->corner[i].x * (1u << sh);
+            u32 dz = (u32)(s32)rec->corner[i].z * (1u << sh);
+
+            V[i].vx = (flags & 2) ? x - dx : x + dx;
+            V[i].vy = y;
+            V[i].vz = (flags & 2) ? z - dz : z + dz;
+        }
+        }
+        gte_lwc2(0, V, 0);
+        gte_lwc2(1, V, 4);
+        gte_lwc2(2, V, 8);
+        gte_lwc2(3, V, 12);
+        gte_lwc2(4, V, 16);
+        gte_lwc2(5, V, 20);
+        gte_ld_wait();
+        gte_rtpt();
+        gte_ld_wait();
+        gte_nclip();
+        face_flags = rec->flags;
+        mac0 = gte_mfc2(24);
+        if (mac0 <= 0 && !(face_flags & 0x40000000)) {
+            if (0 && !(face_flags & 0x20000000)) {
+                return; /* Tile_draw_subdivided: a culled one-sided quad ends the whole list (Tile_draw goes on) */
+            }
+            if (!(face_flags & 0x10000000)) {
+                head = 0;
+            }
+        } else if ((face_flags & 0x10000000) && head == 0) {
+            /* a chained face with no head: dropped */
+        } else {
+            p = PS1_P(TilePacket, (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))));
+            gte_swc2(12, p, 8);
+            gte_swc2(13, p, 0x10);
+            gte_swc2(14, p, 0x18);
+            if (0) {
+                gte_swc2(12, projected, 0);
+                gte_swc2(13, projected, 4);
+                gte_swc2(14, projected, 8);
+            }
+            if (face_flags & 0x20000000) {
+                len = 7;
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))) = (face_flags & 0x3FFFFFF) | 0x24000000;
+                zs[0] = gte_mfc2(17);
+                zs[1] = gte_mfc2(18);
+                zs[2] = gte_mfc2(19);
+                zs[3] = zs[2];
+            } else {
+                len = 9;
+                gte_lwc2(0, V, 24);
+                gte_lwc2(1, V, 28);
+                gte_ld_wait();
+                gte_rtps();
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))) = (face_flags & 0x3FFFFFF) | 0x2C000000;
+                gte_swc2(14, p, 0x20);
+                if (0) {
+                    gte_swc2(14, projected, 12);
+                }
+                zs[0] = gte_mfc2(16);
+                zs[1] = gte_mfc2(17);
+                zs[2] = gte_mfc2(18);
+                zs[3] = gte_mfc2(19);
+            }
+            gte_mtc2(6, (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))));
+            slot = 0;
+            if (!(face_flags & 0x10000000)) {
+                u32 slotaddr;
+
+                maxz = zs[0] < zs[1] ? zs[1] : zs[0];
+                maxz = maxz < (zs[2] < zs[3] ? zs[3] : zs[2]) ? (zs[2] < zs[3] ? zs[3] : zs[2]) : maxz;
+                if ((*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x78)) & 1) && (s32)y >= 0) {
+                    slotaddr = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + 0x1F40;
+                } else {
+                    slotaddr = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + ((maxz >> 3) << 2);
+                }
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x178))) = slotaddr;
+                slot = PS1_P(u32, slotaddr);
+            } else {
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x178))) = PS1_A(head);
+            }
+            gte_ld_wait();
+            gte_dpcs();
+            if (flags & 0x80) {
+                ta = col->first;
+                tb = col->last;
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x180))) = ta;
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x184))) = tb;
+                if (0) {
+                    /* the subdividing draw takes the face from scratchpad, links it and moves the write pointer itself */
+                    TilePacket *last = PS1_P(TilePacket, Tile_split_quad());
+
+                    if (!(face_flags & 0x10000000)) {
+                        head = last;
+                    }
+                    rec++;
+                    col++;
+                    continue;
+                }
+            } else {
+                u32 sel, cell_u, cell_v, off;
+
+                if (flags & 0x8000) {
+                    ta = col->first;
+                    tb = col->last;
+                    sel = n < 4 ? uv_cell : *((u8 *)MEMMAP_PTR(SCRATCHPAD(0x180)) + 7 - n);
+                } else {
+                    ta = 0x1F0000;
+                    tb = 0x1F1F1F00;
+                    sel = uv_cell;
+                }
+                cell_u = sel & 7;
+                cell_v = sel >> 3;
+                off = (cell_u << 5) | (cell_v << 13) | (cell_u << 21) | (cell_v << 29);
+                ta += off;
+                tb += off;
+            }
+            p->uv0 = (ta & 0xFFFF) | (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C0))) | (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x138)));
+            p->uv1 = (ta >> 16) | (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C4)));
+            p->uv2 = tb & 0xFFFF;
+            if (len == 9) {
+                p->uv3 = tb >> 16;
+            }
+            if (face_flags & 0x10000000) {
+                p->tag = (len << 24) | head->tag;
+                head->tag = (len << 24) | (PS1_A(p) & PSX_TAG_ADDR_MASK);
+            } else {
+                p->tag = (len << 24) | slot[0];
+                slot[0] = PS1_A(p) & PSX_TAG_ADDR_MASK;
+                head = p;
+            }
+            gte_swc2(22, p, 4);
+            (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))) += 0x28;
+        }
+        rec++;
+        col++;
+    }
 }
 #else
```

## Tile_draw_subdivided

### tile_draw_subdivided-corner-cursors

Walk packed 3-byte input corners and 8-byte output vectors in lockstep through the rotation, keeping the signed deltas and unsigned wrap.

Full unit 433 / 43982 / 1524 of 1848 B.
Individual link 433 / 43977 / 1524 of 1848 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -991,5 +991,187 @@
  * its primitives and moves the write pointer itself and returns the one that heads the chain. (Called from Map_draw_queued_tiles with the tile word as flags.) */
 void Tile_draw_subdivided(u8 *src, SVECTOR *pos, u32 flags) {
-    Tile_faces(src, pos, flags, 1);
+    extern u32 D_800BADB0[];
+    TileHeader *tile = (TileHeader *)(src - 4);
+    u32 w0 = tile->uvList;
+    u32 w1 = tile->faceList;
+    TileFace *rec = PS1_P(TileFace, (w1 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
+    TileUV *col = PS1_P(TileUV, (w0 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
+    u32 n = w1 >> 24;
+    u32 scale = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74));
+    u32 sh = ((w0 >> 28) + scale) & 31;
+    u32 x, y, z;
+    u32 uv_cell = 0;
+    TilePacket *head = 0;
+    SVECTOR *V = MEMMAP_PTR(SCRATCHPAD(0x1A0));
+    u32 (*projected)[4] = 1 ? MEMMAP_PTR(SCRATCHPAD(0x150)) : NULL;
+
+    if (flags & 0x80) {
+        (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) = tile->clutPage;
+    } else {
+        u32 k = ((flags << 1) & 0xF8) >> 2;
+
+        uv_cell = D_800BADB0[k] & 0xFF;
+        (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) = (D_800BADB0[k] & 0xFFFF0000) | 0x1D;
+        (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x180))) = D_800BADB0[k + 1];
+    }
+    (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C0))) = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) & 0xFFFF0000;
+    (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C4))) = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) << 16;
+    /* Unsigned products preserve SLLV wrap and its count modulo 32. */
+    x = (u32)(s32)pos->vx * (1u << (scale & 31));
+    y = (u32)(s32)pos->vy * (1u << (scale & 31));
+    z = (u32)(s32)pos->vz * (1u << (scale & 31));
+    while (n != 0) {
+        u32 face_flags;
+        TilePacket *p;
+        u32 *slot;
+        u32 len;
+        s32 mac0, maxz, zs[4], i;
+        u32 ta, tb;
+
+        n--;
+        {
+            TileCorner *input = rec->corner;
+            SVECTOR *out = V;
+            for (i = 0; i < 4; i++, input++, out++) {
+            u32 dx = (u32)(s32)input->x * (1u << sh);
+            u32 dz = (u32)(s32)input->z * (1u << sh);
+
+            if (flags & 1) {
+                u32 tmp = dx;
+                dx = dz;
+                dz = 0u - tmp;
+            }
+            out->vx = (flags & 2) ? x - dx : x + dx;
+            out->vy = y;
+            out->vz = (flags & 2) ? z - dz : z + dz;
+        }
+        }
+        gte_lwc2(0, V, 0);
+        gte_lwc2(1, V, 4);
+        gte_lwc2(2, V, 8);
+        gte_lwc2(3, V, 12);
+        gte_lwc2(4, V, 16);
+        gte_lwc2(5, V, 20);
+        gte_ld_wait();
+        gte_rtpt();
+        gte_ld_wait();
+        gte_nclip();
+        face_flags = rec->flags;
+        mac0 = gte_mfc2(24);
+        if (mac0 <= 0 && !(face_flags & 0x40000000)) {
+            if (1 && !(face_flags & 0x20000000)) {
+                return; /* Tile_draw_subdivided: a culled one-sided quad ends the whole list (Tile_draw goes on) */
+            }
+            if (!(face_flags & 0x10000000)) {
+                head = 0;
+            }
+        } else if ((face_flags & 0x10000000) && head == 0) {
+            /* a chained face with no head: dropped */
+        } else {
+            p = PS1_P(TilePacket, (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))));
+            gte_swc2(12, p, 8);
+            gte_swc2(13, p, 0x10);
+            gte_swc2(14, p, 0x18);
+            if (1) {
+                gte_swc2(12, projected, 0);
+                gte_swc2(13, projected, 4);
+                gte_swc2(14, projected, 8);
+            }
+            if (face_flags & 0x20000000) {
+                len = 7;
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))) = (face_flags & 0x3FFFFFF) | 0x24000000;
+                zs[0] = gte_mfc2(17);
+                zs[1] = gte_mfc2(18);
+                zs[2] = gte_mfc2(19);
+                zs[3] = zs[2];
+            } else {
+                len = 9;
+                gte_lwc2(0, V, 24);
+                gte_lwc2(1, V, 28);
+                gte_ld_wait();
+                gte_rtps();
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))) = (face_flags & 0x3FFFFFF) | 0x2C000000;
+                gte_swc2(14, p, 0x20);
+                if (1) {
+                    gte_swc2(14, projected, 12);
+                }
+                zs[0] = gte_mfc2(16);
+                zs[1] = gte_mfc2(17);
+                zs[2] = gte_mfc2(18);
+                zs[3] = gte_mfc2(19);
+            }
+            gte_mtc2(6, (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))));
+            slot = 0;
+            if (!(face_flags & 0x10000000)) {
+                u32 slotaddr;
+
+                maxz = zs[0] < zs[1] ? zs[1] : zs[0];
+                maxz = maxz < (zs[2] < zs[3] ? zs[3] : zs[2]) ? (zs[2] < zs[3] ? zs[3] : zs[2]) : maxz;
+                if ((*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x78)) & 1) && (s32)y >= 0) {
+                    slotaddr = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + 0x1F40;
+                } else {
+                    slotaddr = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + ((maxz >> 3) << 2);
+                }
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x178))) = slotaddr;
+                slot = PS1_P(u32, slotaddr);
+            } else {
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x178))) = PS1_A(head);
+            }
+            gte_ld_wait();
+            gte_dpcs();
+            if (flags & 0x80) {
+                ta = col->first;
+                tb = col->last;
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x180))) = ta;
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x184))) = tb;
+                if (1) {
+                    /* the subdividing draw takes the face from scratchpad, links it and moves the write pointer itself */
+                    TilePacket *last = PS1_P(TilePacket, Tile_split_quad());
+
+                    if (!(face_flags & 0x10000000)) {
+                        head = last;
+                    }
+                    rec++;
+                    col++;
+                    continue;
+                }
+            } else {
+                u32 sel, cell_u, cell_v, off;
+
+                if (flags & 0x8000) {
+                    ta = col->first;
+                    tb = col->last;
+                    sel = n < 4 ? uv_cell : *((u8 *)MEMMAP_PTR(SCRATCHPAD(0x180)) + 7 - n);
+                } else {
+                    ta = 0x1F0000;
+                    tb = 0x1F1F1F00;
+                    sel = uv_cell;
+                }
+                cell_u = sel & 7;
+                cell_v = sel >> 3;
+                off = (cell_u << 5) | (cell_v << 13) | (cell_u << 21) | (cell_v << 29);
+                ta += off;
+                tb += off;
+            }
+            p->uv0 = (ta & 0xFFFF) | (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C0))) | (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x138)));
+            p->uv1 = (ta >> 16) | (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C4)));
+            p->uv2 = tb & 0xFFFF;
+            if (len == 9) {
+                p->uv3 = tb >> 16;
+            }
+            if (face_flags & 0x10000000) {
+                p->tag = (len << 24) | head->tag;
+                head->tag = (len << 24) | (PS1_A(p) & PSX_TAG_ADDR_MASK);
+            } else {
+                p->tag = (len << 24) | slot[0];
+                slot[0] = PS1_A(p) & PSX_TAG_ADDR_MASK;
+                head = p;
+            }
+            gte_swc2(22, p, 4);
+            (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))) += 0x28;
+        }
+        rec++;
+        col++;
+    }
 }
 #else
```

### tile_draw_subdivided-rotation-loops

Separate rotated and straight corner walks, selecting the sign of each axis in unsigned arithmetic before the GTE transfers.

Full unit 445 / 44579 / 1600 of 1848 B.
Individual link 445 / 44434 / 1600 of 1848 B.

```diff
--- a/src/main/world_draw.c
+++ b/src/main/world_draw.c
@@ -991,5 +991,189 @@
  * its primitives and moves the write pointer itself and returns the one that heads the chain. (Called from Map_draw_queued_tiles with the tile word as flags.) */
 void Tile_draw_subdivided(u8 *src, SVECTOR *pos, u32 flags) {
-    Tile_faces(src, pos, flags, 1);
+    extern u32 D_800BADB0[];
+    TileHeader *tile = (TileHeader *)(src - 4);
+    u32 w0 = tile->uvList;
+    u32 w1 = tile->faceList;
+    TileFace *rec = PS1_P(TileFace, (w1 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
+    TileUV *col = PS1_P(TileUV, (w0 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
+    u32 n = w1 >> 24;
+    u32 scale = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74));
+    u32 sh = ((w0 >> 28) + scale) & 31;
+    u32 x, y, z;
+    u32 uv_cell = 0;
+    TilePacket *head = 0;
+    SVECTOR *V = MEMMAP_PTR(SCRATCHPAD(0x1A0));
+    u32 (*projected)[4] = 1 ? MEMMAP_PTR(SCRATCHPAD(0x150)) : NULL;
+
+    if (flags & 0x80) {
+        (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) = tile->clutPage;
+    } else {
+        u32 k = ((flags << 1) & 0xF8) >> 2;
+
+        uv_cell = D_800BADB0[k] & 0xFF;
+        (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) = (D_800BADB0[k] & 0xFFFF0000) | 0x1D;
+        (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x180))) = D_800BADB0[k + 1];
+    }
+    (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C0))) = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) & 0xFFFF0000;
+    (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C4))) = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x13C))) << 16;
+    /* Unsigned products preserve SLLV wrap and its count modulo 32. */
+    x = (u32)(s32)pos->vx * (1u << (scale & 31));
+    y = (u32)(s32)pos->vy * (1u << (scale & 31));
+    z = (u32)(s32)pos->vz * (1u << (scale & 31));
+    while (n != 0) {
+        u32 face_flags;
+        TilePacket *p;
+        u32 *slot;
+        u32 len;
+        s32 mac0, maxz, zs[4], i;
+        u32 ta, tb;
+
+        n--;
+        if (flags & 1) {
+        for (i = 0; i < 4; i++) {
+            u32 dx = (u32)(s32)rec->corner[i].x * (1u << sh);
+            u32 dz = (u32)(s32)rec->corner[i].z * (1u << sh);
+
+            V[i].vx = (flags & 2) ? x - dz : x + dz;
+            V[i].vy = y;
+            V[i].vz = (flags & 2) ? z + dx : z - dx;
+        }
+        } else {
+        for (i = 0; i < 4; i++) {
+            u32 dx = (u32)(s32)rec->corner[i].x * (1u << sh);
+            u32 dz = (u32)(s32)rec->corner[i].z * (1u << sh);
+
+            V[i].vx = (flags & 2) ? x - dx : x + dx;
+            V[i].vy = y;
+            V[i].vz = (flags & 2) ? z - dz : z + dz;
+        }
+        }
+        gte_lwc2(0, V, 0);
+        gte_lwc2(1, V, 4);
+        gte_lwc2(2, V, 8);
+        gte_lwc2(3, V, 12);
+        gte_lwc2(4, V, 16);
+        gte_lwc2(5, V, 20);
+        gte_ld_wait();
+        gte_rtpt();
+        gte_ld_wait();
+        gte_nclip();
+        face_flags = rec->flags;
+        mac0 = gte_mfc2(24);
+        if (mac0 <= 0 && !(face_flags & 0x40000000)) {
+            if (1 && !(face_flags & 0x20000000)) {
+                return; /* Tile_draw_subdivided: a culled one-sided quad ends the whole list (Tile_draw goes on) */
+            }
+            if (!(face_flags & 0x10000000)) {
+                head = 0;
+            }
+        } else if ((face_flags & 0x10000000) && head == 0) {
+            /* a chained face with no head: dropped */
+        } else {
+            p = PS1_P(TilePacket, (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))));
+            gte_swc2(12, p, 8);
+            gte_swc2(13, p, 0x10);
+            gte_swc2(14, p, 0x18);
+            if (1) {
+                gte_swc2(12, projected, 0);
+                gte_swc2(13, projected, 4);
+                gte_swc2(14, projected, 8);
+            }
+            if (face_flags & 0x20000000) {
+                len = 7;
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))) = (face_flags & 0x3FFFFFF) | 0x24000000;
+                zs[0] = gte_mfc2(17);
+                zs[1] = gte_mfc2(18);
+                zs[2] = gte_mfc2(19);
+                zs[3] = zs[2];
+            } else {
+                len = 9;
+                gte_lwc2(0, V, 24);
+                gte_lwc2(1, V, 28);
+                gte_ld_wait();
+                gte_rtps();
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))) = (face_flags & 0x3FFFFFF) | 0x2C000000;
+                gte_swc2(14, p, 0x20);
+                if (1) {
+                    gte_swc2(14, projected, 12);
+                }
+                zs[0] = gte_mfc2(16);
+                zs[1] = gte_mfc2(17);
+                zs[2] = gte_mfc2(18);
+                zs[3] = gte_mfc2(19);
+            }
+            gte_mtc2(6, (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))));
+            slot = 0;
+            if (!(face_flags & 0x10000000)) {
+                u32 slotaddr;
+
+                maxz = zs[0] < zs[1] ? zs[1] : zs[0];
+                maxz = maxz < (zs[2] < zs[3] ? zs[3] : zs[2]) ? (zs[2] < zs[3] ? zs[3] : zs[2]) : maxz;
+                if ((*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x78)) & 1) && (s32)y >= 0) {
+                    slotaddr = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + 0x1F40;
+                } else {
+                    slotaddr = (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C))) + ((maxz >> 3) << 2);
+                }
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x178))) = slotaddr;
+                slot = PS1_P(u32, slotaddr);
+            } else {
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x178))) = PS1_A(head);
+            }
+            gte_ld_wait();
+            gte_dpcs();
+            if (flags & 0x80) {
+                ta = col->first;
+                tb = col->last;
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x180))) = ta;
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x184))) = tb;
+                if (1) {
+                    /* the subdividing draw takes the face from scratchpad, links it and moves the write pointer itself */
+                    TilePacket *last = PS1_P(TilePacket, Tile_split_quad());
+
+                    if (!(face_flags & 0x10000000)) {
+                        head = last;
+                    }
+                    rec++;
+                    col++;
+                    continue;
+                }
+            } else {
+                u32 sel, cell_u, cell_v, off;
+
+                if (flags & 0x8000) {
+                    ta = col->first;
+                    tb = col->last;
+                    sel = n < 4 ? uv_cell : *((u8 *)MEMMAP_PTR(SCRATCHPAD(0x180)) + 7 - n);
+                } else {
+                    ta = 0x1F0000;
+                    tb = 0x1F1F1F00;
+                    sel = uv_cell;
+                }
+                cell_u = sel & 7;
+                cell_v = sel >> 3;
+                off = (cell_u << 5) | (cell_v << 13) | (cell_u << 21) | (cell_v << 29);
+                ta += off;
+                tb += off;
+            }
+            p->uv0 = (ta & 0xFFFF) | (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C0))) | (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x138)));
+            p->uv1 = (ta >> 16) | (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x1C4)));
+            p->uv2 = tb & 0xFFFF;
+            if (len == 9) {
+                p->uv3 = tb >> 16;
+            }
+            if (face_flags & 0x10000000) {
+                p->tag = (len << 24) | head->tag;
+                head->tag = (len << 24) | (PS1_A(p) & PSX_TAG_ADDR_MASK);
+            } else {
+                p->tag = (len << 24) | slot[0];
+                slot[0] = PS1_A(p) & PSX_TAG_ADDR_MASK;
+                head = p;
+            }
+            gte_swc2(22, p, 4);
+            (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))) += 0x28;
+        }
+        rec++;
+        col++;
+    }
 }
 #else
```

## Map_part_collide

### collide-filter-first

Filter unsupported part types before initializing the six bounds and the vertical scratch window.

Full unit 1709 / 97064 / 9064 of 9532 B.
Individual link 1709 / 97064 / 9064 of 9532 B.

```diff
--- a/src/main/collide_moji_hud.c
+++ b/src/main/collide_moji_hud.c
@@ -2064,13 +2064,14 @@

 s32 Map_part_collide(s16 *box, u32 type, s32 res) {
+    u32 t = type & 0xFF;
+    s32 cy, d8, dc, d2;
+
+    if (t >= 0x56) {
+        return 0;
+    }
+    {
     s32 x0 = box[0], x1 = box[1], z0 = box[2], z1 = box[3], ya = box[4], yb = box[5];
     s32 lo = ya - SPAD16S(0x12E);
     s32 hi = yb - SPAD16S(0x12C);
-    u32 t = type & 0xFF;
-    s32 cy, d8, dc, d2;
-
-    if (t >= 0x56) {
-        return 0;
-    }
     cy = SPAD16S(0xC2);
     switch (t) {
@@ -2262,4 +2263,5 @@
     default:
         return 0;
+    }
     }
 }
```
