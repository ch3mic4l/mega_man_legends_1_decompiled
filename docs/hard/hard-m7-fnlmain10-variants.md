# Main FUNCTIONAL pass 10 — measured C variants

Source BASE `961a0a95cf550ffadcf68ac4e189149ac7d15e32`. Each patch applies independently to the named file at BASE. Figures give differing lines / score, then built / expected bytes. These are private linked object comparisons using the project compiler and relocation context. The five menu labels beginning with `layout-` use the corrected link layout at `040e97ef59`; their C patches still apply to BASE. The normal linked promotion checks are in [the pass log](hard-m7-fnlmain10.md). Whitespace on empty lines has been trimmed.

## Table_copy_row8

### assign-backwards

7/278, 76/76 B. Test the registered adjacent-word copy on the two declared elements of one aligned row. Change which input is loaded before the first stack store.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -472,11 +472,10 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    void *address = dst;
+    Ps1Bytes8_ *out = address;
+    Row8 row;
+    row.w[1] = tbl[i].w[1];
+    row.w[0] = tbl[i].w[0];
+    PS1_COPY_BYTES8_WORDS(*out, row.w[0], row.w[1]);
     return dst;
 }
```

### carry-second-builtin-copy

0/0, 76/76 B. The target materializes both input words before the frame and copies eight bytes through an unaligned destination. Compare a byte-span copy against an aligned row snapshot.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -472,11 +472,9 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    Row8 row;
+    u32 second = tbl[i].w[1];
+    row.w[0] = tbl[i].w[0];
+    row.w[1] = second;
+    __builtin_memcpy(dst, &row, sizeof(row));
     return dst;
 }
```

### field-one-last

4/18, 76/76 B. Test the registered adjacent-word copy on the two declared elements of one aligned row. Change which input is loaded before the first stack store.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -472,11 +472,11 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    void *address = dst;
+    Ps1Bytes8_ *out = address;
+    Row8 row;
+    u32 first = tbl[i].w[0];
+    row.w[1] = tbl[i].w[1];
+    row.w[0] = first;
+    PS1_COPY_BYTES8_WORDS(*out, row.w[0], row.w[1]);
     return dst;
 }
```

### field-zero-last

0/0, 76/76 B. Test the registered adjacent-word copy on the two declared elements of one aligned row. Change which input is loaded before the first stack store.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -472,11 +472,11 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    void *address = dst;
+    Ps1Bytes8_ *out = address;
+    Row8 row;
+    u32 second = tbl[i].w[1];
+    row.w[0] = tbl[i].w[0];
+    row.w[1] = second;
+    PS1_COPY_BYTES8_WORDS(*out, row.w[0], row.w[1]);
     return dst;
 }
```

### first-before-second-memcpy

4/18, 76/76 B. Use the project libc declaration to copy the aligned row into eight bytes of arbitrary destination alignment. Compare direct assignment and both member/store orders against the carried second word.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -1,2 +1,3 @@
+#include "psyq/libc.h"
 #include "common.h"
 #include "ovl/stgrec.h"
@@ -472,11 +473,11 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    Row8 row;
+    u32 first = tbl[i].w[0];
+
+    row.w[1] = tbl[i].w[1];
+    row.w[0] = first;
+
+    memcpy(dst, &row, sizeof(row));
     return dst;
 }
```

### row-assignment-memcpy

2/60, 76/76 B. Use the project libc declaration to copy the aligned row into eight bytes of arbitrary destination alignment. Compare direct assignment and both member/store orders against the carried second word.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -1,2 +1,3 @@
+#include "psyq/libc.h"
 #include "common.h"
 #include "ovl/stgrec.h"
@@ -472,11 +473,7 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    Row8 row = tbl[i];
+
+    memcpy(dst, &row, sizeof(row));
     return dst;
 }
```

### row-forward-memcpy

5/265, 76/76 B. Use the project libc declaration to copy the aligned row into eight bytes of arbitrary destination alignment. Compare direct assignment and both member/store orders against the carried second word.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -1,2 +1,3 @@
+#include "psyq/libc.h"
 #include "common.h"
 #include "ovl/stgrec.h"
@@ -472,11 +473,10 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    Row8 row;
+
+    row.w[0] = tbl[i].w[0];
+    row.w[1] = tbl[i].w[1];
+
+    memcpy(dst, &row, sizeof(row));
     return dst;
 }
```

### row-init-index

13/1170, 112/76 B. Test the registered adjacent-word copy on the two declared elements of one aligned row. Change which input is loaded before the first stack store.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -472,11 +472,8 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    void *address = dst;
+    Ps1Bytes8_ *out = address;
+    Row8 row = {{tbl[i].w[0], tbl[i].w[1]}};
+    PS1_COPY_BYTES8_WORDS(*out, row.w[0], row.w[1]);
     return dst;
 }
```

### row-reverse-memcpy

7/278, 76/76 B. Use the project libc declaration to copy the aligned row into eight bytes of arbitrary destination alignment. Compare direct assignment and both member/store orders against the carried second word.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -1,2 +1,3 @@
+#include "psyq/libc.h"
 #include "common.h"
 #include "ovl/stgrec.h"
@@ -472,11 +473,10 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    Row8 row;
+
+    row.w[1] = tbl[i].w[1];
+    row.w[0] = tbl[i].w[0];
+
+    memcpy(dst, &row, sizeof(row));
     return dst;
 }
```

### second-before-first-memcpy

0/0, 76/76 B. Use the project libc declaration to copy the aligned row into eight bytes of arbitrary destination alignment. Compare direct assignment and both member/store orders against the carried second word.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -1,2 +1,3 @@
+#include "psyq/libc.h"
 #include "common.h"
 #include "ovl/stgrec.h"
@@ -472,11 +473,11 @@
 u8 *Table_copy_row8(u8 *dst, u32 table, s32 i) {
     Row8 *tbl = PS1_P(Row8, table);
-    u32 t0 = tbl[i].w[0];
-    u32 t1 = tbl[i].w[1];
-    struct { u32 a, b; } t;
-
-    t.a = t0;
-    t.b = t1;
-    *(Bytes8 *)dst = *(Bytes8 *)&t;
+    Row8 row;
+    u32 second = tbl[i].w[1];
+
+    row.w[0] = tbl[i].w[0];
+    row.w[1] = second;
+
+    memcpy(dst, &row, sizeof(row));
     return dst;
 }
```

## Memory_range_zero

### entry-store

5/330, 28/20 B. The target compares the stored address and increments it in the backward branch slot. Give the store a distinct entry, or take the pre-increment address at loop entry.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -144,8 +144,10 @@
     u32 *end = last;

+    goto store;
     do {
-        *p = 0;
-        PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+        p++;
+    store:
+        *p = 0; PC_HOOK(cpu_clear_word);
+    } while (p != end);
 }
 #else
```

### previous-store

4/370, 24/20 B. The target compares the stored address and increments it in the backward branch slot. Give the store a distinct entry, or take the pre-increment address at loop entry.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -144,8 +144,9 @@
     u32 *end = last;

-    do {
-        *p = 0;
-        PC_HOOK(cpu_clear_word);
-    } while (end != p++);
+    for (;;) {
+        u32 *written = p++;
+        *written = 0; PC_HOOK(cpu_clear_word);
+        if (end == written) break;
+    }
 }
 #else
```

## Memory_range_is_clear

### complement-return

7/570, 44/40 B. The target keeps -1 in v0 at 1e0 and branches directly to the return at 1ec. Test a common live result or derive success from the confirmed matching word.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -175,13 +175,10 @@
  * Equivalence test: src/pc/functest/Memory_range_is_clear.c; 3 lines, 40 / 40 B (docs/hard/hard-m7-mainretry3.md). */
 s32 Memory_range_is_clear(s32 *first, s32 *last) {
-    for (;;) {
-        if (*first != -1) {
-            return -1;
-        }
-        if (last == first) {
-            return 0;
-        }
-        first++;
-    }
+    s32 word;
+    do {
+        word = *first;
+        if (~word) return -1;
+    } while (last != first++);
+    return ~word;
 }
 #else
```

### matched-word-at-end

5/315, 44/40 B. The target keeps -1 in v0 at 1e0 and branches directly to the return at 1ec. Test a common live result or derive success from the confirmed matching word.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -175,13 +175,10 @@
  * Equivalence test: src/pc/functest/Memory_range_is_clear.c; 3 lines, 40 / 40 B (docs/hard/hard-m7-mainretry3.md). */
 s32 Memory_range_is_clear(s32 *first, s32 *last) {
-    for (;;) {
-        if (*first != -1) {
-            return -1;
-        }
-        if (last == first) {
-            return 0;
-        }
-        first++;
-    }
+    s32 word;
+    do {
+        word = *first;
+        if (word != -1) return -1;
+    } while (last != first++);
+    return word + 1;
 }
 #else
```

### sentinel-or-zero

12/1240, 60/40 B. The target keeps -1 in v0 at 1e0 and branches directly to the return at 1ec. Test a common live result or derive success from the confirmed matching word.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -175,13 +175,10 @@
  * Equivalence test: src/pc/functest/Memory_range_is_clear.c; 3 lines, 40 / 40 B (docs/hard/hard-m7-mainretry3.md). */
 s32 Memory_range_is_clear(s32 *first, s32 *last) {
-    for (;;) {
-        if (*first != -1) {
-            return -1;
-        }
-        if (last == first) {
-            return 0;
-        }
-        first++;
-    }
+    s32 result = -1;
+    do {
+        if (result != *first) break;
+        if (last == first) result = 0;
+    } while (last != first++);
+    return result;
 }
 #else
```

## Memory_range_clear

### entry-store

5/335, 32/24 B. The target compares the stored address and increments it in the backward branch slot. Give the store a distinct entry, or take the pre-increment address at loop entry.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -160,7 +160,10 @@
     s32 *end = last;

+    goto store;
     do {
+        p++;
+    store:
         *p = -1;
-    } while (end != p++);
+    } while (p != end);
 }
 #else
```

### previous-store

5/375, 28/24 B. The target compares the stored address and increments it in the backward branch slot. Give the store a distinct entry, or take the pre-increment address at loop entry.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -160,7 +160,9 @@
     s32 *end = last;

-    do {
-        *p = -1;
-    } while (end != p++);
+    for (;;) {
+        s32 *written = p++;
+        *written = -1;
+        if (end == written) break;
+    }
 }
 #else
```

## Memory_clear_mask_bits

### end-by-destination

12/385, 56/52 B. At 218–234 the source and destination loads should occupy t0/t1, alongside a distinct -1 register. Change the lifetime of the two loaded words and the loop end without binding registers.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -201,5 +201,5 @@
 /* Clears in dst (64 words) every bit set in src. */
 void Memory_clear_mask_bits(s32 *src, s32 *dst) {
-    s32 *end = src + 0x40;
+    s32 *end = dst + 0x40;
     s32 ones = -1;
     s32 a, b;
@@ -212,5 +212,5 @@
         src++;
         dst++;
-    } while (end != src);
+    } while (end != dst);
 }
 #else
```

### exclusive-removed-bits

7/245, 44/52 B. At 218–234 the source and destination loads should occupy t0/t1, alongside a distinct -1 register. Change the lifetime of the two loaded words and the loop end without binding registers.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -209,5 +209,5 @@
         b = *dst;
         a = a & b;
-        *dst = b & (a ^ ones);
+        *dst = b ^ a;
         src++;
         dst++;
```

### postincrement-destination

7/65, 52/52 B. At 218–234 the source and destination loads should occupy t0/t1, alongside a distinct -1 register. Change the lifetime of the two loaded words and the loop end without binding registers.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -209,7 +209,6 @@
         b = *dst;
         a = a & b;
-        *dst = b & (a ^ ones);
+        *dst++ = b & (a ^ ones);
         src++;
-        dst++;
     } while (end != src);
 }
```

### postincrement-source

7/65, 52/52 B. At 218–234 the source and destination loads should occupy t0/t1, alongside a distinct -1 register. Change the lifetime of the two loaded words and the loop end without binding registers.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -206,9 +206,8 @@

     do {
-        a = *src;
+        a = *src++;
         b = *dst;
         a = a & b;
         *dst = b & (a ^ ones);
-        src++;
         dst++;
     } while (end != src);
```

### two-ended-index

11/580, 56/52 B. At 218–234 the source and destination loads should occupy t0/t1, alongside a distinct -1 register. Change the lifetime of the two loaded words and the loop end without binding registers.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -201,5 +201,5 @@
 /* Clears in dst (64 words) every bit set in src. */
 void Memory_clear_mask_bits(s32 *src, s32 *dst) {
-    s32 *end = src + 0x40;
+    s32 count = 0x40;
     s32 ones = -1;
     s32 a, b;
@@ -212,5 +212,5 @@
         src++;
         dst++;
-    } while (end != src);
+    } while (--count != 0);
 }
 #else
```

## Bearing_step_toward_angle

### backward-result-first

16/765, 108/112 B. At 744 and 754 the target preserves the default limit independently of the wrapped difference. Change the backward clamp live range or the producing arm to separate the input and return pseudos.

```diff
--- a/src/main/game_80031618.c
+++ b/src/main/game_80031618.c
@@ -326,7 +326,7 @@
         s32 signed_limit = (s16)limit;

-        step = current - 0x1000;
-        if (0x1000 - target >= signed_limit) {
-            step = -limit;
+        step = -limit;
+        if (0x1000 - target < signed_limit) {
+            step = current - 0x1000;
         }
     }
```

### backward-return

27/1535, 112/112 B. At 744 and 754 the target preserves the default limit independently of the wrapped difference. Change the backward clamp live range or the producing arm to separate the input and return pseudos.

```diff
--- a/src/main/game_80031618.c
+++ b/src/main/game_80031618.c
@@ -328,5 +328,5 @@
         step = current - 0x1000;
         if (0x1000 - target >= signed_limit) {
-            step = -limit;
+            return (s16)-limit;
         }
     }
```

### forward-overwrite-limit

15/545, 116/112 B. At 744 and 754 the target preserves the default limit independently of the wrapped difference. Change the backward clamp live range or the producing arm to separate the input and return pseudos.

```diff
--- a/src/main/game_80031618.c
+++ b/src/main/game_80031618.c
@@ -320,7 +320,7 @@
     target = (s16)current;
     if (target < 0x800) {
-        if (target < (s16)limit) {
-            step = current;
-        }
+        if (target >= (s16)limit) return (s16)step;
+        limit = current;
+        step = limit;
     } else {
         s32 signed_limit = (s16)limit;
```

### negate-limit-in-place

8/105, 112/112 B. At 744 and 754 the target preserves the default limit independently of the wrapped difference. Change the backward clamp live range or the producing arm to separate the input and return pseudos.

```diff
--- a/src/main/game_80031618.c
+++ b/src/main/game_80031618.c
@@ -328,5 +328,6 @@
         step = current - 0x1000;
         if (0x1000 - target >= signed_limit) {
-            step = -limit;
+            limit = -limit;
+            step = limit;
         }
     }
```

### negate-narrow-limit

11/550, 108/112 B. At 744 and 754 the target preserves the default limit independently of the wrapped difference. Change the backward clamp live range or the producing arm to separate the input and return pseudos.

```diff
--- a/src/main/game_80031618.c
+++ b/src/main/game_80031618.c
@@ -328,5 +328,5 @@
         step = current - 0x1000;
         if (0x1000 - target >= signed_limit) {
-            step = -limit;
+            step = -signed_limit;
         }
     }
```

### unsigned-default

8/105, 112/112 B. At 744 and 754 the target preserves the default limit independently of the wrapped difference. Change the backward clamp live range or the producing arm to separate the input and return pseudos.

```diff
--- a/src/main/game_80031618.c
+++ b/src/main/game_80031618.c
@@ -311,5 +311,5 @@
  * from a halfword, which callers can store directly. */
 s32 Bearing_step_toward_angle(s32 target, s32 current, s32 limit) {
-    s32 step = limit;
+    u32 step = (u32)limit;

     target -= current;
@@ -328,5 +328,5 @@
         step = current - 0x1000;
         if (0x1000 - target >= signed_limit) {
-            step = -limit;
+            step = 0u - (u32)limit;
         }
     }
```

## Camera_scene_reset

### distance-after-clear

8/245, 588/588 B. At 12cc and 1318–1324 change the live range of the completed clear-loop counter at an individual tail store. The separate backing extent must also be proved before promotion.

```diff
--- a/src/main/game_80037534.c
+++ b/src/main/game_80037534.c
@@ -606,5 +606,9 @@
     Camera_distance_blend_frames = 1;
     D_80098698 = 0;
-    Camera_follow_distance = 0x200;
+    if (i) {
+        Camera_follow_distance = 0x200;
+    } else {
+        Camera_follow_distance = 0x200;
+    }
     D_80097D34 = 0x200;
     Camera_distance_blend_target = 0x4B0;
```

### second-distance-after-clear

8/245, 588/588 B. At 12cc and 1318–1324 change the live range of the completed clear-loop counter at an individual tail store. The separate backing extent must also be proved before promotion.

```diff
--- a/src/main/game_80037534.c
+++ b/src/main/game_80037534.c
@@ -607,5 +607,9 @@
     D_80098698 = 0;
     Camera_follow_distance = 0x200;
-    D_80097D34 = 0x200;
+    if (i) {
+        D_80097D34 = 0x200;
+    } else {
+        D_80097D34 = 0x200;
+    }
     Camera_distance_blend_target = 0x4B0;
     Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->cameraDistance);
```

### zero-before-distance

8/245, 588/588 B. At 12cc and 1318–1324 change the live range of the completed clear-loop counter at an individual tail store. The separate backing extent must also be proved before promotion.

```diff
--- a/src/main/game_80037534.c
+++ b/src/main/game_80037534.c
@@ -605,5 +605,9 @@
     Camera_distance_blend_active = 1;
     Camera_distance_blend_frames = 1;
-    D_80098698 = 0;
+    if (i) {
+        D_80098698 = 0;
+    } else {
+        D_80098698 = 0;
+    }
     Camera_follow_distance = 0x200;
     D_80097D34 = 0x200;
```

## Player_start_hit_effect

### retain-count

17/1000, 432/452 B. At 390–3a4 cc1 merges the tail of the two side-dependent position copies. Test F2 at one Z store or the shared counter load, retaining the original order and source addresses.

```diff
--- a/src/main/game_8003545C.c
+++ b/src/main/game_8003545C.c
@@ -158,5 +158,9 @@
             slot_base = rec + hit_slot * 8;
         }
-        hit_count = *(s16 *)(slot_base + 0x4FA); /* PS1-layout: hit counter */
+        if (side) {
+            hit_count = *(s16 *)(slot_base + 0x4FA); /* PS1-layout: hit counter */
+        } else {
+            hit_count = *(s16 *)(slot_base + 0x4FA); /* PS1-layout: hit counter */
+        }
         if (hit_count != 0x7FFF && hit_slot != 4 && hit_slot != 7 && (u32)(hit_slot - 0xC) >= 2) {
             *(s16 *)(slot_base + 0x4FA) = hit_count - 1; /* PS1-layout: hit counter */
```

### z-live-first

17/1000, 432/452 B. At 390–3a4 cc1 merges the tail of the two side-dependent position copies. Test F2 at one Z store or the shared counter load, retaining the original order and source addresses.

```diff
--- a/src/main/game_8003545C.c
+++ b/src/main/game_8003545C.c
@@ -148,5 +148,9 @@
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
-            *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
+            if (side) {
+                *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
+            } else {
+                *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
+            }
             slot_base = rec + hit_slot * 8;
         } else {
```

### z-live-other

30/798, 444/452 B. At 390–3a4 cc1 merges the tail of the two side-dependent position copies. Test F2 at one Z store or the shared counter load, retaining the original order and source addresses.

```diff
--- a/src/main/game_8003545C.c
+++ b/src/main/game_8003545C.c
@@ -155,5 +155,9 @@
             *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
             *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
-            *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
+            if (index >= 0) {
+                *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
+            } else {
+                *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
+            }
             slot_base = rec + hit_slot * 8;
         }
```

## Memory_copy_blocks16

### address-parameters

18/930, 80/56 B. Eliminate the two independent secondary cursors at loop entry by advancing the original pointer arguments. A complete local snapshot before any destination store retains within-block overlap behavior.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -53,20 +53,17 @@
  * `count` blocks of 16 bytes (a do-while: at least one block); no match found, docs/hard.md. */
 void Memory_copy_blocks16(void *src, void *dst, s32 count) {
-    u32 *s = src;
-    u32 *d = dst;
-    u32 w0, w1, w2, w3;
-
     do {
-        /* a block is read whole before it is stored: the original does, and the ranges may overlap */
-        w0 = s[0];
-        w1 = s[1];
-        w2 = s[2];
-        w3 = s[3];
+        u32 *s = src;
+        u32 *d = dst;
+        u32 w0 = s[0];
+        u32 w1 = s[1];
+        u32 w2 = s[2];
+        u32 w3 = s[3];
         d[0] = w0;
         d[1] = w1;
         d[2] = w2;
         d[3] = w3;
-        s += 4;
-        d += 4;
+        src = s + 4;
+        dst = d + 4;
     } while (--count != 0);
 }
```

### advance-after-snapshot

22/1280, 104/56 B. Eliminate the two independent secondary cursors at loop entry by advancing the original pointer arguments. A complete local snapshot before any destination store retains within-block overlap behavior.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -53,20 +53,13 @@
  * `count` blocks of 16 bytes (a do-while: at least one block); no match found, docs/hard.md. */
 void Memory_copy_blocks16(void *src, void *dst, s32 count) {
-    u32 *s = src;
-    u32 *d = dst;
-    u32 w0, w1, w2, w3;
-
     do {
-        /* a block is read whole before it is stored: the original does, and the ranges may overlap */
-        w0 = s[0];
-        w1 = s[1];
-        w2 = s[2];
-        w3 = s[3];
-        d[0] = w0;
-        d[1] = w1;
-        d[2] = w2;
-        d[3] = w3;
+        u32 *s = src;
+        u32 *d = dst;
+        u32 data[4];
+        __builtin_memcpy(data, s, sizeof(data));
         s += 4;
-        d += 4;
+        __builtin_memcpy(d, data, sizeof(data));
+        src = s;
+        dst = d + 4;
     } while (--count != 0);
 }
```

### local-block-snapshot

22/1280, 104/56 B. Eliminate the two independent secondary cursors at loop entry by advancing the original pointer arguments. A complete local snapshot before any destination store retains within-block overlap behavior.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -53,20 +53,12 @@
  * `count` blocks of 16 bytes (a do-while: at least one block); no match found, docs/hard.md. */
 void Memory_copy_blocks16(void *src, void *dst, s32 count) {
-    u32 *s = src;
-    u32 *d = dst;
-    u32 w0, w1, w2, w3;
-
     do {
-        /* a block is read whole before it is stored: the original does, and the ranges may overlap */
-        w0 = s[0];
-        w1 = s[1];
-        w2 = s[2];
-        w3 = s[3];
-        d[0] = w0;
-        d[1] = w1;
-        d[2] = w2;
-        d[3] = w3;
-        s += 4;
-        d += 4;
+        u32 *s = src;
+        u32 *d = dst;
+        u32 data[4];
+        __builtin_memcpy(data, s, sizeof(data));
+        __builtin_memcpy(d, data, sizeof(data));
+        src = s + 4;
+        dst = d + 4;
     } while (--count != 0);
 }
```

## Sound_stop_used_slots

### acc-and-seq-values

20/682, 152/168 B. At 3d24–3d54 the target walks both the access id and the sequence word. Preserve the one four-element SepSlot declaration while biasing the second typed owner or taking one member pointer per iteration.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2219,9 +2219,10 @@

     for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
+        s32 acc = slots[i].acc;
+        if (acc != -1 && slots[i].mode != -1) {
             if (slots[i].mode == 0) {
-                func_80070114(slots[i].acc);
+                func_80070114(acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(acc, slots[i].seq);
             }
         }
```

### condition-continue

20/682, 152/168 B. At 3d24–3d54 the target walks both the access id and the sequence word. Preserve the one four-element SepSlot declaration while biasing the second typed owner or taking one member pointer per iteration.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2219,5 +2219,8 @@

     for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
