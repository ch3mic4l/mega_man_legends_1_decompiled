# Main FUNCTIONAL pass 11 source trials

Apply each independent C patch to BASE `a7844764c022b3fe30ff8784a58fde3d09971176` using `git apply --unidiff-zero`. Enable the selected NON_MATCHING wrapper in the private translation unit. Figures give differing lines, linked score and compiled:expected bytes.

## Map_draw_queued_tiles

### masked-half-selector

Use the narrowed tile owner to derive the same even element index at 0x1ed4, making its zero extension available to address selection.

Linked result 2 / 15 / 380:380.

Private native fixture. pc-functest: PASS (51 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -957,0 +958 @@
+        u16 tile_word;
@@ -962,2 +963,3 @@
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
@@ -969 +971 @@
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            rec = PS1_P(u8, D_80139F04[(tile_word >> 1) & 0x3e]);
```

### offset-qualified-entry

Qualify only the selected table entry read to test whether the indexed relocation at 0x1ee0 is lowered by a separate address instruction.

Linked result 7 / 330 / 384:380.

Private native fixture. pc-functest: PASS (51 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -957,0 +958 @@
+        u16 tile_word;
@@ -962,2 +963,3 @@
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
@@ -969 +971 @@
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            rec = PS1_P(u8, *(const volatile u32 *)(&D_80139F04[((w << 1) & 0xF8) >> 2]));
```

### symbolic-byte-index

Spell the aligned byte displacement directly inside the declared u32 table; test whether the addressing pseudo-op selects the other operand order at 0x1ee0.

Linked result 22 / 517 / 388:380.

Private native fixture. pc-functest: PASS (51 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -957,0 +958 @@
+        u16 tile_word;
@@ -962,2 +963,3 @@
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
@@ -969 +971 @@
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            rec = PS1_P(u8, *(const u32 *)((const unsigned char *)D_80139F04 + ((w << 1) & 0xf8)));
```

## Moji_cmd_call_selected

### copy-script-builtin

Isolate the actual one-word script switch after the flag call, preserving the selector reload. Test whether cc1 assigns the transferred address to v1 and reserves v0 for success at 0xf490–0xf498.

Linked result 4 / 170 / 116:112.

Private native fixture. pc-functest: PASS (28160 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6768,0 +6769 @@
+    u16 flag = Moji_call_index | 0x500;
@@ -6772,2 +6773,2 @@
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
+    func_8001DA8C(flag);
+    __builtin_memcpy(&slot->w6C, &D_8008CBA4[Moji_call_index], sizeof(slot->w6C));
```

### flag-reuse-result

Reuse the constrained flag after its only call use as the return local; define 1 between the post-call table read and destination store to target the 0xf494 load delay.

Linked result 4 / 170 / 116:112.

Private native fixture. pc-functest: PASS (28160 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6768,0 +6769 @@
+    u16 flag = Moji_call_index | 0x500;
@@ -6772,3 +6773,7 @@
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
-    return 1;
+    func_8001DA8C(flag);
+    {
+        s32 selected = D_8008CBA4[Moji_call_index];
+        flag = 1;
+        slot->w6C = selected;
+    }
+    return flag;
```

### post-call-qualified-destination

Keep the live selector before stack publication, then independently qualify the destination store to test the store scheduler in the load-delay tail at 0xf490.

Linked result 4 / 170 / 116:112.

Private native fixture. pc-functest: PASS (28160 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6768,0 +6769 @@
+    u16 flag = Moji_call_index | 0x500;
@@ -6772,2 +6773,2 @@
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
+    func_8001DA8C(flag);
+    *(volatile s32 *)&slot->w6C = D_8008CBA4[Moji_call_index];
```

### script-switch-inline

Isolate the actual one-word script switch after the flag call, preserving the selector reload. Test whether cc1 assigns the transferred address to v1 and reserves v0 for success at 0xf490–0xf498.

Linked result 4 / 170 / 116:112.

Private native fixture. pc-functest: PASS (28160 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6767,0 +6768,5 @@
+static inline s32 Moji_select_script(MojiSlot *slot, s32 address) {
+    slot->w6C = address;
+    return 1;
+}
+
@@ -6768,0 +6774 @@
+    u16 flag = Moji_call_index | 0x500;
@@ -6772,3 +6778,2 @@
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
-    return 1;
+    func_8001DA8C(flag);
+    return Moji_select_script(slot, D_8008CBA4[Moji_call_index]);
```

### selector-inline-out

Isolate the actual one-word script switch after the flag call, preserving the selector reload. Test whether cc1 assigns the transferred address to v1 and reserves v0 for success at 0xf490–0xf498.

Linked result 4 / 170 / 116:112.

Private native fixture. pc-functest: PASS (28160 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6767,0 +6768,5 @@
+static inline s32 Moji_resolve_script(s32 *out, u8 selector) {
+    *out = D_8008CBA4[selector];
+    return 1;
+}
+
@@ -6768,0 +6774 @@
+    u16 flag = Moji_call_index | 0x500;
@@ -6772,3 +6778,2 @@
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
-    return 1;
+    func_8001DA8C(flag);
+    return Moji_resolve_script(&slot->w6C, Moji_call_index);
```

### table-load-conditional-result

At 0xf494 the literal 1 should fill the load delay before the destination store. Express the successful result as the equality guaranteed by the simple assignment; check whether cc1 coalesces both operands or materializes the same literal earlier.

Linked result 4 / 170 / 116:112.

Private native fixture. pc-functest: PASS (28160 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6768,0 +6769 @@
+    u16 flag = Moji_call_index | 0x500;
@@ -6772,3 +6773,5 @@
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
-    return 1;
+    func_8001DA8C(flag);
+    {
+        s32 selected = D_8008CBA4[Moji_call_index];
+        return (slot->w6C = selected) == selected;
+    }
```

## Map_wall_resolve_diagonal

### axis-product-before-z-join

Set the z numerator by a compound multiplication of its own pre-existing signed axis value after both squares. Store x in its own low-word accumulator before consuming the shared product.

Linked result 2 / 20 / 724:724.

Private native fixture. pc-functest: PASS (60086 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2953 +2953,2 @@
-    s32 dx, dz, t, den;
+    s32 dx, dz, den;
+    u32 scale, z_num;
@@ -2984,5 +2985,7 @@
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    scale = (u32)((long long)dx * dz);
+    z_num = (u32)dx;
+    z_num *= scale;
+    den = (u32)dx * dx + (u32)dz * dz;
+    dz *= scale;
+    e[0] = PS1_DIV(dz, den);
+    e[2] = PS1_DIV((s32)z_num, den);
```

### component-quotient

Use a shared inline operation for each projected component, separating the low-word numerator from division at the two uses. This targets the internal multiply ownership at 0x7a28.

Linked result 6 / 35 / 724:724.

Private native fixture. pc-functest: PASS (60086 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2947,0 +2948,4 @@
+static inline s32 Map_diagonal_component(u32 cross, s32 axis, s32 norm) {
+    return PS1_DIV((s32)(cross * (u32)axis), norm);
+}
+
@@ -2984,5 +2988,7 @@
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        long long product = (long long)dx * (long long)dz;
+        u32 cross = (u32)product;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        e[0] = Map_diagonal_component(cross, dz, den);
+        e[2] = Map_diagonal_component(cross, dx, den);
+    }
```

### compound-cross-owner

Reverse the initial wide cross-product operands together with the Z numerator operand order. Test which low-word multiply at 0x79f8 still differs after the fnlmain9 wide product.

Linked result 3 / 30 / 724:724.

Private native fixture. pc-functest: PASS (60086 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2984,5 +2984,8 @@
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)((long long)dz * dx);
+        u32 nz = (u32)dx * cross;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)((u32)dz * cross);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
```

### cross-as-live-accumulator

Keep the low cross word live from its declaration at function scope through the first component division. The cross takes ownership of the z numerator after its last other use.

Linked result 40 / 710 / 724:724.

Private native fixture. pc-functest: PASS (60086 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2953 +2953,2 @@
-    s32 dx, dz, t, den;
+    u32 cross, z_num;
+    s32 dx, dz, den;
@@ -2984,5 +2985,6 @@
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    cross = (u32)((long long)dx * dz);
+    z_num = cross * (u32)dx;
+    den = (u32)dx * dx + (u32)dz * dz;
+    cross *= (u32)dz;
+    e[0] = PS1_DIV((s32)cross, den);
+    e[2] = PS1_DIV((s32)z_num, den);
```

### division-after-narrowing

Narrow the quotient where it is computed rather than at the two output stores, explicitly representing both projected components as signed halfwords. Check the low-word register ties preceding division.

Linked result 1 / 10 / 724:724.

Private native fixture. pc-functest: PASS (60086 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2984,5 +2984,13 @@
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        long long product = (long long)dx * (long long)dz;
+        u32 cross = (u32)product;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)(cross * (u32)dz);
+        {
+            s16 x = PS1_DIV(dz, den);
+            s16 z = PS1_DIV((s32)nz, den);
+            e[0] = x;
+            e[2] = z;
+        }
+    }
```

### output-component-owners

Write the low-word product into a two-component local with named x and z results and read the two values in division order, while keeping the independent square calculation between component definitions.

Linked result 42 / 431 / 732:724.

Private native fixture. pc-functest: PASS (60086 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2984,5 +2984,10 @@
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        long long product = (long long)dx * (long long)dz;
+        u32 cross = (u32)product;
+        struct { s32 x, z; } numer;
+        numer.z = (s32)(cross * (u32)dx);
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        numer.x = (s32)(cross * (u32)dz);
+        e[0] = PS1_DIV(numer.x, den);
+        e[2] = PS1_DIV(numer.z, den);
+    }
```

### product-low-reuse

Retain both numerators as low words of the same signed-wide cross product, with the X denominator square using its native width; avoid signed overflow by bounding the signed cubic products from the halfword coordinate inputs.

Linked result 69 / 2345 / 804:724.

Private native fixture. pc-functest: PASS (60086 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2984,5 +2984,9 @@
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        long long product = (long long)dx * (long long)dz;
+        u32 cross = (u32)product;
+        s32 nz = (s32)(product * dx);
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)(product * dz);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
```

### square-length-helper

Use a dedicated squared-length calculation for the denominator only, to test whether the independent cross product stays first while cc1 allocates the divisors.

Linked result 1 / 10 / 724:724.

Private native fixture. pc-functest: PASS (60086 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2947,0 +2948,4 @@
+static inline s32 Map_diagonal_length_squared(u32 dx, u32 dz) {
+    return dx * dx + dz * dz;
+}
+
@@ -2984,5 +2988,9 @@
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        long long product = (long long)dx * (long long)dz;
+        u32 cross = (u32)product;
+        u32 nz = cross * (u32)dx;
+        den = Map_diagonal_length_squared(dx, dz);
+        dz = (s32)(cross * (u32)dz);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
```

### two-axis-projection-state

Model both signed axis deltas as real members of the projection state, alongside their shared product. The member assignments are carried out on every effective switch arm; examine the low-word multiplication operand tie at 0x7a28.

Linked result 91 / 2047 / 776:724.

Private native fixture. pc-functest: PASS (60086 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2953 +2953,3 @@
-    s32 dx, dz, t, den;
+    struct { u32 cross; s32 dx, dz; } slope;
+    u32 z_num;
+    s32 den;
@@ -2959 +2961 @@
-        dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - px;
+        slope.dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - px;
@@ -2961 +2963 @@
-        dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        slope.dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
@@ -2965 +2967 @@
-        dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - px;
+        slope.dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - px;
@@ -2967 +2969 @@
-        dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
+        slope.dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
@@ -2971 +2973 @@
-        dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - px;
+        slope.dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - px;
@@ -2973 +2975 @@
-        dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        slope.dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
@@ -2977 +2979 @@
-        dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - px;
+        slope.dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - px;
@@ -2979 +2981 @@
-        dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
+        slope.dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
@@ -2984,5 +2986,6 @@
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    slope.cross = (u32)((long long)slope.dx * slope.dz);
+    z_num = slope.cross * (u32)slope.dx;
+    den = (u32)slope.dx * slope.dx + (u32)slope.dz * slope.dz;
+    slope.dz = (s32)(slope.cross * (u32)slope.dz);
+    e[0] = PS1_DIV(slope.dz, den);
+    e[2] = PS1_DIV((s32)z_num, den);
```

### unsigned-wide-cross

Use unsigned long long widening for the cross product, then retain its low word. This unsigned widening lever reaches 2 / 20, compared with compound-cross-owner's signed-wide form at 3 / 30.

Linked result 2 / 20 / 724:724.

Private native fixture. pc-functest: PASS (60086 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2984,5 +2984,8 @@
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)((unsigned long long)(u32)dz * (u32)dx);
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)((u32)dz * cross);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
```

## Model_split_quad

### live-first-row-u

Retain the U midpoint genuinely used for both +0x190 and +0x194, allowing the first endpoint to die before the second use and targeting the t0/a3 exchange.

Linked result 15 / 200 / 1340:1344.

Private native fixture. pc-functest: PASS (12105 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1888,0 +1889 @@
+    s32 mid_u;
@@ -1953 +1954,2 @@
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
+    mid_u = (u0 + u1) >> 1;
+    *(u8 *)SPAD(0x190) = mid_u;
@@ -1963 +1965 @@
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+    *(u8 *)SPAD(0x194) = (mid_u + ((u2 + u3) >> 1)) >> 1;
```

### pair-middle-values

Define both first-edge midpoint components before publishing either, keeping their common inputs live together during interpolation at +0x190/+0x191.

Linked result 15 / 200 / 1340:1344.

Private native fixture. pc-functest: PASS (12105 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1888,0 +1889 @@
+    s32 mid_u, mid_v;
@@ -1953,2 +1954,4 @@
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
+    mid_u = (u0 + u1) >> 1;
+    mid_v = (v0 + v1) >> 1;
+    *(u8 *)SPAD(0x190) = mid_u;
+    *(u8 *)SPAD(0x191) = mid_v;
@@ -1963 +1966 @@
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+    *(u8 *)SPAD(0x194) = (mid_u + ((u2 + u3) >> 1)) >> 1;
```

### typed-uv-corner-snapshot

Use a real two-byte texture point at each consecutive u/v pair. Capturing corner 1 as an aggregate gives the two loaded components a common lifetime at 0x4488/0x6088 while leaving the separate midpoint stores intact.

Linked result 62 / 1600 / 1360:1344.

Private native fixture. pc-functest: PASS (12105 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1888,0 +1889,2 @@
+    typedef struct { u8 u, v; } TexPoint;
+    const TexPoint *corners = SPAD(0x188);
@@ -1947,6 +1949,9 @@
-    u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
+    u0 = corners[0].u;
+    v0 = corners[0].v;
+    {
+        TexPoint corner = corners[1];
+        u1 = corner.u;
+        v1 = corner.v;
+    }
+    u2 = corners[2].u;
+    u3 = corners[3].u;
@@ -1957,2 +1962,2 @@
-    v2 = *(u8 *)SPAD(0x18D);
-    v3 = *(u8 *)SPAD(0x18F);
+    v2 = corners[2].v;
+    v3 = corners[3].v;
```

## Model_split_quad_copy

### live-first-row-u

Retain the U midpoint genuinely used for both +0x190 and +0x194, allowing the first endpoint to die before the second use and targeting the t0/a3 exchange.

Linked result 17 / 305 / 1344:1344.

Private native fixture. pc-functest: PASS (12105 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2801,0 +2802 @@
+    s32 mid_u;
@@ -2866 +2867,2 @@
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
+    mid_u = (u0 + u1) >> 1;
+    *(u8 *)SPAD(0x190) = mid_u;
@@ -2876 +2878 @@
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+    *(u8 *)SPAD(0x194) = (mid_u + ((u2 + u3) >> 1)) >> 1;
```

### pair-middle-values

Define both first-edge midpoint components before publishing either, keeping their common inputs live together during interpolation at +0x190/+0x191.

Linked result 17 / 305 / 1344:1344.

Private native fixture. pc-functest: PASS (12105 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2801,0 +2802 @@
+    s32 mid_u, mid_v;
@@ -2866,2 +2867,4 @@
-    *(u8 *)SPAD(0x190) = (u0 + u1) >> 1;
-    *(u8 *)SPAD(0x191) = (v0 + v1) >> 1;
+    mid_u = (u0 + u1) >> 1;
+    mid_v = (v0 + v1) >> 1;
+    *(u8 *)SPAD(0x190) = mid_u;
+    *(u8 *)SPAD(0x191) = mid_v;
@@ -2876 +2879 @@
-    *(u8 *)SPAD(0x194) = (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1;
+    *(u8 *)SPAD(0x194) = (mid_u + ((u2 + u3) >> 1)) >> 1;
```

### typed-uv-corner-snapshot

Use a real two-byte texture point at each consecutive u/v pair. Capturing corner 1 as an aggregate gives the two loaded components a common lifetime at 0x4488/0x6088 while leaving the separate midpoint stores intact.

Linked result 64 / 1705 / 1364:1344.

Private native fixture. pc-functest: PASS (12105 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2801,0 +2802,2 @@
+    typedef struct { u8 u, v; } TexPoint;
+    const TexPoint *corners = SPAD(0x188);
@@ -2860,6 +2862,9 @@
-    u0 = *(u8 *)SPAD(0x188);
-    v0 = *(u8 *)SPAD(0x189);
-    u1 = *(u8 *)SPAD(0x18A);
-    v1 = *(u8 *)SPAD(0x18B);
-    u2 = *(u8 *)SPAD(0x18C);
-    u3 = *(u8 *)SPAD(0x18E);
+    u0 = corners[0].u;
+    v0 = corners[0].v;
+    {
+        TexPoint corner = corners[1];
+        u1 = corner.u;
+        v1 = corner.v;
+    }
+    u2 = corners[2].u;
+    u3 = corners[3].u;
@@ -2870,2 +2875,2 @@
-    v2 = *(u8 *)SPAD(0x18D);
-    v3 = *(u8 *)SPAD(0x18F);
+    v2 = corners[2].v;
+    v3 = corners[3].v;
```

## Map_edge_move_nearer

### reuse-horizontal-distances

Compute the nonnegative x/z distances once for both the height comparison and final axis choice. Keep the flag reads at their original predicates while testing the duplicate sign branches around 0x8134.

Linked result 88 / 6934 / 816:1032.

Private native fixture. pc-functest: PASS (90100 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -3114,0 +3115,4 @@
+    {
+    struct { int x, z; } distance;
+    distance.x = edge_delta[0] < 0 ? -(int)edge_delta[0] : edge_delta[0];
+    distance.z = edge_delta[2] < 0 ? -(int)edge_delta[2] : edge_delta[2];
@@ -3116 +3120 @@
-        if (ABS(edge_delta[1]) < MIN(ABS(edge_delta[0]), ABS(edge_delta[2])) && !(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0x30)) {
+        if (ABS(edge_delta[1]) < MIN(distance.x, distance.z) && !(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0x30)) {
@@ -3123,2 +3127,2 @@
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    if (!(distance.x > distance.z || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
+        ((distance.x < distance.z || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && distance.x < distance.z)) {
@@ -3133,0 +3138 @@
+    }
```

## Map_walk_models_mode01

### bit-block-sentinel

Base outer termination on the consumed 64-word bit block. Preserve 32 records per word and keep the inner group end independent of the overall callback table.

Linked result 43 / 2267 / 416:416.

Private native fixture. pc-functest: PASS (411103 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2038 +2038 @@
-    Record *end = rec + 2048;
+    u32 *bits_end = bits + 64;
@@ -2084 +2084 @@
-    } while (rec < end);
+    } while (bits != bits_end);
```

### callback-selected-before-address

Separate the selected callback word from its computed data pointer, targeting a0/v1 allocation of the descriptor at 0x4920/0x6520.

Linked result 20 / 813 / 416:416.

Private native fixture. pc-functest: PASS (411103 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2055 +2055 @@
-                    u32 packed;
+                    u32 packed, target;
@@ -2075 +2075,2 @@
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    target = fns[packed >> 31];
+                    PS1_FN(ModelFn, target)(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
```

### clear-before-table-owner

Move callback row formation after the initial destructive group mask, so the mask precedes the table base at 0x481c/0x641c. Keep the selected row live across groups.

Linked result 18 / 1129 / 416:416.

Private native fixture. pc-functest: PASS (411103 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2039 +2039 @@
-    u32 *fns = &D_80089890[mode * 4];
+    u32 *fns;
@@ -2041,0 +2042 @@
+    fns = D_80089890 + mode * 4;
```

### common-group-advance

Form the 32-record sentinel once before testing the flag word and publish it on both paths. Target keeps that sentinel and the 24-bit model mask in separate saved registers.

Linked result 25 / 1114 / 408:416.

Private native fixture. pc-functest: PASS (411103 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2044,0 +2045 @@
+        Record *group_end = rec + 32;
@@ -2046 +2046,0 @@
-            Record *group_end = rec + 32;
@@ -2080,3 +2080,2 @@
-        } else {
-            rec += 32;
-        }
+        }
+        rec = group_end;
```

## Map_walk_models_mode23

### bit-block-sentinel-context

Mirror the mode01 loop-boundary experiment. Restore the exact function type expected by PS1_FN in the isolated mode23 wrapper. The pointer-to-function typedef in the first private input was rejected by cc1.

Linked result 43 / 2267 / 416:416.

Private native fixture. pc-functest: PASS (411103 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2949,0 +2950,2 @@
+    typedef void ModelFn(u8 *, s32);
+    extern u32 D_80089890[];
@@ -2957 +2959 @@
-    Record *end = rec + 2048;
+    u32 *bits_end = bits + 64;
@@ -3003 +3005 @@
-    } while (rec < end);
+    } while (bits != bits_end);
```

### callback-selected-before-address

Separate the selected callback word from its computed data pointer, targeting a0/v1 allocation of the descriptor at 0x4920/0x6520.

Linked result 20 / 813 / 416:416.

Private native fixture. pc-functest: PASS (411103 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2949,0 +2950,2 @@
+    extern u32 D_80089890[];
+    typedef void ModelFn(u8 *data, s32 depth);
@@ -2974 +2976 @@
-                    u32 packed;
+                    u32 packed, target;
@@ -2994 +2996,2 @@
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    target = fns[packed >> 31];
+                    PS1_FN(ModelFn, target)(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
```

### clear-before-table-owner

Move callback row formation after the initial destructive group mask, so the mask precedes the table base at 0x481c/0x641c. Keep the selected row live across groups.

Linked result 18 / 1129 / 416:416.

Private native fixture. pc-functest: PASS (411103 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2949,0 +2950,2 @@
+    extern u32 D_80089890[];
+    typedef void ModelFn(u8 *data, s32 depth);
@@ -2958 +2960 @@
-    u32 *fns = &D_80089890[mode * 4];
+    u32 *fns;
@@ -2960,0 +2963 @@
+    fns = D_80089890 + mode * 4;
```

### common-group-advance-context

Mirror the mode01 loop-boundary experiment. Restore the exact function type expected by PS1_FN in the isolated mode23 wrapper. The pointer-to-function typedef in the first private input was rejected by cc1.

Linked result 25 / 1114 / 408:416.

Private native fixture. pc-functest: PASS (411103 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2949,0 +2950,2 @@
+    typedef void ModelFn(u8 *, s32);
+    extern u32 D_80089890[];
@@ -2963,0 +2966 @@
+        Record *group_end = rec + 32;
@@ -2965 +2967,0 @@
-            Record *group_end = rec + 32;
@@ -2999,3 +3001,2 @@
-        } else {
-            rec += 32;
-        }
+        }
+        rec = group_end;
```

## Tile_draw_by_depth

### near-queue-single-depth

Use the GTE depth already read for the branch to feed the fog index after the threshold tests. Test the otherwise independent depth reload at the near-queue join.

Linked result 21 / 995 / 412:424.

Private native fixture. pc-functest: PASS (515 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -675 +675 @@
-    v.pad = 0;
+    PS1_RESIDUE(v.pad);
@@ -706 +706 @@
-    fog[2] = Fog_depth_factors[(mac[2] / 512) & 0x1F] << 16; /* the fog word, scratchpad 0x138 */
+    fog[2] = Fog_depth_factors[(depth / 512) & 0x1F] << 16; /* the fog word, scratchpad 0x138 */
```

## Moji_frame_step

### phase-cells-low-byte

Separate the command byte into its declared byte type before publishing the two equal size halfwords. Aim at the extra reloads after the +0xb6 and +0xb4 stores.

Linked result 25 / 1605 / 300:304.

Private native fixture. pc-functest: PASS (3060 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -8375 +8375,2 @@
-        u32 t, gp;
+        u8 t;
+        u32 gp;
```

## Mesh_draw_gouraud_quads

### independent-record-cursors

Give the packet and the index word independent cursors of the actual record type. Both advance one whole record per clip test, including clipped faces. Test whether cc1 merges the separate inductions at the inner loop.

Linked result 31 / 1360 / 464:484.

Private native fixture. pc-functest: PASS (3135 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3637,0 +3638 @@
+            MeshQuadRec *packet_record = rec;
@@ -3639 +3640 @@
-                p = &rec->prim[buf];
+                p = &packet_record->prim[buf];
@@ -3676,0 +3678 @@
+                packet_record++;
```

### preconsume-packet-record

Consume the selected primitive and advance its cursor before issuing RTPT. The independent index cursor must still advance after the OT write; this tests distinct live ranges on the clipped and visible paths.

Linked result 34 / 1755 / 464:484.

Private native fixture. pc-functest: PASS (3135 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3637,0 +3638,2 @@
+            MeshQuadRec *packet_record = rec;
+            u32 selected = buf;
@@ -3639 +3641,2 @@
-                p = &rec->prim[buf];
+                p = packet_record->prim + selected;
+                packet_record++;
```

## Actor_draw_all

### timer-writes-qualified

Use the symbolic timer through a volatile-qualified pointee in the timing-only scope. Check whether cc1 reloads between VSync and each step without numeric substitution.

Linked result 32 / 1105 / 520:500.

Private native fixture. pc-functest: PASS (21701 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3394,0 +3395 @@
+    volatile s32 *last_tick;
@@ -3414 +3415,2 @@
-    Draw_timer_last[0] = VSync(1);
+    last_tick = Draw_timer_last;
+    *last_tick = VSync(1);
@@ -3416,2 +3418,2 @@
-    Draw_elapsed_pools_10C[0] = ((u32)VSync(1) - (u32)Draw_timer_last[0]) & 0xFFFF;
-    Draw_timer_last[0] = VSync(1);
+    Draw_elapsed_pools_10C[0] = ((u32)VSync(1) - (u32)*last_tick) & 0xFFFF;
+    *last_tick = VSync(1);
@@ -3419,2 +3421,2 @@
-    Draw_elapsed_pool48_or_nearobj_pick[0] = ((u32)VSync(1) - (u32)Draw_timer_last[0]) & 0xFFFF;
-    Draw_timer_last[0] = VSync(1);
+    Draw_elapsed_pool48_or_nearobj_pick[0] = ((u32)VSync(1) - (u32)*last_tick) & 0xFFFF;
+    *last_tick = VSync(1);
@@ -3422,2 +3424,2 @@
-    Draw_elapsed_pool50_or_nearobj_total[0] = ((u32)VSync(1) - (u32)Draw_timer_last[0]) & 0xFFFF;
-    Draw_timer_last[0] = VSync(1);
+    Draw_elapsed_pool50_or_nearobj_total[0] = ((u32)VSync(1) - (u32)*last_tick) & 0xFFFF;
+    *last_tick = VSync(1);
@@ -3425,2 +3427,2 @@
-    Draw_elapsed_models_or_shadows[0] = ((u32)VSync(1) - (u32)Draw_timer_last[0]) & 0xFFFF;
-    Draw_timer_last[0] = VSync(1);
+    Draw_elapsed_models_or_shadows[0] = ((u32)VSync(1) - (u32)*last_tick) & 0xFFFF;
+    *last_tick = VSync(1);
@@ -3428 +3430 @@
-    Draw_elapsed_tiles_or_sprites[0] = ((u32)VSync(1) - (u32)Draw_timer_last[0]) & 0xFFFF;
+    Draw_elapsed_tiles_or_sprites[0] = ((u32)VSync(1) - (u32)*last_tick) & 0xFFFF;
```

### timing-owner-after-draws

Keep the real timer extern in one pointer scoped to the five timed calls after both player paths. Test whether cc1 allocates the saved timing base without a numeric timer address (0x73a0 and later).

Linked result 2 / 205 / 500:500.

Private native fixture. pc-functest: PASS (21701 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3394,0 +3395 @@
+    s32 *last_tick;
@@ -3414 +3415,2 @@
-    Draw_timer_last[0] = VSync(1);
+    last_tick = Draw_timer_last;
+    *last_tick = VSync(1);
@@ -3416,2 +3418,2 @@
-    Draw_elapsed_pools_10C[0] = ((u32)VSync(1) - (u32)Draw_timer_last[0]) & 0xFFFF;
-    Draw_timer_last[0] = VSync(1);
+    Draw_elapsed_pools_10C[0] = ((u32)VSync(1) - (u32)*last_tick) & 0xFFFF;
+    *last_tick = VSync(1);
@@ -3419,2 +3421,2 @@
-    Draw_elapsed_pool48_or_nearobj_pick[0] = ((u32)VSync(1) - (u32)Draw_timer_last[0]) & 0xFFFF;
-    Draw_timer_last[0] = VSync(1);
+    Draw_elapsed_pool48_or_nearobj_pick[0] = ((u32)VSync(1) - (u32)*last_tick) & 0xFFFF;
+    *last_tick = VSync(1);
@@ -3422,2 +3424,2 @@
-    Draw_elapsed_pool50_or_nearobj_total[0] = ((u32)VSync(1) - (u32)Draw_timer_last[0]) & 0xFFFF;
-    Draw_timer_last[0] = VSync(1);
+    Draw_elapsed_pool50_or_nearobj_total[0] = ((u32)VSync(1) - (u32)*last_tick) & 0xFFFF;
+    *last_tick = VSync(1);
@@ -3425,2 +3427,2 @@
-    Draw_elapsed_models_or_shadows[0] = ((u32)VSync(1) - (u32)Draw_timer_last[0]) & 0xFFFF;
-    Draw_timer_last[0] = VSync(1);
+    Draw_elapsed_models_or_shadows[0] = ((u32)VSync(1) - (u32)*last_tick) & 0xFFFF;
+    *last_tick = VSync(1);
@@ -3428 +3430 @@
-    Draw_elapsed_tiles_or_sprites[0] = ((u32)VSync(1) - (u32)Draw_timer_last[0]) & 0xFFFF;
+    Draw_elapsed_tiles_or_sprites[0] = ((u32)VSync(1) - (u32)*last_tick) & 0xFFFF;
```

## Moji_cmd_E4_answer_swap

### two-byte-answer-argument

The two adjacent script bytes survive the first text call. Capture that exact pair into a byte-aligned argument object in one copy and use the two values in their original positions. This tests the register/frame mismatch at 0x112e4 and 0x1140c.

Linked result 60 / 2210 / 632:636.

Private native fixture. pc-functest: PASS (3074 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7688,2 +7688 @@
-    u8 a;
-    u8 b;
+    struct { u8 a, b; } reply;
@@ -7723,3 +7722,2 @@
-            b = PS1_P(u8, slot->w6C)[4];
-            a = PS1_P(u8, slot->w6C)[3];
-            slot->sC2 = b;
+            __builtin_memcpy(&reply, PS1_P(u8, slot->w6C) + 3, 2);
+            slot->sC2 = reply.b;
@@ -7727 +7725 @@
-            Moji_start_slot_message(a, text, b);
+            Moji_start_slot_message(reply.a, text, reply.b);
```

## Map_trigger_lookup

### typed-identity-before-yaw

Build the full identity through its nine defined rotation elements, actual pad and translations. Test the dependency between the argument pointer and the identity store at 0x8fc0 without a word overlay on the rotation.

Linked result 56 / 2701 / 1176:1140.

Private native fixture. pc-functest: PASS (27006 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -3670,9 +3670,12 @@
-    mw[1] = 0;
-    mw[2] = 0x1000;
-    mw[3] = 0;
-    mw[4] = 0x1000;
-    mw[5] = 0;
-    mw[6] = 0;
-    mw[7] = 0;
-    mw[0] = 0x1000;
-    RotMatrixY(*(s16 *)(rec + 0x56), &m); /* PS1-layout */
+    {
+        s16 yaw = *(s16 *)(rec + 0x56);
+        m.m[0][0] = 0x1000;
+        m.m[1][1] = 0x1000;
+        m.m[2][2] = 0x1000;
+        m.m[0][1] = m.m[0][2] = 0;
+        m.m[1][0] = m.m[1][2] = 0;
+        m.m[2][0] = m.m[2][1] = 0;
+        PS1_SET_MATRIX_PAD_WORD(m, 0x1000);
+        m.t[0] = m.t[1] = m.t[2] = 0;
+        RotMatrixY(yaw, &m);
+    }
```

## Moji_cmd_CE_name_entry

### flag-bit-source-owner

Tie the initial word and its tested bit to the flag that is written on entry, with a shift/extract of exactly bit 24. The split lifetime ends before the pad read and cursor update at 0xfa28.

Linked result 35 / 1225 / 1316:1316.

Private native fixture. pc-functest: PASS (6056 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6997 +6997,3 @@
-    if (!(slot->flags & 0x1000000)) {
+    {
+    u32 flags = slot->flags;
+    if ((flags >> 24 & 1u) == 0) {
@@ -7000 +7002 @@
-        slot->flags |= 0x1000000;
+        slot->flags = flags | 0x1000000;
@@ -7010,0 +7013 @@
+    }
```

## Mesh_draw_gouraud_tris

### independent-record-cursors

Give the packet and the index word independent cursors of the actual record type. Both advance one whole record per clip test, including clipped faces. Test whether cc1 merges the separate inductions at the inner loop.

Linked result 49 / 1440 / 416:436.

Private native fixture. pc-functest: PASS (3123 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3569,0 +3570 @@
+            MeshTriRec *packet_record = rec;
@@ -3571 +3572 @@
-                p = &rec->prim[buf];
+                p = &packet_record->prim[buf];
@@ -3602,0 +3604 @@
+                packet_record++;
```

### preconsume-packet-record

Consume the selected primitive and advance its cursor before issuing RTPT. The independent index cursor must still advance after the OT write; this tests distinct live ranges on the clipped and visible paths.

Linked result 39 / 1605 / 416:436.

Private native fixture. pc-functest: PASS (3123 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3569,0 +3570,2 @@
+            MeshTriRec *packet_record = rec;
+            u32 selected = buf;
@@ -3571 +3573,2 @@
-                p = &rec->prim[buf];
+                p = packet_record->prim + selected;
+                packet_record++;
```

## Moji_build_window_prims

### advance-gradient-by-record

Historical control. The normalized C edit is identical to the pass 6 gradient-cursor change.

Traverse the four genuine gradients as records while the primitive slots retain their independent index. Test the overlapping induction variables of the +0x24 allocation loop.

Linked result 87 / 3930 / 540:556.

Private native fixture. pc-functest: PASS (943986 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -8562 +8562 @@
-    for (i = 0; i < 4; i++) {
+    for (i = 0; i < 4; i++, gradient++) {
@@ -8568,12 +8568,12 @@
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
```

### flat-pair-end-cursor

Use the address after both flat packets as the allocation cursor. Publish each legal intermediate cursor and each slot in its original order, deriving the first and second packet addresses from the allocation end.

Linked result 44 / 2915 / 552:556.

Private native fixture. pc-functest: PASS (943986 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -8545,5 +8545,7 @@
-    p = *MOJI_PRIM_PTR;
-    *MOJI_PRIM_PTR = p + 0x18;
-    slot->prim[0] = p;
-    *MOJI_PRIM_PTR = p + 0x30;
-    slot->prim[1] = p + 0x18;
+    {
+        u32 end = *MOJI_PRIM_PTR + 0x30;
+        *MOJI_PRIM_PTR = end - 0x18;
+        slot->prim[0] = end - 0x30;
+        *MOJI_PRIM_PTR = end;
+        slot->prim[1] = end - 0x18;
+    }
```

### two-flat-colour-records

Use the six-byte palette entry as its actual pair of three-byte colours. Keep the six MOJI_PB destinations live at their original reads. This isolates the colour-index multiply from the two early allocations and the four gradient cursors.

Linked result 62 / 4675 / 508:556.

Private native fixture. pc-functest: PASS (943986 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -8542,0 +8543,4 @@
+    typedef struct { u8 r, g, b; } RGB3;
+    typedef struct { RGB3 flat[2]; } WindowColour;
+    PS1_LAYOUT(WindowColour, 6);
+    const WindowColour *palette = (const WindowColour *)D_80097F6C;
@@ -8553,3 +8557,3 @@
-    MOJI_PB(slot->prim[0], 4) = D_80097F6C[colour * 6];
-    MOJI_PB(slot->prim[0], 5) = D_80097F6C[colour * 6 + 1];
-    MOJI_PB(slot->prim[0], 6) = D_80097F6C[colour * 6 + 2];
+    MOJI_PB(slot->prim[0], 4) = palette[colour].flat[0].r;
+    MOJI_PB(slot->prim[0], 5) = palette[colour].flat[0].g;
+    MOJI_PB(slot->prim[0], 6) = palette[colour].flat[0].b;
@@ -8559,3 +8563,3 @@
-    MOJI_PB(slot->prim[1], 4) = D_80097F6C[colour * 6 + 3];
-    MOJI_PB(slot->prim[1], 5) = D_80097F6C[colour * 6 + 4];
-    MOJI_PB(slot->prim[1], 6) = D_80097F6C[colour * 6 + 5];
+    MOJI_PB(slot->prim[1], 4) = palette[colour].flat[1].r;
+    MOJI_PB(slot->prim[1], 5) = palette[colour].flat[1].g;
+    MOJI_PB(slot->prim[1], 6) = palette[colour].flat[1].b;
```

## Map_probe_trigger_part

### by-value-byte-snapshot

Pass the complete eight-byte representation across inline reader and writer boundaries by value. Two non-overlapping built-in copies preserve odd addresses and partial overlap. Test scalar replacement of the returned aggregate and the target stack frame.

Linked result 65 / 3023 / 792:696.

Private native fixture. pc-functest: PASS (16237 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1252,0 +1253,11 @@
+typedef struct { u8 bytes[8]; } ProbePointSnapshot;
+static inline ProbePointSnapshot Probe_read_point(const void *source) {
+    ProbePointSnapshot value;
+    __builtin_memcpy(value.bytes, source, sizeof(value.bytes));
+    return value;
+}
+
+static inline void Probe_write_point(void *dest, ProbePointSnapshot value) {
+    __builtin_memcpy(dest, value.bytes, sizeof(value.bytes));
+}
+
@@ -1265,4 +1276,4 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    ProbePointSnapshot point;
+
+    point = Probe_read_point(pos); /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
+    Probe_write_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), point);
```

### byte-representation-half-objects

Split the input into two four-byte character representations in separate full expressions. Write the values through the two consecutive aligned scratchpad words after both reads. Each source access uses memcpy and accepts odd addresses.

Linked result 37 / 1752 / 720:696.

Private native fixture. pc-functest: PASS (16237 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1265,4 +1265,9 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    u32 low;
+    u32 high;
+    __builtin_memcpy(&low, (const unsigned char *)pos, 4);
+    __builtin_memcpy(&high, (const unsigned char *)pos + 4, 4);
+    {
+        u32 *out = MEMMAP_PTR(SCRATCHPAD(0xC0));
+        out[0] = low;
+        out[1] = high;
+    }
@@ -1272,0 +1278 @@
+    do {
@@ -1324,0 +1331 @@
+    } while (0);
```

### full-value-local-return

A single eight-byte register value owns both halves across the read/write boundary. Pair it with the one-statement loop boundary from pass 9 to isolate remaining frame/snapshot costs.

Linked result 37 / 1012 / 728:696.

Private native fixture. pc-functest: PASS (16237 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1265,4 +1265,4 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    typedef union { unsigned long long value; unsigned char bytes[8]; } PointValue;
+    PointValue snapshot;
+    __builtin_memcpy(snapshot.bytes, pos, sizeof snapshot.bytes);
+    __builtin_memcpy(MEMMAP_PTR(SCRATCHPAD(0xC0)), &snapshot.value, sizeof snapshot.value);
@@ -1272,0 +1273 @@
+    do {
@@ -1324,0 +1326 @@
+    } while (0);
```

### overlap-checked-direct-copy

Select a full local snapshot for overlapping addresses and a single byte copy on disjoint inputs. Locate the extra frame and branch cost of a runtime overlap guard. Address aliases still need physical canonicalization before this diagnostic could be eligible.

Linked result 56 / 2982 / 800:696.

Private native fixture. pc-functest: PASS (16237 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1265,4 +1265,10 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    const u8 *src = (const u8 *)pos;
+    u8 *dst = MEMMAP_PTR(SCRATCHPAD(0xC0));
+    if ((PS1_A(pos) - SCRATCHPAD(0xC0) < 8u) ||
+        (SCRATCHPAD(0xC0) - PS1_A(pos) < 8u)) {
+        Bytes8 snapshot;
+        __builtin_memcpy(&snapshot, src, 8);
+        __builtin_memcpy(dst, &snapshot, 8);
+    } else {
+        __builtin_memcpy(dst, src, 8);
+    }
@@ -1272,0 +1279 @@
+    do {
@@ -1324,0 +1332 @@
+    } while (0);
```

### register-byte-value

Allow ordinary register storage for an eight-character value returned by a local GNU statement expression. Use memcpy at both boundaries. A separate object on each side of the expression preserves partial-overlap behavior.

Linked result 53 / 2836 / 792:696.

Private native fixture. pc-functest: PASS (16237 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1265,4 +1265,7 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    register Bytes8 captured = ({
+        Bytes8 input;
+        __builtin_memcpy(&input, pos, sizeof input);
+        input;
+    });
+    Bytes8 output = captured;
+    __builtin_memcpy(MEMMAP_PTR(SCRATCHPAD(0xC0)), &output, sizeof output);
@@ -1272,0 +1276 @@
+    do {
@@ -1324,0 +1329 @@
+    } while (0);
```

### reuse-coordinate-object

Use four signed halfwords of the real six-halfword work array as the first snapshot, before the first use of any of its six elements. Both copies touch exactly eight bytes. This tests whether cc1 allocates a second temporary frame slot for the point.

Linked result 21 / 890 / 728:696.

Private native fixture. pc-functest: PASS (16237 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1265,4 +1265,2 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    __builtin_memcpy(box, pos, 8);
+    __builtin_memcpy(MEMMAP_PTR(SCRATCHPAD(0xC0)), box, 8);
@@ -1272,0 +1271 @@
+    do {
@@ -1324,0 +1324 @@
+    } while (0);
```

## Map_edge_move

### component-delta-pointers

Give the scratch correction destinations and moved X coordinate one local scope per success path. The X tail reloads the delta after the potentially aliasing output store before recording it.

Linked result 33 / 768 / 1136:1136.

Private native fixture. pc-functest: PASS (110113 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2769 +2769 @@
-            pos[0] += edge_delta[0];
+            *pos = (u16)*pos + (u16)edge_delta[0];
@@ -2785 +2785 @@
-        pos[0] += edge_delta[0];
+        *pos = (u16)*pos + (u16)edge_delta[0];
@@ -2788 +2788,5 @@
-        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x10C)) = -(u16)edge_delta[0];
+        {
+            s16 correction = -edge_delta[0];
+            s16 *side = MEMMAP_PTR(SCRATCHPAD(0x10C));
+            *side = correction;
+        }
```

## Map_ground_height

### by-value-byte-snapshot

Pass the complete eight-byte representation across inline reader and writer boundaries by value. Two non-overlapping built-in copies preserve odd addresses and partial overlap. Test scalar replacement of the returned aggregate and the target stack frame.

Linked result 72 / 3903 / 656:572.

Private native fixture. pc-functest: PASS (12262 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -517,0 +518,11 @@
+typedef struct { u8 bytes[8]; } ProbePointSnapshot;
+static inline ProbePointSnapshot Probe_read_point(const void *source) {
+    ProbePointSnapshot value;
+    __builtin_memcpy(value.bytes, source, sizeof(value.bytes));
+    return value;
+}
+
+static inline void Probe_write_point(void *dest, ProbePointSnapshot value) {
+    __builtin_memcpy(dest, value.bytes, sizeof(value.bytes));
+}
+
@@ -534 +545 @@
-    StgPos point;
+    ProbePointSnapshot point;
@@ -540 +551 @@
-    point = *(StgPos *)pos; /* snapshot before the potentially overlapping destination stores */
+    point = Probe_read_point(pos); /* snapshot before the potentially overlapping destination stores */
@@ -542 +553 @@
-    *(StgPos *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    Probe_write_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), point);
```

## Hud_draw_weapon_gauge

### outer-inner-gauge-position

Use one real pair for the signed coordinates consumed by the first and inner sprites; preserve the distinct outer X lifetime and the target position read widths.

Linked result 73 / 2654 / 512:520.

Private native fixture. pc-functest: PASS (101464 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -9117 +9117 @@
-    s32 x, y, h, v, x2;
+    s32 x, y, h, v;
@@ -9136,2 +9136,5 @@
-    x2 = x;
-    Hud_draw_sprite(D_8008D610, x2, y, 0);
+    {
+    struct { s16 x, y; } inner;
+    inner.x = x;
+    inner.y = y;
+    Hud_draw_sprite(D_8008D610, inner.x, inner.y, 0);
@@ -9143 +9146 @@
-    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
+    r = PS1_SRAV((s32)((u32)(t + PS1_SRAV((s32)PS1_SLLV(1u, sh), 16)) << 16), sh);
@@ -9145,3 +9148,3 @@
-        Hud_draw_sprite(D_8008D674, x2, (s16)(y + h), 0);
-    } else {
-        v = (s32)((u32)v << 16) >> sh;
+        Hud_draw_sprite(D_8008D674, inner.x, (s16)(y + h), 0);
+    } else {
+        v = PS1_SRAV((s32)((u32)v << 16), sh);
@@ -9150,4 +9153,5 @@
-            Hud_draw_sprite(D_8008D638, x2, (s16)(top + 1), (u16)(D_8008D640[0] | ((u32)(r - 1) << 8)));
-            Hud_draw_sprite(D_8008D638 + 0x14, x2, (s16)top, 0);
-        }
-        Hud_draw_sprite(D_8008D660, x2, (s16)((y + h) - v), (u16)(D_8008D668[0] | ((u32)v << 8)));
+            Hud_draw_sprite(D_8008D638, inner.x, (s16)(top + 1), (u16)(D_8008D640[0] | ((u32)(r - 1) << 8)));
+            Hud_draw_sprite(D_8008D638 + 0x14, inner.x, (s16)top, 0);
+        }
+        Hud_draw_sprite(D_8008D660, inner.x, (s16)((y + h) - v), (u16)(D_8008D668[0] | ((u32)v << 8)));
+    }
```

### pass9-scoped-inner-x-copy

Historical control from pass 9. Repeat its individual link on this BASE to locate residual differences before trying independent changes.

Linked result 26 / 838 / 516:520.

Private native fixture. pc-functest: PASS (101464 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -9117 +9117 @@
-    s32 x, y, h, v, x2;
+    s32 x, y, h, v;
@@ -9136 +9136,2 @@
-    x2 = x;
+    {
+    const s16 x2 = x;
@@ -9143 +9144 @@
-    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
+    r = PS1_SRAV((s32)((u32)(t + PS1_SRAV((s32)PS1_SLLV(1u, sh), 16)) << 16), sh);
@@ -9147 +9148 @@
-        v = (s32)((u32)v << 16) >> sh;
+        v = PS1_SRAV((s32)((u32)v << 16), sh);
@@ -9153,0 +9155 @@
+    }
```

### saved-baseline-owner

Keep the lower edge of the gauge live from layout selection through all overlay sprite calls. The target keeps more saved registers across these calls at 0x14718. The signed sums of halfword inputs fit s32.

Linked result 67 / 2173 / 480:520.

Private native fixture. pc-functest: PASS (101464 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -9121 +9121 @@
-    s32 top;
+    s32 top, baseline;
@@ -9135,0 +9136 @@
+    baseline = y + h;
@@ -9145 +9146 @@
-        Hud_draw_sprite(D_8008D674, x2, (s16)(y + h), 0);
+        Hud_draw_sprite(D_8008D674, x2, (s16)baseline, 0);
@@ -9149 +9150 @@
-            top = (y + h) - r;
+            top = baseline - r;
@@ -9153,3 +9154,3 @@
-        Hud_draw_sprite(D_8008D660, x2, (s16)((y + h) - v), (u16)(D_8008D668[0] | ((u32)v << 8)));
-    }
-    Hud_draw_sprite(D_8008D624, x, (s16)((y + h) - v), 0);
+        Hud_draw_sprite(D_8008D660, x2, (s16)(baseline - v), (u16)(D_8008D668[0] | ((u32)v << 8)));
+    }
+    Hud_draw_sprite(D_8008D624, x, (s16)(baseline - v), 0);
```

### table-slot-encoded-address

Compute the address of the actual table word in the PS1 address domain before dereferencing it. This preserves signed index displacement modulo 2^32 and keeps the table symbol in the calculation at 0x14798.

Linked result 26 / 838 / 516:520.

Private native fixture. pc-functest: PASS (101464 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -9117 +9117 @@
-    s32 x, y, h, v, x2;
+    s32 x, y, h, v;
@@ -9136 +9136,2 @@
-    x2 = x;
+    {
+    const s16 x2 = x;
@@ -9140 +9141 @@
-    v = PS1_P(s16, Weapon_slot_stat_tables[i])[(s8)p[0x4F5] * 4 + 1];
+    v = PS1_P(s16, *PS1_P(u32, PS1_A(Weapon_slot_stat_tables) + 4u * (u32)i))[(s8)p[0x4F5] * 4 + 1];
@@ -9143 +9144 @@
-    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
+    r = PS1_SRAV((s32)((u32)(t + PS1_SRAV((s32)PS1_SLLV(1u, sh), 16)) << 16), sh);
@@ -9147 +9148 @@
-        v = (s32)((u32)v << 16) >> sh;
+        v = PS1_SRAV((s32)((u32)v << 16), sh);
@@ -9153,0 +9155 @@
+    }
```

### weapon-slot-scaled-row

Give each four-halfword weapon entry its own row type, retaining signed indexing in PS1 address arithmetic. Bind the table selector to the native player index and select the second halfword through that row.

Linked result 26 / 838 / 516:520.

Private native fixture. pc-functest: PASS (101464 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -9117 +9117 @@
-    s32 x, y, h, v, x2;
+    s32 x, y, h, v;
@@ -9118,0 +9119 @@
+    typedef struct { s16 words[4]; } GaugeRow;
@@ -9136 +9137,2 @@
-    x2 = x;
+    {
+    const s16 x2 = x;
@@ -9140 +9142 @@
-    v = PS1_P(s16, Weapon_slot_stat_tables[i])[(s8)p[0x4F5] * 4 + 1];
+    v = PS1_P(GaugeRow, Weapon_slot_stat_tables[i] + (u32)((s8)p[0x4F5] * 8))->words[1];
@@ -9143 +9145 @@
-    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
+    r = PS1_SRAV((s32)((u32)(t + PS1_SRAV((s32)PS1_SLLV(1u, sh), 16)) << 16), sh);
@@ -9147 +9149 @@
-        v = (s32)((u32)v << 16) >> sh;
+        v = PS1_SRAV((s32)((u32)v << 16), sh);
@@ -9153,0 +9156 @@
+    }
```

## Contact_test_object

### object-link-last-argument

Consume the saved third argument as a PS1 address only at the first comparison after the probe; use an unsigned word local scoped to the release test, leaving the shared address value on the active path.

Linked result 12 / 162 / 1568:1568.

Private native fixture. pc-functest: PASS (3277576 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4085 +4085,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4091 +4092 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4096 +4097,2 @@
-        if (*(s8 *)(target_rec + 0x76) == 0 || obj2 != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
+        const u32 owner = obj2;
+        if (*(s8 *)(target_rec + 0x76) == 0 || *(u32 *)(target_rec + 0xC0) != owner) { /* PS1-layout */
@@ -4129 +4131,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4131 +4134,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4148,2 +4152,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4159,2 +4163,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### part-result-argument-owner

Keep the two encoded RAM addresses through both floor probes as well as carry/push. Check the remaining obj/target saves with the measured eight-byte frame and u16 release height.

Linked result 59 / 2073 / 1588:1568.

Private native fixture. pc-functest: PASS (3277576 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4085 +4085,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4091 +4092 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4095 +4096 @@
-    if (Contact_probe_floor(PS1_A(target_rec), PS1_A(object_rec), object_pos, flag, flip) == 0) {
+    if (Contact_probe_floor(target, obj, object_pos, flag, flip) == 0) {
@@ -4129 +4130,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4131 +4133,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4148,2 +4151,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4159,2 +4162,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
@@ -4167 +4173 @@
-    if (Contact_probe_floor(PS1_A(target_rec), PS1_A(object_rec), object_pos, flag, flip) != 0) {
+    if (Contact_probe_floor(target, obj, object_pos, flag, flip) != 0) {
```

### pass9-frame-pad-u16-release-height

Historical control from pass 9. Repeat its individual link on this BASE to locate residual differences before trying independent changes.

Linked result 11 / 152 / 1568:1568.

Private native fixture. pc-functest: PASS (3277576 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4085 +4085,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4091 +4092 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4129 +4130,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4131 +4133,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4148,2 +4151,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4159,2 +4162,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### release-field-volatile-write

Write the released height through a volatile u16 destination on the shared release path, then clear the real hold fields. Test the constant hoist at 0x9b28 without changing the arithmetic or adding a second height read.

Linked result 11 / 152 / 1568:1568.

Private native fixture. pc-functest: PASS (3277576 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4085 +4085,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4091 +4092 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4129 +4130,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4131,3 +4133,4 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
-        }
-        *(u16 *)(target_rec + 0x46) = new_height; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
+        }
+        *(volatile u16 *)(target_rec + 0x46) = new_height; /* PS1-layout */
@@ -4148,2 +4151,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4159,2 +4162,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### release-height-offset-first

Express the downward offset as a conditional low-word bias applied after the shared old height and signed motion, preserving the exact low halfword and separating the load from the release branch.

Linked result 34 / 1637 / 1548:1568.

Private native fixture. pc-functest: PASS (3277576 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4085 +4085,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4091 +4092 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4128,5 +4129,5 @@
-        if (*(s8 *)(target_rec + 0x74) != 0) { /* PS1-layout */
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
-        } else {
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
-        }
+        new_height = *(u16 *)(target_rec + 0x46);
+        if (*(s8 *)(target_rec + 0x74) == 0) {
+            new_height -= 0x200;
+        }
+        new_height += move.vy;
@@ -4148,2 +4149,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4159,2 +4160,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### release-height-store-increment

Keep a single u16 store after both branches, forming one unsigned sum from the stored halfword and motion. The low sixteen bits are identical for negative motion and extreme old height.

Linked result 31 / 552 / 1572:1568.

Private native fixture. pc-functest: PASS (3277576 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4085 +4085,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4091 +4092 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4129 +4130 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = (u32)*(u16 *)(target_rec + 0x46) + (u32)move.vy;
@@ -4131 +4132 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = (u32)*(u16 *)(target_rec + 0x46) + ((u32)move.vy - 0x200u);
@@ -4148,2 +4149,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4159,2 +4160,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### release-return-through-result

Share the actual return result between the release and ordinary completion paths. The return join can own v0 separately from the u16 store at 0x9b28.

Linked result 9 / 282 / 1568:1568.

Private native fixture. pc-functest: PASS (3277576 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4085 +4085,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4091 +4092 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4129 +4130,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4131 +4133,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4136 +4139,2 @@
-        return 0x4000;
+        result = 0x4000;
+        goto finished;
@@ -4148,2 +4152,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4159,2 +4163,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
@@ -4185,0 +4193 @@
+finished:
```

## func_80048EA4

### by-value-byte-snapshot

Pass the complete eight-byte representation across inline reader and writer boundaries by value. Two non-overlapping built-in copies preserve odd addresses and partial overlap. Test scalar replacement of the returned aggregate and the target stack frame.

Linked result 82 / 3373 / 968:872.

Private native fixture. pc-functest: PASS (1434 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -412,0 +413,11 @@
+typedef struct { u8 bytes[8]; } ProbePointSnapshot;
+static inline ProbePointSnapshot Probe_read_point(const void *source) {
+    ProbePointSnapshot value;
+    __builtin_memcpy(value.bytes, source, sizeof(value.bytes));
+    return value;
+}
+
+static inline void Probe_write_point(void *dest, ProbePointSnapshot value) {
+    __builtin_memcpy(dest, value.bytes, sizeof(value.bytes));
+}
+
@@ -424,3 +435,3 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot before either potentially overlapping store */
+    ProbePointSnapshot point;
+
+    point = Probe_read_point(pos); /* snapshot before either potentially overlapping store */
@@ -428 +439 @@
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    Probe_write_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), point);
```

## Moji_run_windows

### paired-slot-counter

Carry the ordinal of the active slot independently through the callback path. Use it for the high-bit mask and the packed byte, preserving the last-slot guard that limits the shift to 24.

Linked result 126 / 6077 / 1908:1980.

Private native fixture. pc-functest: PASS (5066 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4854,0 +4855 @@
+    u32 index;
@@ -4861 +4862 @@
-    for (r = Moji_work; r < Moji_work + 5; r++) {
+    for (r = Moji_work, index = 0; index < 5; index++, r++) {
@@ -4864 +4865 @@
-            D_80098A58 |= 0x8000000 >> (r - Moji_work);
+            D_80098A58 |= 0x8000000 >> index;
@@ -4962,2 +4963,2 @@
-        if (r != &Moji_work[4]) {
-            D_80098B2C |= (u32)(s32)r->b71 << ((r - Moji_work) * 8);
+        if (index != 4) {
+            D_80098B2C |= (u32)(s32)r->b71 << (index * 8);
```

## Moji_cmd_B8_answer_list_build

### mask-before-bit-merge

Read each real scene flag byte at its original PS1 address, select the answer bit within each byte, then combine the selected values using Boolean predicates. Keep the below-base known-bit address defined.

Linked result 75 / 3968 / 936:928.

Private native fixture. pc-functest: PASS (3081 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6390 +6390 @@
-            if (((*PS1_P(u8, known + (i >> 3)) | ~*PS1_P(u8, seen + (i >> 3))) & (0x80 >> (i & 7))) != 0) { /* PS1-layout */
+            if ((*PS1_P(u8, known + (i >> 3)) & (0x80 >> (i & 7))) != 0 || (*PS1_P(u8, seen + (i >> 3)) & (0x80 >> (i & 7))) == 0) { /* PS1-layout */
```

## Contact_push_out

### snapshot-and-box-owner

Give the working origin an ordinary halfword-array copy after conversion. Read all eight scratch bytes at once, before correction clearing, and keep the original frame consumers.

Linked result 63 / 1046 / 1620:1620.

Private native fixture. pc-functest: PASS (314464 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4416 +4416 @@
-    *(Bytes8 *)org = *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
+    __builtin_memcpy(org, MEMMAP_PTR(SCRATCHPAD(0xC0)), sizeof(org));
```

## Model_draw_jointed_pools

### positive-do-offset

Use a positive do-loop count with an independent integer byte offset. The decrement belongs before stage dispatch at 0x8a90, and the back edge can test the post-decrement value directly.

Linked result 18 / 765 / 432:432.

Private native fixture. pc-functest: PASS (4960 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3987 +3987,2 @@
-    s32 i;
+    s32 remaining;
+    u32 offset;
@@ -3994,4 +3995,8 @@
-    for (i = 3; i >= 0; i--) {
-        obj = Pool_class40_records + i * 0x5A4;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    remaining = 4;
+    offset = 4 * 0x5A4;
+    do {
+        offset -= 0x5A4;
+        obj = Pool_class40_records + offset;
+        remaining--;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
@@ -3999,5 +4004,5 @@
-            } else {
-                Model_draw_jointed(obj);
-            }
-        }
-    }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
+        }
+    } while (remaining != 0);
@@ -4006,4 +4011,8 @@
-    for (i = 15; i >= 0; i--) {
-        obj = D_8009F108 + i * 0x3C0;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    remaining = 16;
+    offset = 16 * 0x3C0;
+    do {
+        offset -= 0x3C0;
+        obj = D_8009F108 + offset;
+        remaining--;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
@@ -4011,5 +4020,5 @@
-            } else {
-                Model_draw_jointed(obj);
-            }
-        }
-    }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
+        }
+    } while (remaining != 0);
```

### separate-pool-counts

Use independent trip counts at the second timing boundary, targeting the distinct saved-register lifetimes around the symbolic timer.

Linked result 18 / 765 / 432:432.

Private native fixture. pc-functest: PASS (4960 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3987 +3987,3 @@
-    s32 i;
+    s32 remaining;
+    s32 second_remaining;
+    u32 offset;
@@ -3994,4 +3996,8 @@
-    for (i = 3; i >= 0; i--) {
-        obj = Pool_class40_records + i * 0x5A4;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    remaining = 4;
+    offset = 4 * 0x5A4;
+    do {
+        offset -= 0x5A4;
+        obj = Pool_class40_records + offset;
+        remaining--;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
@@ -3999,5 +4005,5 @@
-            } else {
-                Model_draw_jointed(obj);
-            }
-        }
-    }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
+        }
+    } while (remaining != 0);
@@ -4006,4 +4012,8 @@
-    for (i = 15; i >= 0; i--) {
-        obj = D_8009F108 + i * 0x3C0;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    second_remaining = 16;
+    offset = 16 * 0x3C0;
+    do {
+        offset -= 0x3C0;
+        obj = D_8009F108 + offset;
+        second_remaining--;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
@@ -4011,5 +4021,5 @@
-            } else {
-                Model_draw_jointed(obj);
-            }
-        }
-    }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
+        }
+    } while (second_remaining != 0);
```

### separate-pool-offsets

Use independent four-record and sixteen-record offset owners. Target s0 in the first pass and s2 in the second, with a shared s1 trip count.

Linked result 4 / 520 / 432:432.

Private native fixture. pc-functest: PASS (4960 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3987 +3987,2 @@
-    s32 i;
+    s32 remaining;
+    u32 offset, second_offset;
@@ -3994,4 +3995,8 @@
-    for (i = 3; i >= 0; i--) {
-        obj = Pool_class40_records + i * 0x5A4;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    remaining = 4;
+    offset = 4 * 0x5A4;
+    do {
+        offset -= 0x5A4;
+        obj = Pool_class40_records + offset;
+        remaining--;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
@@ -3999,5 +4004,5 @@
-            } else {
-                Model_draw_jointed(obj);
-            }
-        }
-    }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
+        }
+    } while (remaining != 0);
@@ -4006,4 +4011,8 @@
-    for (i = 15; i >= 0; i--) {
-        obj = D_8009F108 + i * 0x3C0;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    remaining = 16;
+    second_offset = 16 * 0x3C0;
+    do {
+        second_offset -= 0x3C0;
+        obj = D_8009F108 + second_offset;
+        remaining--;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
@@ -4011,5 +4020,5 @@
-            } else {
-                Model_draw_jointed(obj);
-            }
-        }
-    }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
+        }
+    } while (remaining != 0);
```

### stage-first-offset-guard

Use the range-proven 4/16 trip count in a register-only halfword, while decrementing the independent byte offset; test whether cc1 can retain s1 and s0 across each callback.

Linked result 34 / 2205 / 440:432.

Private native fixture. pc-functest: PASS (4960 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3987 +3987,2 @@
-    s32 i;
+    u16 remaining;
+    u32 offset;
@@ -3994,4 +3995,8 @@
-    for (i = 3; i >= 0; i--) {
-        obj = Pool_class40_records + i * 0x5A4;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    remaining = 4;
+    offset = 4 * 0x5A4;
+    do {
+        offset -= 0x5A4;
+        obj = Pool_class40_records + offset;
+        remaining--;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
@@ -3999,5 +4004,5 @@
-            } else {
-                Model_draw_jointed(obj);
-            }
-        }
-    }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
+        }
+    } while (remaining != 0);
@@ -4006,4 +4011,8 @@
-    for (i = 15; i >= 0; i--) {
-        obj = D_8009F108 + i * 0x3C0;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    remaining = 16;
+    offset = 16 * 0x3C0;
+    do {
+        offset -= 0x3C0;
+        obj = D_8009F108 + offset;
+        remaining--;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
@@ -4011,5 +4020,5 @@
-            } else {
-                Model_draw_jointed(obj);
-            }
-        }
-    }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
+        }
+    } while (remaining != 0);
```

### unsigned-do-offset

Give the known positive trip count an unsigned owner and the byte offset an independent size; test the target bnez back edge at 0x8ae4.

Linked result 18 / 765 / 432:432.

Private native fixture. pc-functest: PASS (4960 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3987 +3987,2 @@
-    s32 i;
+    u32 remaining;
+    u32 offset;
@@ -3994,4 +3995,8 @@
-    for (i = 3; i >= 0; i--) {
-        obj = Pool_class40_records + i * 0x5A4;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    remaining = 4;
+    offset = 4 * 0x5A4;
+    do {
+        offset -= 0x5A4;
+        obj = Pool_class40_records + offset;
+        remaining--;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
@@ -3999,5 +4004,5 @@
-            } else {
-                Model_draw_jointed(obj);
-            }
-        }
-    }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
+        }
+    } while (remaining != 0);
@@ -4006,4 +4011,8 @@
-    for (i = 15; i >= 0; i--) {
-        obj = D_8009F108 + i * 0x3C0;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    remaining = 16;
+    offset = 16 * 0x3C0;
+    do {
+        offset -= 0x3C0;
+        obj = D_8009F108 + offset;
+        remaining--;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
@@ -4011,5 +4020,5 @@
-            } else {
-                Model_draw_jointed(obj);
-            }
-        }
-    }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
+        }
+    } while (remaining != 0);
```

## func_80049C54

### by-value-byte-snapshot

Pass the complete eight-byte representation across inline reader and writer boundaries by value. Two non-overlapping built-in copies preserve odd addresses and partial overlap. Test scalar replacement of the returned aggregate and the target stack frame.

Linked result 118 / 6235 / 1236:1036.

Private native fixture. pc-functest: PASS (4642 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -850,0 +851,11 @@
+typedef struct { u8 bytes[8]; } ProbePointSnapshot;
+static inline ProbePointSnapshot Probe_read_point(const void *source) {
+    ProbePointSnapshot value;
+    __builtin_memcpy(value.bytes, source, sizeof(value.bytes));
+    return value;
+}
+
+static inline void Probe_write_point(void *dest, ProbePointSnapshot value) {
+    __builtin_memcpy(dest, value.bytes, sizeof(value.bytes));
+}
+
@@ -855 +866 @@
-    Bytes8 point;
+    ProbePointSnapshot point;
@@ -859,4 +870,4 @@
-    point = *(Bytes8 *)pos;
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
-    point = *(Bytes8 *)pos2;
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC8)) = point;
+    point = Probe_read_point(pos);
+    Probe_write_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), point);
+    point = Probe_read_point(pos2);
+    Probe_write_point(MEMMAP_PTR(SCRATCHPAD(0xC8)), point);
```

## Map_clip_diamond

### halfword-array-bounds-copy

Use a correctly aligned four-halfword local and a fixed eight-byte memcpy before the first relative-coordinate store. Exercise the four incoming halfword lifetimes and their truncations together without dereferencing a different aggregate type.

Linked result 81 / 5585 / 460:448.

Private native fixture. pc-functest: PASS (315931 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2555,4 +2555,8 @@
-    x0 = bounds->x0;
-    x1 = bounds->x1;
-    y0 = bounds->y0;
-    y1 = bounds->y1;
+    {
+        s16 initial[4];
+        __builtin_memcpy(initial, box, sizeof(initial));
+        x0 = initial[0];
+        x1 = initial[1];
+        y0 = initial[2];
+        y1 = initial[3];
+    }
```

## Hud_step

### inline-positive-halfword-tick

Use one helper specialized at the two actual HUD countdown members. It takes their addresses separately, reads the signed halfword once and publishes only a positive countdown. Inspect independent absolute load/store expressions.

Linked result 176 / 2633 / 1124:1128.

Private native fixture. pc-functest: PASS (6237 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -8789,0 +8790,6 @@
+static inline void Hud_tick_positive_count(s16 *count) {
+    s32 remaining = *count;
+    if (remaining > 0)
+        *count = remaining - 1;
+}
+
@@ -8795,6 +8801,2 @@
-    if (Hud_work[0].rec[0].count0 > 0) {
-        Hud_work[0].rec[0].count0 -= 1;
-    }
-    if (Hud_work[0].rec[0].count1 > 0) {
-        Hud_work[0].rec[0].count1 -= 1;
-    }
+    Hud_tick_positive_count(&Hud_work[0].rec[0].count0);
+    Hud_tick_positive_count(&Hud_work[0].rec[0].count1);
```

## Map_probe_ceiling

### by-value-byte-snapshot

Pass the complete eight-byte representation across inline reader and writer boundaries by value. Two non-overlapping built-in copies preserve odd addresses and partial overlap. Test scalar replacement of the returned aggregate and the target stack frame.

Linked result 120 / 5553 / 832:764.

Private native fixture. pc-functest: PASS (4566 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -606,0 +607,11 @@
+typedef struct { u8 bytes[8]; } ProbePointSnapshot;
+static inline ProbePointSnapshot Probe_read_point(const void *source) {
+    ProbePointSnapshot value;
+    __builtin_memcpy(value.bytes, source, sizeof(value.bytes));
+    return value;
+}
+
+static inline void Probe_write_point(void *dest, ProbePointSnapshot value) {
+    __builtin_memcpy(dest, value.bytes, sizeof(value.bytes));
+}
+
@@ -620,4 +631,4 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot first: the caller may pass scratchpad 0xBC, which overlaps 0xC0 by four bytes */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    ProbePointSnapshot point;
+
+    point = Probe_read_point(pos); /* snapshot first: the caller may pass scratchpad 0xBC, which overlaps 0xC0 by four bytes */
+    Probe_write_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), point);
```

## Scene_draw_step

### countdown-with-typed-effect-stride

Represent the witnessed 0x10C-byte slot stride explicitly and count down the 32 slots independently. The callback receives the same active record fields and the projection reads the same eight bytes.

Linked result 103 / 4616 / 808:852.

Private native fixture. pc-functest: PASS (1396 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1433,0 +1434,2 @@
+    typedef struct { u8 bytes[0x10C]; } EffectSlot;
+    EffectSlot *entry;
@@ -1461,2 +1463,3 @@
-    p = Pool_class60_records;
-    for (i = 0; i < 0x20; i++, p += 0x10C) { /* PS1-layout */
+    entry = (EffectSlot *)Pool_class60_records;
+    for (i = 0x20; i != 0; --i, ++entry) { /* PS1-layout */
+        p = entry->bytes;
```

## Map_draw_tiles

### clipped-scale-table-owner

Read the scale once for its test and index while preserving both table-selection branches.

Linked result 122 / 2247 / 1684:1700.

Private native fixture. pc-functest: PASS (2108 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -343,4 +343,6 @@
-    if ((SP_U8(0x78) & 4) && SP_U8(0x74) < 3) {
-        k = D_80097C84[SP_U8(0x74)];
-    } else {
-        k = D_80097C78[SP_U8(0x74)];
+    {
+        u32 scale = SP_U8(0x74);
+        if ((SP_U8(0x78) & 4) && scale < 3)
+            k = D_80097C84[scale];
+        else
+            k = D_80097C78[scale];
```

## Player_draw_prepare

### project-initialized-short-vector

Use a complete initialized SVECTOR for the sole stack GTE vector, storing the three signed coordinates to their real components before the load. Preserve its defined fourth halfword.

Linked result 112 / 4875 / 860:932.

Private native fixture. pc-functest: PASS (4560 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3703 +3703 @@
-    u16 v[4];
+    SVECTOR v;
@@ -3708,4 +3708,4 @@
-    v[0] = *(u16 *)(pl + 0x3A8);
-    v[1] = *(u16 *)(pl + 0x3AA);
-    v[2] = *(u16 *)(pl + 0x3AC);
-    v[3] = 0;
+    v.vx = *(u16 *)(pl + 0x3A8);
+    v.vy = *(u16 *)(pl + 0x3AA);
+    v.vz = *(u16 *)(pl + 0x3AC);
+    v.pad = 0;
@@ -3715 +3715 @@
-    gte_ldv0(v);
+    gte_ldv0(&v);
```

## Map_wall_probe

### by-value-byte-snapshot

Pass the complete eight-byte representation across inline reader and writer boundaries by value. Two non-overlapping built-in copies preserve odd addresses and partial overlap. Test scalar replacement of the returned aggregate and the target stack frame.

Linked result 136 / 4224 / 1216:1112.

Private native fixture. pc-functest: PASS (16737 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -727,0 +728,11 @@
+typedef struct { u8 bytes[8]; } ProbePointSnapshot;
+static inline ProbePointSnapshot Probe_read_point(const void *source) {
+    ProbePointSnapshot value;
+    __builtin_memcpy(value.bytes, source, sizeof(value.bytes));
+    return value;
+}
+
+static inline void Probe_write_point(void *dest, ProbePointSnapshot value) {
+    __builtin_memcpy(dest, value.bytes, sizeof(value.bytes));
+}
+
@@ -733,4 +744,4 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot first: the test passes scratchpad 0xBC, which overlaps 0xC0 by four bytes */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    ProbePointSnapshot point;
+
+    point = Probe_read_point(pos); /* snapshot first: the test passes scratchpad 0xBC, which overlaps 0xC0 by four bytes */
+    Probe_write_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), point);
```

## Map_collide_move

### consume-cell-index-at-read

Rejected diagnostic. Moving the decrement into the lookup left another decrement in the loop. The corrected single-consumption-reverse-index form is measured separately.

Linked result 125 / 2785 / 1820:1820.

Private native fixture. The candidate entered its fixture and stopped with SIGSEGV in the cell walk.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1579 +1579 @@
-        k = n - 1;
+        k = n;
@@ -1583 +1583 @@
-                s16 *cell_slot = &((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[k];
+                s16 *cell_slot = &((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[--k];
```

### single-consumption-reverse-index

Retain n at retry, consume k just before loading the slot and branch on remaining k without a second decrement. Corrects the double-decrement diagnostic.

Linked result 129 / 3450 / 1812:1820.

Private native fixture. pc-functest: PASS (21584 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1579 +1579 @@
-        k = n - 1;
+        k = n;
@@ -1583 +1583 @@
-                s16 *cell_slot = &((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[k];
+                s16 *cell_slot = &((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[--k];
@@ -1680 +1680 @@
-        if (k-- != 0) {
+        if (k != 0) {
```

## Model_draw_block_bounded

### projection-output-cursors

Use walking pointers for the independent screen and halfword depth streams of the projection pass. Retain the absolute starting pointers for the later indexed face pass, targeting the saved mask/base lifetimes at function entry.

Linked result 136 / 6558 / 1088:1088.

Private native fixture. pc-functest: PASS (9254 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3882,0 +3883,2 @@
+    u32 *xy_out = screen_xy;
+    u16 *z_out = depths;
@@ -3894,3 +3896,3 @@
-        gte_swc2(12, &screen_xy[i], 0);
-        gte_swc2(13, &screen_xy[i], 4);
-        gte_swc2(14, &screen_xy[i], 8);
+        gte_swc2(12, xy_out, 0);
+        gte_swc2(13, xy_out, 4);
+        gte_swc2(14, xy_out, 8);
@@ -3900,3 +3902,3 @@
-        depths[i] = group_depth[0];
-        depths[i + 1] = group_depth[1];
-        depths[i + 2] = group_depth[2];
+        z_out[0] = group_depth[0];
+        z_out[1] = group_depth[1];
+        z_out[2] = group_depth[2];
@@ -3903,0 +3906,2 @@
+        xy_out += 3;
+        z_out += 3;
```

## Mesh_draw_textured

### declared-face-list-header

Give both primitive loops one layout-checked 20-byte header. Counts and PS1 list addresses use their declared widths, including the second list after the triangle loop. Examine header reloads and the resulting vertex-table register assignment.

Linked result 138 / 3819 / 1128:1152.

Private native fixture. pc-functest: PASS (9164 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4593,4 +4593,10 @@
-    u32 n = mesh[0]; /* PS1-layout */
-    u16 *uv = PS1_P(u16, *(u32 *)(mesh + 4)); /* PS1-layout */
-    u32 w = *(u32 *)(mesh + 0xC); /* PS1-layout */
-    u8 *vtab = PS1_P(u8, *(u32 *)(mesh + 0x10)); /* PS1-layout */
+    typedef struct {
+        u8 triangles, quads, reserved[2];
+        u32 triangle_list, quad_list, attributes, vertices;
+    } FaceLists;
+    PS1_LAYOUT(FaceLists, 20);
+    const FaceLists *head = (const FaceLists *)mesh;
+    u32 n = head->triangles; /* PS1-layout */
+    u16 *uv = PS1_P(u16, head->triangle_list); /* PS1-layout */
+    u32 w = head->attributes; /* PS1-layout */
+    u8 *vtab = PS1_P(u8, head->vertices); /* PS1-layout */
@@ -4652,2 +4658,2 @@
-    n = mesh[1]; /* PS1-layout */
-    uv = PS1_P(u16, *(u32 *)(mesh + 8)); /* PS1-layout */
+    n = head->quads; /* PS1-layout */
+    uv = PS1_P(u16, head->quad_list); /* PS1-layout */
```

## Map_clip_octagon

### halfword-array-bounds-copy

Use a correctly aligned four-halfword local and a fixed eight-byte memcpy before the first relative-coordinate store. Exercise the four incoming halfword lifetimes and their truncations together without dereferencing a different aggregate type.

Linked result 149 / 7545 / 740:764.

Private native fixture. pc-functest: PASS (323876 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2623,4 +2623,8 @@
-    x0 = bounds->x0;
-    x1 = bounds->x1;
-    y0 = bounds->y0;
-    y1 = bounds->y1;
+    {
+        s16 initial[4];
+        __builtin_memcpy(initial, box, sizeof(initial));
+        x0 = initial[0];
+        x1 = initial[1];
+        y0 = initial[2];
+        y1 = initial[3];
+    }
```

## Effect_draw_radial_mesh

### direction-pair-snapshot

Carry the preceding signed unit direction in an explicit XY pair and copy it by value per emitted quad, before loading the next direction from the two real strided tables.

Linked result 196 / 14351 / 1056:936.

Private native fixture. pc-functest: PASS (8685 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3303 +3303 @@
-    s32 dir_x = 4096, dir_y = 0;
+    struct Direction { s32 x, y; } direction = {4096, 0};
@@ -3309 +3309 @@
-            s32 old_x = dir_x, old_y = dir_y;
+            struct Direction previous = direction;
@@ -3317,2 +3317,2 @@
-            dir_x = ((s16 (*)[4])D_800BAEB8)[j][0];
-            dir_y = ((s16 (*)[4])D_800BBD00)[j][0];
+            direction.x = ((s16 (*)[4])D_800BAEB8)[j][0];
+            direction.y = ((s16 (*)[4])D_800BBD00)[j][0];
@@ -3320,8 +3320,8 @@
-            *(u16 *)(packet + 8) = (u32)((s32)((u32)old_x * previous_radius) >> 12) + (u32)x;
-            *(u16 *)(packet + 10) = (u32)((s32)((u32)old_y * previous_radius) >> 12) + (u32)y;
-            *(u16 *)(packet + 24) = (u32)((s32)((u32)old_x * radius) >> 12) + (u32)x;
-            *(u16 *)(packet + 26) = (u32)((s32)((u32)old_y * radius) >> 12) + (u32)y;
-            *(u16 *)(packet + 16) = (u32)((s32)((u32)dir_x * previous_radius) >> 12) + (u32)x;
-            *(u16 *)(packet + 18) = (u32)((s32)((u32)dir_y * previous_radius) >> 12) + (u32)y;
-            *(u16 *)(packet + 32) = (u32)((s32)((u32)dir_x * radius) >> 12) + (u32)x;
-            *(u16 *)(packet + 34) = (u32)((s32)((u32)dir_y * radius) >> 12) + (u32)y;
+            *(u16 *)(packet + 8) = (u32)((s32)((u32)previous.x * previous_radius) >> 12) + (u32)x;
+            *(u16 *)(packet + 10) = (u32)((s32)((u32)previous.y * previous_radius) >> 12) + (u32)y;
+            *(u16 *)(packet + 24) = (u32)((s32)((u32)previous.x * radius) >> 12) + (u32)x;
+            *(u16 *)(packet + 26) = (u32)((s32)((u32)previous.y * radius) >> 12) + (u32)y;
+            *(u16 *)(packet + 16) = (u32)((s32)((u32)direction.x * previous_radius) >> 12) + (u32)x;
+            *(u16 *)(packet + 18) = (u32)((s32)((u32)direction.y * previous_radius) >> 12) + (u32)y;
+            *(u16 *)(packet + 32) = (u32)((s32)((u32)direction.x * radius) >> 12) + (u32)x;
+            *(u16 *)(packet + 34) = (u32)((s32)((u32)direction.y * radius) >> 12) + (u32)y;
@@ -3335 +3335 @@
-            uv = (u32)((s32)((u32)old_x * previous_linear) >> 12) + (u32)x - offset;
+            uv = (u32)((s32)((u32)previous.x * previous_linear) >> 12) + (u32)x - offset;
@@ -3338 +3338 @@
-            uv = (u32)((s32)((u32)old_y * previous_linear) >> 12) + (u32)y;
+            uv = (u32)((s32)((u32)previous.y * previous_linear) >> 12) + (u32)y;
@@ -3341 +3341 @@
-            uv = (u32)((s32)((u32)dir_x * previous_linear) >> 12) + (u32)x - offset;
+            uv = (u32)((s32)((u32)direction.x * previous_linear) >> 12) + (u32)x - offset;
@@ -3344 +3344 @@
-            uv = (u32)((s32)((u32)dir_y * previous_linear) >> 12) + (u32)y;
+            uv = (u32)((s32)((u32)direction.y * previous_linear) >> 12) + (u32)y;
@@ -3347 +3347 @@
-            uv = (u32)((s32)((u32)old_x * linear) >> 12) + (u32)x - offset;
+            uv = (u32)((s32)((u32)previous.x * linear) >> 12) + (u32)x - offset;
@@ -3350 +3350 @@
-            uv = (u32)((s32)((u32)old_y * linear) >> 12) + (u32)y;
+            uv = (u32)((s32)((u32)previous.y * linear) >> 12) + (u32)y;
@@ -3353 +3353 @@
-            uv = (u32)((s32)((u32)dir_x * linear) >> 12) + (u32)x - offset;
+            uv = (u32)((s32)((u32)direction.x * linear) >> 12) + (u32)x - offset;
@@ -3356 +3356 @@
-            uv = (u32)((s32)((u32)dir_y * linear) >> 12) + (u32)y;
+            uv = (u32)((s32)((u32)direction.y * linear) >> 12) + (u32)y;
```

## Model_draw_jointed_block

### projection-output-cursors

Use walking pointers for the independent screen and halfword depth streams of the projection pass. Retain the absolute starting pointers for the later indexed face pass, targeting the saved mask/base lifetimes at function entry.

Linked result 151 / 4742 / 1064:1072.

Private native fixture. pc-functest: PASS (9145 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4131,0 +4132,2 @@
+    u32 *xy_out = sxy;
+    u16 *z_out = sz;
@@ -4143,3 +4145,3 @@
-        gte_swc2(12, &sxy[i], 0);
-        gte_swc2(13, &sxy[i], 4);
-        gte_swc2(14, &sxy[i], 8);
+        gte_swc2(12, xy_out, 0);
+        gte_swc2(13, xy_out, 4);
+        gte_swc2(14, xy_out, 8);
@@ -4149,3 +4151,3 @@
-        sz[i] = z[0];
-        sz[i + 1] = z[1];
-        sz[i + 2] = z[2];
+        z_out[0] = z[0];
+        z_out[1] = z[1];
+        z_out[2] = z[2];
@@ -4152,0 +4155,2 @@
+        xy_out += 3;
+        z_out += 3;
```

## Mesh_draw_colour_attributes

### declared-face-list-header

Give both primitive loops one layout-checked 20-byte header. Counts and PS1 list addresses use their declared widths, including the second list after the triangle loop. Examine header reloads and the resulting vertex-table register assignment.

Linked result 152 / 3391 / 996:996.

Private native fixture. pc-functest: PASS (4962 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4791 +4791,6 @@
-    u8 *head = PS1_P(u8, list);
+    typedef struct {
+        u8 triangles, quads, reserved[2];
+        u32 triangle_list, quad_list, attributes, vertices;
+    } FaceLists;
+    PS1_LAYOUT(FaceLists, 20);
+    const FaceLists *head = PS1_P(FaceLists, list);
@@ -4802,2 +4807,2 @@
-    n = head[0];
-    rec = PS1_P(u8, *(u32 *)(head + 4));
+    n = head->triangles;
+    rec = PS1_P(u8, head->triangle_list);
@@ -4805 +4810 @@
-    table = PS1_P(u8, *(u32 *)(head + 0x10));
+    table = PS1_P(u8, head->vertices);
@@ -4853,2 +4858,2 @@
-        n = head[1];
-        rec = PS1_P(u8, *(u32 *)(head + 8));
+        n = head->quads;
+        rec = PS1_P(u8, head->quad_list);
```

## Moji_cmd_E9_number_entry

### byte-offset-digit-cell

Use two positive scaled terms in the encoded PS1 address domain for each three-byte digit stride. This replaces a signed difference multiplied by three inside the digit search.

Linked result 253 / 11358 / 1916:1828.

Private native fixture. pc-functest: PASS (6051 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7851 +7851 @@
-#define DIGIT_CELL(k) PS1_P(u8, slot->w6C - ((s8)slot->b72 - (k)) * 3)
+#define DIGIT_CELL(k) PS1_P(u8, (slot->w6C + (u32)((k) * 3)) - (u32)((s8)slot->b72 * 3))
```

## Model_draw_entry_mode1

### origin-halfword-span-and-wrapping-vertex-add

Use a contiguous XYZ halfword origin and explicitly retain the low word when adding or subtracting scaled vertex components. This tests whether the compiler can share the real origin address through unpacking without a fabricated matrix or field alias.

Linked result 160 / 5380 / 2076:2072.

Private native fixture. pc-functest: PASS (35 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2184,0 +2185 @@
+    const s16 *cell_origin = SPAD(0x140);
@@ -2206,3 +2207,3 @@
-    ox = SHL(*(s16 *)SPAD(0x140), scale);
-    oy = SHL(*(s16 *)SPAD(0x142), scale);
-    oz = SHL(*(s16 *)SPAD(0x144), scale);
+    ox = SHL(cell_origin[0], scale);
+    oy = SHL(cell_origin[1], scale);
+    oz = SHL(cell_origin[2], scale);
@@ -2216,4 +2217,4 @@
-        wk->v[0][0] = SHL(SB(z1, 0), sh) + ox;
-        wk->v[0][1] = oy - SHL(UB(z1, 1), sh);
-        wk->v[0][2] = SHL(SB(z1, 2), sh) + oz;
-        wk->v[1][0] = SHL(SB(z1, 3), sh) + ox;
+        wk->v[0][0] = (u32)SHL(SB(z1, 0), sh) + (u32)ox;
+        wk->v[0][1] = (u32)oy - (u32)SHL(UB(z1, 1), sh);
+        wk->v[0][2] = (u32)SHL(SB(z1, 2), sh) + (u32)oz;
+        wk->v[1][0] = (u32)SHL(SB(z1, 3), sh) + (u32)ox;
@@ -2221,4 +2222,4 @@
-        wk->v[1][1] = oy - SHL((u8)z1, sh);
-        wk->v[1][2] = SHL(SB(z1, 1), sh) + oz;
-        wk->v[2][0] = SHL(SB(z1, 2), sh) + ox;
-        wk->v[2][1] = oy - SHL(UB(z1, 3), sh);
+        wk->v[1][1] = (u32)oy - (u32)SHL((u8)z1, sh);
+        wk->v[1][2] = (u32)SHL(SB(z1, 1), sh) + (u32)oz;
+        wk->v[2][0] = (u32)SHL(SB(z1, 2), sh) + (u32)ox;
+        wk->v[2][1] = (u32)oy - (u32)SHL(UB(z1, 3), sh);
@@ -2226 +2227 @@
-        wk->v[2][2] = SHL(SB(z1, 0), sh) + oz;
+        wk->v[2][2] = (u32)SHL(SB(z1, 0), sh) + (u32)oz;
@@ -2235,3 +2236,3 @@
-        wk->v[3][0] = SHL(SB(z1, 1), sh) + ox;
-        wk->v[3][1] = oy - SHL(UB(z1, 2), sh);
-        wk->v[3][2] = SHL(SB(z1, 3), sh) + oz;
+        wk->v[3][0] = (u32)SHL(SB(z1, 1), sh) + (u32)ox;
+        wk->v[3][1] = (u32)oy - (u32)SHL(UB(z1, 2), sh);
+        wk->v[3][2] = (u32)SHL(SB(z1, 3), sh) + (u32)oz;
```

## Model_draw_entry_mode2

### origin-halfword-span-and-wrapping-vertex-add

Use a contiguous XYZ halfword origin and explicitly retain the low word when adding or subtracting scaled vertex components. This tests whether the compiler can share the real origin address through unpacking without a fabricated matrix or field alias.

Linked result 161 / 5335 / 2428:2412.

Private native fixture. pc-functest: PASS (53 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2521,0 +2522 @@
+    const s16 *cell_origin = SPAD(0x140);
@@ -2543,3 +2544,3 @@
-    ox = SHL(*(s16 *)SPAD(0x140), scale);
-    oy = SHL(*(s16 *)SPAD(0x142), scale);
-    oz = SHL(*(s16 *)SPAD(0x144), scale);
+    ox = SHL(cell_origin[0], scale);
+    oy = SHL(cell_origin[1], scale);
+    oz = SHL(cell_origin[2], scale);
@@ -2553,4 +2554,4 @@
-        wk->v[0][0] = SHL(SB(z1, 0), sh & 31) + ox;
-        wk->v[0][1] = oy - SHL(UB(z1, 1), sh & 31);
-        wk->v[0][2] = SHL(SB(z1, 2), sh & 31) + oz;
-        wk->v[1][0] = SHL(SB(z1, 3), sh & 31) + ox;
+        wk->v[0][0] = (u32)SHL(SB(z1, 0), sh & 31) + (u32)ox;
+        wk->v[0][1] = (u32)oy - (u32)SHL(UB(z1, 1), sh & 31);
+        wk->v[0][2] = (u32)SHL(SB(z1, 2), sh & 31) + (u32)oz;
+        wk->v[1][0] = (u32)SHL(SB(z1, 3), sh & 31) + (u32)ox;
@@ -2558,4 +2559,4 @@
-        wk->v[1][1] = oy - SHL((u8)z1, sh & 31);
-        wk->v[1][2] = SHL(SB(z1, 1), sh & 31) + oz;
-        wk->v[2][0] = SHL(SB(z1, 2), sh & 31) + ox;
-        wk->v[2][1] = oy - SHL(UB(z1, 3), sh & 31);
+        wk->v[1][1] = (u32)oy - (u32)SHL((u8)z1, sh & 31);
+        wk->v[1][2] = (u32)SHL(SB(z1, 1), sh & 31) + (u32)oz;
+        wk->v[2][0] = (u32)SHL(SB(z1, 2), sh & 31) + (u32)ox;
+        wk->v[2][1] = (u32)oy - (u32)SHL(UB(z1, 3), sh & 31);
@@ -2563 +2564 @@
-        wk->v[2][2] = SHL(SB(z1, 0), sh & 31) + oz;
+        wk->v[2][2] = (u32)SHL(SB(z1, 0), sh & 31) + (u32)oz;
@@ -2572,3 +2573,3 @@
-        wk->v[3][0] = SHL(SB(z1, 1), sh & 31) + ox;
-        wk->v[3][1] = oy - SHL(UB(z1, 2), sh & 31);
-        wk->v[3][2] = SHL(SB(z1, 3), sh & 31) + oz;
+        wk->v[3][0] = (u32)SHL(SB(z1, 1), sh & 31) + (u32)ox;
+        wk->v[3][1] = (u32)oy - (u32)SHL(UB(z1, 2), sh & 31);
+        wk->v[3][2] = (u32)SHL(SB(z1, 3), sh & 31) + (u32)oz;
```

## Backdrop_draw_layers

### modular-camera-travel

Form both deltas and their sum of squares in unsigned low-word arithmetic before passing the signed result to SquareRoot0. Inspect multiplicand order and allocation through the trigonometric calls.

Linked result 165 / 4225 / 1316:1320.

Private native fixture. pc-functest: PASS (2416 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1235,3 +1235,3 @@
-    dx = Camera_position_block[0] - Camera_position_snapshot[0];
-    dz = Camera_position_block[2] - Camera_position_snapshot[2];
-    sq = dx * dx + dz * dz;
+    dx = (u32)Camera_position_block[0] - Camera_position_snapshot[0];
+    dz = (u32)Camera_position_block[2] - Camera_position_snapshot[2];
+    sq = (u32)dx * dx + (u32)dz * dz;
```

## Model_draw_entry_mode0

### origin-halfword-span-and-wrapping-vertex-add

Use a contiguous XYZ halfword origin and explicitly retain the low word when adding or subtracting scaled vertex components. This tests whether the compiler can share the real origin address through unpacking without a fabricated matrix or field alias.

Linked result 183 / 5231 / 1992:1988.

Private native fixture. pc-functest: PASS (28707 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1661,0 +1662 @@
+    const s16 *cell_origin = SPAD(0x140);
@@ -1683,3 +1684,3 @@
-    ox = SHL(*(s16 *)SPAD(0x140), scale);
-    oy = SHL(*(s16 *)SPAD(0x142), scale);
-    oz = SHL(*(s16 *)SPAD(0x144), scale);
+    ox = SHL(cell_origin[0], scale);
+    oy = SHL(cell_origin[1], scale);
+    oz = SHL(cell_origin[2], scale);
@@ -1693,4 +1694,4 @@
-        wk->v[0][0] = SHL(SB(z1, 0), sh) + ox;
-        wk->v[0][1] = oy - SHL(UB(z1, 1), sh);
-        wk->v[0][2] = SHL(SB(z1, 2), sh) + oz;
-        wk->v[1][0] = SHL(SB(z1, 3), sh) + ox;
+        wk->v[0][0] = (u32)SHL(SB(z1, 0), sh) + (u32)ox;
+        wk->v[0][1] = (u32)oy - (u32)SHL(UB(z1, 1), sh);
+        wk->v[0][2] = (u32)SHL(SB(z1, 2), sh) + (u32)oz;
+        wk->v[1][0] = (u32)SHL(SB(z1, 3), sh) + (u32)ox;
@@ -1698,4 +1699,4 @@
-        wk->v[1][1] = oy - SHL((u8)z1, sh);
-        wk->v[1][2] = SHL(SB(z1, 1), sh) + oz;
-        wk->v[2][0] = SHL(SB(z1, 2), sh) + ox;
-        wk->v[2][1] = oy - SHL(UB(z1, 3), sh);
+        wk->v[1][1] = (u32)oy - (u32)SHL((u8)z1, sh);
+        wk->v[1][2] = (u32)SHL(SB(z1, 1), sh) + (u32)oz;
+        wk->v[2][0] = (u32)SHL(SB(z1, 2), sh) + (u32)ox;
+        wk->v[2][1] = (u32)oy - (u32)SHL(UB(z1, 3), sh);
@@ -1703 +1704 @@
-        wk->v[2][2] = SHL(SB(z1, 0), sh) + oz;
+        wk->v[2][2] = (u32)SHL(SB(z1, 0), sh) + (u32)oz;
@@ -1712,3 +1713,3 @@
-        wk->v[3][0] = SHL(SB(z1, 1), sh) + ox;
-        wk->v[3][1] = oy - SHL(UB(z1, 2), sh);
-        wk->v[3][2] = SHL(SB(z1, 3), sh) + oz;
+        wk->v[3][0] = (u32)SHL(SB(z1, 1), sh) + (u32)ox;
+        wk->v[3][1] = (u32)oy - (u32)SHL(UB(z1, 2), sh);
+        wk->v[3][2] = (u32)SHL(SB(z1, 3), sh) + (u32)oz;
```

## Model_draw_entry_mode3

### origin-halfword-span-and-wrapping-vertex-add

Use a contiguous XYZ halfword origin and explicitly retain the low word when adding or subtracting scaled vertex components. This tests whether the compiler can share the real origin address through unpacking without a fabricated matrix or field alias.

Linked result 198 / 7082 / 2000:1988.

Private native fixture. pc-functest: PASS (28707 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3077,0 +3078 @@
+    const s16 *cell_origin = SPAD(0x140);
@@ -3099,3 +3100,3 @@
-    origin_x = SHL(*(s16 *)SPAD(0x140), cell_shift);
-    origin_y = SHL(*(s16 *)SPAD(0x142), cell_shift);
-    origin_z = SHL(*(s16 *)SPAD(0x144), cell_shift);
+    origin_x = SHL(cell_origin[0], cell_shift);
+    origin_y = SHL(cell_origin[1], cell_shift);
+    origin_z = SHL(cell_origin[2], cell_shift);
@@ -3109,4 +3110,4 @@
-        work->v[0][0] = SHL(SB(corner_or_sz1, 0), vertex_shift) + origin_x;
-        work->v[0][1] = origin_y - SHL(UB(corner_or_sz1, 1), vertex_shift);
-        work->v[0][2] = SHL(SB(corner_or_sz1, 2), vertex_shift) + origin_z;
-        work->v[1][0] = SHL(SB(corner_or_sz1, 3), vertex_shift) + origin_x;
+        work->v[0][0] = (u32)SHL(SB(corner_or_sz1, 0), vertex_shift) + (u32)origin_x;
+        work->v[0][1] = (u32)origin_y - (u32)SHL(UB(corner_or_sz1, 1), vertex_shift);
+        work->v[0][2] = (u32)SHL(SB(corner_or_sz1, 2), vertex_shift) + (u32)origin_z;
+        work->v[1][0] = (u32)SHL(SB(corner_or_sz1, 3), vertex_shift) + (u32)origin_x;
@@ -3114,4 +3115,4 @@
-        work->v[1][1] = origin_y - SHL((u8)corner_or_sz1, vertex_shift);
-        work->v[1][2] = SHL(SB(corner_or_sz1, 1), vertex_shift) + origin_z;
-        work->v[2][0] = SHL(SB(corner_or_sz1, 2), vertex_shift) + origin_x;
-        work->v[2][1] = origin_y - SHL(UB(corner_or_sz1, 3), vertex_shift);
+        work->v[1][1] = (u32)origin_y - (u32)SHL((u8)corner_or_sz1, vertex_shift);
+        work->v[1][2] = (u32)SHL(SB(corner_or_sz1, 1), vertex_shift) + (u32)origin_z;
+        work->v[2][0] = (u32)SHL(SB(corner_or_sz1, 2), vertex_shift) + (u32)origin_x;
+        work->v[2][1] = (u32)origin_y - (u32)SHL(UB(corner_or_sz1, 3), vertex_shift);
@@ -3119 +3120 @@
-        work->v[2][2] = SHL(SB(corner_or_sz1, 0), vertex_shift) + origin_z;
+        work->v[2][2] = (u32)SHL(SB(corner_or_sz1, 0), vertex_shift) + (u32)origin_z;
@@ -3128,3 +3129,3 @@
-        work->v[3][0] = SHL(SB(corner_or_sz1, 1), vertex_shift) + origin_x;
-        work->v[3][1] = origin_y - SHL(UB(corner_or_sz1, 2), vertex_shift);
-        work->v[3][2] = SHL(SB(corner_or_sz1, 3), vertex_shift) + origin_z;
+        work->v[3][0] = (u32)SHL(SB(corner_or_sz1, 1), vertex_shift) + (u32)origin_x;
+        work->v[3][1] = (u32)origin_y - (u32)SHL(UB(corner_or_sz1, 2), vertex_shift);
+        work->v[3][2] = (u32)SHL(SB(corner_or_sz1, 3), vertex_shift) + (u32)origin_z;
```

## Stage_trigger_test

### gate-hit-component-lifetimes

Keep the hit Y alongside X and Z only inside the direction-sensitive case after the eligibility callback, where rereads of the stack hit compete with the saved actor fields.

Linked result 191 / 1620 / 2248:2256.

Private native fixture. pc-functest: PASS (80919 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -3455 +3455 @@
-        s32 hit_x, hit_z;
+        s32 hit_x, hit_y, hit_z;
@@ -3459,0 +3460 @@
+        hit_y = h.pos[1];
@@ -3464 +3465 @@
-            if (hit_x != ent->pos[0] || h.pos[1] != ent->pos[1] || hit_z != ent->pos[2]) {
+            if (hit_x != ent->pos[0] || hit_y != ent->pos[1] || hit_z != ent->pos[2]) {
```

## Model_draw_billboard

### shared-initial-projection

Both scale paths begin with the same eight matrix loads, input projection and three MAC stores. Hoist only this common prefix, preserving the distinct rejection thresholds and the second scaled projection.

Linked result 206 / 15895 / 1252:1344.

Private native fixture. pc-functest: PASS (8526 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4330,0 +4331,15 @@
+    gte_ctc2(0, ((u32 *)SPAD(8))[0]);
+    gte_ctc2(1, ((u32 *)SPAD(8))[1]);
+    gte_ctc2(2, ((u32 *)SPAD(8))[2]);
+    gte_ctc2(3, ((u32 *)SPAD(8))[3]);
+    gte_ctc2(4, ((u32 *)SPAD(8))[4]);
+    gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
+    gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
+    gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
+    gte_lwc2(0, rec, 8);
+    gte_lwc2(1, rec, 12);
+    gte_ld_wait();
+    gte_mvmva(1, 0, 0, 0, 0);
+    gte_swc2(25, mac, 0);
+    gte_swc2(26, mac, 4);
+    gte_swc2(27, mac, 8);
@@ -4332,15 +4346,0 @@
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
-        gte_ld_wait();
-        gte_mvmva(1, 0, 0, 0, 0);
-        gte_swc2(25, mac, 0);
-        gte_swc2(26, mac, 4);
-        gte_swc2(27, mac, 8);
@@ -4352,15 +4351,0 @@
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
-        gte_ld_wait();
-        gte_mvmva(1, 0, 0, 0, 0);
-        gte_swc2(25, mac, 0);
-        gte_swc2(26, mac, 4);
-        gte_swc2(27, mac, 8);
```

## Mesh_draw_sequential_colours

### declared-face-list-header

Give both primitive loops one layout-checked 20-byte header. Counts and PS1 list addresses use their declared widths, including the second list after the triangle loop. Examine header reloads and the resulting vertex-table register assignment.

Linked result 282 / 8635 / 1656:1744.

Private native fixture. pc-functest: PASS (9169 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -5172 +5172,6 @@
-    u8 *head = PS1_P(u8, list);
+    typedef struct {
+        u8 triangles, quads, reserved[2];
+        u32 triangle_list, quad_list, attributes, vertices;
+    } FaceLists;
+    PS1_LAYOUT(FaceLists, 20);
+    const FaceLists *head = PS1_P(FaceLists, list);
@@ -5174,2 +5179,2 @@
-    u8 *vtab = PS1_P(u8, *(u32 *)(head + 0x10)); /* PS1-layout: 8-byte vertex records, indexed by byte in the loops below */
-    u32 w = *(u32 *)(head + 0xC); /* PS1-layout: the list header: counts at +0 (triangles) and +1 (quads), record pointers at +4 (triangles) and +8 (quads), the head word at +0xC, the vertex pointer at +0x10 */
+    u8 *vtab = PS1_P(u8, head->vertices); /* PS1-layout: 8-byte vertex records, indexed by byte in the loops below */
+    u32 w = head->attributes; /* PS1-layout: the list header: counts at +0 (triangles) and +1 (quads), record pointers at +4 (triangles) and +8 (quads), the head word at +0xC, the vertex pointer at +0x10 */
@@ -5179,2 +5184,2 @@
-    u32 n = head[0]; /* PS1-layout: the list header's triangle count (+0) */
-    u16 *rec = PS1_P(u16, *(u32 *)(head + 4)); /* PS1-layout: the list header's triangle record pointer (+4) */
+    u32 n = head->triangles; /* PS1-layout: the list header's triangle count (+0) */
+    u16 *rec = PS1_P(u16, head->triangle_list); /* PS1-layout: the list header's triangle record pointer (+4) */
@@ -5229,2 +5234,2 @@
-    n = head[1]; /* PS1-layout: the list header's quad count (+1) */
-    rec = PS1_P(u16, *(u32 *)(head + 8)); /* PS1-layout: the list header's quad record pointer (+8) */
+    n = head->quads; /* PS1-layout: the list header's quad count (+1) */
+    rec = PS1_P(u16, head->quad_list); /* PS1-layout: the list header's quad record pointer (+8) */
```

## Tile_split_quad

### midpoints-per-component

Interleave the three independent first-pass edges by coordinate. This keeps the same nine signed halfword midpoints, computed before the first RTPT, while shortening each source-component lifetime.

Linked result 285 / 19997 / 1500:1344.

Private native fixture. pc-functest: PASS (9234 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1024,0 +1025,2 @@
+    mid[1].vx = (corner[0].vx + corner[2].vx) >> 1; /* M02 */
+    mid[2].vx = (corner[3].vx + corner[1].vx) >> 1; /* M13 */
@@ -1025,0 +1028,2 @@
+    mid[1].vy = (corner[0].vy + corner[2].vy) >> 1;
+    mid[2].vy = (corner[3].vy + corner[1].vy) >> 1;
@@ -1027,2 +1030,0 @@
-    mid[1].vx = (corner[0].vx + corner[2].vx) >> 1; /* M02 */
-    mid[1].vy = (corner[0].vy + corner[2].vy) >> 1;
@@ -1030,2 +1031,0 @@
-    mid[2].vx = (corner[3].vx + corner[1].vx) >> 1; /* M13 */
-    mid[2].vy = (corner[3].vy + corner[1].vy) >> 1;
```

## Map_part_slope_height

### ramp-axis-store-test

Express the two output slots as ordinary named halfword destinations selected with an explicit branch on the masked type band. Both duplicated low/high ramp cases use the same height result.

Linked result 321 / 6355 / 3140:3116.

Private native fixture. pc-functest: PASS (6088 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1014 +1014,5 @@
-        box[4 + ((part_type >> 4) & 1)] = height;
+        if ((type & 0x10) != 0) {
+            box[5] = height;
+        } else {
+            box[4] = height;
+        }
```

## Mesh_draw_indexed_colours

### declared-face-list-header

Give both primitive loops one layout-checked 20-byte header. Counts and PS1 list addresses use their declared widths, including the second list after the triangle loop. Examine header reloads and the resulting vertex-table register assignment.

Linked result 300 / 9230 / 1728:1796.

Private native fixture. pc-functest: PASS (9169 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4989 +4989,6 @@
-    u8 *head = PS1_P(u8, list);
+    typedef struct {
+        u8 triangles, quads, reserved[2];
+        u32 triangle_list, quad_list, attributes, vertices;
+    } FaceLists;
+    PS1_LAYOUT(FaceLists, 20);
+    const FaceLists *head = PS1_P(FaceLists, list);
@@ -4991,2 +4996,2 @@
-    u8 *vtab = PS1_P(u8, *(u32 *)(head + 0x10)); /* PS1-layout: 8-byte vertex records (SVECTOR), indexed by byte in the loops below */
-    u32 w = *(u32 *)(head + 0xC) & ~0x60u;
+    u8 *vtab = PS1_P(u8, head->vertices); /* PS1-layout: 8-byte vertex records (SVECTOR), indexed by byte in the loops below */
+    u32 w = head->attributes & ~0x60u;
@@ -4996,2 +5001,2 @@
-    u32 n = head[0];
-    u16 *rec = PS1_P(u16, *(u32 *)(head + 4));
+    u32 n = head->triangles;
+    u16 *rec = PS1_P(u16, head->triangle_list);
@@ -5048,2 +5053,2 @@
-    n = head[1];
-    rec = PS1_P(u16, *(u32 *)(head + 8));
+    n = head->quads;
+    rec = PS1_P(u16, head->quad_list);
```

## Tile_draw

### early-last-depth-pair

Specialize this wrapper in its own body. Collapse the triangle pair to its single SZ3 and compare the final two quad depths directly after their GTE reads. Preserve the different culling and subdivision paths.

Linked result 415 / 38486 / 1344:1740.

Private native fixture. pc-functest: PASS (17704 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -921,0 +922,2 @@
+#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
+#define SW(o) (*(u32 *)SPAD(o))
@@ -923,2 +925,185 @@
-    Tile_faces(src, pos, flags, 0);
-}
+    enum { sub = 0 };
+    extern u32 Tile_cell_table[];
+    TileHeader *tile = (TileHeader *)(src - 4);
+    u32 w0 = tile->uvList;
+    u32 w1 = tile->faceList;
+    TileFace *rec = PS1_P(TileFace, (w1 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
+    TileUV *col = PS1_P(TileUV, (w0 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
+    u32 n = w1 >> 24;
+    u32 scale = *(u8 *)SPAD(0x74);
+    u32 sh = ((w0 >> 28) + scale) & 31;
+    u32 x, y, z;
+    u32 uv_cell = 0;
+    TilePacket *head = 0;
+    SVECTOR *V = SPAD(0x1A0);
+    u32 (*projected)[4] = sub ? SPAD(0x150) : NULL;
+
+    if (flags & 0x80) {
+        SW(0x13C) = tile->clutPage;
+    } else {
+        u32 k = ((flags << 1) & 0xF8) >> 2;
+
+        uv_cell = Tile_cell_table[k] & 0xFF;
+        SW(0x13C) = (Tile_cell_table[k] & 0xFFFF0000) | 0x1D;
+        SW(0x180) = Tile_cell_table[k + 1];
+    }
+    SW(0x1C0) = SW(0x13C) & 0xFFFF0000;
+    SW(0x1C4) = SW(0x13C) << 16;
+    /* Unsigned products preserve SLLV wrap and its count modulo 32. */
+    x = (u32)(s32)pos->vx * (1u << (scale & 31));
+    y = (u32)(s32)pos->vy * (1u << (scale & 31));
+    z = (u32)(s32)pos->vz * (1u << (scale & 31));
+    while (n != 0) {
+        u32 face_flags;
+        TilePacket *p;
+        u32 *slot;
+        u32 len;
+        s32 mac0, maxz, zs[4], far_pair, i;
+        u32 ta, tb;
+
+        n--;
+        for (i = 0; i < 4; i++) {
+            u32 dx = (u32)(s32)rec->corner[i].x * (1u << sh);
+            u32 dz = (u32)(s32)rec->corner[i].z * (1u << sh);
+
+            if (flags & 1) {
+                u32 tmp = dx;
+                dx = dz;
+                dz = 0u - tmp;
+            }
+            V[i].vx = (flags & 2) ? x - dx : x + dx;
+            V[i].vy = y;
+            V[i].vz = (flags & 2) ? z - dz : z + dz;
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
+            if (sub && !(face_flags & 0x20000000)) {
+                return; /* Tile_draw_subdivided: a culled one-sided quad ends the whole list (Tile_draw goes on) */
+            }
+            if (!(face_flags & 0x10000000)) {
+                head = 0;
+            }
+        } else if ((face_flags & 0x10000000) && head == 0) {
+            /* a chained face with no head: dropped */
+        } else {
+            p = PS1_P(TilePacket, SW(0x70));
+            gte_swc2(12, p, 8);
+            gte_swc2(13, p, 0x10);
+            gte_swc2(14, p, 0x18);
+            if (sub) {
+                gte_swc2(12, projected, 0);
+                gte_swc2(13, projected, 4);
+                gte_swc2(14, projected, 8);
+            }
+            if (face_flags & 0x20000000) {
+                len = 7;
+                SW(0x144) = (face_flags & 0x3FFFFFF) | 0x24000000;
+                zs[0] = gte_mfc2(17);
+                zs[1] = gte_mfc2(18);
+                zs[2] = gte_mfc2(19);
+                far_pair = zs[2];
+            } else {
+                len = 9;
+                gte_lwc2(0, V, 24);
+                gte_lwc2(1, V, 28);
+                gte_ld_wait();
+                gte_rtps();
+                SW(0x144) = (face_flags & 0x3FFFFFF) | 0x2C000000;
+                gte_swc2(14, p, 0x20);
+                if (sub) {
+                    gte_swc2(14, projected, 12);
+                }
+                zs[0] = gte_mfc2(16);
+                zs[1] = gte_mfc2(17);
+                zs[2] = gte_mfc2(18);
+                zs[3] = gte_mfc2(19);
+                far_pair = zs[2] > zs[3] ? zs[2] : zs[3];
+            }
+            gte_mtc2(6, SW(0x144));
+            slot = 0;
+            if (!(face_flags & 0x10000000)) {
+                u32 slotaddr;
+
+                maxz = zs[0] < zs[1] ? zs[1] : zs[0];
+                if (maxz < far_pair)
+                    maxz = far_pair;
+                if ((*(u8 *)SPAD(0x78) & 1) && (s32)y >= 0) {
+                    slotaddr = SW(0x3C) + 0x1F40;
+                } else {
+                    slotaddr = SW(0x3C) + ((maxz >> 3) << 2);
+                }
+                SW(0x178) = slotaddr;
+                slot = PS1_P(u32, slotaddr);
+            } else {
+                SW(0x178) = PS1_A(head);
+            }
+            gte_ld_wait();
+            gte_dpcs();
+            if (flags & 0x80) {
+                ta = col->first;
+                tb = col->last;
+                SW(0x180) = ta;
+                SW(0x184) = tb;
+                if (sub) {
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
+                    sel = n < 4 ? uv_cell : *((u8 *)SPAD(0x180) + 7 - n);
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
+            p->uv0 = (ta & 0xFFFF) | SW(0x1C0) | SW(0x138);
+            p->uv1 = (ta >> 16) | SW(0x1C4);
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
+            SW(0x70) += 0x28;
+        }
+        rec++;
+        col++;
+    }
+}
+#undef SW
+#undef SPAD
```

## Tile_draw_subdivided

### early-last-depth-pair

Specialize this wrapper in its own body. Collapse the triangle pair to its single SZ3 and compare the final two quad depths directly after their GTE reads. Preserve the different culling and subdivision paths.

Linked result 427 / 43172 / 1472:1848.

Private native fixture. pc-functest: PASS (17704 checks, 1 function(s))

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -991,0 +992,2 @@
+#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
+#define SW(o) (*(u32 *)SPAD(o))
@@ -993,2 +995,185 @@
-    Tile_faces(src, pos, flags, 1);
-}
+    enum { sub = 1 };
+    extern u32 Tile_cell_table[];
+    TileHeader *tile = (TileHeader *)(src - 4);
+    u32 w0 = tile->uvList;
+    u32 w1 = tile->faceList;
+    TileFace *rec = PS1_P(TileFace, (w1 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
+    TileUV *col = PS1_P(TileUV, (w0 & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
+    u32 n = w1 >> 24;
+    u32 scale = *(u8 *)SPAD(0x74);
+    u32 sh = ((w0 >> 28) + scale) & 31;
+    u32 x, y, z;
+    u32 uv_cell = 0;
+    TilePacket *head = 0;
+    SVECTOR *V = SPAD(0x1A0);
+    u32 (*projected)[4] = sub ? SPAD(0x150) : NULL;
+
+    if (flags & 0x80) {
+        SW(0x13C) = tile->clutPage;
+    } else {
+        u32 k = ((flags << 1) & 0xF8) >> 2;
+
+        uv_cell = Tile_cell_table[k] & 0xFF;
+        SW(0x13C) = (Tile_cell_table[k] & 0xFFFF0000) | 0x1D;
+        SW(0x180) = Tile_cell_table[k + 1];
+    }
+    SW(0x1C0) = SW(0x13C) & 0xFFFF0000;
+    SW(0x1C4) = SW(0x13C) << 16;
+    /* Unsigned products preserve SLLV wrap and its count modulo 32. */
+    x = (u32)(s32)pos->vx * (1u << (scale & 31));
+    y = (u32)(s32)pos->vy * (1u << (scale & 31));
+    z = (u32)(s32)pos->vz * (1u << (scale & 31));
+    while (n != 0) {
+        u32 face_flags;
+        TilePacket *p;
+        u32 *slot;
+        u32 len;
+        s32 mac0, maxz, zs[4], far_pair, i;
+        u32 ta, tb;
+
+        n--;
+        for (i = 0; i < 4; i++) {
+            u32 dx = (u32)(s32)rec->corner[i].x * (1u << sh);
+            u32 dz = (u32)(s32)rec->corner[i].z * (1u << sh);
+
+            if (flags & 1) {
+                u32 tmp = dx;
+                dx = dz;
+                dz = 0u - tmp;
+            }
+            V[i].vx = (flags & 2) ? x - dx : x + dx;
+            V[i].vy = y;
+            V[i].vz = (flags & 2) ? z - dz : z + dz;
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
+            if (sub && !(face_flags & 0x20000000)) {
+                return; /* Tile_draw_subdivided: a culled one-sided quad ends the whole list (Tile_draw goes on) */
+            }
+            if (!(face_flags & 0x10000000)) {
+                head = 0;
+            }
+        } else if ((face_flags & 0x10000000) && head == 0) {
+            /* a chained face with no head: dropped */
+        } else {
+            p = PS1_P(TilePacket, SW(0x70));
+            gte_swc2(12, p, 8);
+            gte_swc2(13, p, 0x10);
+            gte_swc2(14, p, 0x18);
+            if (sub) {
+                gte_swc2(12, projected, 0);
+                gte_swc2(13, projected, 4);
+                gte_swc2(14, projected, 8);
+            }
+            if (face_flags & 0x20000000) {
+                len = 7;
+                SW(0x144) = (face_flags & 0x3FFFFFF) | 0x24000000;
+                zs[0] = gte_mfc2(17);
+                zs[1] = gte_mfc2(18);
+                zs[2] = gte_mfc2(19);
+                far_pair = zs[2];
+            } else {
+                len = 9;
+                gte_lwc2(0, V, 24);
+                gte_lwc2(1, V, 28);
+                gte_ld_wait();
+                gte_rtps();
+                SW(0x144) = (face_flags & 0x3FFFFFF) | 0x2C000000;
+                gte_swc2(14, p, 0x20);
+                if (sub) {
+                    gte_swc2(14, projected, 12);
+                }
+                zs[0] = gte_mfc2(16);
+                zs[1] = gte_mfc2(17);
+                zs[2] = gte_mfc2(18);
+                zs[3] = gte_mfc2(19);
+                far_pair = zs[2] > zs[3] ? zs[2] : zs[3];
+            }
+            gte_mtc2(6, SW(0x144));
+            slot = 0;
+            if (!(face_flags & 0x10000000)) {
+                u32 slotaddr;
+
+                maxz = zs[0] < zs[1] ? zs[1] : zs[0];
+                if (maxz < far_pair)
+                    maxz = far_pair;
+                if ((*(u8 *)SPAD(0x78) & 1) && (s32)y >= 0) {
+                    slotaddr = SW(0x3C) + 0x1F40;
+                } else {
+                    slotaddr = SW(0x3C) + ((maxz >> 3) << 2);
+                }
+                SW(0x178) = slotaddr;
+                slot = PS1_P(u32, slotaddr);
+            } else {
+                SW(0x178) = PS1_A(head);
+            }
+            gte_ld_wait();
+            gte_dpcs();
+            if (flags & 0x80) {
+                ta = col->first;
+                tb = col->last;
+                SW(0x180) = ta;
+                SW(0x184) = tb;
+                if (sub) {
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
+                    sel = n < 4 ? uv_cell : *((u8 *)SPAD(0x180) + 7 - n);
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
+            p->uv0 = (ta & 0xFFFF) | SW(0x1C0) | SW(0x138);
+            p->uv1 = (ta >> 16) | SW(0x1C4);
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
+            SW(0x70) += 0x28;
+        }
+        rec++;
+        col++;
+    }
+}
+#undef SW
+#undef SPAD
```

## Map_part_collide

### halfword-box-parameter-snapshot

Snapshot the six incoming box components before dispatch using their true signed halfword widths. Promote to int at arithmetic uses to shorten overlapping input lifetimes.

Linked result 1841 / 129848 / 9776:9532.

Private native fixture. pc-functest: PASS (400075 checks, 1 function(s))

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2070 +2070 @@
-    s32 x0 = box[0], x1 = box[1], z0 = box[2], z1 = box[3], ya = box[4], yb = box[5];
+    s16 x0 = box[0], x1 = box[1], z0 = box[2], z1 = box[3], ya = box[4], yb = box[5];
```

## Inputs without a linked figure

These private inputs failed before comparison. The mode23 experiments were repeated with the correct function type. The two byte-copy spellings left unresolved external symbols in their private objects.

**Map_probe_trigger_part / bsd-overlap-copy**

Linker could not resolve `bcopy`.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1265,4 +1265,2 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    extern void bcopy(const void *, void *, unsigned int);
+    bcopy(pos, MEMMAP_PTR(SCRATCHPAD(0xC0)), 8);
@@ -1272,0 +1271 @@
+    do {
@@ -1324,0 +1324 @@
+    } while (0);
```

**Map_probe_trigger_part / builtin-overlap-copy**

Linker could not resolve `__builtin_bcopy`.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1265,4 +1265 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    __builtin_bcopy(pos, MEMMAP_PTR(SCRATCHPAD(0xC0)), 8);
@@ -1272,0 +1270 @@
+    do {
@@ -1324,0 +1323 @@
+    } while (0);
```

**Map_walk_models_mode23 / bit-block-sentinel**

Compiler rejected a call through a pointer-to-pointer typedef.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2949,0 +2950,2 @@
+    typedef void (*ModelFn)(u8 *, s32);
+    extern u32 D_80089890[];
@@ -2957 +2959 @@
-    Record *end = rec + 2048;
+    u32 *bits_end = bits + 64;
@@ -3003 +3005 @@
-    } while (rec < end);
+    } while (bits != bits_end);
```

**Map_walk_models_mode23 / common-group-advance**

Compiler rejected a call through a pointer-to-pointer typedef.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2949,0 +2950,2 @@
+    typedef void (*ModelFn)(u8 *, s32);
+    extern u32 D_80089890[];
@@ -2963,0 +2966 @@
+        Record *group_end = rec + 32;
@@ -2965 +2967,0 @@
-            Record *group_end = rec + 32;
@@ -2999,3 +3001,2 @@
-        } else {
-            rec += 32;
-        }
+        }
+        rec = group_end;
```