+        if (slots[i].acc == -1 || slots[i].mode == -1) {
+            continue;
+        }
+        {
             if (slots[i].mode == 0) {
                 func_80070114(slots[i].acc);
```

### cursor-and-owner

15/408, 164/168 B. At 3d24–3d54 the target walks both the access id and the sequence word. Preserve the one four-element SepSlot declaration while biasing the second typed owner or taking one member pointer per iteration.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2216,12 +2216,13 @@
 void Sound_stop_used_slots(void) {
     SepSlot *slots = (SepSlot *)D_80098AF8; /* PS1-layout */
+    SepSlot *seq_slot = slots;
     s32 i;

-    for (i = 0; i < 4; i++) {
+    for (i = 0; i < 4; i++, seq_slot++) {
         if (slots[i].acc != -1 && slots[i].mode != -1) {
             if (slots[i].mode == 0) {
                 func_80070114(slots[i].acc);
             } else {
-                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
+                _SsSndPlay_8007013c(slots[i].acc, seq_slot->seq);
             }
         }
```

### mode-at-use

20/877, 152/168 B. At 3d24–3d54 the target walks both the access id and the sequence word. Preserve the one four-element SepSlot declaration while biasing the second typed owner or taking one member pointer per iteration. Rejected control. The s16 pointer reads two bytes at an s8 mode field.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2219,6 +2219,7 @@

     for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
-            if (slots[i].mode == 0) {
+        const s16 *mode = &slots[i].mode;
+        if (slots[i].acc != -1 && *mode != -1) {
+            if (*mode == 0) {
                 func_80070114(slots[i].acc);
             } else {
```

### mode-byte-at-use

20/682, 152/168 B. Keep a pointer of the exact declared s8 type when testing the mode. The separate s16 mode-at-use experiment reads the priority byte too and is a rejected negative control.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2219,6 +2219,7 @@

     for (i = 0; i < 4; i++) {
-        if (slots[i].acc != -1 && slots[i].mode != -1) {
-            if (slots[i].mode == 0) {
+        const s8 *mode = &slots[i].mode;
+        if (slots[i].acc != -1 && *mode != -1) {
+            if (*mode == 0) {
                 func_80070114(slots[i].acc);
             } else {
```

## Start_bar_draw

### first-texture-half

20/900, 548/548 B. Declare both repeated texture fields before the column arithmetic, testing whether cc1 schedules their constants into t5 and t4 ahead of the shifts.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -1506,4 +1506,6 @@
     u32 *start;
     s32 row = y + which * 2;
+    u16 page = 0xC;
+    u16 clut = 0x3E83;
     u32 col = ((u32)which * 8u + 0x90u) << 8;
     u32 col2 = ((u32)which * 8u + 0x95u) << 8;
@@ -1519,6 +1521,6 @@
     prim->y0 = prim->y1 = row;
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = page;
+    prim->clut = clut;
     prim->uv3 = col2 | 0x61;
     start = (u32 *)prim;
@@ -1531,6 +1533,6 @@
     prim->y0 = prim->y1 = row;
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = page;
+    prim->clut = clut;
     prim->uv1 = col | 0x73;
     prim->uv2 = col2 | 0x6F;
```

### first-texture-unsigned

20/900, 548/548 B. Declare both repeated texture fields before the column arithmetic, testing whether cc1 schedules their constants into t5 and t4 ahead of the shifts.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -1506,4 +1506,6 @@
     u32 *start;
     s32 row = y + which * 2;
+    u32 page = 0xC;
+    u32 clut = 0x3E83;
     u32 col = ((u32)which * 8u + 0x90u) << 8;
     u32 col2 = ((u32)which * 8u + 0x95u) << 8;
@@ -1519,6 +1521,6 @@
     prim->y0 = prim->y1 = row;
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = page;
+    prim->clut = clut;
     prim->uv3 = col2 | 0x61;
     start = (u32 *)prim;
@@ -1531,6 +1533,6 @@
     prim->y0 = prim->y1 = row;
     prim->y2 = prim->y3 = row + 5;
-    prim->tpage = 0xC;
-    prim->clut = 0x3E83;
+    prim->tpage = page;
+    prim->clut = clut;
     prim->uv1 = col | 0x73;
     prim->uv2 = col2 | 0x6F;
```

### split-tag-address

68/1205, 548/548 B. Give the second packet address a live local across the field stores to target the early t3 address allocation.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -1504,4 +1504,5 @@
 void Start_bar_draw(s32 x, s32 y, s32 width, s32 which) {
     Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    Ft4H *next;
     u32 *start;
     s32 row = y + which * 2;
@@ -1510,5 +1511,6 @@
     DispBuf *ot;

-    catPrimLen(prim, prim + 1, 9);
+    next = prim + 1;
+    catPrimLen(prim, next, 9);
     prim->x0 = prim->x2 = x;
     prim->uv0 = col | 0x60;
@@ -1523,6 +1525,7 @@
     prim->uv3 = col2 | 0x61;
     start = (u32 *)prim;
-    prim++;
-    catPrimLen(prim, prim + 1, 9);
+    prim = next;
+    next = prim + 1;
+    catPrimLen(prim, next, 9);
     prim->uv0 = col | 0x6F;
     prim->rgb = 0x2C808080;
```

## StgFx_spray

### explicit-type-row

52/1531, 764/764 B. At 1db8–1dcc the count and odds saves exchange order. Separate odds extraction, count lifetime, or the selected row address across the first rand call.

```diff
--- a/src/main/game_80043F34.c
+++ b/src/main/game_80043F34.c
@@ -1148,4 +1148,5 @@
     u32 type;
     u32 odds_v = odds;
+    const u8 *types;

     if (count > 0x10) {
@@ -1155,4 +1156,5 @@
         row = 5;
     }
+    types = StgFx_spray_type_rows[row];
     step = StgFx_spray_angle_steps[count];
     angle = rand() & 0xFFF;
@@ -1186,5 +1188,5 @@
         memcpy(rec + 0x38, pos, 8); /* PS1-layout */
         r = rand();
-        type = StgFx_spray_type_rows[row][r & 0xF];
+        type = types[r & 0xF];
         rec[0xA] = type; /* PS1-layout */
         *(u16 *)(rec + 0x3E) = StgFx_spray_scales[type]; /* PS1-layout */
```

### predecode-all-odds

85/3356, 804/764 B. At 1db8–1dcc the count and odds saves exchange order. Separate odds extraction, count lifetime, or the selected row address across the first rand call.

```diff
--- a/src/main/game_80043F34.c
+++ b/src/main/game_80043F34.c
@@ -1147,5 +1147,5 @@
     u32 t;
     u32 type;
-    u32 odds_v = odds;
+    u32 high = odds >> 24, mid = (odds >> 16) & 255, low = (odds >> 8) & 255, last = odds & 255;

     if (count > 0x10) {
@@ -1166,15 +1166,15 @@
         rec[2] = 0x86; /* PS1-layout */
         pick = rand() & 0xFF;
-        t = odds_v >> 24;
+        t = high;
         if (pick < t) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_0); /* PS1-layout */
             rec[9] = 0; /* PS1-layout */
-        } else if (pick < (t += (odds_v >> 16) & 0xFF)) {
+        } else if (pick < (t += mid)) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_1); /* PS1-layout */
             rec[9] = 1; /* PS1-layout */
-        } else if (pick < (t += (odds_v >> 8) & 0xFF)) {
+        } else if (pick < (t += low)) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_2); /* PS1-layout */
             rec[9] = 2; /* PS1-layout */
-        } else if (pick < (t += odds_v & 0xFF)) {
+        } else if (pick < (t += last)) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_3); /* PS1-layout */
             rec[9] = 3; /* PS1-layout */
```

### predecode-high-odds

59/802, 772/764 B. At 1db8–1dcc the count and odds saves exchange order. Separate odds extraction, count lifetime, or the selected row address across the first rand call.

```diff
--- a/src/main/game_80043F34.c
+++ b/src/main/game_80043F34.c
@@ -1148,4 +1148,5 @@
     u32 type;
     u32 odds_v = odds;
+    u32 high = odds >> 24;

     if (count > 0x10) {
@@ -1166,5 +1167,5 @@
         rec[2] = 0x86; /* PS1-layout */
         pick = rand() & 0xFF;
-        t = odds_v >> 24;
+        t = high;
         if (pick < t) {
             *(u32 *)(rec + 0x44) = PS1_A(StgFx_spray_variant_entry_0); /* PS1-layout */
```

### remaining-count

68/1730, 752/764 B. At 1db8–1dcc the count and odds saves exchange order. Separate odds extraction, count lifetime, or the selected row address across the first rand call.

```diff
--- a/src/main/game_80043F34.c
+++ b/src/main/game_80043F34.c
@@ -1157,5 +1157,5 @@
     step = StgFx_spray_angle_steps[count];
     angle = rand() & 0xFFF;
-    for (i = 0; i < count; i++, angle += step) {
+    for (i = count; i != 0; i--, angle += step) {
         rec = func_80031618();
         if (rec == NULL) {
```

## Fade_draw_overlay

### both-packet-owners

34/1450, 268/268 B. At 51c/52c/58c the conditional frame is 0x18 and the packet buffer and tag mask use a2/a3 in reversed order. Keep the SDK linking operation and expose its two packet owners independently.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -361,7 +361,10 @@
 /* Draw the fade overlay: set its colour and link the buffer's TILE and draw-mode packet into the buffer's table. */
 void Fade_draw_overlay(void) {
+    s32 frame[6];
     if (D_80098A70[0] != 0) {
         FadeDB *db;
         u8 buf;
+        TILE *tile;
+        DR_MODE *mode;

         D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].r0 = D_80098A76;
@@ -369,7 +372,9 @@
         D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].b0 = D_80098A76;
         buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
+        mode = D_80098A10 + buf;
+        tile = D_80098A28 + buf;
         db = PS1_P(FadeDB, D_80098934[0]);
-        addPrim(&db->ot1, &D_80098A28[buf]);
-        addPrim(&db->ot1, &D_80098A10[buf]);
+        addPrim(&db->ot1, tile);
+        addPrim(&db->ot1, mode);
     }
 }
```

### mode-packet-first

32/1245, 268/268 B. At 51c/52c/58c the conditional frame is 0x18 and the packet buffer and tag mask use a2/a3 in reversed order. Keep the SDK linking operation and expose its two packet owners independently.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -361,7 +361,9 @@
 /* Draw the fade overlay: set its colour and link the buffer's TILE and draw-mode packet into the buffer's table. */
 void Fade_draw_overlay(void) {
+    s32 frame[6];
     if (D_80098A70[0] != 0) {
         FadeDB *db;
         u8 buf;
+        DR_MODE *mode;

         D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].r0 = D_80098A76;
@@ -369,7 +371,8 @@
         D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].b0 = D_80098A76;
         buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
+        mode = D_80098A10 + buf;
         db = PS1_P(FadeDB, D_80098934[0]);
         addPrim(&db->ot1, &D_80098A28[buf]);
-        addPrim(&db->ot1, &D_80098A10[buf]);
+        addPrim(&db->ot1, mode);
     }
 }
```

### palette-before-packets

27/780, 252/268 B. At 51c/52c/58c the conditional frame is 0x18 and the packet buffer and tag mask use a2/a3 in reversed order. Keep the SDK linking operation and expose its two packet owners independently.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -361,11 +361,13 @@
 /* Draw the fade overlay: set its colour and link the buffer's TILE and draw-mode packet into the buffer's table. */
 void Fade_draw_overlay(void) {
+    s32 frame[6];
     if (D_80098A70[0] != 0) {
         FadeDB *db;
         u8 buf;
-
-        D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].r0 = D_80098A76;
-        D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].g0 = D_80098A76;
-        D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].b0 = D_80098A76;
+        const u8 *shade = &D_80098A76;
+
+        D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].r0 = *shade;
+        D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].g0 = *shade;
+        D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].b0 = *shade;
         buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
         db = PS1_P(FadeDB, D_80098934[0]);
```

### tag-address-at-use

21/105, 268/268 B. At 51c/52c/58c the conditional frame is 0x18 and the packet buffer and tag mask use a2/a3 in reversed order. Keep the SDK linking operation and expose its two packet owners independently.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -361,6 +361,7 @@
 /* Draw the fade overlay: set its colour and link the buffer's TILE and draw-mode packet into the buffer's table. */
 void Fade_draw_overlay(void) {
+    s32 frame[6];
     if (D_80098A70[0] != 0) {
-        FadeDB *db;
+        u32 *tag;
         u8 buf;

@@ -369,7 +370,7 @@
         D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].b0 = D_80098A76;
         buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
-        db = PS1_P(FadeDB, D_80098934[0]);
-        addPrim(&db->ot1, &D_80098A28[buf]);
-        addPrim(&db->ot1, &D_80098A10[buf]);
+        tag = &PS1_P(FadeDB, D_80098934[0])->ot1;
+        addPrim(tag, &D_80098A28[buf]);
+        addPrim(tag, &D_80098A10[buf]);
     }
 }
```

## Actor_aim_turn_step

### branch-by-direction

35/2142, 208/192 B. At 6274–62a0 the target preserves the original held halfword in s1 and schedules the right-hand test before the left mask finishes. Separate the two predicate computations and their load order.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3670,5 +3670,5 @@
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if ((held & right) != 0 ? (held & left) == 0 : (held & left) != 0) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
```

### held-at-animation

13/758, 196/192 B. The target saves held in s1 although it dies before the call. Use the admitted F2 identical-arm form at this exact call/store/return to test whether making held live there recovers the saved register.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3673,5 +3673,9 @@
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### held-at-clear

13/758, 196/192 B. The target saves held in s1 although it dies before the call. Use the admitted F2 identical-arm form at this exact call/store/return to test whether making held live there recovers the saved register.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3679,5 +3679,9 @@
             Actor_anim_request(rec, 0, 0, 0);
         }
-        *(u16 *)(rec + 0xB4) = 0;
+        if (held) {
+            *(u16 *)(rec + 0xB4) = 0;
+        } else {
+            *(u16 *)(rec + 0xB4) = 0;
+        }
     }
     return result;
```

### held-at-inactive-animation

27/837, 188/192 B. The target saves held in s1 although it dies before the call. Use the admitted F2 identical-arm form at this exact call/store/return to test whether making held live there recovers the saved register.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3677,5 +3677,9 @@
     } else {
         if (force != 0) {
-            Actor_anim_request(rec, 0, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0, 0, 0);
+            }
         }
         *(u16 *)(rec + 0xB4) = 0;
```

### held-at-return

18/596, 196/192 B. The target saves held in s1 although it dies before the call. Use the admitted F2 identical-arm form at this exact call/store/return to test whether making held live there recovers the saved register.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3681,5 +3681,9 @@
         *(u16 *)(rec + 0xB4) = 0;
     }
-    return result;
+    if (held) {
+        return result;
+    } else {
+        return result;
+    }
 }
 #else
```

### held-at-turn-result

23/817, 188/192 B. The target saves held in s1 although it dies before the call. Use the admitted F2 identical-arm form at this exact call/store/return to test whether making held live there recovers the saved register.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3671,5 +3671,9 @@

     if (((held & right) == 0) != ((held & left) == 0)) {
-        result = Actor_turn_accel(rec, turn_step, turn_limit, right);
+        if (held) {
+            result = Actor_turn_accel(rec, turn_step, turn_limit, right);
+        } else {
+            result = Actor_turn_accel(rec, turn_step, turn_limit, right);
+        }
         if (force != 0) {
             Actor_anim_request(rec, 0xD, 0, 0);
```

### held-bits-right

0/0, 192/192 B. At 6288 only the AND input order differs in right-boolean-first. Write the held value first in that temporary; compare the truth and halfword temporary controls.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,13 +3665,18 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
+    u32 bits_right = held & right;
     u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if ((bits_right == 0) != ((held & left) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### held-mask-truth

17/1395, 228/192 B. At 6288 only the AND input order differs in right-boolean-first. Write the held value first in that temporary; compare the truth and halfword temporary controls.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,13 +3665,18 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
+    u32 bits_right = (held & right) == 0;
     u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (bits_right != ((held & left) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### high-left-before-right

13/763, 196/192 B. The 192-byte F2 control has an exact tail but forms the left group first. Carry one real left/right half across the opposite pair, or read both mask pairs through their existing PL_WORK fields; the held access stays a halfword.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,7 +3665,8 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    u32 hi_left = *(u16 *)(rec + 0x12C);
+    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
+    u32 left = *(u16 *)(rec + 0x128) | hi_left;
     s32 result = 0;

@@ -3673,5 +3674,9 @@
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### interleaved-left-high

17/1395, 228/192 B. Keep held live across the animation call using the measured F2 form, but separate the signed-button loads and first zero test so the low-left load can issue after the right mask (627c–6298).

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,13 +3665,19 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
+    u32 upper_left = *(u16 *)(rec + 0x12C);
+    u32 no_right = (held & right) == 0;
+    u32 left = *(u16 *)(rec + 0x128) | upper_left;
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (no_right != ((held & left) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### late-left-mask

17/1395, 228/192 B. Keep held live across the animation call using the measured F2 form, but separate the signed-button loads and first zero test so the low-left load can issue after the right mask (627c–6298).

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,13 +3665,18 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
+    u32 no_right = (held & right) == 0;
     u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (no_right != ((held & left) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### left-bit-xor-tests

17/1590, 228/192 B. The left-first F2 control gets the entire 192-byte frame and tail right. Change which exclusive-button predicate is evaluated first or held as the branch input to move the right-mask group ahead of the left one.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3666,12 +3666,16 @@
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
     u16 held = *(u16 *)(rec + 0x11C);
+    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (((held & right) == 0) ^ ((held & left) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### left-high-first

13/763, 196/192 B. Keep held live across the animation call using the measured F2 form, but separate the signed-button loads and first zero test so the low-left load can issue after the right mask (627c–6298).

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,7 +3665,7 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
+    u32 left = *(u16 *)(rec + 0x12C) | *(u16 *)(rec + 0x128);
     s32 result = 0;

@@ -3673,5 +3673,9 @@
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### left-invert-left-or

11/120, 192/192 B. Change only the order of the two nonvolatile halfword loads feeding one mask; target fetches the second left half before the first while preserving the F2 register frame.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3666,6 +3666,6 @@
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
     u16 held = *(u16 *)(rec + 0x11C);
+    u32 left = *(u16 *)(rec + 0x12C) | *(u16 *)(rec + 0x128);
     u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

@@ -3673,5 +3673,9 @@
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### left-invert-right-or

11/120, 192/192 B. Change only the order of the two nonvolatile halfword loads feeding one mask; target fetches the second left half before the first while preserving the F2 register frame.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3666,6 +3666,6 @@
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
     u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
+    u32 right = *(u16 *)(rec + 0x12E) | *(u16 *)(rec + 0x12A);
     s32 result = 0;

@@ -3673,5 +3673,9 @@
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### left-mask-before-right

11/120, 192/192 B. Keep held live across the animation call using the measured F2 form, but separate the signed-button loads and first zero test so the low-left load can issue after the right mask (627c–6298).

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3666,6 +3666,6 @@
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
     u16 held = *(u16 *)(rec + 0x11C);
+    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

@@ -3673,5 +3673,9 @@
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### left-positive-tests

11/500, 192/192 B. The left-first F2 control gets the entire 192-byte frame and tail right. Change which exclusive-button predicate is evaluated first or held as the branch input to move the right-mask group ahead of the left one.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3666,12 +3666,16 @@
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
     u16 held = *(u16 *)(rec + 0x11C);
+    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (((held & right) != 0) != ((held & left) != 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### left-predicate-first

30/1177, 184/192 B. At 6274–62a0 the target preserves the original held halfword in s1 and schedules the right-hand test before the left mask finishes. Separate the two predicate computations and their load order.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3670,5 +3670,5 @@
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (((held & left) != 0) != ((held & right) != 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
```

### left-reverse-positive-tests

11/465, 192/192 B. The left-first F2 control gets the entire 192-byte frame and tail right. Change which exclusive-button predicate is evaluated first or held as the branch input to move the right-mask group ahead of the left one.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3666,12 +3666,16 @@
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
     u16 held = *(u16 *)(rec + 0x11C);
+    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (((held & left) != 0) != ((held & right) != 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### left-reverse-zero-tests

9/65, 192/192 B. The left-first F2 control gets the entire 192-byte frame and tail right. Change which exclusive-button predicate is evaluated first or held as the branch input to move the right-mask group ahead of the left one.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3666,12 +3666,16 @@
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
     u16 held = *(u16 *)(rec + 0x11C);
+    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (((held & left) == 0) != ((held & right) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### low-left-before-right

13/758, 196/192 B. The 192-byte F2 control has an exact tail but forms the left group first. Carry one real left/right half across the opposite pair, or read both mask pairs through their existing PL_WORK fields; the held access stays a halfword.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,7 +3665,8 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    u32 lo_left = *(u16 *)(rec + 0x128);
+    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
+    u32 left = lo_left | *(u16 *)(rec + 0x12C);
     s32 result = 0;

@@ -3673,5 +3674,9 @@
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### mask-accumulator

34/1981, 216/192 B. At 6274–62a0 the target preserves the original held halfword in s1 and schedules the right-hand test before the left mask finishes. Separate the two predicate computations and their load order.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3667,8 +3667,9 @@
     u16 held = *(u16 *)(rec + 0x11C);
     u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
+    u32 buttons = held;
     u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (((buttons & right) != 0) ^ ((buttons & left) != 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
```

### mask-load-halves

13/763, 196/192 B. Keep held live across the animation call using the measured F2 form, but separate the signed-button loads and first zero test so the low-left load can issue after the right mask (627c–6298).

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,7 +3665,8 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
+    u32 upper_left = *(u16 *)(rec + 0x12C);
+    u32 left = *(u16 *)(rec + 0x128) | upper_left;
     s32 result = 0;

@@ -3673,5 +3674,9 @@
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### right-bit-xor-tests

17/1590, 228/192 B. The left-first F2 control gets the entire 192-byte frame and tail right. Change which exclusive-button predicate is evaluated first or held as the branch input to move the right-mask group ahead of the left one.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3670,8 +3670,12 @@
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (((held & right) == 0) ^ ((held & left) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### right-boolean-first

1/10, 192/192 B. The 192-byte F2 control has an exact tail but forms the left group first. Carry one real left/right half across the opposite pair, or read both mask pairs through their existing PL_WORK fields; the held access stays a halfword.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,13 +3665,18 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
+    u32 bits_right = right & held;
     u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if ((bits_right == 0) != ((held & left) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### right-positive-tests

15/1213, 196/192 B. The left-first F2 control gets the entire 192-byte frame and tail right. Change which exclusive-button predicate is evaluated first or held as the branch input to move the right-mask group ahead of the left one.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3670,8 +3670,12 @@
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (((held & right) != 0) != ((held & left) != 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### right-reverse-positive-tests

15/1218, 196/192 B. The left-first F2 control gets the entire 192-byte frame and tail right. Change which exclusive-button predicate is evaluated first or held as the branch input to move the right-mask group ahead of the left one.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3670,8 +3670,12 @@
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (((held & left) != 0) != ((held & right) != 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### right-reverse-zero-tests

15/758, 196/192 B. The left-first F2 control gets the entire 192-byte frame and tail right. Change which exclusive-button predicate is evaluated first or held as the branch input to move the right-mask group ahead of the left one.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3670,8 +3670,12 @@
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (((held & left) == 0) != ((held & right) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### split-right-mask

17/1395, 228/192 B. Keep held live across the animation call using the measured F2 form, but separate the signed-button loads and first zero test so the low-left load can issue after the right mask (627c–6298).

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,13 +3665,21 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    u32 right0 = *(u16 *)(rec + 0x12A);
+    u32 right1 = *(u16 *)(rec + 0x12E);
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
+    u32 left1 = *(u16 *)(rec + 0x12C);
+    u32 right = right0 | right1;
+    u32 no_right = (held & right) == 0;
+    u32 left = *(u16 *)(rec + 0x128) | left1;
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (no_right != ((held & left) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### stage-right-predicate

35/1611, 216/192 B. At 6274–62a0 the target preserves the original held halfword in s1 and schedules the right-hand test before the left mask finishes. Separate the two predicate computations and their load order.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3667,8 +3667,9 @@
     u16 held = *(u16 *)(rec + 0x11C);
     u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
+    s32 no_right = (held & right) == 0;
     u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if (no_right != ((held & left) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
```

### stagger-right-low

11/120, 192/192 B. The 192-byte F2 control has an exact tail but forms the left group first. Carry one real left/right half across the opposite pair, or read both mask pairs through their existing PL_WORK fields; the held access stays a halfword.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,7 +3665,8 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    u32 r0 = *(u16 *)(rec + 0x12A);
+    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
+    u32 right = r0 | *(u16 *)(rec + 0x12E);
     s32 result = 0;

@@ -3673,5 +3674,9 @@
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### typed-both-masks

11/120, 192/192 B. The 192-byte F2 control has an exact tail but forms the left group first. Carry one real left/right half across the opposite pair, or read both mask pairs through their existing PL_WORK fields; the held access stays a halfword.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,7 +3665,8 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    PL_WORK *pl = (PL_WORK *)rec;
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
+    u32 left = pl->f128 | pl->f12C;
+    u32 right = pl->f12A | pl->f12E;
     s32 result = 0;

@@ -3673,5 +3674,9 @@
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### typed-four-masks

0/0, 192/192 B. Reapply the exact held-first AND expression with both mask pairs read via their typed PL_WORK members.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,13 +3665,19 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    PL_WORK *pl = (PL_WORK *)rec;
+    u32 right = pl->f12A | pl->f12E;
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
+    u32 bits_right = held & right;
+    u32 left = pl->f128 | pl->f12C;
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if ((bits_right == 0) != ((held & left) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### typed-held-bits

11/545, 196/192 B. At 6288 only the AND input order differs in right-boolean-first. Write the held value first in that temporary; compare the truth and halfword temporary controls.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,13 +3665,18 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
+    u16 bits_right = held & right;
     u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if ((bits_right == 0) != ((held & left) == 0)) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### typed-right-first

13/758, 196/192 B. The 192-byte F2 control has an exact tail but forms the left group first. Carry one real left/right half across the opposite pair, or read both mask pairs through their existing PL_WORK fields; the held access stays a halfword.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3665,7 +3665,8 @@
 /* PS1-layout */
 s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
+    PL_WORK *pl = (PL_WORK *)rec;
+    u32 right = pl->f12A | pl->f12E;
     u16 held = *(u16 *)(rec + 0x11C);
-    u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
-    u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
+    u32 left = pl->f128 | pl->f12C;
     s32 result = 0;

@@ -3673,5 +3674,9 @@
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
-            Actor_anim_request(rec, 0xD, 0, 0);
+            if (held) {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            } else {
+                Actor_anim_request(rec, 0xD, 0, 0);
+            }
         }
     } else {
```

### union-then-intersection

37/2141, 224/192 B. At 6274–62a0 the target preserves the original held halfword in s1 and schedules the right-hand test before the left mask finishes. Separate the two predicate computations and their load order.

```diff
--- a/src/main/game_8003BE40.c
+++ b/src/main/game_8003BE40.c
@@ -3667,8 +3667,9 @@
     u16 held = *(u16 *)(rec + 0x11C);
     u32 right = *(u16 *)(rec + 0x12A) | *(u16 *)(rec + 0x12E);
+    u32 right_pressed = right & held;
     u32 left = *(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12C);
     s32 result = 0;

-    if (((held & right) == 0) != ((held & left) == 0)) {
+    if ((right_pressed != 0) + ((left & held) != 0) == 1) {
         result = Actor_turn_accel(rec, turn_step, turn_limit, right);
         if (force != 0) {
```

## Start_down_menu_step

### block-result-position

21/118, 1256/1256 B. At 1944–1958 the player and saved list position exchange s1/s2. Change the lexical owner of the position, give f170 a separate typed use, or shorten the player lifetime independently of opaque calls.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -927,13 +927,14 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
-        }
-        list_pos = ST(5);
+            list_pos = ST(5);
+        }
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
```

### case3-slot-local

21/118, 1256/1256 B. At 1944–1958 the saved player pointer and position exchange s1/s2. Reduce the farm result to one change at a time, or express the actual slot comparison with a local or switched state.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,5 +847,4 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -925,11 +924,14 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        s32 slot;
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -938,5 +940,6 @@
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
+            slot = (s8)pl->f172;
+            if (slot == list_pos) {
                 Screen_fx_start(0, 0x2001C);
             } else {
@@ -972,4 +975,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### equal-outside-draw

11/415, 1256/1256 B. Reuse the cached equipped slot as the bar target only when equality proves it has the original list position. No second read follows the effect call.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,5 +847,4 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -925,11 +924,13 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -938,10 +939,14 @@
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
-                Screen_fx_start(0, 0x2001C);
-            } else {
-                Screen_fx_stop(0);
-            }
-            Start_load_bar_targets(state_word, list_pos);
+            {
+                s32 slot = (s8)pl->f172;
+                if (slot != list_pos) {
+                    Screen_fx_stop(0);
+                    slot = list_pos;
+                } else {
+                    Screen_fx_start(0, 0x2001C);
+                }
+                Start_load_bar_targets(state_word, slot);
+            }
         } else {
             ST(5) = 0;
@@ -972,4 +977,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### extract-player-before-choice

21/123, 1256/1256 B. At 1944–1958 the player and saved list position exchange s1/s2. Change the lexical owner of the position, give f170 a separate typed use, or shorten the player lifetime independently of opaque calls.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -927,16 +927,17 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
         }
-        list_pos = ST(5);
+        list_pos = (u32)(u8)ST(5);
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
+            if (list_pos == (u32)(s32)(s8)pl->f172) {
                 Screen_fx_start(0, 0x2001C);
             } else {
```

### farm-duplicate-only

1/5, 1256/1256 B. At 1944–1958 the saved player pointer and position exchange s1/s2. Reduce the farm result to one change at a time, or express the actual slot comparison with a local or switched state.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,5 +847,4 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -925,11 +924,13 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -939,5 +940,9 @@
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
             if ((s8)pl->f172 == list_pos) {
-                Screen_fx_start(0, 0x2001C);
+                if (pl) {
+                    Screen_fx_start(0, 0x2001C);
+                } else {
+                    Screen_fx_start(0, 0x2001C);
+                }
             } else {
                 Screen_fx_stop(0);
@@ -972,4 +977,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### farm-mask-and-duplicate

1/5, 1256/1256 B. At 1944–1958 the saved player pointer and position exchange s1/s2. Reduce the farm result to one change at a time, or express the actual slot comparison with a local or switched state.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,7 +847,7 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
+    s32 mask;
     s32 flags;

@@ -885,6 +885,7 @@
     case 2:
         flags = D_80098A58;
+        mask = 0xFF;
         if (flags & 0x40000000) {
-            u32 ans = flags & 0xFF;
+            u32 ans = flags & mask;
             switch (ans) {
             case 0:
@@ -925,11 +926,13 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -939,5 +942,9 @@
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
             if ((s8)pl->f172 == list_pos) {
-                Screen_fx_start(0, 0x2001C);
+                if (pl) {
+                    Screen_fx_start(0, 0x2001C);
+                } else {
+                    Screen_fx_start(0, 0x2001C);
+                }
             } else {
                 Screen_fx_stop(0);
@@ -972,4 +979,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### farm-mask-only

21/118, 1256/1256 B. At 1944–1958 the saved player pointer and position exchange s1/s2. Reduce the farm result to one change at a time, or express the actual slot comparison with a local or switched state.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,7 +847,7 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
+    s32 mask;
     s32 flags;

@@ -885,6 +885,7 @@
     case 2:
         flags = D_80098A58;
+        mask = 0xFF;
         if (flags & 0x40000000) {
-            u32 ans = flags & 0xFF;
+            u32 ans = flags & mask;
             switch (ans) {
             case 0:
@@ -925,11 +926,13 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -972,4 +975,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### field-address-equality

21/123, 1256/1256 B. At 1944–1958 the saved player pointer and position exchange s1/s2. Reduce the farm result to one change at a time, or express the actual slot comparison with a local or switched state.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,5 +847,4 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -925,11 +924,13 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -938,5 +939,5 @@
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
+            if (list_pos == *(s8 *)&pl->f172) {
                 Screen_fx_start(0, 0x2001C);
             } else {
@@ -972,4 +973,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### first-stop-then-start

27/503, 1256/1256 B. At 1944–1958 the saved player pointer and position exchange s1/s2. Reduce the farm result to one change at a time, or express the actual slot comparison with a local or switched state.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,5 +847,4 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -925,11 +924,13 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -938,8 +939,8 @@
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
+            if ((s8)pl->f172 != list_pos) {
+                Screen_fx_stop(0);
+            } else {
                 Screen_fx_start(0, 0x2001C);
-            } else {
-                Screen_fx_stop(0);
             }
             Start_load_bar_targets(state_word, list_pos);
@@ -972,4 +973,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### keep-flag-number

54/1222, 1268/1256 B. Use the fnlmain8 narrowed position control, then vary the lifetime of the player pointer or of the flag index used across both opaque calls in case 3. Diagnostic only. Moving the 0x4c0 addition across a narrowed list-position assignment needs an independent range proof.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -927,21 +927,22 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
         }
-        list_pos = ST(5);
-        if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
+        list_pos = ST(5) + 0x4C0;
+        if (ST(4) < 0xD && Sce_flag_test(list_pos) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
+            if ((s8)pl->f172 == (list_pos - 0x4C0)) {
                 Screen_fx_start(0, 0x2001C);
             } else {
                 Screen_fx_stop(0);
             }
-            Start_load_bar_targets(state_word, list_pos);
+            Start_load_bar_targets(state_word, list_pos - 0x4C0);
         } else {
             ST(5) = 0;
@@ -957,5 +958,5 @@
                 Sound_queue_command(0x82, 1, 0);
                 ST(1) += 2;
-            } else if (Sce_flag_test(list_pos + 0x4C0) != 0) {
+            } else if (Sce_flag_test(list_pos) != 0) {
                 Sound_queue_command(0x82, 1, 0);
                 Moji_start_slot_message(0, START_TEXT, ST(4) + 0xE4);
```

### keep-original-scope-with-duplicate

1/5, 1256/1256 B. At 1944–1958 the saved player pointer and position exchange s1/s2. Reduce the farm result to one change at a time, or express the actual slot comparison with a local or switched state.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -927,9 +927,10 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -939,5 +940,9 @@
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
             if ((s8)pl->f172 == list_pos) {
-                Screen_fx_start(0, 0x2001C);
+                if (pl) {
+                    Screen_fx_start(0, 0x2001C);
+                } else {
+                    Screen_fx_start(0, 0x2001C);
+                }
             } else {
                 Screen_fx_stop(0);
```

### layout-byte-position

1/5, 1256/1256 B. Measured after split 040e97ef59 assigned the four alignment bytes after the seven switch entries to their own input. Determine whether the bounded position copy is necessary independently of the duplicate arms.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -927,9 +927,10 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u8 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -939,5 +940,9 @@
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
             if ((s8)pl->f172 == list_pos) {
-                Screen_fx_start(0, 0x2001C);
+                if (pl) {
+                    Screen_fx_start(0, 0x2001C);
+                } else {
+                    Screen_fx_start(0, 0x2001C);
+                }
             } else {
                 Screen_fx_stop(0);
```

### layout-corrected-duplicate

0/0, 1256/1256 B. Measured after split 040e97ef59 assigned the four alignment bytes after the seven switch entries to their own input. Determine whether the bounded position copy is necessary independently of the duplicate arms.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -927,9 +927,10 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -939,5 +940,9 @@
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
             if ((s8)pl->f172 == list_pos) {
-                Screen_fx_start(0, 0x2001C);
+                if (pl) {
+                    Screen_fx_start(0, 0x2001C);
+                } else {
+                    Screen_fx_start(0, 0x2001C);
+                }
             } else {
                 Screen_fx_stop(0);
```

### layout-fullwidth-position

27/235, 1252/1256 B. Measured after split 040e97ef59 assigned the four alignment bytes after the seven switch entries to their own input. Determine whether the bounded position copy is necessary independently of the duplicate arms.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -927,9 +927,10 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u32 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -939,5 +940,9 @@
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
             if ((s8)pl->f172 == list_pos) {
-                Screen_fx_start(0, 0x2001C);
+                if (pl) {
+                    Screen_fx_start(0, 0x2001C);
+                } else {
+                    Screen_fx_start(0, 0x2001C);
+                }
             } else {
                 Screen_fx_stop(0);
```

### layout-original-byte-choice

27/235, 1252/1256 B. Measured after split 040e97ef59 assigned the four alignment bytes after the seven switch entries to their own input. Determine whether the bounded position copy is necessary independently of the duplicate arms.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -939,5 +939,9 @@
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
             if ((s8)pl->f172 == list_pos) {
-                Screen_fx_start(0, 0x2001C);
+                if (pl) {
+                    Screen_fx_start(0, 0x2001C);
+                } else {
+                    Screen_fx_start(0, 0x2001C);
+                }
             } else {
                 Screen_fx_stop(0);
```

### layout-single-choice

27/235, 1252/1256 B. Measured after split 040e97ef59 assigned the four alignment bytes after the seven switch entries to their own input. Determine whether the bounded position copy is necessary independently of the duplicate arms.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -927,5 +927,5 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            u32 choice = Start_choice_index;

             ST(4) = choice;
@@ -939,5 +939,9 @@
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
             if ((s8)pl->f172 == list_pos) {
-                Screen_fx_start(0, 0x2001C);
+                if (pl) {
+                    Screen_fx_start(0, 0x2001C);
+                } else {
+                    Screen_fx_start(0, 0x2001C);
+                }
             } else {
                 Screen_fx_stop(0);
```

### limit-player-lifetime

78/2284, 1292/1256 B. At 1944–1958 the player and saved list position exchange s1/s2. Change the lexical owner of the position, give f170 a separate typed use, or shorten the player lifetime independently of opaque calls.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -848,5 +848,5 @@
 s32 Start_down_menu_step(u32 *state_word) {
     u32 list_pos;
-    PL_WORK *pl = (PL_WORK *)D_800B51B0;
+    PL_WORK *pl;
     u16 pad = Pad_state_port1_edge[0];
     s32 flags;
@@ -861,4 +861,5 @@
         break;
     case 1:
+        pl = (PL_WORK *)D_800B51B0;
         if (Cd_is_busy() != 0) {
             return 0;
@@ -884,4 +885,5 @@
         break;
     case 2:
+        pl = (PL_WORK *)D_800B51B0;
         flags = D_80098A58;
         if (flags & 0x40000000) {
@@ -927,9 +929,10 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -938,5 +941,5 @@
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
+            if ((s8)((PL_WORK *)D_800B51B0)->f172 == list_pos) {
                 Screen_fx_start(0, 0x2001C);
             } else {
```

### localize-player-case1

78/2284, 1292/1256 B. Use the fnlmain8 narrowed position control, then vary the lifetime of the player pointer or of the flag index used across both opaque calls in case 3.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -848,5 +848,5 @@
 s32 Start_down_menu_step(u32 *state_word) {
     u32 list_pos;
-    PL_WORK *pl = (PL_WORK *)D_800B51B0;
+    PL_WORK *pl;
     u16 pad = Pad_state_port1_edge[0];
     s32 flags;
@@ -861,4 +861,5 @@
         break;
     case 1:
+        pl = (PL_WORK *)D_800B51B0;
         if (Cd_is_busy() != 0) {
             return 0;
@@ -884,4 +885,5 @@
         break;
     case 2:
+        pl = (PL_WORK *)D_800B51B0;
         flags = D_80098A58;
         if (flags & 0x40000000) {
@@ -927,12 +929,14 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
         }
+        pl = (PL_WORK *)D_800B51B0;
         list_pos = ST(5);
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
```

### player-position-conditional

21/123, 1256/1256 B. At 1944–1958 the saved player pointer and position exchange s1/s2. Reduce the farm result to one change at a time, or express the actual slot comparison with a local or switched state.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,5 +847,4 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -925,11 +924,13 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -938,5 +939,5 @@
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
+            if (list_pos == (s32)(s8)pl->f172) {
                 Screen_fx_start(0, 0x2001C);
             } else {
@@ -972,4 +973,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### point-at-first-player-field

59/419, 1260/1256 B. At 1944–1958 the player and saved list position exchange s1/s2. Change the lexical owner of the position, give f170 a separate typed use, or shorten the player lifetime independently of opaque calls.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -849,4 +849,5 @@
     u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
+    s8 *weapon = &pl->f170;
     u16 pad = Pad_state_port1_edge[0];
     s32 flags;
@@ -865,5 +866,5 @@
         }
         Cd_enqueue_7_file(0x16);
-        if (pl->f170 != 0) {
+        if (*weapon != 0) {
             Moji_start_slot_message(0, START_TEXT, 0x5C);
         } else {
@@ -903,9 +904,9 @@
                     Moji_start_slot_message(0, START_TEXT, 0x5E);
                     pl->f44F = 1;
-                    pl->f170 = pl->f172;
+                    *weapon = pl->f172;
                 } else {
                     Moji_start_slot_message(0, START_TEXT, 0x5F);
                     pl->f44F = 0;
-                    pl->f170 = 0;
+                    *weapon = 0;
                 }
                 ST(1) += 3;
@@ -927,9 +928,10 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
```

### position-case-scope

21/118, 1256/1256 B. At 1944–1958 the player and saved list position exchange s1/s2. Change the lexical owner of the position, give f170 a separate typed use, or shorten the player lifetime independently of opaque calls.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,5 +847,4 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -925,11 +924,13 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -972,4 +973,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### separate-second-test

21/118, 1256/1256 B. Use the fnlmain8 narrowed position control, then vary the lifetime of the player pointer or of the flag index used across both opaque calls in case 3.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -927,14 +927,15 @@
     case 3:
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
         }
         list_pos = ST(5);
-        if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
+        if (ST(4) < 0xD && Sce_flag_test(0x4C0 + list_pos) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
             if ((s8)pl->f172 == list_pos) {
@@ -957,5 +958,5 @@
                 Sound_queue_command(0x82, 1, 0);
                 ST(1) += 2;
-            } else if (Sce_flag_test(list_pos + 0x4C0) != 0) {
+            } else if (Sce_flag_test(0x4C0 + list_pos) != 0) {
                 Sound_queue_command(0x82, 1, 0);
                 Moji_start_slot_message(0, START_TEXT, ST(4) + 0xE4);
```

### shared-selected-slot

20/113, 1256/1256 B. Reuse the cached equipped slot as the bar target only when equality proves it has the original list position. No second read follows the effect call.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,5 +847,4 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -925,11 +924,13 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -938,10 +939,14 @@
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
-                Screen_fx_start(0, 0x2001C);
-            } else {
-                Screen_fx_stop(0);
-            }
-            Start_load_bar_targets(state_word, list_pos);
+            {
+                s32 slot = (s8)pl->f172;
+                if (slot == list_pos) {
+                    list_pos = slot;
+                    Screen_fx_start(0, 0x2001C);
+                } else {
+                    Screen_fx_stop(0);
+                }
+                Start_load_bar_targets(state_word, list_pos);
+            }
         } else {
             ST(5) = 0;
@@ -972,4 +977,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### slot-switch

21/118, 1256/1256 B. At 1944–1958 the saved player pointer and position exchange s1/s2. Reduce the farm result to one change at a time, or express the actual slot comparison with a local or switched state.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,5 +847,4 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -925,11 +924,13 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -938,8 +939,11 @@
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
+            switch ((s8)pl->f172 == list_pos) {
+            case 1:
                 Screen_fx_start(0, 0x2001C);
-            } else {
+                break;
+            default:
                 Screen_fx_stop(0);
+                break;
             }
             Start_load_bar_targets(state_word, list_pos);
@@ -972,4 +976,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### test-slot-subtraction

21/123, 1256/1256 B. At 1944–1958 the saved player pointer and position exchange s1/s2. Reduce the farm result to one change at a time, or express the actual slot comparison with a local or switched state.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,5 +847,4 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -925,11 +924,13 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -938,5 +939,5 @@
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
+            if (list_pos - (s8)pl->f172 == 0) {
                 Screen_fx_start(0, 0x2001C);
             } else {
@@ -972,4 +973,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

### use-selected-slot

44/333, 1260/1256 B. Reuse the cached equipped slot as the bar target only when equality proves it has the original list position. No second read follows the effect call.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -847,5 +847,4 @@

 s32 Start_down_menu_step(u32 *state_word) {
-    u32 list_pos;
     PL_WORK *pl = (PL_WORK *)D_800B51B0;
     u16 pad = Pad_state_port1_edge[0];
@@ -925,11 +924,13 @@
         Start_buster_bars_blend(state_word, 1);
         break;
-    case 3:
+    case 3: {
+        u32 list_pos;
         {
-            u8 choice = Start_choice_index;
+            s32 choice = Start_choice_index;
+            u16 pos = choice;

             ST(4) = choice;
-            ST(5) = choice;
-            if (choice != 0) {
+            ST(5) = pos;
+            if (pos != 0) {
                 ST(5) = choice + 1;
             }
@@ -938,10 +939,14 @@
         if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
             Screen_fx_start(1, ST(4) + 9 | 0x20000);
-            if ((s8)pl->f172 == list_pos) {
-                Screen_fx_start(0, 0x2001C);
-            } else {
-                Screen_fx_stop(0);
-            }
-            Start_load_bar_targets(state_word, list_pos);
+            {
+                s32 slot = (s8)pl->f172;
+                if (slot == list_pos) {
+                    Screen_fx_start(0, 0x2001C);
+                    Start_load_bar_targets(state_word, slot);
+                } else {
+                    Screen_fx_stop(0);
+                    Start_load_bar_targets(state_word, list_pos);
+                }
+            }
         } else {
             ST(5) = 0;
@@ -972,4 +977,5 @@
         Start_buster_bars_blend(state_word, 1);
         break;
+    }
     case 4:
         if (!(D_80098A58 & 0x08000000)) {
```

## func_800176DC

### address-parameters

28/1150, 116/88 B. Eliminate the two independent secondary cursors at loop entry by advancing the original pointer arguments. A complete local snapshot before any destination store retains within-block overlap behavior.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -80,18 +80,15 @@
  * `blocks` blocks of 32 bytes (a do-while: at least one block); no match found, docs/hard.md. */
 void func_800176DC(void *src, void *dst, s32 blocks) {
-    u32 *s = src;
-    u32 *d = dst;
-    u32 w0, w1, w2, w3, w4, w5, w6, w7;
-
     do {
-        /* a block is read whole before it is stored: the original does, and the ranges may overlap */
-        w0 = s[0];
-        w1 = s[1];
-        w2 = s[2];
-        w3 = s[3];
-        w4 = s[4];
-        w5 = s[5];
-        w6 = s[6];
-        w7 = s[7];
+        u32 *s = src;
+        u32 *d = dst;
+        u32 w0 = s[0];
+        u32 w1 = s[1];
+        u32 w2 = s[2];
+        u32 w3 = s[3];
+        u32 w4 = s[4];
+        u32 w5 = s[5];
+        u32 w6 = s[6];
+        u32 w7 = s[7];
         d[0] = w0;
         d[1] = w1;
@@ -102,6 +99,6 @@
         d[6] = w6;
         d[7] = w7;
-        s += 8;
-        d += 8;
+        src = s + 8;
+        dst = d + 8;
     } while (--blocks != 0);
 }
```

### advance-after-snapshot

39/2220, 168/88 B. Eliminate the two independent secondary cursors at loop entry by advancing the original pointer arguments. A complete local snapshot before any destination store retains within-block overlap behavior.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -80,28 +80,13 @@
  * `blocks` blocks of 32 bytes (a do-while: at least one block); no match found, docs/hard.md. */
 void func_800176DC(void *src, void *dst, s32 blocks) {
-    u32 *s = src;
-    u32 *d = dst;
-    u32 w0, w1, w2, w3, w4, w5, w6, w7;
-
     do {
-        /* a block is read whole before it is stored: the original does, and the ranges may overlap */
-        w0 = s[0];
-        w1 = s[1];
-        w2 = s[2];
-        w3 = s[3];
-        w4 = s[4];
-        w5 = s[5];
-        w6 = s[6];
-        w7 = s[7];
-        d[0] = w0;
-        d[1] = w1;
-        d[2] = w2;
-        d[3] = w3;
-        d[4] = w4;
-        d[5] = w5;
-        d[6] = w6;
-        d[7] = w7;
+        u32 *s = src;
+        u32 *d = dst;
+        u32 data[8];
+        __builtin_memcpy(data, s, sizeof(data));
         s += 8;
-        d += 8;
+        __builtin_memcpy(d, data, sizeof(data));
+        src = s;
+        dst = d + 8;
     } while (--blocks != 0);
 }
```

### local-block-snapshot

39/2220, 168/88 B. Eliminate the two independent secondary cursors at loop entry by advancing the original pointer arguments. A complete local snapshot before any destination store retains within-block overlap behavior.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -80,28 +80,12 @@
  * `blocks` blocks of 32 bytes (a do-while: at least one block); no match found, docs/hard.md. */
 void func_800176DC(void *src, void *dst, s32 blocks) {
-    u32 *s = src;
-    u32 *d = dst;
-    u32 w0, w1, w2, w3, w4, w5, w6, w7;
-
     do {
-        /* a block is read whole before it is stored: the original does, and the ranges may overlap */
-        w0 = s[0];
-        w1 = s[1];
-        w2 = s[2];
-        w3 = s[3];
-        w4 = s[4];
-        w5 = s[5];
-        w6 = s[6];
-        w7 = s[7];
-        d[0] = w0;
-        d[1] = w1;
-        d[2] = w2;
-        d[3] = w3;
-        d[4] = w4;
-        d[5] = w5;
-        d[6] = w6;
-        d[7] = w7;
-        s += 8;
-        d += 8;
+        u32 *s = src;
+        u32 *d = dst;
+        u32 data[8];
+        __builtin_memcpy(data, s, sizeof(data));
+        __builtin_memcpy(d, data, sizeof(data));
+        src = s + 8;
+        dst = d + 8;
     } while (--blocks != 0);
 }
```

## Cd_read_buffer_start

### direct-lba-to-pos

30/1303, 232/228 B. At 5668–5678 the target saves the destination in s1 and the file index in s0. Keep a real typed file entry or translated destination live over CdIntToPos; keep the size read after the call.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -3076,5 +3076,5 @@
     D_80098964 = 0;
     D_80098A7C = lba;
-    CdIntToPos(lba, D_80098814);
+    CdIntToPos(D_80098A7C, D_80098814);
     D_800987A4 = PS1_A(dest);
     D_8009881C = Cd_file_table[file].size;
```

### local-destination-address

30/1303, 232/228 B. At 5668–5678 the target saves the destination in s1 and the file index in s0. Keep a real typed file entry or translated destination live over CdIntToPos; keep the size read after the call.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -3069,4 +3069,6 @@
     s32 lba;

+    u32 destination = PS1_A(dest);
+
     lba = Cd_file_table[file].lba;
     D_800988C0 = 1;
@@ -3077,5 +3079,5 @@
     D_80098A7C = lba;
     CdIntToPos(lba, D_80098814);
-    D_800987A4 = PS1_A(dest);
+    D_800987A4 = destination;
     D_8009881C = Cd_file_table[file].size;
     CdReadyCallback(Cd_ready_cb_buffer);
```

### size-after-callback-setup

43/2164, 228/228 B. At 5668–5678 the target saves the destination in s1 and the file index in s0. Keep a real typed file entry or translated destination live over CdIntToPos; keep the size read after the call.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -3068,6 +3068,8 @@
 void Cd_read_buffer_start(s32 file, u8 *dest) {
     s32 lba;
-
-    lba = Cd_file_table[file].lba;
+    const CdFileEntry *entry;
+
+    entry = &Cd_file_table[file];
+    lba = entry->lba;
     D_800988C0 = 1;
     D_80098B42 = 7;
@@ -3078,5 +3080,5 @@
     CdIntToPos(lba, D_80098814);
     D_800987A4 = PS1_A(dest);
-    D_8009881C = Cd_file_table[file].size;
+    D_8009881C = entry->size;
     CdReadyCallback(Cd_ready_cb_buffer);
     Cd_control_b_retry(2, D_80098814, Cd_result);
```

## Cd_supervise

### branch-to-dispatch

37/875, 340/336 B. Use the status byte already copied from the first command, or explicitly send both early paths to the common dispatch. This changes the buffer-address live range without an alias declaration.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2971,8 +2971,10 @@
         }
     }
-    if (D_800988D0 == 2) {
+    if (D_800988D0 != 2) goto dispatch;
+    {
         Cd_control_b_retry(1, NULL, Cd_result);
         Cd_last_status[0] = Cd_result[0];
-        if (Cd_result[0] & 0x20) {
+        if (!(Cd_result[0] & 0x20)) goto dispatch;
+        {
             Cd_control_b_retry(0x11, NULL, Cd_result);
             D_800989D8 = CdPosToInt(D_80098A9D);
@@ -2986,4 +2988,5 @@
         }
     }
+dispatch:
     PS1_FN(CdStateFn, D_80087680[CD_CUR()->kind])(); /* the table holds code addresses (C1) */
 }
```

### status-snapshot

37/875, 340/336 B. Use the status byte already copied from the first command, or explicitly send both early paths to the common dispatch. This changes the buffer-address live range without an alias declaration.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2973,6 +2973,8 @@
     if (D_800988D0 == 2) {
         Cd_control_b_retry(1, NULL, Cd_result);
-        Cd_last_status[0] = Cd_result[0];
-        if (Cd_result[0] & 0x20) {
+        {
+            u8 status = Cd_result[0];
+            Cd_last_status[0] = status;
+            if (status & 0x20) {
             Cd_control_b_retry(0x11, NULL, Cd_result);
             D_800989D8 = CdPosToInt(D_80098A9D);
@@ -2985,4 +2987,5 @@
             }
         }
+    }
     }
     PS1_FN(CdStateFn, D_80087680[CD_CUR()->kind])(); /* the table holds code addresses (C1) */
```

### test-copied-status

37/875, 340/336 B. Use the status byte already copied from the first command, or explicitly send both early paths to the common dispatch. This changes the buffer-address live range without an alias declaration.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2974,5 +2974,5 @@
         Cd_control_b_retry(1, NULL, Cd_result);
         Cd_last_status[0] = Cd_result[0];
-        if (Cd_result[0] & 0x20) {
+        if (Cd_last_status[0] & 0x20) {
             Cd_control_b_retry(0x11, NULL, Cd_result);
             D_800989D8 = CdPosToInt(D_80098A9D);
```

## Sound_init

### bounded-two-owners

48/2815, 432/436 B. Use the actual two object arrays for the four slot initializations, with independent complete pointers or a common index. Loop-end addresses stay within each declared array.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -1552,7 +1552,12 @@
         D_800C1CC8[i].id = 0xFF;
     }
-    for (i = 0; i < 0x20; i += 8) { /* i: the slot's byte offset */
-        D_80098AFA[i] = -1;
-        ((u8 *)&D_80098AD0)[i] = 0xFF; /* PS1-layout */
+    {
+    SepSlot *sep = D_80098AF8;
+    SeqSlot *seq = D_80098AD0;
+    do {
+        sep->mode = -1;
+        seq->id = 0xFF;
+        seq++;
+    } while (++sep != D_80098AF8 + 4);
     }
     D_80098A50 = PS1_A(D_800B51B0);
```

### owner-index-four

36/890, 436/436 B. Use the actual two object arrays for the four slot initializations, with independent complete pointers or a common index. Loop-end addresses stay within each declared array.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -1552,7 +1552,9 @@
         D_800C1CC8[i].id = 0xFF;
     }
-    for (i = 0; i < 0x20; i += 8) { /* i: the slot's byte offset */
-        D_80098AFA[i] = -1;
-        ((u8 *)&D_80098AD0)[i] = 0xFF; /* PS1-layout */
+    {
+    for (i = 0; i < 4; i++) {
+        D_80098AF8[i].mode = -1;
+        D_80098AD0[i].id = 0xFF;
+    }
     }
     D_80098A50 = PS1_A(D_800B51B0);
```

### sequence-end-test

48/2815, 432/436 B. Use the actual two object arrays for the four slot initializations, with independent complete pointers or a common index. Loop-end addresses stay within each declared array.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -1552,7 +1552,12 @@
         D_800C1CC8[i].id = 0xFF;
     }
-    for (i = 0; i < 0x20; i += 8) { /* i: the slot's byte offset */
-        D_80098AFA[i] = -1;
-        ((u8 *)&D_80098AD0)[i] = 0xFF; /* PS1-layout */
+    {
+    SepSlot *sep = D_80098AF8;
+    SeqSlot *seq = D_80098AD0;
+    do {
+        sep->mode = -1;
+        seq->id = 0xFF;
+        sep++;
+    } while (++seq != D_80098AD0 + 4);
     }
     D_80098A50 = PS1_A(D_800B51B0);
```

## Cd_flush_marked_image_pages

### inline-block-snapshot

56/3110, 224/152 B. Inline the eight-load/eight-store copy body ahead of the page-end comparison. Keep each destination 0x4000 beyond its source, with independent end pointers for the two loops.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -121,13 +121,19 @@
     u32 mask = D_80098868;
     u8 *page = D_800AD168;
-    s32 i;
-
-    for (i = 0; i < 32; i++) {
+    u8 *end = page + 0x4000;
+
+    do {
         if (mask & 1) {
-            func_800176DC(page, page + 0x4000, 0x10);
+            u32 *p = (u32 *)page;
+            u32 *last = p + 120;
+            do {
+                u32 tmp[8];
+                __builtin_memcpy(tmp, p, 32);
+                __builtin_memcpy(p + 0x1000, tmp, 32);
+            } while (p != last && (p += 8) != 0);
         }
         page += 0x200;
         mask >>= 1;
-    }
+    } while (page != end);
     D_80098868 = 0;
 }
```

### inline-eight-words

40/1725, 152/152 B. Inline the eight-load/eight-store copy body ahead of the page-end comparison. Keep each destination 0x4000 beyond its source, with independent end pointers for the two loops.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -121,13 +121,32 @@
     u32 mask = D_80098868;
     u8 *page = D_800AD168;
-    s32 i;
-
-    for (i = 0; i < 32; i++) {
+    u8 *end = page + 0x4000;
+
+    do {
         if (mask & 1) {
-            func_800176DC(page, page + 0x4000, 0x10);
+            u32 *p = (u32 *)page;
+            u32 *last = p + 120;
+            do {
+                u32 w0 = p[0];
+                u32 w1 = p[1];
+                u32 w2 = p[2];
+                u32 w3 = p[3];
+                u32 w4 = p[4];
+                u32 w5 = p[5];
+                u32 w6 = p[6];
+                u32 w7 = p[7];
+                p[4096] = w0;
+                p[4097] = w1;
+                p[4098] = w2;
+                p[4099] = w3;
+                p[4100] = w4;
+                p[4101] = w5;
+                p[4102] = w6;
+                p[4103] = w7;
+            } while (p != last && (p += 8) != 0);
         }
         page += 0x200;
         mask >>= 1;
-    }
+    } while (page != end);
     D_80098868 = 0;
 }
```

### page-end-cursor

40/3551, 112/152 B. Use the original source end as the 32-page termination guard at +198, keeping the single snapshot of the mask.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -121,7 +121,7 @@
     u32 mask = D_80098868;
     u8 *page = D_800AD168;
-    s32 i;
-
-    for (i = 0; i < 32; i++) {
+    u8 *end = page + 0x4000;
+
+    do {
         if (mask & 1) {
             func_800176DC(page, page + 0x4000, 0x10);
@@ -129,5 +129,5 @@
         page += 0x200;
         mask >>= 1;
-    }
+    } while (page != end);
     D_80098868 = 0;
 }
```

## Sound_mixer_step

### bounded-slot-end

101/1743, 1024/1024 B. The sequence loop uses both the mode address and its containing slot across a library call. Unify the accesses on the actual array, or shorten the preset pointer lifetime after the loop.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2152,8 +2152,8 @@
     }
     sl = D_80098AF8;
-    for (i = 0; i < 4; i++, sl++) {
-        if (sl->acc != -1 && D_80098AFA[i * 8] != -1) {
+    for (; sl != D_80098AF8 + 4; sl++) {
+        if (sl->acc != -1 && sl->mode != -1) {
             v = (s16)s->levelA * (s16)s->fade12 / 127;
-            if (D_80098AFA[i * 8] == 0) {
+            if (sl->mode == 0) {
                 func_80070634(sl->acc, v, v);
             } else {
```

### mode-on-owner

85/693, 1024/1024 B. The sequence loop uses both the mode address and its containing slot across a library call. Unify the accesses on the actual array, or shorten the preset pointer lifetime after the loop.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2153,7 +2153,7 @@
     sl = D_80098AF8;
     for (i = 0; i < 4; i++, sl++) {
-        if (sl->acc != -1 && D_80098AFA[i * 8] != -1) {
+        if (sl->acc != -1 && sl->mode != -1) {
             v = (s16)s->levelA * (s16)s->fade12 / 127;
-            if (D_80098AFA[i * 8] == 0) {
+            if (sl->mode == 0) {
                 func_80070634(sl->acc, v, v);
             } else {
```

### switch-local-preset

90/1208, 1036/1024 B. The sequence loop uses both the mode address and its containing slot across a library call. Unify the accesses on the actual array, or shorten the preset pointer lifetime after the loop.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2153,7 +2153,7 @@
     sl = D_80098AF8;
     for (i = 0; i < 4; i++, sl++) {
-        if (sl->acc != -1 && D_80098AFA[i * 8] != -1) {
+        if (sl->acc != -1 && sl->mode != -1) {
             v = (s16)s->levelA * (s16)s->fade12 / 127;
-            if (D_80098AFA[i * 8] == 0) {
+            if (sl->mode == 0) {
                 func_80070634(sl->acc, v, v);
             } else {
@@ -2168,8 +2168,9 @@
     }
     s->reservedPrev = s->reserved;
-    rev = PS1_KUSEG_P(u8, s->reverb); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
+    /* preset is fetched in the active switch arm */ /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
     switch (s->reverbStep) {
     case 0:
         if (s->reverb != s->reverbCur) {
+            rev = PS1_KUSEG_P(u8, s->reverb);
             SsUtSetReverbType(rev[0]);
             SsUtReverbOn();
@@ -2181,4 +2182,5 @@
         s->reverbWait--;
         if (s->reverbWait == 0) {
+            rev = PS1_KUSEG_P(u8, s->reverb);
             if (rev[0] != 0) {
                 SsUtSetReverbDepth(rev[2], rev[2]);
```

### two-slot-owners

53/880, 1032/1024 B. The sequence loop uses both the mode address and its containing slot across a library call. Unify the accesses on the actual array, or shorten the preset pointer lifetime after the loop.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2153,7 +2153,7 @@
     sl = D_80098AF8;
     for (i = 0; i < 4; i++, sl++) {
-        if (sl->acc != -1 && D_80098AFA[i * 8] != -1) {
+        if (sl->acc != -1 && D_80098AF8[i].mode != -1) {
             v = (s16)s->levelA * (s16)s->fade12 / 127;
-            if (D_80098AFA[i * 8] == 0) {
+            if (D_80098AF8[i].mode == 0) {
                 func_80070634(sl->acc, v, v);
             } else {
```

## Nearobj_collide_pairs

### class-bit-test

68/3813, 420/416 B. At fc–114 the target consumes the two link words together. Express the high-byte condition as a range of unsigned differences and compare two independent changes to the class-mask and keep initialization.

```diff
--- a/src/main/game_8003450C.c
+++ b/src/main/game_8003450C.c
@@ -53,5 +53,5 @@
             u32 cj = *(u16 *)(D_800A2F4E + j * 12) >> 13;

-            if (((D_80097D00[ci] << cj) & 0x80) == 0) {
+            if ((D_80097D00[ci] & (0x80u >> cj)) == 0) {
                 continue;
             }
```

### initialize-with-memset

51/3140, 416/416 B. At fc–114 the target consumes the two link words together. Express the high-byte condition as a range of unsigned differences and compare two independent changes to the class-mask and keep initialization.

```diff
--- a/src/main/game_8003450C.c
+++ b/src/main/game_8003450C.c
@@ -47,5 +47,5 @@
     }
     Draw_elapsed_pool48_or_nearobj_pick[0] = (VSync(1) - Draw_timer_last[0]) & 0xFFFF;
-    keep[0] = keep[1] = keep[2] = keep[3] = 0;
+    memset(keep, 0, sizeof(keep));
     for (i = 0; i < n - 1; i++) {
         for (j = i + 1; j < n; j++) {
```

### link-difference-range

58/2463, 428/416 B. At fc–114 the target consumes the two link words together. Express the high-byte condition as a range of unsigned differences and compare two independent changes to the class-mask and keep initialization.

```diff
--- a/src/main/game_8003450C.c
+++ b/src/main/game_8003450C.c
@@ -56,5 +56,5 @@
                 continue;
             }
-            if ((*(u32 *)(D_800A2F4E + 2 + i * 12) >> 24) == (*(u32 *)(D_800A2F4E + 2 + j * 12) >> 24)) {
+            if ((*(u32 *)(D_800A2F4E + 2 + i * 12) ^ *(u32 *)(D_800A2F4E + 2 + j * 12)) < (1u << 24)) {
                 continue;
             }
```

## Stage_idx_apply_choices

### idx-chunk-cursor

125/5132, 956/1068 B. Use the registered request-byte pair and the declared IdxRecord.d at +6 in the 16-slot walk. Compare the saved table counter versus row cursor without a casted halfword store.

```diff
--- a/src/main/game_80037534.c
+++ b/src/main/game_80037534.c
@@ -1875,6 +1875,7 @@
     u32 bits;
     s32 *base;
-
-    if (Stage_downtown_setup_request[0] != 0 || Stage_city_hall_setup_request[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    IdxRecord *row;
+
+    if (PS1_GET_BYTE_PAIR_HALF(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
     }
@@ -1916,6 +1917,6 @@
     for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
         bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+        for (j = 0, row = &((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i]; j < 16; j++, row++) {
+            if (row->node == 0) {
                 return;
             }
@@ -1923,24 +1924,24 @@
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    row->d = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    row->d = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, row->node) & 0xFFFF0000) == 0x81000000) {
+                        row->node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, row->node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        row->node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, row->node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
                     break;
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    row->d = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, row->node) & 0xFFFF0000) == 0x81000000) {
+                        row->node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, row->node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        row->node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, row->node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
                     break;
```

### idx-loop-bits

88/2782, 1080/1068 B. Use the registered request-byte pair and the declared IdxRecord.d at +6 in the 16-slot walk. Compare the saved table counter versus row cursor without a casted halfword store.

```diff
--- a/src/main/game_80037534.c
+++ b/src/main/game_80037534.c
@@ -1876,5 +1876,5 @@
     s32 *base;

-    if (Stage_downtown_setup_request[0] != 0 || Stage_city_hall_setup_request[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
     }
@@ -1916,15 +1916,15 @@
     for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops (see above) */
         bits = base[i >> 4];
-        for (j = 0; j < 16; j++) {
+        for (j = 0; j < 16; j++, bits >>= 2) {
             if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
                 return;
             }
             if (i + j != 0) {
-                switch ((bits >> (j * 2)) & 3) {
+                switch (bits & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
+                    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d = 100;
                     if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                         ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
@@ -1936,5 +1936,5 @@
                     break;
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
+                    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d = 200;
                     if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                         ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
```

### idx-row-owner

109/4012, 1048/1068 B. Use the registered request-byte pair and the declared IdxRecord.d at +6 in the 16-slot walk. Compare the saved table counter versus row cursor without a casted halfword store.

```diff
--- a/src/main/game_80037534.c
+++ b/src/main/game_80037534.c
@@ -1876,5 +1876,5 @@
     s32 *base;

-    if (Stage_downtown_setup_request[0] != 0 || Stage_city_hall_setup_request[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
     }
@@ -1917,5 +1917,6 @@
         bits = base[i >> 4];
         for (j = 0; j < 16; j++) {
-            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
+            IdxRecord *row = &((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j];
+            if (row->node == 0) {
                 return;
             }
@@ -1923,24 +1924,24 @@
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    row->d = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    row->d = 100;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, row->node) & 0xFFFF0000) == 0x81000000) {
+                        row->node =
+                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, row->node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        row->node =
+                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, row->node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
                     break;
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
-                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                    row->d = 200;
+                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, row->node) & 0xFFFF0000) == 0x81000000) {
+                        row->node =
+                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, row->node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     } else {
-                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
-                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
+                        row->node =
+                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, row->node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                     }
                     break;
```

### idx-separate-halfword

93/1662, 1060/1068 B. Use the registered request-byte pair and the declared IdxRecord.d at +6 in the 16-slot walk. Compare the saved table counter versus row cursor without a casted halfword store.

```diff
--- a/src/main/game_80037534.c
+++ b/src/main/game_80037534.c
@@ -1876,5 +1876,5 @@
     s32 *base;

-    if (Stage_downtown_setup_request[0] != 0 || Stage_city_hall_setup_request[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
     }
@@ -1917,4 +1917,5 @@
         bits = base[i >> 4];
         for (j = 0; j < 16; j++) {
+            u16 *status = &((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d;
             if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
                 return;
@@ -1923,8 +1924,8 @@
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    *status = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
+                    *status = 100;
                     if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                         ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
@@ -1936,5 +1937,5 @@
                     break;
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
+                    *status = 200;
                     if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                         ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
```

### idx-typed-status-field

82/2402, 1084/1068 B. Use the registered request-byte pair and the declared IdxRecord.d at +6 in the 16-slot walk. Compare the saved table counter versus row cursor without a casted halfword store.

```diff
--- a/src/main/game_80037534.c
+++ b/src/main/game_80037534.c
@@ -1876,5 +1876,5 @@
     s32 *base;

-    if (Stage_downtown_setup_request[0] != 0 || Stage_city_hall_setup_request[0] != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
+    if (PS1_GET_BYTE_PAIR_HALF(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0]) != 0) { /* the asm reads the two request bytes with one lhu (no read macro on this branch yet: FUNCTIONAL only) */
         Stage_choice_setup();
     }
@@ -1923,8 +1923,8 @@
                 switch ((bits >> (j * 2)) & 3) {
                 case 0:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
+                    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d = 0;
                     break;
                 case 1:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
+                    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d = 100;
                     if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                         ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
@@ -1936,5 +1936,5 @@
                     break;
                 case 2:
-                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
+                    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].d = 200;
                     if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                         ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
```

## Start_pair_digits_draw

### digit-after-guard

61/5260, 252/236 B. Calculate the remainder only for emitted digits, inside the visibility arm, to shorten its live range across the guard.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -1743,6 +1743,7 @@
     u32 position = xy + (u32)rightmost * 7;
     for (i = rightmost; i >= 0; i--) {
-        s32 digit = value % 10;
+
         if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
+            s32 digit = value % 10;
             u32 *packet = PS1_P(u32, prim);
             catPrim(packet, packet + 5);
```

### leading-zero-input

53/4005, 248/236 B. Retain the incoming value and drive the decimal loop with a distinct signed working copy at the initial count check.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -1740,9 +1740,10 @@
 u32 Start_pair_digits_draw(u32 prim, u32 xy, s32 value, s32 flags) {
     s32 rightmost = (flags & 0xFF) - 1;
+    s32 number = value;
     s32 i;
     u32 position = xy + (u32)rightmost * 7;
     for (i = rightmost; i >= 0; i--) {
-        s32 digit = value % 10;
-        if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
+        s32 digit = number % 10;
+        if (!((i != rightmost || (flags & 0x200)) && number == 0 && (flags & 0x100))) {
             u32 *packet = PS1_P(u32, prim);
             catPrim(packet, packet + 5);
@@ -1755,5 +1756,5 @@
         }
         position -= 7;
-        value /= 10;
+        number /= 10;
     }
     return prim;
```

### one-tag-store

66/3645, 252/236 B. Use the project combined packet tag/length macro at the conditional write to shorten the tag dependency chain.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -1746,6 +1746,5 @@
         if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
             u32 *packet = PS1_P(u32, prim);
-            catPrim(packet, packet + 5);
-            setlen(packet, 4);
+            catPrimLen(packet, packet + 5, 4);
             packet[1] = 0x64808080;
             packet[2] = position;
```

### texture-before-extent

55/3750, 248/236 B. Move the sprite extent store immediately after the digit texture, testing the observed texture packet schedule.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -1750,6 +1750,6 @@
             packet[1] = 0x64808080;
             packet[2] = position;
+            packet[3] = 0x3E82C000u | ((u32)digit * 8);
             packet[4] = 0x80006;
-            packet[3] = 0x3E82C000u | ((u32)digit * 8);
             prim += 20;
         }
```

## Actor_pools_update_distances

### select-distance-output

97/6450, 536/552 B. At 77c–7a0 and the +80/+84 distance stores the expected code keeps the player coordinates in registers while traversing each pool. Split that coordinate snapshot or shorten live distance/result-address lifetimes, preserving the threshold.

```diff
--- a/src/main/game_800358F0.c
+++ b/src/main/game_800358F0.c
@@ -234,6 +234,6 @@
                     s32 dz = (r->pos.z - at.z) >> 1;
                     u32 d = (u32)(dx * dx) + (u32)(dz * dz);
-                    if (d > 0x10000000) r->distance[p] = -1;
-                    else r->distance[p] = d << 2;
+                    u32 *out = &r->distance[p];
+                    *out = d > 0x10000000 ? (u32)-1 : d << 2;
                 }
             }
@@ -247,6 +247,6 @@
                     s32 dz = (r->pos.z - at.z) >> 1;
                     u32 d = (u32)(dx * dx) + (u32)(dz * dz);
-                    if (d > 0x10000000) r->distance[p] = -1;
-                    else r->distance[p] = d << 2;
+                    u32 *out = &r->distance[p];
+                    *out = d > 0x10000000 ? (u32)-1 : d << 2;
                 }
             }
@@ -260,6 +260,6 @@
                     s32 dz = (r->pos.z - at.z) >> 1;
                     u32 d = (u32)(dx * dx) + (u32)(dz * dz);
-                    if (d > 0x10000000) r->distance[p] = -1;
-                    else r->distance[p] = d << 2;
+                    u32 *out = &r->distance[p];
+                    *out = d > 0x10000000 ? (u32)-1 : d << 2;
                 }
             }
```

### signed-origin-components

102/5015, 464/552 B. At 77c–7a0 and the +80/+84 distance stores the expected code keeps the player coordinates in registers while traversing each pool. Split that coordinate snapshot or shorten live distance/result-address lifetimes, preserving the threshold.

```diff
--- a/src/main/game_800358F0.c
+++ b/src/main/game_800358F0.c
@@ -225,5 +225,6 @@
     s32 p, i;
     for (p = 0; p < 2; ++p) {
-        StgPos at = players[p].pos;
+        s32 px = players[p].pos.x;
+        s32 pz = players[p].pos.z;
         {
             Pool16 *next = (Pool16 *)D_8009F108;
@@ -231,6 +232,6 @@
                 Pool16 *r = next++;
                 if (r->flags | 1) {
-                    s32 dx = (r->pos.x - at.x) >> 1;
-                    s32 dz = (r->pos.z - at.z) >> 1;
+                    s32 dx = (r->pos.x - px) >> 1;
+                    s32 dz = (r->pos.z - pz) >> 1;
                     u32 d = (u32)(dx * dx) + (u32)(dz * dz);
                     if (d > 0x10000000) r->distance[p] = -1;
@@ -244,6 +245,6 @@
                 Pool4 *r = next++;
                 if (r->flags | 1) {
-                    s32 dx = (r->pos.x - at.x) >> 1;
-                    s32 dz = (r->pos.z - at.z) >> 1;
+                    s32 dx = (r->pos.x - px) >> 1;
+                    s32 dz = (r->pos.z - pz) >> 1;
                     u32 d = (u32)(dx * dx) + (u32)(dz * dz);
                     if (d > 0x10000000) r->distance[p] = -1;
@@ -257,6 +258,6 @@
                 Pool32 *r = next++;
                 if (r->flags | 1) {
-                    s32 dx = (r->pos.x - at.x) >> 1;
-                    s32 dz = (r->pos.z - at.z) >> 1;
+                    s32 dx = (r->pos.x - px) >> 1;
+                    s32 dz = (r->pos.z - pz) >> 1;
                     u32 d = (u32)(dx * dx) + (u32)(dz * dz);
                     if (d > 0x10000000) r->distance[p] = -1;
```

### snapshot-position-last

102/5015, 464/552 B. At 77c–7a0 and the +80/+84 distance stores the expected code keeps the player coordinates in registers while traversing each pool. Split that coordinate snapshot or shorten live distance/result-address lifetimes, preserving the threshold.

```diff
--- a/src/main/game_800358F0.c
+++ b/src/main/game_800358F0.c
@@ -225,5 +225,7 @@
     s32 p, i;
     for (p = 0; p < 2; ++p) {
-        StgPos at = players[p].pos;
+        const StgPos *from = &players[p].pos;
+        s32 pz = from->z;
+        s32 px = from->x;
         {
             Pool16 *next = (Pool16 *)D_8009F108;
@@ -231,6 +233,6 @@
                 Pool16 *r = next++;
                 if (r->flags | 1) {
-                    s32 dx = (r->pos.x - at.x) >> 1;
-                    s32 dz = (r->pos.z - at.z) >> 1;
+                    s32 dx = (r->pos.x - px) >> 1;
+                    s32 dz = (r->pos.z - pz) >> 1;
                     u32 d = (u32)(dx * dx) + (u32)(dz * dz);
                     if (d > 0x10000000) r->distance[p] = -1;
@@ -244,6 +246,6 @@
                 Pool4 *r = next++;
                 if (r->flags | 1) {
-                    s32 dx = (r->pos.x - at.x) >> 1;
-                    s32 dz = (r->pos.z - at.z) >> 1;
+                    s32 dx = (r->pos.x - px) >> 1;
+                    s32 dz = (r->pos.z - pz) >> 1;
                     u32 d = (u32)(dx * dx) + (u32)(dz * dz);
                     if (d > 0x10000000) r->distance[p] = -1;
@@ -257,6 +259,6 @@
                 Pool32 *r = next++;
                 if (r->flags | 1) {
-                    s32 dx = (r->pos.x - at.x) >> 1;
-                    s32 dz = (r->pos.z - at.z) >> 1;
+                    s32 dx = (r->pos.x - px) >> 1;
+                    s32 dz = (r->pos.z - pz) >> 1;
                     u32 d = (u32)(dx * dx) + (u32)(dz * dz);
                     if (d > 0x10000000) r->distance[p] = -1;
```

### working-squared-distance

96/5735, 492/552 B. At 77c–7a0 and the +80/+84 distance stores the expected code keeps the player coordinates in registers while traversing each pool. Split that coordinate snapshot or shorten live distance/result-address lifetimes, preserving the threshold.

```diff
--- a/src/main/game_800358F0.c
+++ b/src/main/game_800358F0.c
@@ -234,6 +234,7 @@
                     s32 dz = (r->pos.z - at.z) >> 1;
                     u32 d = (u32)(dx * dx) + (u32)(dz * dz);
-                    if (d > 0x10000000) r->distance[p] = -1;
-                    else r->distance[p] = d << 2;
+                    if (d <= 0x10000000) d <<= 2;
+                    else d = (u32)-1;
+                    r->distance[p] = d;
                 }
             }
@@ -247,6 +248,7 @@
                     s32 dz = (r->pos.z - at.z) >> 1;
                     u32 d = (u32)(dx * dx) + (u32)(dz * dz);
-                    if (d > 0x10000000) r->distance[p] = -1;
-                    else r->distance[p] = d << 2;
+                    if (d <= 0x10000000) d <<= 2;
+                    else d = (u32)-1;
+                    r->distance[p] = d;
                 }
             }
@@ -260,6 +262,7 @@
                     s32 dz = (r->pos.z - at.z) >> 1;
                     u32 d = (u32)(dx * dx) + (u32)(dz * dz);
-                    if (d > 0x10000000) r->distance[p] = -1;
-                    else r->distance[p] = d << 2;
+                    if (d <= 0x10000000) d <<= 2;
+                    else d = (u32)-1;
+                    r->distance[p] = d;
                 }
             }
```

## Start_strip_digits_draw

### digit-after-guard

63/4455, 256/240 B. Calculate the remainder only for emitted digits, inside the visibility arm, to shorten its live range across the guard.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -1676,7 +1676,8 @@

     for (i = n; i >= 0; i--) {
-        s32 digit = value % 10;
+

         if (!((i != n || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
+            s32 digit = value % 10;
             catPrim(prim_ptr, prim_ptr + 5);
             setlen(prim_ptr, 4);
```

### leading-zero-input

61/3685, 252/240 B. Retain the incoming value and drive the decimal loop with a distinct signed working copy at the initial count check.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -1673,10 +1673,11 @@
     u32 *prim_ptr = PS1_P(u32, prim);
     s32 n = (flags & 0xFF) - 1;
+    s32 number = value;
     s32 i;

     for (i = n; i >= 0; i--) {
-        s32 digit = value % 10;
-
-        if (!((i != n || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
+        s32 digit = number % 10;
+
+        if (!((i != n || (flags & 0x200)) && number == 0 && (flags & 0x100))) {
             catPrim(prim_ptr, prim_ptr + 5);
             setlen(prim_ptr, 4);
@@ -1687,5 +1688,5 @@
             prim_ptr += 5;
         }
-        value /= 10;
+        number /= 10;
     }
     return PS1_A(prim_ptr);
```

### one-tag-store

64/2760, 256/240 B. Use the project combined packet tag/length macro at the conditional write to shorten the tag dependency chain.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -1679,6 +1679,5 @@

         if (!((i != n || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
-            catPrim(prim_ptr, prim_ptr + 5);
-            setlen(prim_ptr, 4);
+            catPrimLen(prim_ptr, prim_ptr + 5, 4);
             prim_ptr[1] = 0x64808080;
             prim_ptr[2] = xy + i * 7;
```

### texture-before-extent

61/3115, 252/240 B. Move the sprite extent store immediately after the digit texture, testing the observed texture packet schedule.

```diff
--- a/src/main/game_8005ECE0.c
+++ b/src/main/game_8005ECE0.c
@@ -1683,6 +1683,6 @@
             prim_ptr[1] = 0x64808080;
             prim_ptr[2] = xy + i * 7;
+            prim_ptr[3] = (digit * 8 + 0x60) | 0x3E75B000;
             prim_ptr[4] = 0x80008;
-            prim_ptr[3] = (digit * 8 + 0x60) | 0x3E75B000;
             prim_ptr += 5;
         }
```

## Cd_state_read_range

### linked-filter-pair

61/1155, 680/688 B. Make the two actual stack parameter arrays or the request fields a single lifetime at state 2. The switch form also exposes state 1/2/3 fallthrough directly without any alternate buffer-address extern.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2457,6 +2457,5 @@
  * drive that does not report reading within 0x96 polls sets error flag 0x10. D_800988C0 is the flag the CD callbacks set (volatile). */
 void Cd_state_read_range(void) {
-    u8 pos[8];
-    u8 filter[2];
+    struct { u8 pos[8]; u8 filter[2]; } args;
     s16 i;
     s32 state = Cd_state;
@@ -2499,11 +2498,11 @@
         CdRequest *req = CD_CUR();

-        filter[0] = 1;
-        filter[1] = ((u32)req->arg8 >> 24) & 0x1F; /* the 5-bit filter: byte +0xB */
+        args.filter[0] = 1;
+        args.filter[1] = ((u32)req->arg8 >> 24) & 0x1F; /* the 5-bit filter: byte +0xB */
         /* the offsets are the low 24 bits of +8 and +C: masked, so never negative */
         D_800989B0 = Cd_file_table[req->file].lba + (req->argC & 0xFFFFFF);
-        CdIntToPos(Cd_file_table[req->file].lba + (req->arg8 & 0xFFFFFF), pos);
-        Cd_control_b_retry(0xD, filter, Cd_result);
-        Cd_control_b_retry(2, pos, Cd_result);
+        CdIntToPos(Cd_file_table[req->file].lba + (req->arg8 & 0xFFFFFF), args.pos);
+        Cd_control_b_retry(0xD, args.filter, Cd_result);
+        Cd_control_b_retry(2, args.pos, Cd_result);
         Cd_control_b_retry(0x1B, NULL, Cd_result);
         Cd_state_ticks = 0;
```

### mask-both-offsets

78/2420, 680/688 B. Make the two actual stack parameter arrays or the request fields a single lifetime at state 2. The switch form also exposes state 1/2/3 fallthrough directly without any alternate buffer-address extern.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2499,9 +2499,12 @@
         CdRequest *req = CD_CUR();

+        u32 start_offset = req->arg8 & 0xFFFFFF;
+        u32 end_offset = req->argC & 0xFFFFFF;
+
         filter[0] = 1;
         filter[1] = ((u32)req->arg8 >> 24) & 0x1F; /* the 5-bit filter: byte +0xB */
         /* the offsets are the low 24 bits of +8 and +C: masked, so never negative */
-        D_800989B0 = Cd_file_table[req->file].lba + (req->argC & 0xFFFFFF);
-        CdIntToPos(Cd_file_table[req->file].lba + (req->arg8 & 0xFFFFFF), pos);
+        D_800989B0 = Cd_file_table[req->file].lba + end_offset;
+        CdIntToPos(Cd_file_table[req->file].lba + start_offset, pos);
         Cd_control_b_retry(0xD, filter, Cd_result);
         Cd_control_b_retry(2, pos, Cd_result);
```

### state-fallthrough-switch

65/1760, 704/688 B. Make the two actual stack parameter arrays or the request fields a single lifetime at state 2. The switch form also exposes state 1/2/3 fallthrough directly without any alternate buffer-address extern.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2462,18 +2462,7 @@
     s32 state = Cd_state;

-    if (state == 1) {
-        goto c1;
-    }
-    if (state == 0) {
-        goto c0;
-    }
-    if (state == 2) {
-        goto c2;
-    }
-    if (state == 3) {
-        goto c3;
-    }
-    return;
-c0:
+    switch (state) {
+    default: return;
+    case 0:
     if (D_80098964 == 0) {
         Cd_pause_drive();
@@ -2481,5 +2470,5 @@
     D_800988D0 = 2;
     Cd_state += 1;
-c1:
+    case 1:
     if (D_80098964 == 0) {
         return;
@@ -2488,5 +2477,5 @@
     Cd_set_mode(0xC8);
     Cd_state += 1;
-c2:
+    case 2:
     if (Cd_state_ticks != 0) {
         Cd_state_ticks -= 1;
@@ -2511,5 +2500,5 @@
     }
     Cd_state += 1;
-c3:
+    case 3:
     if (!(Cd_last_status[0] & 0x20)) {
         Cd_state_ticks += 1;
@@ -2525,4 +2514,5 @@
     D_800AD142[0] &= 0x7FFF;
     Cd_request_finish();
+    }
 }
 #else
```

## func_8002C8CC

### slot-after-probe

66/3007, 284/324 B. Give the first store an indexed owner. Materialize the full slot after the optional height probe for the remaining five fields, preserving late actor/count reloads.

```diff
--- a/src/main/game_8002C794.c
+++ b/src/main/game_8002C794.c
@@ -94,5 +94,6 @@

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        QueueRec *slot;
+        D_800ACE00[n].f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
             h = *(s16 *)(actor + 0x16); /* PS1-layout */
@@ -106,13 +107,14 @@
             }
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        slot = &D_800ACE00[n];
+        slot->f2 = h;
+        slot->f4 = *(u16 *)(actor + 0x18); /* PS1-layout */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
+        slot->f8 = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
+        slot->f6 = (w56 & 0xFFF) | (((u32)div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        slot->fA = h - w16;
     }
 }
```

### unsigned-pack

61/2332, 312/324 B. Form the packed upper nibble entirely in unsigned arithmetic. Only input bits 6..9 survive the halfword store, including for a negative spread.

```diff
--- a/src/main/game_8002C794.c
+++ b/src/main/game_8002C794.c
@@ -111,5 +111,5 @@
         D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
+        D_800ACE06[n * 6] = (w56 & 0xFFF) | (((u32)div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
```

### whole-slot-unsigned-pack

65/3316, 268/324 B. Keep the slot as the actual twelve-byte record across the probe; avoid the overlapping field externs and use a defined unsigned packed shift.

```diff
--- a/src/main/game_8002C794.c
+++ b/src/main/game_8002C794.c
@@ -94,5 +94,6 @@

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        QueueRec *slot = &D_800ACE00[n];
+        slot->f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
             h = *(s16 *)(actor + 0x16); /* PS1-layout */
@@ -106,13 +107,13 @@
             }
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        slot->f2 = h;
+        slot->f4 = *(u16 *)(actor + 0x18); /* PS1-layout */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
+        slot->f8 = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
+        slot->f6 = (w56 & 0xFFF) | (((u32)div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        slot->fA = h - w16;
     }
 }
```

## Camera_build_eye

### direct-component-results

63/2503, 364/368 B. At 7ac–7d8 target interleaves the component snapshots with independent loads. Change only the position and order of the direct result stores; keep the deliberate defined fourth word unchanged.

```diff
--- a/src/main/game_8001DDE4.c
+++ b/src/main/game_8001DDE4.c
@@ -318,9 +318,6 @@

     if (Camera_follow_actor == 0) {
-        s32 x = Camera_motion_pos_x + Camera_view_offset_x;
-        s32 y = Camera_motion_pos_y[0] + D_800BC7D4;
-
-        eye[0] = x >> 16;
-        eye[1] = y >> 16;
+        eye[0] = (Camera_motion_pos_x + Camera_view_offset_x) >> 16;
+        eye[1] = (Camera_motion_pos_y[0] + D_800BC7D4) >> 16;
         eye_z_fixed = Camera_motion_pos_z + Camera_view_offset_z;
     } else {
```

### optional-offsets-first

63/2508, 364/368 B. At 7ac–7d8 target interleaves the component snapshots with independent loads. Change only the position and order of the direct result stores; keep the deliberate defined fourth word unchanged.

```diff
--- a/src/main/game_8001DDE4.c
+++ b/src/main/game_8001DDE4.c
@@ -318,10 +318,7 @@

     if (Camera_follow_actor == 0) {
-        s32 x = Camera_motion_pos_x + Camera_view_offset_x;
-        s32 y = Camera_motion_pos_y[0] + D_800BC7D4;
-
-        eye[0] = x >> 16;
-        eye[1] = y >> 16;
-        eye_z_fixed = Camera_motion_pos_z + Camera_view_offset_z;
+        eye[0] = (Camera_view_offset_x + Camera_motion_pos_x) >> 16;
+        eye[1] = (D_800BC7D4 + Camera_motion_pos_y[0]) >> 16;
+        eye_z_fixed = Camera_view_offset_z + Camera_motion_pos_z;
     } else {
         u8 *t = PS1_P(u8, Scene_slot_actors[Camera_follow_slot]);
```

### z-store-inside-branches

37/1564, 368/368 B. At 7ac–7d8 target interleaves the component snapshots with independent loads. Change only the position and order of the direct result stores; keep the deliberate defined fourth word unchanged.

```diff
--- a/src/main/game_8001DDE4.c
+++ b/src/main/game_8001DDE4.c
@@ -318,10 +318,7 @@

     if (Camera_follow_actor == 0) {
-        s32 x = Camera_motion_pos_x + Camera_view_offset_x;
-        s32 y = Camera_motion_pos_y[0] + D_800BC7D4;
-
-        eye[0] = x >> 16;
-        eye[1] = y >> 16;
-        eye_z_fixed = Camera_motion_pos_z + Camera_view_offset_z;
+        eye[0] = (Camera_motion_pos_x + Camera_view_offset_x) >> 16;
+        eye[1] = (Camera_motion_pos_y[0] + D_800BC7D4) >> 16;
+        eye[2] = (Camera_motion_pos_z + Camera_view_offset_z) >> 16;
     } else {
         u8 *t = PS1_P(u8, Scene_slot_actors[Camera_follow_slot]);
@@ -333,6 +330,6 @@
         eye_z_fixed = *(s32 *)(t + 0x24) + Camera_follow_offset_z; /* PS1-layout */
         Camera_motion_pos_z = eye_z_fixed;
-    }
-    eye[2] = eye_z_fixed >> 16;
+        eye[2] = eye_z_fixed >> 16;
+    }
     if (obj[8] == 0) {
         Camera_set_orbit_view(eye, *(s16 *)(obj + 0x4A), *(s16 *)(obj + 0x42), *(s16 *)(obj + 0x46)); /* PS1-layout */
```

## Shadow_queue_actor_unclamped

### slot-after-probe

66/2935, 276/312 B. Give the first store an indexed owner. Materialize the full slot after the optional height probe for the remaining five fields, preserving late actor/count reloads.

```diff
--- a/src/main/game_8002C794.c
+++ b/src/main/game_8002C794.c
@@ -58,5 +58,6 @@

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        QueueRec *slot;
+        D_800ACE00[n].f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
             h = *(s16 *)(actor + 0x16); /* PS1-layout */
@@ -64,16 +65,17 @@
             h = func_80048E6C(actor);
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        slot = &D_800ACE00[n];
+        slot->f2 = h;
+        slot->f4 = *(u16 *)(actor + 0x18); /* PS1-layout */
         /* the original's order of loads and stores (they can overlap when actor lies in the queue or on the count): +0x56 and +0x116 before the store
          * of +8, the count read before the store of +6, +0x16 read after it and before the count's store */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
         w116 = *(u16 *)(actor + 0x116); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
+        slot->f8 = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
+        slot->f6 = ((w56 - w116) & 0xFFF) | (((u32)div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        slot->fA = h - w16;
     }
 }
```

### unsigned-pack

64/2365, 304/312 B. Form the packed upper nibble entirely in unsigned arithmetic. Only input bits 6..9 survive the halfword store, including for a negative spread.

```diff
--- a/src/main/game_8002C794.c
+++ b/src/main/game_8002C794.c
@@ -72,5 +72,5 @@
         D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
+        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | (((u32)div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
```

### whole-slot-unsigned-pack

67/3009, 256/312 B. Keep the slot as the actual twelve-byte record across the probe; avoid the overlapping field externs and use a defined unsigned packed shift.

```diff
--- a/src/main/game_8002C794.c
+++ b/src/main/game_8002C794.c
@@ -58,5 +58,6 @@

     if (n < 0x40) {
-        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
+        QueueRec *slot = &D_800ACE00[n];
+        slot->f0 = *(u16 *)(actor + 0x14); /* PS1-layout */
         if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
             h = *(s16 *)(actor + 0x16); /* PS1-layout */
@@ -64,16 +65,16 @@
             h = func_80048E6C(actor);
         }
-        D_800ACE02[n * 6] = h;
-        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
+        slot->f2 = h;
+        slot->f4 = *(u16 *)(actor + 0x18); /* PS1-layout */
         /* the original's order of loads and stores (they can overlap when actor lies in the queue or on the count): +0x56 and +0x116 before the store
          * of +8, the count read before the store of +6, +0x16 read after it and before the count's store */
         w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
         w116 = *(u16 *)(actor + 0x116); /* PS1-layout */
-        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
+        slot->f8 = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
         cnt = D_800987D8_view[0];
-        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
+        slot->f6 = ((w56 - w116) & 0xFFF) | (((u32)div64 >> 6) << 12);
         w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
         D_800987D8_view[0] = cnt + 1;
-        D_800ACE0A[n * 6] = h - w16;
+        slot->fA = h - w16;
     }
 }
```

## func_8002EA50

### choose-player-base

69/2450, 1096/1088 B. At 1a50–1a74 the saved list and player bases exchange, and at 1b94 the player cursor has a different bias. Isolate the cursor scope, branch-select its base, or advance the original byte list.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -956,8 +956,5 @@
             if (place != 0) {
                 Pool_player_in_use[0] |= (1u << 31) >> r->h2.b[1];
-                pl = D_800B51B0 + 0x5F4; /* PS1-layout: the second player record */
-                if (r->h2.b[1] == 0) {
-                    pl -= 0x5F4;
-                }
+                pl = r->h2.b[1] != 0 ? D_800B51B0 + 0x5F4 : D_800B51B0;
                 q = pl + 0x58; /* PS1-layout: the asm addresses the record from its +0x58 on */
                 pl[0] = r->flag; /* PS1-layout */
```

### declare-player-at-use

68/2245, 1096/1088 B. At 1a50–1a74 the saved list and player bases exchange, and at 1b94 the player cursor has a different bias. Isolate the cursor scope, branch-select its base, or advance the original byte list.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -948,6 +948,4 @@
     SpawnRec *r = (SpawnRec *)list;
     u8 *s;
-    u8 *pl;
-    u8 *q;

     while (r->flag != -1) {
@@ -955,4 +953,5 @@
         case 0x00:
             if (place != 0) {
+                u8 *pl, *q;
                 Pool_player_in_use[0] |= (1u << 31) >> r->h2.b[1];
                 pl = D_800B51B0 + 0x5F4; /* PS1-layout: the second player record */
```

### walk-list-parameter

115/3585, 1092/1088 B. At 1a50–1a74 the saved list and player bases exchange, and at 1b94 the player cursor has a different bias. Isolate the cursor scope, branch-select its base, or advance the original byte list.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -946,10 +946,10 @@
  * any other kind is skipped. A full pool skips the entry. */
 void func_8002EA50(u8 *list, s32 place) {
-    SpawnRec *r = (SpawnRec *)list;
+    SpawnRec *r;
     u8 *s;
     u8 *pl;
     u8 *q;

-    while (r->flag != -1) {
+    while ((r = (SpawnRec *)list)->flag != -1) {
         switch (r->type) {
         case 0x00:
@@ -1032,5 +1032,5 @@
             break;
         }
-        r++;
+        list += sizeof(*r);
     }
 }
```

## Effect_scale_start

### two-word-high-first

88/4441, 900/848 B. Stage both source words in separate exactly four-byte memcpy locals before either child store. This preserves possibly overlapping record contents and tests the extra stack temporary at 0x18.

```diff
--- a/src/main/game_80047318.c
+++ b/src/main/game_80047318.c
@@ -116,18 +116,22 @@
         {
             u8 *child = func_80031618();
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
+            u32 lo, hi; /* both source words are read before either store: the records may overlap */
             if (child != 0) {
                 child[0] = 5; child[2] = 0x80; child[3] = 5;
-                memcpy(position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
-                memcpy(child + 0x38, position, 8); /* PS1-layout: child position +0x38 */
+                __builtin_memcpy(&hi, rec + 0x3C, 4);
+                __builtin_memcpy(&lo, rec + 0x38, 4);
+                __builtin_memcpy(child + 0x38, &lo, 4);
+                __builtin_memcpy(child + 0x3C, &hi, 4);
             }
         }
         {
             u8 *child = func_80031618();
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
+            u32 lo, hi; /* both source words are read before either store: the records may overlap */
             if (child != 0) {
                 child[0] = 5; child[2] = 0x80; child[3] = 6;
-                memcpy(position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
-                memcpy(child + 0x38, position, 8); /* PS1-layout: child position +0x38 */
+                __builtin_memcpy(&hi, rec + 0x3C, 4);
+                __builtin_memcpy(&lo, rec + 0x38, 4);
+                __builtin_memcpy(child + 0x38, &lo, 4);
+                __builtin_memcpy(child + 0x3C, &hi, 4);
             }
         }
```

### two-word-reverse-output

84/4381, 900/848 B. Stage both source words in separate exactly four-byte memcpy locals before either child store. This preserves possibly overlapping record contents and tests the extra stack temporary at 0x18.

```diff
--- a/src/main/game_80047318.c
+++ b/src/main/game_80047318.c
@@ -116,18 +116,22 @@
         {
             u8 *child = func_80031618();
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
+            u32 lo, hi; /* both source words are read before either store: the records may overlap */
             if (child != 0) {
                 child[0] = 5; child[2] = 0x80; child[3] = 5;
-                memcpy(position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
-                memcpy(child + 0x38, position, 8); /* PS1-layout: child position +0x38 */
+                __builtin_memcpy(&lo, rec + 0x38, 4);
+                __builtin_memcpy(&hi, rec + 0x3C, 4);
+                __builtin_memcpy(child + 0x3C, &hi, 4);
+                __builtin_memcpy(child + 0x38, &lo, 4);
             }
         }
         {
             u8 *child = func_80031618();
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
+            u32 lo, hi; /* both source words are read before either store: the records may overlap */
             if (child != 0) {
                 child[0] = 5; child[2] = 0x80; child[3] = 6;
-                memcpy(position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
-                memcpy(child + 0x38, position, 8); /* PS1-layout: child position +0x38 */
+                __builtin_memcpy(&lo, rec + 0x38, 4);
+                __builtin_memcpy(&hi, rec + 0x3C, 4);
+                __builtin_memcpy(child + 0x3C, &hi, 4);
+                __builtin_memcpy(child + 0x38, &lo, 4);
             }
         }
```

### two-word-snapshot

84/4401, 900/848 B. Stage both source words in separate exactly four-byte memcpy locals before either child store. This preserves possibly overlapping record contents and tests the extra stack temporary at 0x18.

```diff
--- a/src/main/game_80047318.c
+++ b/src/main/game_80047318.c
@@ -116,18 +116,22 @@
         {
             u8 *child = func_80031618();
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
+            u32 lo, hi; /* both source words are read before either store: the records may overlap */
             if (child != 0) {
                 child[0] = 5; child[2] = 0x80; child[3] = 5;
-                memcpy(position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
-                memcpy(child + 0x38, position, 8); /* PS1-layout: child position +0x38 */
+                __builtin_memcpy(&lo, rec + 0x38, 4);
+                __builtin_memcpy(&hi, rec + 0x3C, 4);
+                __builtin_memcpy(child + 0x38, &lo, 4);
+                __builtin_memcpy(child + 0x3C, &hi, 4);
             }
         }
         {
             u8 *child = func_80031618();
-            u32 position[2]; /* both source words are read before either store: the records may overlap */
+            u32 lo, hi; /* both source words are read before either store: the records may overlap */
             if (child != 0) {
                 child[0] = 5; child[2] = 0x80; child[3] = 6;
-                memcpy(position, rec + 0x38, 8); /* PS1-layout: parent position +0x38 */
-                memcpy(child + 0x38, position, 8); /* PS1-layout: child position +0x38 */
+                __builtin_memcpy(&lo, rec + 0x38, 4);
+                __builtin_memcpy(&hi, rec + 0x3C, 4);
+                __builtin_memcpy(child + 0x38, &lo, 4);
+                __builtin_memcpy(child + 0x3C, &hi, 4);
             }
         }
```

## Screen_curtain_draw

### advancing-ps1-address

70/3621, 332/324 B. At 193c and 1954 the height is read twice. A saved display slot displaces the target packet registers, and s0 advances by 0x28 at 1988. Isolate address rematerialization, volatile load boundaries, and the order of independent field stores.

```diff
--- a/src/main/game_800155A4.c
+++ b/src/main/game_800155A4.c
@@ -1057,5 +1057,6 @@
     disp_buf = PS1_P(BarDB, D_80098934[0]);
     AddPrim(&disp_buf->ot1, bar);
-    bar = PS1_P(POLY_F4, prim_addr + 0x28); /* the packets are 0x28 bytes apart whatever their size */
+    prim_addr += 0x28;
+    bar = PS1_P(POLY_F4, prim_addr); /* the packets are 0x28 bytes apart whatever their size */

     setlen(bar, 5);
@@ -1074,5 +1075,5 @@
     AddPrim(&disp_buf->ot1, bar);

-    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = prim_addr + 0x50;
+    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = prim_addr + 0x28;
 }
 #else
```

### packet-field-order

74/3919, 328/324 B. At 193c and 1954 the height is read twice. A saved display slot displaces the target packet registers, and s0 advances by 0x28 at 1988. Isolate address rematerialization, volatile load boundaries, and the order of independent field stores.

```diff
--- a/src/main/game_800155A4.c
+++ b/src/main/game_800155A4.c
@@ -1050,6 +1050,6 @@
     bar->y1 = 0;
     bar->x2 = 0;
+    bar->y2 = 0x78 - D_800C1B18;
     bar->x3 = 0x140;
-    bar->y2 = 0x78 - D_800C1B18;
     setRGB0(bar, 0, 0, 0);
     setSemiTrans(bar, 0);
@@ -1062,6 +1062,6 @@
     setcode(bar, 0x28);
     bar->x0 = 0;
+    bar->y0 = D_800C1B18 + 0x77;
     bar->x1 = 0x140;
-    bar->y0 = D_800C1B18 + 0x77;
     setSemiTrans(bar, 0);
     bar->x2 = 0;
```

### volatile-disp-slot

74/3919, 328/324 B. At 193c and 1954 the height is read twice. A saved display slot displaces the target packet registers, and s0 advances by 0x28 at 1988. Isolate address rematerialization, volatile load boundaries, and the order of independent field stores.

```diff
--- a/src/main/game_800155A4.c
+++ b/src/main/game_800155A4.c
@@ -1041,4 +1041,5 @@
     u32 prim_addr = *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)); /* a PS1 address, advanced as it is: the second packet ends at the last byte of RAM at the most */
     POLY_F4 *bar = PS1_P(POLY_F4, prim_addr);
+    u32 volatile *disp_slot = D_80098934;
     BarDB *disp_buf;

@@ -1055,5 +1056,5 @@
     setSemiTrans(bar, 0);
     bar->y3 = 0x78 - D_800C1B18;
-    disp_buf = PS1_P(BarDB, D_80098934[0]);
+    disp_buf = PS1_P(BarDB, *disp_slot);
     AddPrim(&disp_buf->ot1, bar);
     bar = PS1_P(POLY_F4, prim_addr + 0x28); /* the packets are 0x28 bytes apart whatever their size */
@@ -1071,5 +1072,5 @@
     setRGB0(bar, 0, 0, 0);
     bar->y1 = D_800C1B18 + 0x77;
-    disp_buf = PS1_P(BarDB, D_80098934[0]);
+    disp_buf = PS1_P(BarDB, *disp_slot);
     AddPrim(&disp_buf->ot1, bar);

```

### volatile-height

68/5141, 332/324 B. At 193c and 1954 the height is read twice. A saved display slot displaces the target packet registers, and s0 advances by 0x28 at 1988. Isolate address rematerialization, volatile load boundaries, and the order of independent field stores.

```diff
--- a/src/main/game_800155A4.c
+++ b/src/main/game_800155A4.c
@@ -1041,4 +1041,5 @@
     u32 prim_addr = *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)); /* a PS1 address, advanced as it is: the second packet ends at the last byte of RAM at the most */
     POLY_F4 *bar = PS1_P(POLY_F4, prim_addr);
+    volatile u16 *height = &D_800C1B18;
     BarDB *disp_buf;

@@ -1051,8 +1052,8 @@
     bar->x2 = 0;
     bar->x3 = 0x140;
-    bar->y2 = 0x78 - D_800C1B18;
+    bar->y2 = 0x78 - *height;
     setRGB0(bar, 0, 0, 0);
     setSemiTrans(bar, 0);
-    bar->y3 = 0x78 - D_800C1B18;
+    bar->y3 = 0x78 - *height;
     disp_buf = PS1_P(BarDB, D_80098934[0]);
     AddPrim(&disp_buf->ot1, bar);
@@ -1063,5 +1064,5 @@
     bar->x0 = 0;
     bar->x1 = 0x140;
-    bar->y0 = D_800C1B18 + 0x77;
+    bar->y0 = *height + 0x77;
     setSemiTrans(bar, 0);
     bar->x2 = 0;
@@ -1070,5 +1071,5 @@
     bar->y3 = 0xF0;
     setRGB0(bar, 0, 0, 0);
-    bar->y1 = D_800C1B18 + 0x77;
+    bar->y1 = *height + 0x77;
     disp_buf = PS1_P(BarDB, D_80098934[0]);
     AddPrim(&disp_buf->ot1, bar);
```

## Score_records_init

### array-character-displacement

69/1360, 392/396 B. Starting from fnlmain8 sri-asg-after-a, recover the target +0x30 relationship using two Rec16 elements from the same array. Avoid indexing through a pointer to a member of another element.

```diff
--- a/src/main/game_80064060.c
+++ b/src/main/game_80064060.c
@@ -1712,28 +1712,29 @@
  * name Moji_cmd_CE_name_entry commits (Moji_cmd_CC_copy_name_glyphs copies it). */
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

     if (restore == 0) {
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[i] + 4);
+            pb = &Score_records[i].b;
+            pc = &Score_records[i].c;
             Score_records[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             Score_records[i].zero = 0;
         }
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&Score_records[12 + i] + 4);
+            unsigned char *arena = (unsigned char *)&Score_records;
+            Rec16 *record = (Rec16 *)(arena + (9 + i) * sizeof(Rec16));
             Score_records[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            Score_records[12 + i].a = D_80098148[i];
+            pb = &record->b;
+            pc = &Score_records[9 + i].c;
+            qc = &Score_records[12 + i].c;
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            record[3].b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             Score_records[9 + i].zero = 0;
-            Score_records[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             Score_records[12 + i].zero = 0;
         }
```

### index-second-from-first

84/2215, 400/396 B. Starting from fnlmain8 sri-asg-after-a, recover the target +0x30 relationship using two Rec16 elements from the same array. Avoid indexing through a pointer to a member of another element.

```diff
--- a/src/main/game_80064060.c
+++ b/src/main/game_80064060.c
@@ -1712,29 +1712,29 @@
  * name Moji_cmd_CE_name_entry commits (Moji_cmd_CC_copy_name_glyphs copies it). */
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

     if (restore == 0) {
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[i] + 4);
+            pb = &Score_records[i].b;
+            pc = &Score_records[i].c;
             Score_records[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             Score_records[i].zero = 0;
         }
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&Score_records[12 + i] + 4);
-            Score_records[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
-            Score_records[9 + i].zero = 0;
-            Score_records[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
-            Score_records[12 + i].zero = 0;
+            s32 first_index = 9 + i;
+            Score_records[first_index].a = D_8009813C[i];
+            Score_records[first_index + 3].a = D_80098148[i];
+            pb = &Score_records[first_index].b;
+            pc = &Score_records[first_index].c;
+            qc = &Score_records[first_index + 3].c;
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            Score_records[first_index + 3].b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
+            Score_records[first_index].zero = 0;
+            Score_records[first_index + 3].zero = 0;
         }
     } else {
```

### paired-record-cursor

70/2630, 340/396 B. Starting from fnlmain8 sri-asg-after-a, recover the target +0x30 relationship using two Rec16 elements from the same array. Avoid indexing through a pointer to a member of another element.

```diff
--- a/src/main/game_80064060.c
+++ b/src/main/game_80064060.c
@@ -1712,29 +1712,29 @@
  * name Moji_cmd_CE_name_entry commits (Moji_cmd_CC_copy_name_glyphs copies it). */
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
+    Rec16 *record;
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

     if (restore == 0) {
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[i] + 4);
+            pb = &Score_records[i].b;
+            pc = &Score_records[i].c;
             Score_records[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             Score_records[i].zero = 0;
         }
-        for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&Score_records[12 + i] + 4);
-            Score_records[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
-            Score_records[9 + i].zero = 0;
-            Score_records[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
-            Score_records[12 + i].zero = 0;
+        for (i = 0, record = Score_records + 9; i < 3; i++, record++) {
+            record[0].a = D_8009813C[i];
+            record[3].a = D_80098148[i];
+            pb = &record[0].b;
+            pc = &record[0].c;
+            qc = &record[3].c;
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            record[3].b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
+            record[0].zero = 0;
+            record[3].zero = 0;
         }
     } else {
```

### records-rebased-at-three

85/2615, 396/396 B. Starting from fnlmain8 sri-asg-after-a, recover the target +0x30 relationship using two Rec16 elements from the same array. Avoid indexing through a pointer to a member of another element.

```diff
--- a/src/main/game_80064060.c
+++ b/src/main/game_80064060.c
@@ -1712,28 +1712,28 @@
  * name Moji_cmd_CE_name_entry commits (Moji_cmd_CC_copy_name_glyphs copies it). */
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
+    Rec16 *pair_base = Score_records + 3;
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

     if (restore == 0) {
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[i] + 4);
+            pb = &Score_records[i].b;
+            pc = &Score_records[i].c;
             Score_records[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             Score_records[i].zero = 0;
         }
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&Score_records[12 + i] + 4);
             Score_records[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            Score_records[12 + i].a = D_80098148[i];
+            pb = &Score_records[9 + i].b;
+            pc = &Score_records[9 + i].c;
+            qc = &pair_base[9 + i].c;
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            pair_base[9 + i].b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             Score_records[9 + i].zero = 0;
-            Score_records[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             Score_records[12 + i].zero = 0;
         }
```

### second-b-via-peer

56/1375, 396/396 B. Starting from fnlmain8 sri-asg-after-a, recover the target +0x30 relationship using two Rec16 elements from the same array. Avoid indexing through a pointer to a member of another element.

```diff
--- a/src/main/game_80064060.c
+++ b/src/main/game_80064060.c
@@ -1712,28 +1712,28 @@
  * name Moji_cmd_CE_name_entry commits (Moji_cmd_CC_copy_name_glyphs copies it). */
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

     if (restore == 0) {
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[i] + 4);
+            pb = &Score_records[i].b;
+            pc = &Score_records[i].c;
             Score_records[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             Score_records[i].zero = 0;
         }
         for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&Score_records[12 + i] + 4);
+            Rec16 *record = &Score_records[9 + i];
             Score_records[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            Score_records[12 + i].a = D_80098148[i];
+            pb = &Score_records[9 + i].b;
+            pc = &Score_records[9 + i].c;
+            qc = &Score_records[12 + i].c;
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            record[3].b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             Score_records[9 + i].zero = 0;
-            Score_records[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             Score_records[12 + i].zero = 0;
         }
```

### second-cursor-walk

50/1065, 392/396 B. Starting from fnlmain8 sri-asg-after-a, recover the target +0x30 relationship using two Rec16 elements from the same array. Avoid indexing through a pointer to a member of another element.

```diff
--- a/src/main/game_80064060.c
+++ b/src/main/game_80064060.c
@@ -1712,28 +1712,28 @@
  * name Moji_cmd_CE_name_entry commits (Moji_cmd_CC_copy_name_glyphs copies it). */
 void Score_records_init(s32 restore) {
-    typedef struct {u32 b, c;} Pair;
-    PS1_LAYOUT(Pair, 8);
+    Rec16 *last;
     s32 i;
-
-    /* PS1-layout: each 16-byte record contains the b/c sub-record at +4. */
+    u32 *pb, *pc, *qc;

     if (restore == 0) {
         for (i = 0; i < 9; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[i] + 4);
+            pb = &Score_records[i].b;
+            pc = &Score_records[i].c;
             Score_records[i].a = D_8008FF64[i];
-            pair->b = D_8008D034[i * 2];
-            pair->c = D_8008D034[i * 2 + 1];
+            *pb = D_8008D034[i * 2];
+            *pc = D_8008D034[i * 2 + 1];
             Score_records[i].zero = 0;
         }
-        for (i = 0; i < 3; i++) {
-            Pair *pair = (Pair *)((u8 *)&Score_records[9 + i] + 4);
-            Pair *tail = (Pair *)((u8 *)&Score_records[12 + i] + 4);
+        for (i = 0, last = Score_records + 12; i < 3; i++, last++) {
             Score_records[9 + i].a = D_8009813C[i];
-            pair->b = D_8008D07C[i * 2];
-            pair->c = D_8008D07C[i * 2 + 1];
+            Score_records[12 + i].a = D_80098148[i];
+            pb = &Score_records[9 + i].b;
+            pc = &Score_records[9 + i].c;
+            qc = &Score_records[12 + i].c;
+            *pb = D_8008D07C[i * 2];
+            *pc = D_8008D07C[i * 2 + 1];
+            last->b = D_8008D07C[i * 2 + 6];
+            *qc = D_8008D07C[i * 2 + 7];
             Score_records[9 + i].zero = 0;
-            Score_records[12 + i].a = D_80098148[i];
-            tail->b = D_8008D07C[i * 2 + 6];
-            tail->c = D_8008D07C[i * 2 + 7];
             Score_records[12 + i].zero = 0;
         }
```

## Math_steer_direction

### invert-final-selection

98/3308, 780/696 B. At 1e58–1e8c the dir register and three product operands diverge. Exchange multiplier inputs, reuse the matrix routine return pointer, or invert the signed winner comparison while retaining tie behavior.

```diff
--- a/src/main/actor_anim.c
+++ b/src/main/actor_anim.c
@@ -1064,5 +1064,5 @@
     ApplyMatrix(&D_8009857C, &D_80098604, &D_8009861C);
     dot2 = (u32)dir->vx * (u32)D_8009861C.vx + (u32)dir->vy * (u32)D_8009861C.vy + (u32)dir->vz * (u32)D_8009861C.vz;
-    VectorNormalS((s32)dot2 < (s32)dot1 ? &D_8009860C : &D_8009861C, &D_800985FC);
+    VectorNormalS((s32)dot1 <= (s32)dot2 ? &D_8009861C : &D_8009860C, &D_800985FC);
     *out = D_800985FC;
     return out;
```

### return-matrix-input

101/3798, 772/696 B. At 1e58–1e8c the dir register and three product operands diverge. Exchange multiplier inputs, reuse the matrix routine return pointer, or invert the signed winner comparison while retaining tie behavior.

```diff
--- a/src/main/actor_anim.c
+++ b/src/main/actor_anim.c
@@ -1028,4 +1028,5 @@
  * on a tie) is normalised into *out. Returns out. The dot products wrap in 32 bits, as the asm's. */
 SVECTOR *Math_steer_direction(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b) {
+    VECTOR *first;
     u32 dot1;
     u32 dot2;
@@ -1060,6 +1061,6 @@
     D_8009857C.m[1][0] = D_8009864C.vy;
     D_8009857C.m[2][0] = D_8009864C.vz;
-    ApplyMatrix(&D_8009857C, &D_800985FC, &D_8009860C);
-    dot1 = (u32)dir->vx * (u32)D_8009860C.vx + (u32)dir->vy * (u32)D_8009860C.vy + (u32)dir->vz * (u32)D_8009860C.vz;
+    first = ApplyMatrix(&D_8009857C, &D_800985FC, &D_8009860C);
+    dot1 = (u32)dir->vx * (u32)first->vx + (u32)dir->vy * (u32)first->vy + (u32)dir->vz * (u32)first->vz;
     ApplyMatrix(&D_8009857C, &D_80098604, &D_8009861C);
     dot2 = (u32)dir->vx * (u32)D_8009861C.vx + (u32)dir->vy * (u32)D_8009861C.vy + (u32)dir->vz * (u32)D_8009861C.vz;
```

### vector-first-products

105/3568, 780/696 B. At 1e58–1e8c the dir register and three product operands diverge. Exchange multiplier inputs, reuse the matrix routine return pointer, or invert the signed winner comparison while retaining tie behavior.

```diff
--- a/src/main/actor_anim.c
+++ b/src/main/actor_anim.c
@@ -1061,7 +1061,7 @@
     D_8009857C.m[2][0] = D_8009864C.vz;
     ApplyMatrix(&D_8009857C, &D_800985FC, &D_8009860C);
-    dot1 = (u32)dir->vx * (u32)D_8009860C.vx + (u32)dir->vy * (u32)D_8009860C.vy + (u32)dir->vz * (u32)D_8009860C.vz;
+    dot1 = (u32)D_8009860C.vx * (u32)dir->vx + (u32)D_8009860C.vy * (u32)dir->vy + (u32)D_8009860C.vz * (u32)dir->vz;
     ApplyMatrix(&D_8009857C, &D_80098604, &D_8009861C);
-    dot2 = (u32)dir->vx * (u32)D_8009861C.vx + (u32)dir->vy * (u32)D_8009861C.vy + (u32)dir->vz * (u32)D_8009861C.vz;
+    dot2 = (u32)D_8009861C.vx * (u32)dir->vx + (u32)D_8009861C.vy * (u32)dir->vy + (u32)D_8009861C.vz * (u32)dir->vz;
     VectorNormalS((s32)dot2 < (s32)dot1 ? &D_8009860C : &D_8009861C, &D_800985FC);
     *out = D_800985FC;
```

## Stage_fade_step

### rate-as-expression

115/1360, 1308/1296 B. The first rate update after the switch changes the cursor register and subsequent stores. Fuse the update, retain its narrowed result locally, or move the shared terminal block out of the dispatch.

```diff
--- a/src/main/game_80043F34.c
+++ b/src/main/game_80043F34.c
@@ -267,6 +267,5 @@
     case 0:
     default:
-        fade_rates[0] += fade_rates[1];
-        fx->f38.w += fade_rates[0];
+        fx->f38.w += (fade_rates[0] += fade_rates[1]);
         level = 0x80;
         if (fade_rates[0] <= 0) {
@@ -289,6 +288,5 @@
         break;
     case 1:
-        fade_rates[0] += fade_rates[1];
-        fx->f38.w += fade_rates[0];
+        fx->f38.w += (fade_rates[0] += fade_rates[1]);
         if (fx->f38.w <= 0) {
             goto effect_end;
@@ -309,6 +307,5 @@
         break;
     case 2:
-        fade_rates[0] += fade_rates[1];
-        fx->f38.w += fade_rates[0];
+        fx->f38.w += (fade_rates[0] += fade_rates[1]);
         if (fade_rates[0] <= 0) {
         effect_end: /* the shared end of the kinds that finish: no colour, no matrix */
@@ -326,6 +323,5 @@
         break;
     case 4:
-        fade_rates[0] += fade_rates[1];
-        fx->f38.w += fade_rates[0];
+        fx->f38.w += (fade_rates[0] += fade_rates[1]);
         level = 0x80;
         if (fade_rates[0] <= 0) {
@@ -344,6 +340,5 @@
         break;
     case 5:
-        fade_rates[0] += fade_rates[1];
-        fx->f38.w += fade_rates[0];
+        fx->f38.w += (fade_rates[0] += fade_rates[1]);
         if (fade_rates[0] < 0x82) {
             fx->f0A++;
@@ -357,6 +352,5 @@
         break;
     case 6:
-        fade_rates[0] += fade_rates[1];
-        fx->f38.w += fade_rates[0];
+        fx->f38.w += (fade_rates[0] += fade_rates[1]);
         if (fx->f38.w > 0x800) {
             fx->f0A += 0xA;
```

### rate-temporary

115/1360, 1308/1296 B. The first rate update after the switch changes the cursor register and subsequent stores. Fuse the update, retain its narrowed result locally, or move the shared terminal block out of the dispatch.

```diff
--- a/src/main/game_80043F34.c
+++ b/src/main/game_80043F34.c
@@ -263,10 +263,12 @@
     s16 *fade_rates = (s16 *)((u8 *)fx + 0x44); /* PS1-layout: f44, then f46 */
     s32 level, intensity_nibble;
+    s16 rate;

     switch (fx->f03 & 0xF) {
     case 0:
     default:
-        fade_rates[0] += fade_rates[1];
-        fx->f38.w += fade_rates[0];
+        rate = fade_rates[0] + fade_rates[1];
+        fade_rates[0] = rate;
+        fx->f38.w += rate;
         level = 0x80;
         if (fade_rates[0] <= 0) {
@@ -289,6 +291,7 @@
         break;
     case 1:
-        fade_rates[0] += fade_rates[1];
-        fx->f38.w += fade_rates[0];
+        rate = fade_rates[0] + fade_rates[1];
+        fade_rates[0] = rate;
+        fx->f38.w += rate;
         if (fx->f38.w <= 0) {
             goto effect_end;
@@ -309,6 +312,7 @@
         break;
     case 2:
-        fade_rates[0] += fade_rates[1];
-        fx->f38.w += fade_rates[0];
+        rate = fade_rates[0] + fade_rates[1];
+        fade_rates[0] = rate;
+        fx->f38.w += rate;
         if (fade_rates[0] <= 0) {
         effect_end: /* the shared end of the kinds that finish: no colour, no matrix */
@@ -326,6 +330,7 @@
         break;
     case 4:
-        fade_rates[0] += fade_rates[1];
-        fx->f38.w += fade_rates[0];
+        rate = fade_rates[0] + fade_rates[1];
+        fade_rates[0] = rate;
+        fx->f38.w += rate;
         level = 0x80;
         if (fade_rates[0] <= 0) {
@@ -344,6 +349,7 @@
         break;
     case 5:
-        fade_rates[0] += fade_rates[1];
-        fx->f38.w += fade_rates[0];
+        rate = fade_rates[0] + fade_rates[1];
+        fade_rates[0] = rate;
+        fx->f38.w += rate;
         if (fade_rates[0] < 0x82) {
             fx->f0A++;
@@ -357,6 +363,7 @@
         break;
     case 6:
-        fade_rates[0] += fade_rates[1];
-        fx->f38.w += fade_rates[0];
+        rate = fade_rates[0] + fade_rates[1];
+        fade_rates[0] = rate;
+        fx->f38.w += rate;
         if (fx->f38.w > 0x800) {
             fx->f0A += 0xA;
```

### terminal-label-after-switch

127/2095, 1312/1296 B. The first rate update after the switch changes the cursor register and subsequent stores. Fuse the update, retain its narrowed result locally, or move the shared terminal block out of the dispatch.

```diff
--- a/src/main/game_80043F34.c
+++ b/src/main/game_80043F34.c
@@ -312,8 +312,5 @@
         fx->f38.w += fade_rates[0];
         if (fade_rates[0] <= 0) {
-        effect_end: /* the shared end of the kinds that finish: no colour, no matrix */
-            fx->f38.w = 0;
-            fx->f08++;
-            return;
+            goto effect_end;
         }
         if (Stage_fade_scale_bound_kind2[fx->f0D * 4] < fx->f38.w) {
@@ -373,4 +370,8 @@
     }
     Stg_fx_matrix(fx);
+    return;
+effect_end:
+    fx->f38.w = 0;
+    fx->f08++;
 }
 #else
```

## Fx_grid_draw

### select-entry-after-header

119/3054, 1056/1040 B. At 2ac–2c8 the target builds the initial packet header without spilling rec. Change the lifetime of start, the tag store order, and the first entry load across header setup.

```diff
--- a/src/main/game_80064060.c
+++ b/src/main/game_80064060.c
@@ -133,5 +133,5 @@
  * test the one before; none does). */
 void Fx_grid_draw(EffectRec *rec) {
-    FxItemEntry *ent = PS1_P(FxItemEntry, rec->word);
+    FxItemEntry *ent;
     u32 *prim;
     u32 *start;
@@ -146,4 +146,5 @@
     start = prim;
     prim += 10;
+    ent = PS1_P(FxItemEntry, rec->word);
     do {
         s32 cell = ent->cellmode & 0xFF;
```

### start-from-scratch

120/3188, 1056/1040 B. At 2ac–2c8 the target builds the initial packet header without spilling rec. Change the lifetime of start, the tag store order, and the first entry load across header setup.

```diff
--- a/src/main/game_80064060.c
+++ b/src/main/game_80064060.c
@@ -139,10 +139,10 @@
     u32 n = 0; /* the count or byte a mode tests (kept from the entry before for a mode 9..12 that has none) */

-    prim = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    start = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
+    prim = start;
     prim[1] = 0xE100000C;
     PSX_TAG_WORD(prim) = 2 << PSX_TAG_LEN_SHIFT;
     prim[2] = 0;
     catPrim(prim, prim + 10);
-    start = prim;
     prim += 10;
     do {
```

### tag-after-payload

101/1933, 1036/1040 B. At 2ac–2c8 the target builds the initial packet header without spilling rec. Change the lifetime of start, the tag store order, and the first entry load across header setup.

```diff
--- a/src/main/game_80064060.c
+++ b/src/main/game_80064060.c
@@ -141,6 +141,6 @@
     prim = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
     prim[1] = 0xE100000C;
+    prim[2] = 0;
     PSX_TAG_WORD(prim) = 2 << PSX_TAG_LEN_SHIFT;
-    prim[2] = 0;
     catPrim(prim, prim + 10);
     start = prim;
```

## Effect_draw_queued_squares

### outer-corner-frame

72/4465, 724/740 B. At a4c–a54 the GTE reads XY and Z from stack. Change each load to address its owning vector, extend the corner array to function scope, or schedule the three equal depth assignments together.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -362,4 +362,5 @@
 void Effect_draw_queued_squares(void) {
     u32 count = (u32)Effect_sprite_queue_count, i;
+    SVECTOR corners[3];
     Effect_sprite_queue_count = 0;
     for (i = 0; i < count; i++) {
@@ -368,5 +369,4 @@
         u32 radius, sxy0, sxy1, fog;
         u32 *slot;
-        SVECTOR corners[3] = {0};
         gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(8)));
         gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(8)));
@@ -385,4 +385,5 @@
         radius = *(u32 *)(rec + 0x18);
         /* VZ upper halves are ignored by the GTE; initialize their C storage. */
+        corners[0].pad = corners[1].pad = corners[2].pad = 0;
         corners[0].vx = (u32)center[0] - radius;
         corners[0].vy = (u32)center[1] - radius;
```

### pack-centres-first

100/4325, 736/740 B. At a4c–a54 the GTE reads XY and Z from stack. Change each load to address its owning vector, extend the corner array to function scope, or schedule the three equal depth assignments together.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -368,5 +368,5 @@
         u32 radius, sxy0, sxy1, fog;
         u32 *slot;
-        SVECTOR corners[3] = {0};
+        SVECTOR corners[3];
         gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(8)));
         gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(8)));
@@ -385,13 +385,14 @@
         radius = *(u32 *)(rec + 0x18);
         /* VZ upper halves are ignored by the GTE; initialize their C storage. */
+        corners[0].pad = corners[1].pad = corners[2].pad = 0;
         corners[0].vx = (u32)center[0] - radius;
         corners[0].vy = (u32)center[1] - radius;
-        corners[0].vz = depth;
+
         corners[1].vx = (u32)center[0] + radius;
         corners[1].vy = (u32)center[1] + radius;
-        corners[1].vz = depth;
+
         corners[2].vx = center[0];
         corners[2].vy = center[1];
-        corners[2].vz = depth;
+        corners[0].vz = corners[1].vz = corners[2].vz = depth;
         gte_lwc2(0, corners, 0);
         gte_lwc2(1, corners, 4);
```

### per-corner-loads

94/4959, 756/740 B. At a4c–a54 the GTE reads XY and Z from stack. Change each load to address its owning vector, extend the corner array to function scope, or schedule the three equal depth assignments together.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -368,5 +368,5 @@
         u32 radius, sxy0, sxy1, fog;
         u32 *slot;
-        SVECTOR corners[3] = {0};
+        SVECTOR corners[3];
         gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(8)));
         gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(8)));
@@ -385,4 +385,5 @@
         radius = *(u32 *)(rec + 0x18);
         /* VZ upper halves are ignored by the GTE; initialize their C storage. */
+        corners[0].pad = corners[1].pad = corners[2].pad = 0;
         corners[0].vx = (u32)center[0] - radius;
         corners[0].vy = (u32)center[1] - radius;
@@ -395,9 +396,9 @@
         corners[2].vz = depth;
         gte_lwc2(0, corners, 0);
-        gte_lwc2(1, corners, 4);
-        gte_lwc2(2, corners, 8);
-        gte_lwc2(3, corners, 12);
-        gte_lwc2(4, corners, 16);
-        gte_lwc2(5, corners, 20);
+        gte_lwc2(1, &corners[0], 4);
+        gte_lwc2(2, &corners[1], 0);
+        gte_lwc2(3, &corners[1], 4);
+        gte_lwc2(4, &corners[2], 0);
+        gte_lwc2(5, &corners[2], 4);
         gte_ld_wait();
         gte_rtpt();
```

## Load_screen_spin_step

### per-corner-point

177/9885, 704/796 B. At f24–f30 the picture and phase occupy different live registers. The corner indexes feed paired halfword stores, so make each point owner explicit or advance the four-index row directly.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -806,12 +806,24 @@
         quad->tpage = (quad->tpage & 0x7F) | page;
         quad->clut = GetClut(0, 0x1F0);
-        quad->x0 = D_80099190[corner[i][0]].x;
-        quad->y0 = D_80099190[corner[i][0]].y;
-        quad->x1 = D_80099190[corner[i][1]].x;
-        quad->y1 = D_80099190[corner[i][1]].y;
-        quad->x2 = D_80099190[corner[i][2]].x;
-        quad->y2 = D_80099190[corner[i][2]].y;
-        quad->x3 = D_80099190[corner[i][3]].x;
-        quad->y3 = D_80099190[corner[i][3]].y;
+        {
+            const Pt16 *point = &D_80099190[corner[i][0]];
+            quad->x0 = point->x;
+            quad->y0 = point->y;
+        }
+        {
+            const Pt16 *point = &D_80099190[corner[i][1]];
+            quad->x1 = point->x;
+            quad->y1 = point->y;
+        }
+        {
+            const Pt16 *point = &D_80099190[corner[i][2]];
+            quad->x2 = point->x;
+            quad->y2 = point->y;
+        }
+        {
+            const Pt16 *point = &D_80099190[corner[i][3]];
+            quad->x3 = point->x;
+            quad->y3 = point->y;
+        }
         addPrim(&PS1_P(ShadeDB, D_80098934[0])->ot2, quad);
     }
```

### select-colour-index

155/7400, 800/796 B. At f24–f30 the picture and phase occupy different live registers. The corner indexes feed paired halfword stores, so make each point owner explicit or advance the four-index row directly.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -787,9 +787,5 @@
     quad = D_80098E70[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))];
     pic = Fade_ctl_substep;
-    if ((step & 3) == 0) {
-        col = D_80097A60[pic][0];
-    } else {
-        col = D_80097A60[pic][1];
-    }
+    col = D_80097A60[pic][(step & 3) != 0];
     page = D_80097A78[pic];
     if (pic == 1) {
```

### walk-face-corners

128/5660, 824/796 B. At f24–f30 the picture and phase occupy different live registers. The corner indexes feed paired halfword stores, so make each point owner explicit or advance the four-index row directly.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -798,5 +798,5 @@
         Load_screen_transform_points(0xA0, 0x78, step * 32, step * 200 + 0x100);
     }
-    for (i = 0; i < 10; i++, quad++) {
+    for (i = 0; i < 10; i++, quad++, corner++) {
         setlen(quad, 9);
         quad->r0 = col;
@@ -806,12 +806,12 @@
         quad->tpage = (quad->tpage & 0x7F) | page;
         quad->clut = GetClut(0, 0x1F0);
-        quad->x0 = D_80099190[corner[i][0]].x;
-        quad->y0 = D_80099190[corner[i][0]].y;
-        quad->x1 = D_80099190[corner[i][1]].x;
-        quad->y1 = D_80099190[corner[i][1]].y;
-        quad->x2 = D_80099190[corner[i][2]].x;
-        quad->y2 = D_80099190[corner[i][2]].y;
-        quad->x3 = D_80099190[corner[i][3]].x;
-        quad->y3 = D_80099190[corner[i][3]].y;
+        quad->x0 = D_80099190[corner[0][0]].x;
+        quad->y0 = D_80099190[corner[0][0]].y;
+        quad->x1 = D_80099190[corner[0][1]].x;
+        quad->y1 = D_80099190[corner[0][1]].y;
+        quad->x2 = D_80099190[corner[0][2]].x;
+        quad->y2 = D_80099190[corner[0][2]].y;
+        quad->x3 = D_80099190[corner[0][3]].x;
+        quad->y3 = D_80099190[corner[0][3]].y;
         addPrim(&PS1_P(ShadeDB, D_80098934[0])->ot2, quad);
     }
```

## Load_screen_close_ring

### next-index-in-loop-update

271/9425, 1588/1624 B. At 1670–1674 the index advances independently of the corner address. Change when the wrapped successor is formed and whether both trig components use one materialized point.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -950,6 +950,5 @@
         k = *(s8 *)&Fade_ctl_counter * 4;
         D_80098810 = 0;
-        for (i = 0; i < 32; i++) {
-            j = i + 1;
+        for (i = 0, j = 1; i < 32; i++, j++) {
             buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
             q = &D_800991D8[buf][i];
@@ -985,6 +984,5 @@
         outer = left * 16 + 0x10;
         db = PS1_P(ShadeDB, D_80098934[0]);
-        for (i = 0; i < 32; i++) {
-            j = i + 1;
+        for (i = 0, j = 1; i < 32; i++, j++) {
             buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
             q = &D_800991D8[buf][i];
```

### normalize-next-once

145/2325, 1620/1624 B. At 1670–1674 the index advances independently of the corner address. Change when the wrapped successor is formed and whether both trig components use one materialized point.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -951,15 +951,15 @@
         D_80098810 = 0;
         for (i = 0; i < 32; i++) {
-            j = i + 1;
+            j = (i + 1) & 31;
             buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
             q = &D_800991D8[buf][i];
             q->x0 = ((Load_screen_ring_sincos[i].cos * k) >> 12) + 0xA0;
             q->y0 = ((Load_screen_ring_sincos[i].sin * k) >> 12) + 0x78;
-            q->x1 = ((Load_screen_ring_sincos[j & 0x1F].cos * k) >> 12) + 0xA0;
-            q->y1 = ((Load_screen_ring_sincos[j & 0x1F].sin * k) >> 12) + 0x78;
+            q->x1 = ((Load_screen_ring_sincos[j].cos * k) >> 12) + 0xA0;
+            q->y1 = ((Load_screen_ring_sincos[j].sin * k) >> 12) + 0x78;
             q->x2 = ((Load_screen_ring_sincos[i].cos * 105) >> 11) + 0xA0;
             q->y2 = ((Load_screen_ring_sincos[i].sin * 105) >> 11) + 0x78;
-            q->x3 = ((Load_screen_ring_sincos[j & 0x1F].cos * 105) >> 11) + 0xA0;
-            q->y3 = ((Load_screen_ring_sincos[j & 0x1F].sin * 105) >> 11) + 0x78;
+            q->x3 = ((Load_screen_ring_sincos[j].cos * 105) >> 11) + 0xA0;
+            q->y3 = ((Load_screen_ring_sincos[j].sin * 105) >> 11) + 0x78;
             addPrim(&db->ot2, q);
         }
@@ -986,15 +986,15 @@
         db = PS1_P(ShadeDB, D_80098934[0]);
         for (i = 0; i < 32; i++) {
-            j = i + 1;
+            j = (i + 1) & 31;
             buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
             q = &D_800991D8[buf][i];
             q->x0 = ((Load_screen_ring_sincos[i].cos * k) >> 12) + 0xA0;
             q->y0 = ((Load_screen_ring_sincos[i].sin * k) >> 12) + 0x78;
-            q->x1 = ((Load_screen_ring_sincos[j & 0x1F].cos * k) >> 12) + 0xA0;
-            q->y1 = ((Load_screen_ring_sincos[j & 0x1F].sin * k) >> 12) + 0x78;
+            q->x1 = ((Load_screen_ring_sincos[j].cos * k) >> 12) + 0xA0;
+            q->y1 = ((Load_screen_ring_sincos[j].sin * k) >> 12) + 0x78;
             q->x2 = ((Load_screen_ring_sincos[i].cos * outer) >> 12) + 0xA0;
             q->y2 = ((Load_screen_ring_sincos[i].sin * outer) >> 12) + 0x78;
-            q->x3 = ((Load_screen_ring_sincos[j & 0x1F].cos * outer) >> 12) + 0xA0;
-            q->y3 = ((Load_screen_ring_sincos[j & 0x1F].sin * outer) >> 12) + 0x78;
+            q->x3 = ((Load_screen_ring_sincos[j].cos * outer) >> 12) + 0xA0;
+            q->y3 = ((Load_screen_ring_sincos[j].sin * outer) >> 12) + 0x78;
             addPrim(&db->ot2, q);
         }
```

### select-next-point

273/14665, 1556/1624 B. At 1670–1674 the index advances independently of the corner address. Change when the wrapped successor is formed and whether both trig components use one materialized point.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -921,4 +921,5 @@
     s32 outer;
     s32 left;
+    const SinCos *next;
     POLY_G4 *q;
     ShadeDB *db;
@@ -952,14 +953,15 @@
         for (i = 0; i < 32; i++) {
             j = i + 1;
+            next = &Load_screen_ring_sincos[j & 0x1F];
             buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
             q = &D_800991D8[buf][i];
             q->x0 = ((Load_screen_ring_sincos[i].cos * k) >> 12) + 0xA0;
             q->y0 = ((Load_screen_ring_sincos[i].sin * k) >> 12) + 0x78;
-            q->x1 = ((Load_screen_ring_sincos[j & 0x1F].cos * k) >> 12) + 0xA0;
-            q->y1 = ((Load_screen_ring_sincos[j & 0x1F].sin * k) >> 12) + 0x78;
+            q->x1 = ((next->cos * k) >> 12) + 0xA0;
+            q->y1 = ((next->sin * k) >> 12) + 0x78;
             q->x2 = ((Load_screen_ring_sincos[i].cos * 105) >> 11) + 0xA0;
             q->y2 = ((Load_screen_ring_sincos[i].sin * 105) >> 11) + 0x78;
-            q->x3 = ((Load_screen_ring_sincos[j & 0x1F].cos * 105) >> 11) + 0xA0;
-            q->y3 = ((Load_screen_ring_sincos[j & 0x1F].sin * 105) >> 11) + 0x78;
+            q->x3 = ((next->cos * 105) >> 11) + 0xA0;
+            q->y3 = ((next->sin * 105) >> 11) + 0x78;
             addPrim(&db->ot2, q);
         }
@@ -987,14 +989,15 @@
         for (i = 0; i < 32; i++) {
             j = i + 1;
+            next = &Load_screen_ring_sincos[j & 0x1F];
             buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
             q = &D_800991D8[buf][i];
             q->x0 = ((Load_screen_ring_sincos[i].cos * k) >> 12) + 0xA0;
             q->y0 = ((Load_screen_ring_sincos[i].sin * k) >> 12) + 0x78;
-            q->x1 = ((Load_screen_ring_sincos[j & 0x1F].cos * k) >> 12) + 0xA0;
-            q->y1 = ((Load_screen_ring_sincos[j & 0x1F].sin * k) >> 12) + 0x78;
+            q->x1 = ((next->cos * k) >> 12) + 0xA0;
+            q->y1 = ((next->sin * k) >> 12) + 0x78;
             q->x2 = ((Load_screen_ring_sincos[i].cos * outer) >> 12) + 0xA0;
             q->y2 = ((Load_screen_ring_sincos[i].sin * outer) >> 12) + 0x78;
-            q->x3 = ((Load_screen_ring_sincos[j & 0x1F].cos * outer) >> 12) + 0xA0;
-            q->y3 = ((Load_screen_ring_sincos[j & 0x1F].sin * outer) >> 12) + 0x78;
+            q->x3 = ((next->cos * outer) >> 12) + 0xA0;
+            q->y3 = ((next->sin * outer) >> 12) + 0x78;
             addPrim(&db->ot2, q);
         }
```

## Nearobj_pick_screen_centre

### defer-limit-pointer

177/7095, 1376/1444 B. The extra saved register is occupied before the projector call at 9d0. Change the flag walker or form the candidate window only inside its tested branch, and compare the two signed distance formulations.

```diff
--- a/src/main/game_8003450C.c
+++ b/src/main/game_8003450C.c
@@ -245,4 +245,5 @@
     s32 zbase, zcur, bestA, bestB, idxA, idxB;
     u32 j, cls;
+    s16 *window;
     SVECTOR unused[4]; /* never read or written: the original's frame has these 0x20 bytes below sxy */
     s16 sxy[2];
@@ -297,6 +298,7 @@
                                 }
                             }
-                            if (zbase < zcur && zcur < D_8008994C[mode * 6] && D_8008994C[mode * 6 + 1] < sxy[0] && sxy[0] < D_8008994C[mode * 6 + 2]
-                                && D_8008994C[mode * 6 + 3] < sxy[1] && sxy[1] < D_8008994C[mode * 6 + 4]) {
+                            window = &D_8008994C[mode * 6];
+                            if (zbase < zcur && zcur < window[0] && window[1] < sxy[0] && sxy[0] < window[2]
+                                && window[3] < sxy[1] && sxy[1] < window[4]) {
                                 if (ABS(0xA0 - sxy[0]) < ABS(0xA0 - bestB)) {
                                     idxB = j;
```

### projected-x-local

172/8236, 1420/1444 B. The extra saved register is occupied before the projector call at 9d0. Change the flag walker or form the candidate window only inside its tested branch, and compare the two signed distance formulations.

```diff
--- a/src/main/game_8003450C.c
+++ b/src/main/game_8003450C.c
@@ -291,5 +291,5 @@
                             gte_swc2(14, sxy, 0);
                             if (zbase < zcur && zcur < 0x500 && (u32)((u16)sxy[0] - 0x83) < 0x3B && (u32)((u16)sxy[1] - 1) < 0xEF) {
-                                if (ABS(0xA0 - sxy[0]) < ABS(0xA0 - bestA)) {
+                                if (ABS(sxy[0] - 0xA0) < ABS(0xA0 - bestA)) {
                                     idxA = j;
                                     bestA = sxy[0];
@@ -299,5 +299,5 @@
                             if (zbase < zcur && zcur < D_8008994C[mode * 6] && D_8008994C[mode * 6 + 1] < sxy[0] && sxy[0] < D_8008994C[mode * 6 + 2]
                                 && D_8008994C[mode * 6 + 3] < sxy[1] && sxy[1] < D_8008994C[mode * 6 + 4]) {
-                                if (ABS(0xA0 - sxy[0]) < ABS(0xA0 - bestB)) {
+                                if (ABS(sxy[0] - 0xA0) < ABS(0xA0 - bestB)) {
                                     idxB = j;
                                     bestB = sxy[0];
```

### read-actor-flag-at-use

173/7415, 1408/1444 B. The extra saved register is occupied before the projector call at 9d0. Change the flag walker or form the candidate window only inside its tested branch, and compare the two signed distance formulations.

```diff
--- a/src/main/game_8003450C.c
+++ b/src/main/game_8003450C.c
@@ -311,15 +311,15 @@
             }
             if (idxA >= 0) {
-                if (fl->f174 & 0x20) {
+                if (((PL_WORK *)D_800B51B0)[i].f174 & 0x20) {
                     Player_start_hit_effect(&cur, 1, (u8 *)&((PL_WORK *)D_800B51B0)[i], idxA, 0); /* PS1-layout: Player_work's record i (i is 0) */
                 }
-            } else if (fl->f174 & 0x20) {
+            } else if (((PL_WORK *)D_800B51B0)[i].f174 & 0x20) {
                 Player_start_hit_effect(&cur, 0, (u8 *)&((PL_WORK *)D_800B51B0)[i], -1, 0); /* PS1-layout: Player_work's record i (i is 0) */
             }
             if (idxB >= 0) {
-                if (fl->f174 & 0x10) {
+                if (((PL_WORK *)D_800B51B0)[i].f174 & 0x10) {
                     Player_start_hit_effect(&cur, 1, (u8 *)&((PL_WORK *)D_800B51B0)[i], idxB, 1); /* PS1-layout: Player_work's record i (i is 0) */
                 }
-            } else if (fl->f174 & 0x10) {
+            } else if (((PL_WORK *)D_800B51B0)[i].f174 & 0x10) {
                 Player_start_hit_effect(&cur, 0, (u8 *)&((PL_WORK *)D_800B51B0)[i], -1, 1); /* PS1-layout: Player_work's record i (i is 0) */
             }
```

## Debug_draw_crash_screen

### shared-stack-snapshot

189/11265, 1156/1228 B. Change which stack address remains live at the name and register copy loops by grouping the three arrays into a single local snapshot.

```diff
--- a/src/main/game.c
+++ b/src/main/game.c
@@ -378,7 +378,5 @@
  * at the loop top is the PC build's bounded exit (empty on PS1); the TCB and frame buffers are reached as PS1 addresses (C1). */
 s32 Debug_draw_crash_screen(void) {
-    u32 names[16];
-    u32 cursors[2];
-    u32 regs[48];
+    struct { u32 names[16], cursors[2], regs[48]; } snap;
     u32 *tcb;
     u32 cause, epc, code, memory_region, page, buf, pad, break_code, column;
@@ -387,10 +385,14 @@
     u8 *cur_buf;

-    for (i = 0; i < 16; i++) {
-        names[i] = Debug_exception_name_table[i];
+    {
+        u32 *dst = snap.names;
+        u32 *src = Debug_exception_name_table;
+        do {
+            *dst++ = *src++;
+        } while (src != Debug_exception_name_table + 16);
     }
     tcb = PS1_P(u32, *PS1_P(u32, *(u32 *)MEMMAP_PTR(PS1_KSEG0_BASE + PS1_KVAR_PCB)));
     for (i = 0; i < 48; i++) {
-        regs[i] = tcb[i];
+        snap.regs[i] = tcb[i];
     }
     cause = tcb[0x98 / 4];
@@ -398,6 +400,6 @@
     ExitCriticalSection();
     memory_region = 0;
-    cursors[0] = PS1_KSEG0_BASE;
-    cursors[1] = PS1_SCRATCH_BASE;
+    snap.cursors[0] = PS1_KSEG0_BASE;
+    snap.cursors[1] = PS1_SCRATCH_BASE;
     D_800C0C48[0].draw.ofs[1] = 0;
     D_800C0C48[0].draw.clip.y = 0;
@@ -434,5 +436,5 @@
         Debug_draw_text();
         Debug_text_page[0] = 0;
-        Debug_text_append(CRASH_POS(header_rows[0]), PS1_P(u8, header_rows[0].str), (s32)names[code]);
+        Debug_text_append(CRASH_POS(header_rows[0]), PS1_P(u8, header_rows[0].str), (s32)snap.names[code]);
         pad = Pad_state_port2_edge[0];
         if (pad & 1) {
@@ -443,6 +445,6 @@
         }
         if (page != 0) {
-            Debug_move_memory_cursor(&cursors[memory_region]);
-            Debug_mem_view_draw(cursors[memory_region], page - 1);
+            Debug_move_memory_cursor(&snap.cursors[memory_region]);
+            Debug_mem_view_draw(snap.cursors[memory_region], page - 1);
             continue;
         }
@@ -466,8 +468,8 @@
                 column = 1;
             }
-            Debug_text_append(((column * 20 + 7) << 3) | ((i - column * 20 + 4) << 12), Debug_crash_hex_format, (s32)regs[2 + i]);
+            Debug_text_append(((column * 20 + 7) << 3) | ((i - column * 20 + 4) << 12), Debug_crash_hex_format, (s32)snap.regs[2 + i]);
         }
         for (i = 0; i < 5; i++) { /* epc, hi, lo, sr, cause */
-            Debug_text_append(0x100D8 + i * 0x1000, Debug_crash_hex_format, (s32)regs[0x22 + i]);
+            Debug_text_append(0x100D8 + i * 0x1000, Debug_crash_hex_format, (s32)snap.regs[0x22 + i]);
         }
     }
```

### table-end-cursor

196/11315, 1156/1228 B. At 7dc–7f0 expose the source end address to the loop comparison and give the destination its own cursor.

```diff
--- a/src/main/game.c
+++ b/src/main/game.c
@@ -387,6 +387,10 @@
     u8 *cur_buf;

-    for (i = 0; i < 16; i++) {
-        names[i] = Debug_exception_name_table[i];
+    {
+        u32 *dst = names;
+        u32 *src = Debug_exception_name_table;
+        do {
+            *dst++ = *src++;
+        } while (src != Debug_exception_name_table + 16);
     }
     tcb = PS1_P(u32, *PS1_P(u32, *(u32 *)MEMMAP_PTR(PS1_KSEG0_BASE + PS1_KVAR_PCB)));
```

### two-source-end-cursors

200/10645, 1152/1228 B. Use a source-end comparison for both stack snapshots, including the 48-register copy following the two kernel indirections.

```diff
--- a/src/main/game.c
+++ b/src/main/game.c
@@ -387,10 +387,18 @@
     u8 *cur_buf;

-    for (i = 0; i < 16; i++) {
-        names[i] = Debug_exception_name_table[i];
+    {
+        u32 *dst = names;
+        u32 *src = Debug_exception_name_table;
+        do {
+            *dst++ = *src++;
+        } while (src != Debug_exception_name_table + 16);
     }
     tcb = PS1_P(u32, *PS1_P(u32, *(u32 *)MEMMAP_PTR(PS1_KSEG0_BASE + PS1_KVAR_PCB)));
-    for (i = 0; i < 48; i++) {
-        regs[i] = tcb[i];
+    {
+        u32 *dst = regs;
+        u32 *src = tcb;
+        do {
+            *dst++ = *src++;
+        } while (src != tcb + 48);
     }
     cause = tcb[0x98 / 4];
```

## Model_block_draw

### explicit-coordinate-indices

216/14407, 1000/984 B. At 1590 the original has retained the ordering table across the draw. Change the owning pointer or the address exposed to the GTE store. The index-ahead-vertex form deliberately omits the initial six-word lookahead and is a negative control.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -719,6 +719,6 @@
             next5 = vtx_in[5];
             gte_swc2(12, sxy, 0);
-            gte_swc2(13, sxy, 4);
-            gte_swc2(14, sxy, 8);
+            gte_swc2(13, sxy + 1, 0);
+            gte_swc2(14, sxy + 2, 0);
             sz[0] = gte_mfc2_nd(17);
             sz[1] = gte_mfc2_nd(18);
```

### index-ahead-vertex

216/14272, 992/984 B. At 1590 the original has retained the ordering table across the draw. Change the owning pointer or the address exposed to the GTE store. The index-ahead-vertex form deliberately omits the initial six-word lookahead and is a negative control. Rejected control. This changes which vertex is selected on the repeat path.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -711,5 +711,4 @@
         for (i = 0; i < nvert; i += 3) {
             gte_rtpt();
-            vtx_in += 6;
             next0 = vtx_in[0];
             next1 = vtx_in[1];
@@ -718,4 +717,5 @@
             next4 = vtx_in[4];
             next5 = vtx_in[5];
+            vtx_in += 6;
             gte_swc2(12, sxy, 0);
             gte_swc2(13, sxy, 4);
```

### lookahead-before-advance

215/14850, 980/984 B. At 1590 retain the original vertex cursor and fetch the next six coordinates with a positive displacement before advancing it. Unlike the negative control these read the next vertex.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -711,11 +711,11 @@
         for (i = 0; i < nvert; i += 3) {
             gte_rtpt();
+            next0 = vtx_in[6];
+            next1 = vtx_in[7];
+            next2 = vtx_in[8];
+            next3 = vtx_in[9];
+            next4 = vtx_in[10];
+            next5 = vtx_in[11];
             vtx_in += 6;
-            next0 = vtx_in[0];
-            next1 = vtx_in[1];
-            next2 = vtx_in[2];
-            next3 = vtx_in[3];
-            next4 = vtx_in[4];
-            next5 = vtx_in[5];
             gte_swc2(12, sxy, 0);
             gte_swc2(13, sxy, 4);
```

### preload-ordering-table

213/14477, 988/984 B. At 1590 the original has retained the ordering table across the draw. Change the owning pointer or the address exposed to the GTE store. The index-ahead-vertex form deliberately omits the initial six-word lookahead and is a negative control.

```diff
--- a/src/main/game_8002D004.c
+++ b/src/main/game_8002D004.c
@@ -693,5 +693,5 @@
     u32 i, nvert;
     u32 depth;
-    u32 *ot;
+    u32 *ot, *table;
     u32 *prim;
     ModelFace *face;
@@ -735,4 +735,5 @@
         sxy = SPAD(0x100);
         sz = SPAD(0x300);
+        table = PS1_P(u32, work->ordering_table);
         face = PS1_P(ModelFace, blk->tri);
         for (i = blk->ntri; i != 0; i--, face++) {
@@ -753,5 +754,5 @@
                 gte_avsz3();
                 gte_swc2(7, &depth, 0);
-                ot = PS1_P(u32, work->ordering_table) + (depth >> 1);
+                ot = table + (depth >> 1);
                 addPrimLen(ot, prim, 7);
                 prim[1] = work->colour | 0x24000000;
@@ -781,5 +782,5 @@
                 gte_avsz4();
                 gte_swc2(7, &depth, 0);
-                ot = PS1_P(u32, work->ordering_table) + (depth >> 1);
+                ot = table + (depth >> 1);
                 addPrimLen(ot, prim, 9);
                 prim[1] = work->colour | 0x2C000000;
```

## Cd_state_read_chunks

### bank-case-base

345/3419, 3220/3236 B. case 6 uses the bank cursor exclusively. Set it before the first byte test on every entry or address the same fields through their work-array owner. The earlier bank-cursor-at-use negative control tested an unset pointer and cannot be used.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2595,5 +2595,4 @@
             w = Cd_chunk_work;
             q = w + 2;
-            r = w + 7;
             switch (D_800989C8) {
             case 0:
@@ -2796,4 +2795,5 @@
                 break;
             case 6: /* a sound bank: header copy, then the body through the SPU */
+                r = w + 7;
                 if (*(u8 *)r == 0) {
                     r[-6] -= 1;
```

### bank-case-direct-base

291/5234, 3292/3236 B. case 6 uses the bank cursor exclusively. Set it before the first byte test on every entry or address the same fields through their work-array owner. The earlier bank-cursor-at-use negative control tested an unset pointer and cannot be used.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2595,5 +2595,4 @@
             w = Cd_chunk_work;
             q = w + 2;
-            r = w + 7;
             switch (D_800989C8) {
             case 0:
@@ -2796,4 +2795,5 @@
                 break;
             case 6: /* a sound bank: header copy, then the body through the SPU */
+                r = &Cd_chunk_work[7];
                 if (*(u8 *)r == 0) {
                     r[-6] -= 1;
```

### bank-cursor-at-use

273/5570, 3320/3236 B. At 46b4–46bc the target holds independent sound and parameter bases. Form the bank pointer only in the arms which use it. Rejected control. Entry at case 6 can use r before initialization. See the bank-case-base and direct-base forms.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2595,5 +2595,4 @@
             w = Cd_chunk_work;
             q = w + 2;
-            r = w + 7;
             switch (D_800989C8) {
             case 0:
@@ -2797,18 +2796,29 @@
             case 6: /* a sound bank: header copy, then the body through the SPU */
                 if (*(u8 *)r == 0) {
+                    r = &Cd_chunk_work[7];
                     r[-6] -= 1;
+                    r = &Cd_chunk_work[7];
                     if (r[-6] == 0) {
                         D_800989C8 = 0;
                     }
+                r = &Cd_chunk_work[7];
                 } else if (r[-2] >= 0x800) {
+                    r = &Cd_chunk_work[7];
                     func_800176DC(Cd_sector_ring.sectors[D_800987A8].data, PS1_P(u8, r[-1]), 0x40);
                     PC_HOOK(cpu_sector_copy);
+                    r = &Cd_chunk_work[7];
                     r[-1] += 0x800;
+                    r = &Cd_chunk_work[7];
                     r[-2] -= 0x800;
+                r = &Cd_chunk_work[7];
                 } else if (r[-2] != 0) {
+                    r = &Cd_chunk_work[7];
                     Memory_copy_words((s32 *)(Cd_sector_ring.sectors[D_800987A8].data), PS1_P(s32, r[-1]), r[-2] / 4);
+                    r = &Cd_chunk_work[7];
                     r[-2] = 0;
+                    r = &Cd_chunk_work[7];
                     D_800C1CC8[r[-5]].v = SsVabOpenHeadSticky(PS1_P(u8, r[-5] * 0x1820 + VAB_AREA), r[-5], r[-3]);
                 } else {
+                    r = &Cd_chunk_work[7];
                     if (SsVabTransBodyPartly(Cd_sector_ring.sectors[D_800987A8].data, 0x800, D_800C1CC8[r[-5]].v) == D_800C1CC8[r[-5]].v) {
                         D_800989C8 = 0;
```

### bank-whole-owner

345/3419, 3220/3236 B. case 6 uses the bank cursor exclusively. Set it before the first byte test on every entry or address the same fields through their work-array owner. The earlier bank-cursor-at-use negative control tested an unset pointer and cannot be used.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2595,5 +2595,4 @@
             w = Cd_chunk_work;
             q = w + 2;
-            r = w + 7;
             switch (D_800989C8) {
             case 0:
@@ -2796,20 +2795,20 @@
                 break;
             case 6: /* a sound bank: header copy, then the body through the SPU */
-                if (*(u8 *)r == 0) {
-                    r[-6] -= 1;
-                    if (r[-6] == 0) {
+                if (*(u8 *)&w[7] == 0) {
+                    w[1] -= 1;
+                    if (w[1] == 0) {
                         D_800989C8 = 0;
                     }
-                } else if (r[-2] >= 0x800) {
-                    func_800176DC(Cd_sector_ring.sectors[D_800987A8].data, PS1_P(u8, r[-1]), 0x40);
+                } else if (w[5] >= 0x800) {
+                    func_800176DC(Cd_sector_ring.sectors[D_800987A8].data, PS1_P(u8, w[6]), 0x40);
                     PC_HOOK(cpu_sector_copy);
-                    r[-1] += 0x800;
-                    r[-2] -= 0x800;
-                } else if (r[-2] != 0) {
-                    Memory_copy_words((s32 *)(Cd_sector_ring.sectors[D_800987A8].data), PS1_P(s32, r[-1]), r[-2] / 4);
-                    r[-2] = 0;
-                    D_800C1CC8[r[-5]].v = SsVabOpenHeadSticky(PS1_P(u8, r[-5] * 0x1820 + VAB_AREA), r[-5], r[-3]);
+                    w[6] += 0x800;
+                    w[5] -= 0x800;
+                } else if (w[5] != 0) {
+                    Memory_copy_words((s32 *)(Cd_sector_ring.sectors[D_800987A8].data), PS1_P(s32, w[6]), w[5] / 4);
+                    w[5] = 0;
+                    D_800C1CC8[w[2]].v = SsVabOpenHeadSticky(PS1_P(u8, w[2] * 0x1820 + VAB_AREA), w[2], w[4]);
                 } else {
-                    if (SsVabTransBodyPartly(Cd_sector_ring.sectors[D_800987A8].data, 0x800, D_800C1CC8[r[-5]].v) == D_800C1CC8[r[-5]].v) {
+                    if (SsVabTransBodyPartly(Cd_sector_ring.sectors[D_800987A8].data, 0x800, D_800C1CC8[w[2]].v) == D_800C1CC8[w[2]].v) {
                         D_800989C8 = 0;
                     }
```

### group-bank-offset

285/4003, 3244/3236 B. At the image-copy calculations 4c5c–4c68, group the 0x100 component and the normalized bank offset with unsigned arithmetic.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2630,12 +2630,8 @@
                         if (x < 0x140) {
                             y = rec[4];
-                            k = y + ((y & 0x100) >> 4);
-                            k -= 0xF0;
-                            k -= y & 0x100;
+                            k = (y & ~0x100U) + ((y & 0x100) >> 4) - 0xF0;
                             Memory_copy_blocks16(data + 0x100, (u16 *)D_800AD168 + (x + (k << 8)), ((rec[6] * rec[5]) >> 4) * 2); /* PS1-layout */
                             y = rec[4];
-                            k = y + ((y & 0x100) >> 4);
-                            k -= 0xF0;
-                            k -= y & 0x100;
+                            k = (y & ~0x100U) + ((y & 0x100) >> 4) - 0xF0;
                             D_80098868 |= 1 << k;
                         } else {
@@ -2668,12 +2664,8 @@
                     if (x < 0x100) {
                         y = rec[4];
-                        k = y + ((y & 0x100) >> 4);
-                        k -= 0xF0;
-                        k -= y & 0x100;
+                        k = (y & ~0x100U) + ((y & 0x100) >> 4) - 0xF0;
                         Memory_copy_blocks16(data + 0x100, (u16 *)D_800AD168 + (x + (k << 8)), ((rec[6] * rec[5]) >> 4) * 2); /* PS1-layout */
                         y = rec[4];
-                        k = y + ((y & 0x100) >> 4);
-                        k -= 0xF0;
-                        k -= y & 0x100;
+                        k = (y & ~0x100U) + ((y & 0x100) >> 4) - 0xF0;
                         D_80098868 |= 1 << k;
                     } else {
```

### parameters-from-count

328/3373, 3220/3236 B. Expose the adjacent header count as the base for the parameter list and all later count updates.

```diff
--- a/src/main/game_80017618.c
+++ b/src/main/game_80017618.c
@@ -2594,5 +2594,6 @@
         while (Cd_ring_flags[D_800987A8] == 1) {
             w = Cd_chunk_work;
-            q = w + 2;
+            cnt = &w[1];
+            q = cnt + 1;
             r = w + 7;
             switch (D_800989C8) {
@@ -2611,5 +2612,5 @@
                 case 0:
                     q[0] = rec[3];
-                    q[-1] -= 1;
+                    *cnt -= 1;
                     break;
                 case 1:
@@ -2649,6 +2650,5 @@
                     rect->w = 0x20;
                     rect->h = 0x20;
-                    cnt = &Cd_chunk_work[1];
-                    *cnt -= 1;
+                        *cnt -= 1;
                     break;
                 case 3:
@@ -2716,6 +2716,5 @@
                         }
                     }
-                    cnt = &Cd_chunk_work[1];
-                    *cnt -= 1;
+                        *cnt -= 1;
                     break;
                 case 7: {
@@ -2761,5 +2760,4 @@
                     }
                 }
-                cnt = &Cd_chunk_work[1];
                 *cnt -= 1;
                 if (*cnt == 0) {
```

## Nearobj_pair_collide

### explicit-halfword-restore

368/23119, 2368/2060 B. At 1a0–1b8 index and endpoint copies enlarge the frame. Adjust the width, timing and lifetime of the keep loads and the order of the two flag reads.

```diff
--- a/src/main/game_8003450C.c
+++ b/src/main/game_8003450C.c
@@ -95,5 +95,8 @@
     u8 *obj;

-    memcpy(&first_end, keep, sizeof(first_end));
+    first_end.x = keep[0];
+    first_end.y = keep[1];
+    first_end.z = keep[2];
+    first_end.w = keep[3];
     second_end.x = second_end.y = second_end.z = second_end.w = 0;
     first_start = *(NearPt *)&Nearobj_table[*pi];
```

### first-second-flag-reads

366/23411, 2356/2060 B. At 1a0–1b8 index and endpoint copies enlarge the frame. Adjust the width, timing and lifetime of the keep loads and the order of the two flag reads.

```diff
--- a/src/main/game_8003450C.c
+++ b/src/main/game_8003450C.c
@@ -98,6 +98,6 @@
     second_end.x = second_end.y = second_end.z = second_end.w = 0;
     first_start = *(NearPt *)&Nearobj_table[*pi];
+    first_flags = (u16)first_start.w;
     second_start = *(NearPt *)&Nearobj_table[*pj];
-    first_flags = (u16)first_start.w;
     second_flags = (u16)second_start.w;
     first_radius = first_flags & 0x1FF;
```

### keep-copy-after-first-pair

363/22672, 2360/2060 B. At 1a0–1b8 index and endpoint copies enlarge the frame. Adjust the width, timing and lifetime of the keep loads and the order of the two flag reads.

```diff
--- a/src/main/game_8003450C.c
+++ b/src/main/game_8003450C.c
@@ -95,5 +95,4 @@
     u8 *obj;

-    memcpy(&first_end, keep, sizeof(first_end));
     second_end.x = second_end.y = second_end.z = second_end.w = 0;
     first_start = *(NearPt *)&Nearobj_table[*pi];
@@ -101,4 +100,5 @@
     first_flags = (u16)first_start.w;
     second_flags = (u16)second_start.w;
+    memcpy(&first_end, keep, sizeof(first_end));
     first_radius = first_flags & 0x1FF;
     second_radius = second_flags & 0x1FF;
```

## Actor_anim_decode_frames

### decode-before-store-1

460/41396, 1848/1996 B. At 91c–948 the target keeps more packed fields live. Decode three scalar components before the first destination write in each vector. Preserve the fourth halfword.

```diff
--- a/src/main/actor_anim.c
+++ b/src/main/actor_anim.c
@@ -560,52 +560,132 @@
     Memory_copy_words(f2, MEMMAP_PTR(SCRATCHPAD(0x1D0)), 0xC);
     out1 = MEMMAP_PTR(SCRATCHPAD(0x120));
-    out1[0].x = Pose_field((u32 *)f1, 0);
-    out1[0].y = Pose_field((u32 *)f1, 1);
-    out1[0].z = Pose_field((u32 *)f1, 2);
-    out1[1].x = Pose_field((u32 *)f1, 3);
-    out1[1].y = Pose_field((u32 *)f1, 4);
-    out1[1].z = Pose_field((u32 *)f1, 5);
-    out1[2].x = Pose_field((u32 *)f1, 6);
-    out1[2].y = Pose_field((u32 *)f1, 7);
-    out1[2].z = Pose_field((u32 *)f1, 8);
-    out1[3].x = Pose_field((u32 *)f1, 9);
-    out1[3].y = Pose_field((u32 *)f1, 10);
-    out1[3].z = Pose_field((u32 *)f1, 11);
-    out1[4].x = Pose_field((u32 *)f1, 12);
-    out1[4].y = 0;
-    out1[4].z = 0;
-    out1[5].x = 0;
-    out1[5].y = Pose_field((u32 *)f1, 13);
-    out1[5].z = Pose_field((u32 *)f1, 14);
-    out1[6].x = Pose_field((u32 *)f1, 15);
-    out1[6].y = Pose_field((u32 *)f1, 16);
-    out1[6].z = Pose_field((u32 *)f1, 17);
-    out1[7].x = Pose_field((u32 *)f1, 18);
-    out1[7].y = 0;
-    out1[7].z = 0;
-    out1[8].x = 0;
-    out1[8].y = Pose_field((u32 *)f1, 19);
-    out1[8].z = Pose_field((u32 *)f1, 20);
-    out1[9].x = Pose_field((u32 *)f1, 21);
-    out1[9].y = Pose_field((u32 *)f1, 22);
-    out1[9].z = Pose_field((u32 *)f1, 23);
-    out1[10].x = Pose_field((u32 *)f1, 24);
-    out1[10].y = Pose_field((u32 *)f1, 25);
-    out1[10].z = Pose_field((u32 *)f1, 26);
-    out1[11].x = Pose_field((u32 *)f1, 27);
-    out1[11].y = 0;
-    out1[11].z = 0;
-    out1[12].x = Pose_field((u32 *)f1, 28);
-    out1[12].y = Pose_field((u32 *)f1, 29);
-    out1[12].z = Pose_field((u32 *)f1, 30);
-    out1[13].x = Pose_field((u32 *)f1, 31);
-    out1[13].y = Pose_field((u32 *)f1, 32);
-    out1[13].z = Pose_field((u32 *)f1, 33);
-    out1[14].x = Pose_field((u32 *)f1, 34);
-    out1[14].y = 0;
-    out1[14].z = 0;
-    out1[15].x = Pose_field((u32 *)f1, 35);
-    out1[15].y = Pose_field((u32 *)f1, 36);
-    out1[15].z = ((u8 *)f1)[0x38] << 4; /* PS1-layout: packed stream byte 0x38. */
+    {
+        s16 x = Pose_field((u32 *)f1, 0);
+        s16 y = Pose_field((u32 *)f1, 1);
+        s16 z = Pose_field((u32 *)f1, 2);
+        out1[0].x = x;
+        out1[0].y = y;
+        out1[0].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 3);
+        s16 y = Pose_field((u32 *)f1, 4);
+        s16 z = Pose_field((u32 *)f1, 5);
+        out1[1].x = x;
+        out1[1].y = y;
+        out1[1].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 6);
+        s16 y = Pose_field((u32 *)f1, 7);
+        s16 z = Pose_field((u32 *)f1, 8);
+        out1[2].x = x;
+        out1[2].y = y;
+        out1[2].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 9);
+        s16 y = Pose_field((u32 *)f1, 10);
+        s16 z = Pose_field((u32 *)f1, 11);
+        out1[3].x = x;
+        out1[3].y = y;
+        out1[3].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 12);
+        s16 y = 0;
+        s16 z = 0;
+        out1[4].x = x;
+        out1[4].y = y;
+        out1[4].z = z;
+    }
+    {
+        s16 x = 0;
+        s16 y = Pose_field((u32 *)f1, 13);
+        s16 z = Pose_field((u32 *)f1, 14);
+        out1[5].x = x;
+        out1[5].y = y;
+        out1[5].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 15);
+        s16 y = Pose_field((u32 *)f1, 16);
+        s16 z = Pose_field((u32 *)f1, 17);
+        out1[6].x = x;
+        out1[6].y = y;
+        out1[6].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 18);
+        s16 y = 0;
+        s16 z = 0;
+        out1[7].x = x;
+        out1[7].y = y;
+        out1[7].z = z;
+    }
+    {
+        s16 x = 0;
+        s16 y = Pose_field((u32 *)f1, 19);
+        s16 z = Pose_field((u32 *)f1, 20);
+        out1[8].x = x;
+        out1[8].y = y;
+        out1[8].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 21);
+        s16 y = Pose_field((u32 *)f1, 22);
+        s16 z = Pose_field((u32 *)f1, 23);
+        out1[9].x = x;
+        out1[9].y = y;
+        out1[9].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 24);
+        s16 y = Pose_field((u32 *)f1, 25);
+        s16 z = Pose_field((u32 *)f1, 26);
+        out1[10].x = x;
+        out1[10].y = y;
+        out1[10].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 27);
+        s16 y = 0;
+        s16 z = 0;
+        out1[11].x = x;
+        out1[11].y = y;
+        out1[11].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 28);
+        s16 y = Pose_field((u32 *)f1, 29);
+        s16 z = Pose_field((u32 *)f1, 30);
+        out1[12].x = x;
+        out1[12].y = y;
+        out1[12].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 31);
+        s16 y = Pose_field((u32 *)f1, 32);
+        s16 z = Pose_field((u32 *)f1, 33);
+        out1[13].x = x;
+        out1[13].y = y;
+        out1[13].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 34);
+        s16 y = 0;
+        s16 z = 0;
+        out1[14].x = x;
+        out1[14].y = y;
+        out1[14].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 35);
+        s16 y = Pose_field((u32 *)f1, 36);
+        s16 z = ((u8 *)f1)[0x38] << 4;
+        out1[15].x = x;
+        out1[15].y = y;
+        out1[15].z = z;
+    } /* PS1-layout: packed stream byte 0x38. */
     out2 = MEMMAP_PTR(SCRATCHPAD(0x1A0));
     out2[0].x = Pose_field((u32 *)f2, 0);
```

### decode-before-store-2

460/38476, 1784/1996 B. At 91c–948 the target keeps more packed fields live. Decode three scalar components before the first destination write in each vector. Preserve the fourth halfword.

```diff
--- a/src/main/actor_anim.c
+++ b/src/main/actor_anim.c
@@ -560,80 +560,205 @@
     Memory_copy_words(f2, MEMMAP_PTR(SCRATCHPAD(0x1D0)), 0xC);
     out1 = MEMMAP_PTR(SCRATCHPAD(0x120));
-    out1[0].x = Pose_field((u32 *)f1, 0);
-    out1[0].y = Pose_field((u32 *)f1, 1);
-    out1[0].z = Pose_field((u32 *)f1, 2);
-    out1[1].x = Pose_field((u32 *)f1, 3);
-    out1[1].y = Pose_field((u32 *)f1, 4);
-    out1[1].z = Pose_field((u32 *)f1, 5);
-    out1[2].x = Pose_field((u32 *)f1, 6);
-    out1[2].y = Pose_field((u32 *)f1, 7);
-    out1[2].z = Pose_field((u32 *)f1, 8);
-    out1[3].x = Pose_field((u32 *)f1, 9);
-    out1[3].y = Pose_field((u32 *)f1, 10);
-    out1[3].z = Pose_field((u32 *)f1, 11);
-    out1[4].x = Pose_field((u32 *)f1, 12);
-    out1[4].y = 0;
-    out1[4].z = 0;
-    out1[5].x = 0;
-    out1[5].y = Pose_field((u32 *)f1, 13);
-    out1[5].z = Pose_field((u32 *)f1, 14);
-    out1[6].x = Pose_field((u32 *)f1, 15);
-    out1[6].y = Pose_field((u32 *)f1, 16);
-    out1[6].z = Pose_field((u32 *)f1, 17);
-    out1[7].x = Pose_field((u32 *)f1, 18);
-    out1[7].y = 0;
-    out1[7].z = 0;
-    out1[8].x = 0;
-    out1[8].y = Pose_field((u32 *)f1, 19);
-    out1[8].z = Pose_field((u32 *)f1, 20);
-    out1[9].x = Pose_field((u32 *)f1, 21);
-    out1[9].y = Pose_field((u32 *)f1, 22);
-    out1[9].z = Pose_field((u32 *)f1, 23);
-    out1[10].x = Pose_field((u32 *)f1, 24);
-    out1[10].y = Pose_field((u32 *)f1, 25);
-    out1[10].z = Pose_field((u32 *)f1, 26);
-    out1[11].x = Pose_field((u32 *)f1, 27);
-    out1[11].y = 0;
-    out1[11].z = 0;
-    out1[12].x = Pose_field((u32 *)f1, 28);
-    out1[12].y = Pose_field((u32 *)f1, 29);
-    out1[12].z = Pose_field((u32 *)f1, 30);
-    out1[13].x = Pose_field((u32 *)f1, 31);
-    out1[13].y = Pose_field((u32 *)f1, 32);
-    out1[13].z = Pose_field((u32 *)f1, 33);
-    out1[14].x = Pose_field((u32 *)f1, 34);
-    out1[14].y = 0;
-    out1[14].z = 0;
-    out1[15].x = Pose_field((u32 *)f1, 35);
-    out1[15].y = Pose_field((u32 *)f1, 36);
-    out1[15].z = ((u8 *)f1)[0x38] << 4; /* PS1-layout: packed stream byte 0x38. */
+    {
+        s16 x = Pose_field((u32 *)f1, 0);
+        s16 y = Pose_field((u32 *)f1, 1);
+        s16 z = Pose_field((u32 *)f1, 2);
+        out1[0].x = x;
+        out1[0].y = y;
+        out1[0].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 3);
+        s16 y = Pose_field((u32 *)f1, 4);
+        s16 z = Pose_field((u32 *)f1, 5);
+        out1[1].x = x;
+        out1[1].y = y;
+        out1[1].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 6);
+        s16 y = Pose_field((u32 *)f1, 7);
+        s16 z = Pose_field((u32 *)f1, 8);
+        out1[2].x = x;
+        out1[2].y = y;
+        out1[2].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 9);
+        s16 y = Pose_field((u32 *)f1, 10);
+        s16 z = Pose_field((u32 *)f1, 11);
+        out1[3].x = x;
+        out1[3].y = y;
+        out1[3].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 12);
+        s16 y = 0;
+        s16 z = 0;
+        out1[4].x = x;
+        out1[4].y = y;
+        out1[4].z = z;
+    }
+    {
+        s16 x = 0;
+        s16 y = Pose_field((u32 *)f1, 13);
+        s16 z = Pose_field((u32 *)f1, 14);
+        out1[5].x = x;
+        out1[5].y = y;
+        out1[5].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 15);
+        s16 y = Pose_field((u32 *)f1, 16);
+        s16 z = Pose_field((u32 *)f1, 17);
+        out1[6].x = x;
+        out1[6].y = y;
+        out1[6].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 18);
+        s16 y = 0;
+        s16 z = 0;
+        out1[7].x = x;
+        out1[7].y = y;
+        out1[7].z = z;
+    }
+    {
+        s16 x = 0;
+        s16 y = Pose_field((u32 *)f1, 19);
+        s16 z = Pose_field((u32 *)f1, 20);
+        out1[8].x = x;
+        out1[8].y = y;
+        out1[8].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 21);
+        s16 y = Pose_field((u32 *)f1, 22);
+        s16 z = Pose_field((u32 *)f1, 23);
+        out1[9].x = x;
+        out1[9].y = y;
+        out1[9].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 24);
+        s16 y = Pose_field((u32 *)f1, 25);
+        s16 z = Pose_field((u32 *)f1, 26);
+        out1[10].x = x;
+        out1[10].y = y;
+        out1[10].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 27);
+        s16 y = 0;
+        s16 z = 0;
+        out1[11].x = x;
+        out1[11].y = y;
+        out1[11].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 28);
+        s16 y = Pose_field((u32 *)f1, 29);
+        s16 z = Pose_field((u32 *)f1, 30);
+        out1[12].x = x;
+        out1[12].y = y;
+        out1[12].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 31);
+        s16 y = Pose_field((u32 *)f1, 32);
+        s16 z = Pose_field((u32 *)f1, 33);
+        out1[13].x = x;
+        out1[13].y = y;
+        out1[13].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 34);
+        s16 y = 0;
+        s16 z = 0;
+        out1[14].x = x;
+        out1[14].y = y;
+        out1[14].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f1, 35);
+        s16 y = Pose_field((u32 *)f1, 36);
+        s16 z = ((u8 *)f1)[0x38] << 4;
+        out1[15].x = x;
+        out1[15].y = y;
+        out1[15].z = z;
+    } /* PS1-layout: packed stream byte 0x38. */
     out2 = MEMMAP_PTR(SCRATCHPAD(0x1A0));
-    out2[0].x = Pose_field((u32 *)f2, 0);
-    out2[0].y = Pose_field((u32 *)f2, 1);
-    out2[0].z = Pose_field((u32 *)f2, 2);
-    out2[1].x = Pose_field((u32 *)f2, 3);
-    out2[1].y = Pose_field((u32 *)f2, 4);
-    out2[1].z = Pose_field((u32 *)f2, 5);
-    out2[2].x = Pose_field((u32 *)f2, 6);
-    out2[2].y = Pose_field((u32 *)f2, 7);
-    out2[2].z = Pose_field((u32 *)f2, 8);
-    out2[3].x = Pose_field((u32 *)f2, 9);
-    out2[3].y = Pose_field((u32 *)f2, 10);
-    out2[3].z = Pose_field((u32 *)f2, 11);
-    out2[4].x = Pose_field((u32 *)f2, 12);
-    out2[4].y = 0;
-    out2[4].z = 0;
-    out2[5].x = 0;
-    out2[5].y = Pose_field((u32 *)f2, 13);
-    out2[5].z = Pose_field((u32 *)f2, 14);
-    out2[6].x = Pose_field((u32 *)f2, 15);
-    out2[6].y = Pose_field((u32 *)f2, 16);
-    out2[6].z = Pose_field((u32 *)f2, 17);
-    out2[7].x = Pose_field((u32 *)f2, 18);
-    out2[7].y = 0;
-    out2[7].z = 0;
-    out2[8].x = 0;
-    out2[8].y = Pose_field((u32 *)f2, 19);
-    out2[8].z = Pose_field((u32 *)f2, 20);
+    {
+        s16 x = Pose_field((u32 *)f2, 0);
+        s16 y = Pose_field((u32 *)f2, 1);
+        s16 z = Pose_field((u32 *)f2, 2);
+        out2[0].x = x;
+        out2[0].y = y;
+        out2[0].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f2, 3);
+        s16 y = Pose_field((u32 *)f2, 4);
+        s16 z = Pose_field((u32 *)f2, 5);
+        out2[1].x = x;
+        out2[1].y = y;
+        out2[1].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f2, 6);
+        s16 y = Pose_field((u32 *)f2, 7);
+        s16 z = Pose_field((u32 *)f2, 8);
+        out2[2].x = x;
+        out2[2].y = y;
+        out2[2].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f2, 9);
+        s16 y = Pose_field((u32 *)f2, 10);
+        s16 z = Pose_field((u32 *)f2, 11);
+        out2[3].x = x;
+        out2[3].y = y;
+        out2[3].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f2, 12);
+        s16 y = 0;
+        s16 z = 0;
+        out2[4].x = x;
+        out2[4].y = y;
+        out2[4].z = z;
+    }
+    {
+        s16 x = 0;
+        s16 y = Pose_field((u32 *)f2, 13);
+        s16 z = Pose_field((u32 *)f2, 14);
+        out2[5].x = x;
+        out2[5].y = y;
+        out2[5].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f2, 15);
+        s16 y = Pose_field((u32 *)f2, 16);
+        s16 z = Pose_field((u32 *)f2, 17);
+        out2[6].x = x;
+        out2[6].y = y;
+        out2[6].z = z;
+    }
+    {
+        s16 x = Pose_field((u32 *)f2, 18);
+        s16 y = 0;
+        s16 z = 0;
+        out2[7].x = x;
+        out2[7].y = y;
+        out2[7].z = z;
+    }
+    {
+        s16 x = 0;
+        s16 y = Pose_field((u32 *)f2, 19);
+        s16 z = Pose_field((u32 *)f2, 20);
+        out2[8].x = x;
+        out2[8].y = y;
+        out2[8].z = z;
+    }
     out1[0].x = (s16)(out1[0].x << 4) >> 4;
     out1[0].y = (s16)(out1[0].y << 4) >> 4;
```

### decode-stream-lifetimes

471/45041, 2000/1996 B. Name both input streams after the scratch copies before reading packed fields, reducing parameter lifetimes at entry.

```diff
--- a/src/main/actor_anim.c
+++ b/src/main/actor_anim.c
@@ -554,4 +554,5 @@
     s32 *f1 = Pose_frame(r, slot1, 0x98);
     s32 *f2 = Pose_frame(r, slot2, 0xFC);
+    u32 *stream1, *stream2;
     PoseVector8 *out1;
     PoseVector8 *out2;
@@ -559,81 +560,83 @@
     Memory_copy_words(f1, MEMMAP_PTR(SCRATCHPAD(0x164)), 0x12);
     Memory_copy_words(f2, MEMMAP_PTR(SCRATCHPAD(0x1D0)), 0xC);
+    stream1 = (u32 *)f1;
+    stream2 = (u32 *)f2;
     out1 = MEMMAP_PTR(SCRATCHPAD(0x120));
-    out1[0].x = Pose_field((u32 *)f1, 0);
-    out1[0].y = Pose_field((u32 *)f1, 1);
-    out1[0].z = Pose_field((u32 *)f1, 2);
-    out1[1].x = Pose_field((u32 *)f1, 3);
-    out1[1].y = Pose_field((u32 *)f1, 4);
-    out1[1].z = Pose_field((u32 *)f1, 5);
-    out1[2].x = Pose_field((u32 *)f1, 6);
-    out1[2].y = Pose_field((u32 *)f1, 7);
-    out1[2].z = Pose_field((u32 *)f1, 8);
-    out1[3].x = Pose_field((u32 *)f1, 9);
-    out1[3].y = Pose_field((u32 *)f1, 10);
-    out1[3].z = Pose_field((u32 *)f1, 11);
-    out1[4].x = Pose_field((u32 *)f1, 12);
+    out1[0].x = Pose_field(stream1, 0);
+    out1[0].y = Pose_field(stream1, 1);
+    out1[0].z = Pose_field(stream1, 2);
+    out1[1].x = Pose_field(stream1, 3);
+    out1[1].y = Pose_field(stream1, 4);
+    out1[1].z = Pose_field(stream1, 5);
+    out1[2].x = Pose_field(stream1, 6);
+    out1[2].y = Pose_field(stream1, 7);
+    out1[2].z = Pose_field(stream1, 8);
+    out1[3].x = Pose_field(stream1, 9);
+    out1[3].y = Pose_field(stream1, 10);
+    out1[3].z = Pose_field(stream1, 11);
+    out1[4].x = Pose_field(stream1, 12);
     out1[4].y = 0;
     out1[4].z = 0;
     out1[5].x = 0;
-    out1[5].y = Pose_field((u32 *)f1, 13);
-    out1[5].z = Pose_field((u32 *)f1, 14);
-    out1[6].x = Pose_field((u32 *)f1, 15);
-    out1[6].y = Pose_field((u32 *)f1, 16);
-    out1[6].z = Pose_field((u32 *)f1, 17);
-    out1[7].x = Pose_field((u32 *)f1, 18);
+    out1[5].y = Pose_field(stream1, 13);
+    out1[5].z = Pose_field(stream1, 14);
+    out1[6].x = Pose_field(stream1, 15);
+    out1[6].y = Pose_field(stream1, 16);
+    out1[6].z = Pose_field(stream1, 17);
+    out1[7].x = Pose_field(stream1, 18);
     out1[7].y = 0;
     out1[7].z = 0;
     out1[8].x = 0;
-    out1[8].y = Pose_field((u32 *)f1, 19);
-    out1[8].z = Pose_field((u32 *)f1, 20);
-    out1[9].x = Pose_field((u32 *)f1, 21);
-    out1[9].y = Pose_field((u32 *)f1, 22);
-    out1[9].z = Pose_field((u32 *)f1, 23);
-    out1[10].x = Pose_field((u32 *)f1, 24);
-    out1[10].y = Pose_field((u32 *)f1, 25);
-    out1[10].z = Pose_field((u32 *)f1, 26);
-    out1[11].x = Pose_field((u32 *)f1, 27);
+    out1[8].y = Pose_field(stream1, 19);
+    out1[8].z = Pose_field(stream1, 20);
+    out1[9].x = Pose_field(stream1, 21);
+    out1[9].y = Pose_field(stream1, 22);
+    out1[9].z = Pose_field(stream1, 23);
+    out1[10].x = Pose_field(stream1, 24);
+    out1[10].y = Pose_field(stream1, 25);
+    out1[10].z = Pose_field(stream1, 26);
+    out1[11].x = Pose_field(stream1, 27);
     out1[11].y = 0;
     out1[11].z = 0;
-    out1[12].x = Pose_field((u32 *)f1, 28);
-    out1[12].y = Pose_field((u32 *)f1, 29);
-    out1[12].z = Pose_field((u32 *)f1, 30);
-    out1[13].x = Pose_field((u32 *)f1, 31);
-    out1[13].y = Pose_field((u32 *)f1, 32);
-    out1[13].z = Pose_field((u32 *)f1, 33);
-    out1[14].x = Pose_field((u32 *)f1, 34);
+    out1[12].x = Pose_field(stream1, 28);
+    out1[12].y = Pose_field(stream1, 29);
+    out1[12].z = Pose_field(stream1, 30);
+    out1[13].x = Pose_field(stream1, 31);
+    out1[13].y = Pose_field(stream1, 32);
+    out1[13].z = Pose_field(stream1, 33);
+    out1[14].x = Pose_field(stream1, 34);
     out1[14].y = 0;
     out1[14].z = 0;
-    out1[15].x = Pose_field((u32 *)f1, 35);
-    out1[15].y = Pose_field((u32 *)f1, 36);
+    out1[15].x = Pose_field(stream1, 35);
+    out1[15].y = Pose_field(stream1, 36);
     out1[15].z = ((u8 *)f1)[0x38] << 4; /* PS1-layout: packed stream byte 0x38. */
     out2 = MEMMAP_PTR(SCRATCHPAD(0x1A0));
-    out2[0].x = Pose_field((u32 *)f2, 0);
-    out2[0].y = Pose_field((u32 *)f2, 1);
-    out2[0].z = Pose_field((u32 *)f2, 2);
-    out2[1].x = Pose_field((u32 *)f2, 3);
-    out2[1].y = Pose_field((u32 *)f2, 4);
-    out2[1].z = Pose_field((u32 *)f2, 5);
-    out2[2].x = Pose_field((u32 *)f2, 6);
-    out2[2].y = Pose_field((u32 *)f2, 7);
-    out2[2].z = Pose_field((u32 *)f2, 8);
-    out2[3].x = Pose_field((u32 *)f2, 9);
-    out2[3].y = Pose_field((u32 *)f2, 10);
-    out2[3].z = Pose_field((u32 *)f2, 11);
-    out2[4].x = Pose_field((u32 *)f2, 12);
+    out2[0].x = Pose_field(stream2, 0);
+    out2[0].y = Pose_field(stream2, 1);
+    out2[0].z = Pose_field(stream2, 2);
+    out2[1].x = Pose_field(stream2, 3);
+    out2[1].y = Pose_field(stream2, 4);
+    out2[1].z = Pose_field(stream2, 5);
+    out2[2].x = Pose_field(stream2, 6);
+    out2[2].y = Pose_field(stream2, 7);
+    out2[2].z = Pose_field(stream2, 8);
+    out2[3].x = Pose_field(stream2, 9);
+    out2[3].y = Pose_field(stream2, 10);
+    out2[3].z = Pose_field(stream2, 11);
+    out2[4].x = Pose_field(stream2, 12);
     out2[4].y = 0;
     out2[4].z = 0;
     out2[5].x = 0;
-    out2[5].y = Pose_field((u32 *)f2, 13);
-    out2[5].z = Pose_field((u32 *)f2, 14);
-    out2[6].x = Pose_field((u32 *)f2, 15);
-    out2[6].y = Pose_field((u32 *)f2, 16);
-    out2[6].z = Pose_field((u32 *)f2, 17);
-    out2[7].x = Pose_field((u32 *)f2, 18);
+    out2[5].y = Pose_field(stream2, 13);
+    out2[5].z = Pose_field(stream2, 14);
+    out2[6].x = Pose_field(stream2, 15);
+    out2[6].y = Pose_field(stream2, 16);
+    out2[6].z = Pose_field(stream2, 17);
+    out2[7].x = Pose_field(stream2, 18);
     out2[7].y = 0;
     out2[7].z = 0;
     out2[8].x = 0;
-    out2[8].y = Pose_field((u32 *)f2, 19);
-    out2[8].z = Pose_field((u32 *)f2, 20);
+    out2[8].y = Pose_field(stream2, 19);
+    out2[8].z = Pose_field(stream2, 20);
     out1[0].x = (s16)(out1[0].x << 4) >> 4;
     out1[0].y = (s16)(out1[0].y << 4) >> 4;
```
