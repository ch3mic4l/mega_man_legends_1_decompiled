# Main FUNCTIONAL pass 9 — measured C variants

BASE `c59edd791bbe966377b9156226fe651086a669f7`. Figures are differing lines / score / built:expected bytes, including relocation and jump-table comparisons. Each measured form was compiled with the unit’s normal PS1 flags and linked by replacing only that unit object in the normal main linker script. Other FUNCTIONAL wrappers used INCLUDE_ASM. The private ELF supplied relocation addresses to `tools/diff.py`’s comparison engine. A zero also required equal size and a whole-main binary comparison. No generated assembly or game bytes are retained.

168 linked measurements across 56 functions: 164 new forms plus four explicitly labelled historical controls; 162 new forms remain after rejecting two bad private diagnostics. 8 source/context/link failures are recorded but are not measured attempts. Patches use zero context to fit the repository’s 512 KiB artifact cap. Each is against BASE unless its heading names an earlier measured form; figures always compare with the original expected code. The scratch-only include path is retained literally; recreate the private header shown below before reproducing those proposals.

## Private snapshot header (proposal only)

This authored header was never installed in the repository or admitted as a production macro. Its PC arm snapshots all eight source bytes before any destination write, including odd source addresses and partial overlap. The PS1 arm preserves the unaligned-capable byte-array aggregate expression. P5/RB3 still bars promotion without an explicit ruling for this shape.

```c
#ifndef FNLMAIN9_SNAPSHOT_PROPOSAL_H
#define FNLMAIN9_SNAPSHOT_PROPOSAL_H
/* Private ruling study only: partial-overlap copies remain excluded by P5.
 * ps1-split macros: FNL_SNAPSHOT8
 * Proposed shape: eight complete source bytes before any destination byte. */
typedef struct { u8 b[8]; } FnlSnapshot8;
#ifdef VERSION_PC
static inline void fnl_snapshot8_(void *dst, const void *src) {
    u8 snapshot[8];
    u32 i;
    for (i = 0; i < 8; i++) snapshot[i] = ((const u8 *)src)[i];
    for (i = 0; i < 8; i++) ((u8 *)dst)[i] = snapshot[i];
}
#define FNL_SNAPSHOT8(dst, src) fnl_snapshot8_((dst), (src))
#else
#define FNL_SNAPSHOT8(dst, src) (*(FnlSnapshot8 *)(dst) = *(const FnlSnapshot8 *)(src))
#endif
#endif
```

## Measurement pipeline

Apply each zero-context C patch with `git apply --unidiff-zero` on BASE in task scratch (or its explicitly named prior-form base), then enable only its FUNCTIONAL wrapper (helper-only declaration blocks stay active), and keep all other FUNCTIONAL wrappers on INCLUDE_ASM. The following are the actual normal unit pipelines; substitute the named candidate source/object paths. The source flags include the unit’s existing absolute-extern configuration, not a new per-function override.

`main/game_800203A8`:

```sh
cpp-12 -undef -nostdinc -Iinclude -DVERSION_US -DMASPSX_INCLUDE_ASM_HACK CANDIDATE.c | bin/gcc-2.7.2-psx/cc1 -O2 -G32 -funsigned-char -quiet -mcpu=3000 -fpeephole -ffunction-cse -fpcc-struct-return -fcommon -fverbose-asm -fgnu-linker -mgas -msoft-float -gcoff | .venv/bin/python tools/extern_absolute.py --symbol D_800987DC --symbol D_8009893C -- .venv/bin/python tools/maspsx/maspsx.py --aspsx-version=2.56 --expand-div -G32 | mipsel-linux-gnu-as -march=r3000 -mtune=r3000 -no-pad-sections -O1 -G0 -Iinclude -o CANDIDATE.o
```

`main/game_800485E4`:

```sh
cpp-12 -undef -nostdinc -Iinclude -DVERSION_US -DMASPSX_INCLUDE_ASM_HACK CANDIDATE.c | bin/gcc-2.7.2-psx/cc1 -O2 -G32 -funsigned-char -quiet -mcpu=3000 -fpeephole -ffunction-cse -fpcc-struct-return -fcommon -fverbose-asm -fgnu-linker -mgas -msoft-float -gcoff | .venv/bin/python tools/extern_absolute.py --symbol D_80098934 -- .venv/bin/python tools/maspsx/maspsx.py --aspsx-version=2.56 --expand-div -G32 | mipsel-linux-gnu-as -march=r3000 -mtune=r3000 -no-pad-sections -O1 -G0 -Iinclude -o CANDIDATE.o
```

For each candidate, replace only its unit object path in a private copy of `build/us/main.ld`, then link and compare:

```sh
mipsel-linux-gnu-ld -nostdlib --no-check-sections -T CANDIDATE.main.ld -T build/us/main.undefined_syms_auto.txt -T build/us/main.undefined_funcs_auto.txt -T build/us/main.aliases.ld -e __SN_ENTRY_POINT -o CANDIDATE.main.elf
```

Call `tools.diff.diff_function(ROOT, function, candidate_object, expected_unit_object, context=2, elf=candidate_elf, original=tools.diff.original_symbols(ROOT, unit))`; this is the comparison engine of `tools/diff.py`. For a zero, extract the private ELF as binary and compare to normal `build/us/main.bin`. Each heading below identifies the exact function, candidate and returned figure. The full-unit BASE census uses the same compiler with `-DNON_MATCHING` and the normal current ELF. Native equivalence evidence is limited to the named controls below and the retained promoted fixture.

## Landed promotion

Final committed source, including the plain-form simplifications identified before promotion. The one-line marker correction changes comments only. Normal linked comparison is MATCH, 440 bytes, with whole-image `make check` green.

```diff
diff --git a/src/main/game_800485E4.c b/src/main/game_800485E4.c
index 1f4fa97ba8..ec9ca43115 100644
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1403,8 +1403,8 @@ void Map_set_probe_vector(Vec3i *vec) {
 s32 Map_collide_move(SVECTOR *pos, SVECTOR *dst, s32 mode, u32 flag);

 extern s32 D_80098AC4[]; /* the probe's height: the +4 word of the vector D_80098AC0, declared where Contact_probe_floor uses it */
-#ifdef NON_MATCHING
-/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_8004B414.c (pc_functest: literal truth-table rows, each also run through a model of the asm on the same input, and random records, on the production callee chain Map_set_probe_vector, Pool_class_of_id, Map_collide_move, Map_part_collide and the box tests: the result bits 0x300, 0xC00 and 0x3000 alone and combined); a match attempt (the near-match of docs/hard.md: the second read of each scratchpad halfword only reloads through a volatile first read, 18 differing lines at best here, then the permuter in an earlier session: score 200) stays open. */
+/* Equivalence test: src/pc/functest/func_8004B414.c; the production collision
+ * callees are exercised by literal truth-table rows and randomized records. */
 /* The position update of an actor record after its collision move: Map_collide_move moves the working position of the record's (x, y, z) at +0x14
  * towards the saved one at +0x2C (the mode byte +0x74; `flag` 0x8000 for the record class zero, byte +1 below 0x10; the vector at the PS1 address in +0x78, or none,
  * gives the offsets Map_set_probe_vector puts in the scratchpad). A positive result r says which axes moved (0x300 x, 0xC00 z, 0x3000 y): each one
@@ -1417,59 +1417,65 @@ extern s32 D_80098AC4[]; /* the probe's height: the +4 word of the vector D_8009
 #define SPAD16S(off) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(off)))
 #define SPAD8(off) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(off)))

+/* FAKEMATCH(D7, carry-temp, edited body): one-field scratch pointers and restore values held across unrelated clears (M13/M15, 2026-11-02); functest retained. */
 s32 func_8004B414(u8 *rec) {
-    u32 vec = *(u32 *)(rec + 0x78);
+    u32 vec = *(u32 *)(rec + 0x78); /* PS1-layout */
     u32 flag;
     s32 r;

     Map_set_probe_vector(vec != 0 ? PS1_P(Vec3i, vec) : NULL);
     flag = (Pool_class_of_id(rec[1]) == 0) << 15; /* PS1-layout */
     /* PS1-layout: the actor record's position +0x14, target +0x2C and mode byte +0x74 */
-    r = Map_collide_move((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag);
-    if (r == 0) {
-        return r;
-    }
-    if (r > 0) {
-        if (r & 0x300) {
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
-        }
-        if (r & 0xC00) {
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
-        }
-        if (r & 0x3000) {
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
-        }
-        if (*(s8 *)(rec + 0x74) != 2) {
-            rec[0x74] = SPAD8(0xF6);
-        }
-        return r;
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
+    r = Map_collide_move((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag); /* PS1-layout */
+    if (r != 0) {
+        if (r > 0) {
+            typedef struct { s16 x, y, z; } ProbePoint;
+            PS1_LAYOUT(ProbePoint, 6);
+            if (r & 0x300) {
+                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+                *(u16 *)(rec + 0x14) = probe->x; /* PS1-layout */
+                *(s32 *)(rec + 0x1C) = (s32)((u32)(s32)probe->x << 16); /* PS1-layout */
+            }
+            if (r & 0xC00) {
+                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+                *(u16 *)(rec + 0x18) = probe->z; /* PS1-layout */
+                *(s32 *)(rec + 0x24) = (s32)((u32)(s32)probe->z << 16); /* PS1-layout */
+            }
+            if (r & 0x3000) {
+                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+                *(u16 *)(rec + 0x16) = probe->y; /* PS1-layout */
+                *(s32 *)(rec + 0x20) = (s32)((u32)(s32)probe->y << 16); /* PS1-layout */
+            }
+            if (*(s8 *)(rec + 0x74) != 2) { /* PS1-layout */
+                rec[0x74] = SPAD8(0xF6);
+            }
+            return r;
+        }
+        if (flag != 0) {
+            /* PS1-layout: saved position +0x2C/+0x30, fixed words +0x34/+0x3C, mode +0x74. */
+            u32 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30); /* PS1-layout */
+            s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C); /* PS1-layout */
+            s32 mode = *(s8 *)(rec + 0x74); /* PS1-layout */
+
+            *(u16 *)(rec + 0x48) = 0; /* PS1-layout */
+            *(u16 *)(rec + 0x44) = 0; /* PS1-layout */
+            *(u16 *)(rec + 0x14) = h2C; /* PS1-layout */
+            *(u16 *)(rec + 0x18) = h30; /* PS1-layout */
+            *(s32 *)(rec + 0x1C) = w34; /* PS1-layout */
+            *(s32 *)(rec + 0x24) = w3C; /* PS1-layout */
+            if (mode != 0) {
+                rec[0x74] = 0;
+                *(u16 *)(rec + 0x46) = 0; /* PS1-layout */
+                *(u16 *)(rec + 0x16) = *(u16 *)(rec + 0x2E); /* PS1-layout */
+                *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38); /* PS1-layout */
+            }
+        } else {
+            *(SVECTOR *)(rec + 0x14) = *(SVECTOR *)(rec + 0x2C); /* PS1-layout */
+            *(s32 *)(rec + 0x1C) = *(s32 *)(rec + 0x34); /* PS1-layout */
+            *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38); /* PS1-layout */
+            *(s32 *)(rec + 0x24) = *(s32 *)(rec + 0x3C); /* PS1-layout */
+            *(s32 *)(rec + 0x28) = *(s32 *)(rec + 0x40); /* PS1-layout */
         }
-    } else {
-        *(SVECTOR *)(rec + 0x14) = *(SVECTOR *)(rec + 0x2C);
-        *(s32 *)(rec + 0x1C) = *(s32 *)(rec + 0x34);
-        *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38);
-        *(s32 *)(rec + 0x24) = *(s32 *)(rec + 0x3C);
-        *(s32 *)(rec + 0x28) = *(s32 *)(rec + 0x40);
     }
     return r;
 }
@@ -1477,9 +1483,6 @@ s32 func_8004B414(u8 *rec) {
 #undef SPAD16
 #undef SPAD16S
 #undef SPAD8
-#else
-INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004B414);
-#endif

 /* Load the effect's collision bounds and test its move against the stage.
  * Copy the corrected axes from scratchpad on a hit. A negative result
```

## Moji_cmd_call_selected

### flag-halfword-lifetime

New constrained narrow local before the depth update; selector/flag is register-only and fits its declared type (P-Q1), unlike fnlmain6 u32 flag. Preserve post-call reload and the real void prototype.

Individual link: 4 / 170 / 116:112. Physical linked words different: 11.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6765,0 +6766 @@
+    u16 flag = Moji_call_index | 0x500;
@@ -6769 +6770 @@
-    func_8001DA8C(Moji_call_index | 0x500);
+    func_8001DA8C(flag);
```

### selector-byte-lifetime

New constrained narrow local before the depth update; selector/flag is register-only and fits its declared type (P-Q1), unlike fnlmain6 u32 flag. Preserve post-call reload and the real void prototype.

Individual link: 4 / 170 / 116:112. Physical linked words different: 11.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6765,0 +6766 @@
+    u8 selector = Moji_call_index;
@@ -6769 +6770 @@
-    func_8001DA8C(Moji_call_index | 0x500);
+    func_8001DA8C(selector | 0x500);
```

### tail-f1-live-word

New combination: the post-call fetched word is live across a single-statement F1 store rather than the entire fetch/store being inside F1. Test v1 allocation at target +0x50 and return setup in its load delay slot.

Individual link: 4 / 170 / 116:112. Physical linked words different: 11.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6765,0 +6766 @@
+    u32 flag = Moji_call_index | 0x500;
@@ -6769,3 +6770,7 @@
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
-    return 1;
+    func_8001DA8C(flag);
+    {
+        s32 *position = &slot->w6C;
+        s32 script = D_8008CBA4[Moji_call_index];
+        do { *position = script; } while (0);
+        return 1;
+    }
```

### single-expression-copy-and-return

New tail ownership: place post-call copy and literal in one return expression. The comma sequences the real store before the return value, with no cancellation or fake predicate. Target +0x50 loads the word into v1 and uses the load delay for v0=1; prior separate store and F1 store forms kept the value in v0.

Individual link: 4 / 170 / 116:112. Physical linked words different: 11.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6765,0 +6766 @@
+    u16 flag = Moji_call_index | 0x500;
@@ -6769,3 +6770,2 @@
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
-    return 1;
+    func_8001DA8C(flag);
+    return (slot->w6C = D_8008CBA4[Moji_call_index], 1);
```

### single-return-expression-f1

New one-return F1 variant of the comma-expression tail, isolating the actual store+return expression as a single statement. Unlike earlier F1 store, the constant result belongs inside the same statement. The actual void flag-callee prototype and post-call selector reload remain unchanged.

Individual link: 4 / 170 / 116:112. Physical linked words different: 11.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6765,0 +6766 @@
+    u16 flag = Moji_call_index | 0x500;
@@ -6769,3 +6770,2 @@
-    func_8001DA8C(Moji_call_index | 0x500);
-    slot->w6C = D_8008CBA4[Moji_call_index];
-    return 1;
+    func_8001DA8C(flag);
+    do { return (slot->w6C = D_8008CBA4[Moji_call_index], 1); } while (0);
```

## Map_draw_queued_tiles

### projection-aggregate

New frame grouping: point and three live MAC outputs form one aggregate. Retain PC pad zero through PS1_RESIDUE; test the empty queue-load slot without changing the queue count or callee effects.

Individual link: 22 / 517 / 388:380. Physical linked words different: 93.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -952,2 +952 @@
-        SVECTOR v;
-        s32 out[3];
+        struct { SVECTOR point; s32 mac[3]; } projected;
@@ -959,3 +958,3 @@
-        v.vx = ((w >> 24) << 9) - 0x7F00;
-        v.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
-        v.vy = -((u32)(w & 0x1F00) >> 1);
+        projected.point.vx = ((w >> 24) << 9) - 0x7F00;
+        projected.point.vz = (((w >> 16) & 0xFF) << 9) - 0x7F00;
+        projected.point.vy = -((u32)(w & 0x1F00) >> 1);
@@ -963,3 +962,3 @@
-        v.pad = 0;
-        gte_lwc2(0, &v, 0);
-        gte_lwc2(1, &v, 4);
+        PS1_RESIDUE(projected.point.pad);
+        gte_lwc2(0, &projected.point, 0);
+        gte_lwc2(1, &projected.point, 4);
@@ -974,2 +973,2 @@
-        gte_swc2_mac(out);
-        z = out[2];
+        gte_swc2_mac(projected.mac);
+        z = projected.mac[2];
@@ -978 +977 @@
-        Tile_draw_subdivided(PS1_P(u8, p) + 8, &v, tile);
+        Tile_draw_subdivided(PS1_P(u8, p) + 8, &projected.point, tile);
```

### pad-after-mac

New placement of the defined pad store after MAC output and before the opaque tile draw. The GTE ignores upper VZ bits, while the tile callee needs pad zero; test whether keeping that PC-visible zero later avoids the queue-load slot.

Individual link: 2 / 210 / 380:380. Physical linked words different: 2.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -963 +963 @@
-        v.pad = 0;
+        PS1_RESIDUE(v.pad);
@@ -975,0 +976 @@
+        v.pad = 0;
```

### volatile-queue-read

New volatile qualification only on queue reads, with the admitted residue macro. Unlike prior LWC2/address/cursor trials, constrain the loop load itself to test target empty delay-slot scheduling; prospective volatile+ps1-split only.

Individual link: 22 / 517 / 388:380. Physical linked words different: 93.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -948 +948 @@
-    u32 *queue = D_800BBE50;
+    volatile u32 *queue = D_800BBE50;
@@ -963 +963 @@
-        v.pad = 0;
+        PS1_RESIDUE(v.pad);
```

### residue-node-memory-z

New combination of admitted pad residue, the existing canonical StgNode layout for +0x18, and memory-operand GTE loads. Earlier fnlmain6 memory-load forms retained the pad store; this tests the saved vector-address register created when it is omitted. No numeric table base or overlapping tail view.

Individual link: 15 / 579 / 392:380. Physical linked words different: 88.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -943,0 +944 @@
+#include "stagedata.h"
@@ -954 +955 @@
-        u8 *rec;
+        StgNode *rec;
@@ -963 +964 @@
-        v.pad = 0;
+        PS1_RESIDUE(v.pad);
@@ -965 +966 @@
-        gte_lwc2(1, &v, 4);
+        gte_lwc2_m(1, &v, 4);
@@ -969 +970 @@
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            rec = PS1_P(StgNode, D_80139F04[((w << 1) & 0xF8) >> 2]);
@@ -973 +974 @@
-        p = *(u32 *)(rec + 0x18); /* PS1-layout */
+        p = rec->sub[0];
```

### residue-node-memory-both

New combination of admitted pad residue, the existing canonical StgNode layout for +0x18, and memory-operand GTE loads. Earlier fnlmain6 memory-load forms retained the pad store; this tests the saved vector-address register created when it is omitted. No numeric table base or overlapping tail view.

Individual link: 17 / 689 / 388:380. Physical linked words different: 89.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -943,0 +944 @@
+#include "stagedata.h"
@@ -954 +955 @@
-        u8 *rec;
+        StgNode *rec;
@@ -963,3 +964,3 @@
-        v.pad = 0;
-        gte_lwc2(0, &v, 0);
-        gte_lwc2(1, &v, 4);
+        PS1_RESIDUE(v.pad);
+        gte_lwc2_m(0, &v, 0);
+        gte_lwc2_m(1, &v, 4);
@@ -969 +970 @@
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            rec = PS1_P(StgNode, D_80139F04[((w << 1) & 0xF8) >> 2]);
@@ -973 +974 @@
-        p = *(u32 *)(rec + 0x18); /* PS1-layout */
+        p = rec->sub[0];
```

### residue-node-individual-mac

New direct individual MAC spill invocations rather than the combined macro, with the canonical node and residue. Targets the stack-output address that shares the vector base in the omitted-pad compile; all register transfers stay in the same order.

Individual link: 23 / 717 / 388:380. Physical linked words different: 94.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -943,0 +944 @@
+#include "stagedata.h"
@@ -954 +955 @@
-        u8 *rec;
+        StgNode *rec;
@@ -963 +964 @@
-        v.pad = 0;
+        PS1_RESIDUE(v.pad);
@@ -969 +970 @@
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            rec = PS1_P(StgNode, D_80139F04[((w << 1) & 0xF8) >> 2]);
@@ -973,2 +974,4 @@
-        p = *(u32 *)(rec + 0x18); /* PS1-layout */
-        gte_swc2_mac(out);
+        p = rec->sub[0];
+        gte_swc2(25, out, 0);
+        gte_swc2(26, out, 4);
+        gte_swc2(27, out, 8);
```

### residue-only-control

New isolated residue control, without the typed StgNode or GTE memory-operand changes in this pass earlier combinations. Target has an empty queue load slot and no pad store; the registered residue preserves native zero. Separates the table-base register pressure caused by omitting the pad from the record-type and GTE-input changes.

Individual link: 22 / 517 / 388:380. Physical linked words different: 93.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -963 +963 @@
-        v.pad = 0;
+        PS1_RESIDUE(v.pad);
```

### residue-halfword-tile-owner

New exact-width queued tile owner on the isolated residue form. The asm explicitly keeps only the low halfword for the later tile callee; all uses fit u16. Test whether reducing the post-projection tile pseudo lifetime avoids hoisting the stage-table address into an extra saved register.

Individual link: 6 / 380 / 384:380. Physical linked words different: 30.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -957 +957 @@
-        u32 tile;
+        u16 tile;
@@ -963 +963 @@
-        v.pad = 0;
+        PS1_RESIDUE(v.pad);
```

### residue-index-first-table-add

New direct typed pointer addition with the index operand first, corresponding to target indexed addu at 0x1EE0. Both forms address the same u32 array element without integer-address conversion, numeric base substitution, cast read or negative index. Combined with isolated residue to remove the spurious pad store.

Individual link: 22 / 517 / 388:380. Physical linked words different: 93.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -963 +963 @@
-        v.pad = 0;
+        PS1_RESIDUE(v.pad);
@@ -969 +969 @@
-            rec = PS1_P(u8, D_80139F04[((w << 1) & 0xF8) >> 2]);
+            rec = PS1_P(u8, *((((w << 1) & 0xF8) >> 2) + D_80139F04));
```

### residue-u16-to-wide-cast

New explicit zero-extension boundary into the existing full-width tile owner, rather than a bitwise mask or a u16 owner. The u16-only form delays normalization until the tile-call slot; target normalizes before GTE. Cast is a register conversion, not a memory width view; all original u32 tile bits are preserved.

Individual link: 22 / 517 / 388:380. Physical linked words different: 93.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -962,2 +962,2 @@
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile = (u16)w;
+        PS1_RESIDUE(v.pad);
```

### residue-narrow-then-wide-tile

New separate narrow input and wide ABI owner. Both source values fit exactly, but the wide tile must be normalized before its branch and later call, unlike the prior u16-only form. Test whether separating those lifetimes keeps the target early andi without hoisting the table base.

Individual link: 1 / 10 / 380:380. Physical linked words different: 1.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -956,0 +957 @@
+        u16 tile_word;
@@ -962,2 +963,3 @@
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        tile_word = w;
+        tile = tile_word;
+        PS1_RESIDUE(v.pad);
```

### residue-tile-definition-f1

New one-assignment F1 at the actual tile definition before GTE projection. This targets the same early-normalization and invariant-address lifetime without changing record type, loop walk or memory-operand GTE interface; it is distinct from prior pad-store and outer-vector forms.

Individual link: 23 / 577 / 388:380. Physical linked words different: 93.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -962,2 +962,2 @@
-        tile = w & 0xFFFF;
-        v.pad = 0;
+        do { tile = w & 0xFFFF; } while (0);
+        PS1_RESIDUE(v.pad);
```

## Map_wall_resolve_diagonal

### wide-cross-low-word

New widened signed cross product followed by explicit low-word extraction, on fnlmain6 delay-z lifetime. Unlike wide-x/wide-z delta types, widen the multiply itself; all later products remain unsigned wrapping.

Not measured: source/context/link failed. compiling <scratch>/Map_wall_resolve_diagonal--wide-cross-low-word/candidate.c at -G32 failed: <scratch>/Map_wall_resolve_diagonal--wide-cross-low-word/candidate.c: In function `Map_wall_resolve_diagonal': <scratch>/Map_wall_resolve_diagonal--wide-cross-low-word/candidate.c:2982: `s64' undeclared (first use this function) <scratch>/Map_wall_resolve_diagonal--wide-cross-low-word/candidate.c:2982: (Each undeclared identifier is reported only once <scratch>/Map_wall_resolve_diagonal--wide-cross-low-word/candidate.c:2982: for each function it appears in.) <scratch>/Map_wall_resolve_diagonal--wide-cross-low-word/candidate.c:2982: parse error befor

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2981,5 +2981,9 @@
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        s64 product = (s64)dx * (s64)dz;
+        u32 cross = (u32)product;
+        u32 nz = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        dz = (s32)(cross * (u32)dz);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
```

### prior-delay-z-control

Reproduce fnlmain6 diag16-delay-z against current BASE. Control only; not a new lever.

Historical control only: fnlmain6 delayed-Z control. Excluded from new hand-form counts; the initial lever description above was superseded by this audit.

Individual link: 1 / 10 / 724:724. Physical linked words different: 1.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2981,5 +2981,8 @@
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
```

### wide-cross-low-word-corrected

Correct the scratch-only s64 spelling to long long. Widen the initial cross product itself, then truncate; fnlmain6 wide-z/ wide-x widened final cubic products, not this operation.

Individual link: 1 / 10 / 724:724. Physical linked words different: 1.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2981,5 +2981,9 @@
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
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
```

### numerator-pair

New actual numerator array, indexed only at 0 and 1. Test whether independent output components preserve multiply source ownership at target 0x7A28 without cancellation or a narrowing copy.

Individual link: 42 / 431 / 732:724. Physical linked words different: 108.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2981,5 +2981,9 @@
-    t = (u32)dx * (u32)dz;
-    den = (u32)dx * (u32)dx;
-    den += (u32)dz * (u32)dz;
-    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
-    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
+    {
+        u32 cross = (u32)dx * (u32)dz;
+        u32 numerators[2];
+        numerators[1] = cross * (u32)dx;
+        den = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
+        numerators[0] = cross * (u32)dz;
+        e[0] = PS1_DIV((s32)numerators[0], den);
+        e[2] = PS1_DIV((s32)numerators[1], den);
+    }
```

### volatile-position

New volatility only on real position fields, on the measured wide-cross form. Test whether retaining field access sequencing changes destructive numerator allocation without adding cancellation or narrowing the mode.

Individual link: 38 / 2710 / 768:724. Physical linked words different: 169.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2948 +2948 @@
-    Point *point = (Point *)pos;
+    volatile Point *point = (volatile Point *)pos;
@@ -2981,5 +2981,9 @@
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
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
```

### coordinate-as-numerator

New reuse of the fully consumed point-Z coordinate local as the signed numerator. M14 allows a dead local to take a second real value. This separates the product destination from its dz input at target 0x7A28.

Individual link: 8 / 50 / 724:724. Physical linked words different: 8.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2981,5 +2981,9 @@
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
+        pz = (s32)(cross * (u32)dz);
+        e[0] = PS1_DIV(pz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
```

### unsigned-wide-final

New unsigned full-precision final product followed by low-word extraction. fnlmain6 used signed long long final products; test how unsigned widening assigns the multiplier destination without relying on overflow.

Individual link: 1 / 10 / 724:724. Physical linked words different: 1.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2981,5 +2981,9 @@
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
+        dz = (s32)((unsigned long long)cross * (u32)dz);
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
```

### boolean-correction-latch

New register-only 0/1 branch latch after quotient narrowing. Tests whether the correction join changes the earlier product allocation; preserves all three signed absolute-value comparisons and scratch reads.

Individual link: 48 / 2728 / 744:724. Physical linked words different: 51.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2981,5 +2981,9 @@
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
+        e[0] = PS1_DIV(dz, den);
+        e[2] = PS1_DIV((s32)nz, den);
+    }
@@ -2991,2 +2995,4 @@
-    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) == 0 || (e[0] < 0 ? -e[0] : e[0]) < (e[1] < 0 ? -e[1] : e[1])
-        || (e[2] < 0 ? -e[2] : e[2]) < (e[1] < 0 ? -e[1] : e[1])) {
+    {
+    u8 move_xz = (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) == 0 || (e[0] < 0 ? -e[0] : e[0]) < (e[1] < 0 ? -e[1] : e[1])
+        || (e[2] < 0 ? -e[2] : e[2]) < (e[1] < 0 ? -e[1] : e[1]));
+    if (move_xz) {
@@ -3004,0 +3011 @@
+    }
```

## Model_split_quad

### uv-halfword-copy

New P-Q1 constrained halfword copies of the two byte-loaded UV endpoints. fnlmain6 tested u8 and s32; this targets their t0/a3 live ranges without changing load width or arithmetic range (inputs 0..255).

Individual link: 31 / 445 / 1344:1344. Physical linked words different: 160.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1889 +1889,2 @@
-    s32 u0, v0, u1, v1, u2, v2, u3, v3;
+    s32 u0, v0, u2, v2, u3, v3;
+    u16 u1, v1;
```

### uv-signed-halfword-copy

New P-Q1 constrained halfword copies of the two byte-loaded UV endpoints. fnlmain6 tested u8 and s32; this targets their t0/a3 live ranges without changing load width or arithmetic range (inputs 0..255).

Individual link: 30 / 345 / 1340:1344. Physical linked words different: 92.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1889 +1889,2 @@
-    s32 u0, v0, u1, v1, u2, v2, u3, v3;
+    s32 u0, v0, u2, v2, u3, v3;
+    s16 u1, v1;
```

### triangle-publish-f1

New F1 boundary around only the triangle cursor publication; test the missing lw-to-move at 0x4704/0x6304, preserving the original subsequent reload by catPrimLen.

Individual link: 24 / 590 / 1344:1344. Physical linked words different: 82.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2003 +2003 @@
-            *(u32 *)SPAD(0x70) = last + 0x20;
+            do { *(u32 *)SPAD(0x70) = last + 0x20; } while (0);
```

### u1-load-f1

New F1 boundary around only the u1 endpoint byte load. Prior fnlmain6 reordered ordinary loads/stores; the target fixes u1/v1 to t0/a3, so constrain a single load live range while retaining its exact byte access and all uses.

Individual link: 41 / 685 / 1340:1344. Physical linked words different: 103.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1949 +1949 @@
-    u1 = *(u8 *)SPAD(0x18A);
+    do { u1 = *(u8 *)SPAD(0x18A); } while (0);
```

### v1-load-f1

New F1 boundary around only the v1 endpoint byte load. Prior fnlmain6 reordered ordinary loads/stores; the target fixes u1/v1 to t0/a3, so constrain a single load live range while retaining its exact byte access and all uses.

Individual link: 40 / 675 / 1340:1344. Physical linked words different: 102.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1950 +1950 @@
-    v1 = *(u8 *)SPAD(0x18B);
+    do { v1 = *(u8 *)SPAD(0x18B); } while (0);
```

### triangle-fetch-f1

New F1 only around the triangle allocation fetch, unlike the measured publication F1. Target 0x4704/0x6304 loads a temporary and then copies it; this tests that exact fetch lifetime without changing allocation order.

Individual link: 30 / 980 / 1344:1344. Physical linked words different: 82.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2001 +2001 @@
-            prim = *(u32 *)SPAD(0x70);
+            do { prim = *(u32 *)SPAD(0x70); } while (0);
```

## Model_split_quad_copy

### uv-halfword-copy

New P-Q1 constrained halfword copies of the two byte-loaded UV endpoints. fnlmain6 tested u8 and s32; this targets their t0/a3 live ranges without changing load width or arithmetic range (inputs 0..255).

Individual link: 33 / 550 / 1348:1344. Physical linked words different: 221.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2802 +2802,2 @@
-    s32 u0, v0, u1, v1, u2, v2, u3, v3;
+    s32 u0, v0, u2, v2, u3, v3;
+    u16 u1, v1;
```

### uv-signed-halfword-copy

New P-Q1 constrained halfword copies of the two byte-loaded UV endpoints. fnlmain6 tested u8 and s32; this targets their t0/a3 live ranges without changing load width or arithmetic range (inputs 0..255).

Individual link: 32 / 450 / 1344:1344. Physical linked words different: 33.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2802 +2802,2 @@
-    s32 u0, v0, u1, v1, u2, v2, u3, v3;
+    s32 u0, v0, u2, v2, u3, v3;
+    s16 u1, v1;
```

### u1-load-f1

New F1 boundary around only the u1 endpoint byte load. Prior fnlmain6 reordered ordinary loads/stores; the target fixes u1/v1 to t0/a3, so constrain a single load live range while retaining its exact byte access and all uses.

Individual link: 43 / 790 / 1344:1344. Physical linked words different: 44.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2862 +2862 @@
-    u1 = *(u8 *)SPAD(0x18A);
+    do { u1 = *(u8 *)SPAD(0x18A); } while (0);
```

### v1-load-f1

New F1 boundary around only the v1 endpoint byte load. Prior fnlmain6 reordered ordinary loads/stores; the target fixes u1/v1 to t0/a3, so constrain a single load live range while retaining its exact byte access and all uses.

Individual link: 42 / 780 / 1344:1344. Physical linked words different: 43.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2863 +2863 @@
-    v1 = *(u8 *)SPAD(0x18B);
+    do { v1 = *(u8 *)SPAD(0x18B); } while (0);
```

## Map_edge_move_nearer

### boolean-axis-latch

New admitted narrow-latch lever: keep the exact short-circuit predicate and its flag reads, but retain its 0/1 result across the axis branch. fnlmain6 tried sign/flag branch rewrites; this tests a register-only boolean join at target 0x8134.

Individual link: 35 / 1806 / 1036:1032. Physical linked words different: 83.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -3120,2 +3120,4 @@
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    {
+    u8 move_x = (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
+        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2])));
+    if (move_x) {
@@ -3130,0 +3133 @@
+    }
```

### boolean-axis-wide-control

Wide control for the new boolean-axis latch. Distinguishes a source CFG change from the narrow-copy device.

Individual link: 30 / 1156 / 1032:1032. Physical linked words different: 63.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -3120,2 +3120,4 @@
-    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
-        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2]))) {
+    {
+    s32 move_x = (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
+        ((ABS(edge_delta[0]) < ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(edge_delta[0]) < ABS(edge_delta[2])));
+    if (move_x) {
@@ -3130,0 +3133 @@
+    }
```

## Map_walk_models_mode23

### descriptor-selector-lifetime

Twin control of the new explicit dispatch selector at target 0x6520. Preserve all group advancement and the two typed callback arguments.

Not measured: source/context/link failed. compiling <scratch>/Map_walk_models_mode23--descriptor-selector-lifetime/candidate.c at -G32 failed: <scratch>/Map_walk_models_mode23--descriptor-selector-lifetime/candidate.c: In function `Map_walk_models_mode23': <scratch>/Map_walk_models_mode23--descriptor-selector-lifetime/candidate.c:2958: `D_80089890' undeclared (first use this function) <scratch>/Map_walk_models_mode23--descriptor-selector-lifetime/candidate.c:2958: (Each undeclared identifier is reported only once <scratch>/Map_walk_models_mode23--descriptor-selector-lifetime/candidate.c:2958: for each function it appears in.) <scratch>/Map_walk_models_mode23--descriptor-selector-life

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2974,0 +2975 @@
+                    u32 selector;
@@ -2994 +2995,2 @@
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    selector = packed >> 31;
+                    PS1_FN(ModelFn, fns[selector])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
```

### descriptor-selector-context

Same authored selector trial with private declarations restored: ModelFn and D_80089890 live in the other FUNCTIONAL wrapper. The prior scratch compile failed, so only this compiled figure is evidence for this row.

Individual link: 20 / 813 / 416:416. Physical linked words different: 20.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2949,0 +2950,2 @@
+    extern u32 D_80089890[];
+    typedef void ModelFn(u8 *data, s32 depth);
@@ -2974,0 +2977 @@
+                    u32 selector;
@@ -2994 +2997,2 @@
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    selector = packed >> 31;
+                    PS1_FN(ModelFn, fns[selector])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
```

## Map_walk_models_mode01

### post-clear-table-mask

Historical fnlmain6 walk01-mask-first control: the exact authored table-after-highbit-clear and invariant-mask edits repeat that earlier form (18 / 1129 / 416:416); not a new lever.

Historical control only: fnlmain6 walk01-mask-first (exact authored edit-text repeat; historical control). Excluded from new hand-form counts; the initial lever description above was superseded by this audit.

Individual link: 18 / 1129 / 416:416. Physical linked words different: 18.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2039 +2039,2 @@
-    u32 *fns = &D_80089890[mode * 4];
+    const u32 address_mask = PSX_TAG_ADDR_MASK;
+    u32 *fns;
@@ -2041,0 +2043 @@
+    fns = &D_80089890[mode * 4];
@@ -2052 +2054 @@
-                    u8 *model = PS1_KUSEG_P(u8, tail->model & PSX_TAG_ADDR_MASK);
+                    u8 *model = PS1_KUSEG_P(u8, tail->model & address_mask);
@@ -2075 +2077 @@
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & address_mask), out[2]);
```

### descriptor-selector-lifetime

New separate dispatch selector value from the same packed word, after LOD selection. Targets a0/v1 ownership at 0x4920 while retaining the actual group bitmask and call depth. The descriptor and selector remain unsigned full-width.

Individual link: 20 / 813 / 416:416. Physical linked words different: 20.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2055,0 +2056 @@
+                    u32 selector;
@@ -2075 +2076,2 @@
-                    PS1_FN(ModelFn, fns[packed >> 31])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
+                    selector = packed >> 31;
+                    PS1_FN(ModelFn, fns[selector])(PS1_KUSEG_P(u8, packed & PSX_TAG_ADDR_MASK), out[2]);
```

## Tile_draw_by_depth

### depth-pad-after-mac

New delayed defined pad store after the three MAC transfers, as in the new queue trial, instead of only omitting the pad. GTE uses low Z half; drawing still sees pad zero and the queue branch remains unchanged.

Individual link: 22 / 860 / 420:424. Physical linked words different: 100.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -675 +675 @@
-    v.pad = 0;
+    PS1_RESIDUE(v.pad);
@@ -688,0 +689 @@
+    v.pad = 0;
```

### depth-count-volatile-read

New volatile qualification of only the count read, leaving the later ordinary count store. Aim at the independent address materialization at 0x168C, unlike previous tile-width and GTE transfer forms. Prospective volatile+ps1-split only.

Individual link: 19 / 695 / 416:424. Physical linked words different: 93.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -675 +675 @@
-    v.pad = 0;
+    PS1_RESIDUE(v.pad);
@@ -696 +696 @@
-        u32 n = D_8009886C[0];
+        u32 n = *(volatile u32 *)D_8009886C;
```

## func_8004B414

### typed-probe-reloads

New single honest six-byte scratch point view used for all three corrected axes, after Map_collide_move. Unlike prior one-axis pointers, its three actual fields justify the common base; unsigned shifts define negative-coordinate wrap. Volatile form tests the target reloads after record halfword stores.

Individual link: 9 / 655 / 440:440. Physical linked words different: 10.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1432,0 +1433,2 @@
+        typedef struct { s16 x, y, z; } ProbePoint;
+        ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
@@ -1434,2 +1436,2 @@
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            *(u16 *)(rec + 0x14) = (u16)probe->x;
+            *(s32 *)(rec + 0x1C) = (s32)((u32)(s32)probe->x << 16);
@@ -1438,2 +1440,2 @@
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            *(u16 *)(rec + 0x18) = (u16)probe->z;
+            *(s32 *)(rec + 0x24) = (s32)((u32)(s32)probe->z << 16);
@@ -1442,2 +1444,2 @@
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            *(u16 *)(rec + 0x16) = (u16)probe->y;
+            *(s32 *)(rec + 0x20) = (s32)((u32)(s32)probe->y << 16);
```

### typed-volatile-probe-reloads

New single honest six-byte scratch point view used for all three corrected axes, after Map_collide_move. Unlike prior one-axis pointers, its three actual fields justify the common base; unsigned shifts define negative-coordinate wrap. Volatile form tests the target reloads after record halfword stores.

Individual link: 12 / 1255 / 440:440. Physical linked words different: 13.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1432,0 +1433,2 @@
+        typedef struct { s16 x, y, z; } ProbePoint;
+        volatile ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
@@ -1434,2 +1436,2 @@
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            *(u16 *)(rec + 0x14) = (u16)probe->x;
+            *(s32 *)(rec + 0x1C) = (s32)((u32)(s32)probe->x << 16);
@@ -1438,2 +1440,2 @@
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            *(u16 *)(rec + 0x18) = (u16)probe->z;
+            *(s32 *)(rec + 0x24) = (s32)((u32)(s32)probe->z << 16);
@@ -1442,2 +1444,2 @@
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            *(u16 *)(rec + 0x16) = (u16)probe->y;
+            *(s32 *)(rec + 0x20) = (s32)((u32)(s32)probe->y << 16);
```

### typed-probe-restore-loads

Follow the new typed-probe result: target 0x2F40 loads h2C/h30 before the two words and mode. Reorder only independent loads with no intervening store or call (M12).

Individual link: 4 / 265 / 440:440. Physical linked words different: 5.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1432,0 +1433,2 @@
+        typedef struct { s16 x, y, z; } ProbePoint;
+        ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
@@ -1434,2 +1436,2 @@
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            *(u16 *)(rec + 0x14) = (u16)probe->x;
+            *(s32 *)(rec + 0x1C) = (s32)((u32)(s32)probe->x << 16);
@@ -1438,2 +1440,2 @@
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            *(u16 *)(rec + 0x18) = (u16)probe->z;
+            *(s32 *)(rec + 0x24) = (s32)((u32)(s32)probe->z << 16);
@@ -1442,2 +1444,2 @@
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            *(u16 *)(rec + 0x16) = (u16)probe->y;
+            *(s32 *)(rec + 0x20) = (s32)((u32)(s32)probe->y << 16);
@@ -1450,0 +1453,2 @@
+        u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);
+        s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
@@ -1452,2 +1455,0 @@
-        s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
-        u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);
```

### typed-probe-statement-base

New declaration/assignment separation at the positive branch, combined with restore-load order, to test the target delay-slot LUI at 0x2E94. The real scratch base serves three fields, not a one-use manufactured view.

Individual link: 4 / 265 / 440:440. Physical linked words different: 5.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1432,0 +1433,3 @@
+        typedef struct { s16 x, y, z; } ProbePoint;
+        ProbePoint *probe;
+        probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
@@ -1434,2 +1437,2 @@
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            *(u16 *)(rec + 0x14) = (u16)probe->x;
+            *(s32 *)(rec + 0x1C) = (s32)((u32)(s32)probe->x << 16);
@@ -1438,2 +1441,2 @@
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            *(u16 *)(rec + 0x18) = (u16)probe->z;
+            *(s32 *)(rec + 0x24) = (s32)((u32)(s32)probe->z << 16);
@@ -1442,2 +1445,2 @@
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            *(u16 *)(rec + 0x16) = (u16)probe->y;
+            *(s32 *)(rec + 0x20) = (s32)((u32)(s32)probe->y << 16);
@@ -1450,0 +1454,2 @@
+        u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);
+        s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
@@ -1452,2 +1456,0 @@
-        s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
-        u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);
```

### typed-probe-common-return

New shared r return around the existing positive/negative cases, on the four-line typed-probe result. The target leaves the zero-hit branch delay slot empty; early return r lets cc1 fill it with a literal zero.

Individual link: 2 / 60 / 440:440. Physical linked words different: 3.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1429,3 +1429 @@
-    if (r == 0) {
-        return r;
-    }
+    if (r != 0) {
@@ -1432,0 +1431,2 @@
+        typedef struct { s16 x, y, z; } ProbePoint;
+        ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
@@ -1434,2 +1434,2 @@
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            *(u16 *)(rec + 0x14) = (u16)probe->x;
+            *(s32 *)(rec + 0x1C) = (s32)((u32)(s32)probe->x << 16);
@@ -1438,2 +1438,2 @@
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            *(u16 *)(rec + 0x18) = (u16)probe->z;
+            *(s32 *)(rec + 0x24) = (s32)((u32)(s32)probe->z << 16);
@@ -1442,2 +1442,2 @@
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            *(u16 *)(rec + 0x16) = (u16)probe->y;
+            *(s32 *)(rec + 0x20) = (s32)((u32)(s32)probe->y << 16);
@@ -1450,0 +1451,2 @@
+        u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);
+        s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
@@ -1452,2 +1453,0 @@
-        s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
-        u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);
@@ -1472,0 +1473 @@
+    }
```

### per-axis-typed-base

New branch-local scratch bases on the typed view. Aim to sink the X-base LUI into the 0x300 branch slot at 0x2E94; each pointer addresses an honest scratch record and is consumed without an intervening call (prospective D7 if the style rule requires it).

Individual link: 2 / 205 / 440:440. Physical linked words different: 2.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1432,0 +1433 @@
+        typedef struct { s16 x, y, z; } ProbePoint;
@@ -1434,2 +1435,3 @@
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+            *(u16 *)(rec + 0x14) = (u16)probe->x;
+            *(s32 *)(rec + 0x1C) = (s32)((u32)(s32)probe->x << 16);
@@ -1438,2 +1440,3 @@
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+            *(u16 *)(rec + 0x18) = (u16)probe->z;
+            *(s32 *)(rec + 0x24) = (s32)((u32)(s32)probe->z << 16);
@@ -1442,2 +1445,3 @@
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+            *(u16 *)(rec + 0x16) = (u16)probe->y;
+            *(s32 *)(rec + 0x20) = (s32)((u32)(s32)probe->y << 16);
@@ -1450,0 +1455,2 @@
+        u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);
+        s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
@@ -1452,2 +1457,0 @@
-        s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
-        u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);
```

### per-axis-common-return

Combine the two residual causes: shared return for the zero result and branch-local bases for the positive corrections, preserving the newly recovered restore-load order.

Individual link: 0 / 0 / 440:440. Physical linked words different: 0. Whole main binary equal: yes.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1429,3 +1429 @@
-    if (r == 0) {
-        return r;
-    }
+    if (r != 0) {
@@ -1432,0 +1431 @@
+        typedef struct { s16 x, y, z; } ProbePoint;
@@ -1434,2 +1433,3 @@
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
+            ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+            *(u16 *)(rec + 0x14) = (u16)probe->x;
+            *(s32 *)(rec + 0x1C) = (s32)((u32)(s32)probe->x << 16);
@@ -1438,2 +1438,3 @@
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
+            ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+            *(u16 *)(rec + 0x18) = (u16)probe->z;
+            *(s32 *)(rec + 0x24) = (s32)((u32)(s32)probe->z << 16);
@@ -1442,2 +1443,3 @@
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
+            ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+            *(u16 *)(rec + 0x16) = (u16)probe->y;
+            *(s32 *)(rec + 0x20) = (s32)((u32)(s32)probe->y << 16);
@@ -1450,0 +1453,2 @@
+        u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);
+        s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
@@ -1452,2 +1455,0 @@
-        s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
-        u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);
@@ -1472,0 +1475 @@
+    }
```

### scoped-cache-x

Manual completion of the formlint cache control that its prologue insertion could not compile because ProbePoint is block-local. Put the cache in the actual x branch, after the real ProbePoint declaration, then use its one loaded signed halfword for both stores. Tests whether that field reread can be removed while retaining the linked match; production FAKEMATCH tokens are untouched.

Individual link: 10 / 435 / 432:440. Physical linked words different: 87.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1421 +1421 @@
-    u32 vec = *(u32 *)(rec + 0x78);
+    u32 vec = *(u32 *)(rec + 0x78); /* PS1-layout */
@@ -1428,45 +1428,51 @@
-    r = Map_collide_move((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag);
-    if (r == 0) {
-        return r;
-    }
-    if (r > 0) {
-        if (r & 0x300) {
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
-        }
-        if (r & 0xC00) {
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
-        }
-        if (r & 0x3000) {
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
-        }
-        if (*(s8 *)(rec + 0x74) != 2) {
-            rec[0x74] = SPAD8(0xF6);
-        }
-        return r;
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
+    r = Map_collide_move((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag); /* PS1-layout */
+    if (r != 0) {
+        if (r > 0) {
+            typedef struct { s16 x, y, z; } ProbePoint;
+            PS1_LAYOUT(ProbePoint, 6);
+            if (r & 0x300) {
+                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+                s16 corrected = probe->x;
+                *(u16 *)(rec + 0x14) = corrected; /* PS1-layout */
+                *(s32 *)(rec + 0x1C) = (s32)((u32)(s32)corrected << 16); /* PS1-layout */
+            }
+            if (r & 0xC00) {
+                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+                *(u16 *)(rec + 0x18) = probe->z; /* PS1-layout */
+                *(s32 *)(rec + 0x24) = (s32)((u32)(s32)probe->z << 16); /* PS1-layout */
+            }
+            if (r & 0x3000) {
+                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+                *(u16 *)(rec + 0x16) = probe->y; /* PS1-layout */
+                *(s32 *)(rec + 0x20) = (s32)((u32)(s32)probe->y << 16); /* PS1-layout */
+            }
+            if (*(s8 *)(rec + 0x74) != 2) { /* PS1-layout */
+                rec[0x74] = SPAD8(0xF6);
+            }
+            return r;
+        }
+        if (flag != 0) {
+            /* PS1-layout: saved position +0x2C/+0x30, fixed words +0x34/+0x3C, mode +0x74. */
+            u32 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30); /* PS1-layout */
+            s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C); /* PS1-layout */
+            s32 mode = *(s8 *)(rec + 0x74); /* PS1-layout */
+
+            *(u16 *)(rec + 0x48) = 0; /* PS1-layout */
+            *(u16 *)(rec + 0x44) = 0; /* PS1-layout */
+            *(u16 *)(rec + 0x14) = h2C; /* PS1-layout */
+            *(u16 *)(rec + 0x18) = h30; /* PS1-layout */
+            *(s32 *)(rec + 0x1C) = w34; /* PS1-layout */
+            *(s32 *)(rec + 0x24) = w3C; /* PS1-layout */
+            if (mode != 0) {
+                rec[0x74] = 0;
+                *(u16 *)(rec + 0x46) = 0; /* PS1-layout */
+                *(u16 *)(rec + 0x16) = *(u16 *)(rec + 0x2E); /* PS1-layout */
+                *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38); /* PS1-layout */
+            }
+        } else {
+            *(SVECTOR *)(rec + 0x14) = *(SVECTOR *)(rec + 0x2C); /* PS1-layout */
+            *(s32 *)(rec + 0x1C) = *(s32 *)(rec + 0x34); /* PS1-layout */
+            *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38); /* PS1-layout */
+            *(s32 *)(rec + 0x24) = *(s32 *)(rec + 0x3C); /* PS1-layout */
+            *(s32 *)(rec + 0x28) = *(s32 *)(rec + 0x40); /* PS1-layout */
+        }
```

### scoped-cache-z

Manual completion of the formlint cache control that its prologue insertion could not compile because ProbePoint is block-local. Put the cache in the actual z branch, after the real ProbePoint declaration, then use its one loaded signed halfword for both stores. Tests whether that field reread can be removed while retaining the linked match; production FAKEMATCH tokens are untouched.

Individual link: 6 / 315 / 428:440. Physical linked words different: 72.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1421 +1421 @@
-    u32 vec = *(u32 *)(rec + 0x78);
+    u32 vec = *(u32 *)(rec + 0x78); /* PS1-layout */
@@ -1428,45 +1428,51 @@
-    r = Map_collide_move((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag);
-    if (r == 0) {
-        return r;
-    }
-    if (r > 0) {
-        if (r & 0x300) {
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
-        }
-        if (r & 0xC00) {
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
-        }
-        if (r & 0x3000) {
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
-        }
-        if (*(s8 *)(rec + 0x74) != 2) {
-            rec[0x74] = SPAD8(0xF6);
-        }
-        return r;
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
+    r = Map_collide_move((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag); /* PS1-layout */
+    if (r != 0) {
+        if (r > 0) {
+            typedef struct { s16 x, y, z; } ProbePoint;
+            PS1_LAYOUT(ProbePoint, 6);
+            if (r & 0x300) {
+                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+                *(u16 *)(rec + 0x14) = probe->x; /* PS1-layout */
+                *(s32 *)(rec + 0x1C) = (s32)((u32)(s32)probe->x << 16); /* PS1-layout */
+            }
+            if (r & 0xC00) {
+                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+                s16 corrected = probe->z;
+                *(u16 *)(rec + 0x18) = corrected; /* PS1-layout */
+                *(s32 *)(rec + 0x24) = (s32)((u32)(s32)corrected << 16); /* PS1-layout */
+            }
+            if (r & 0x3000) {
+                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+                *(u16 *)(rec + 0x16) = probe->y; /* PS1-layout */
+                *(s32 *)(rec + 0x20) = (s32)((u32)(s32)probe->y << 16); /* PS1-layout */
+            }
+            if (*(s8 *)(rec + 0x74) != 2) { /* PS1-layout */
+                rec[0x74] = SPAD8(0xF6);
+            }
+            return r;
+        }
+        if (flag != 0) {
+            /* PS1-layout: saved position +0x2C/+0x30, fixed words +0x34/+0x3C, mode +0x74. */
+            u32 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30); /* PS1-layout */
+            s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C); /* PS1-layout */
+            s32 mode = *(s8 *)(rec + 0x74); /* PS1-layout */
+
+            *(u16 *)(rec + 0x48) = 0; /* PS1-layout */
+            *(u16 *)(rec + 0x44) = 0; /* PS1-layout */
+            *(u16 *)(rec + 0x14) = h2C; /* PS1-layout */
+            *(u16 *)(rec + 0x18) = h30; /* PS1-layout */
+            *(s32 *)(rec + 0x1C) = w34; /* PS1-layout */
+            *(s32 *)(rec + 0x24) = w3C; /* PS1-layout */
+            if (mode != 0) {
+                rec[0x74] = 0;
+                *(u16 *)(rec + 0x46) = 0; /* PS1-layout */
+                *(u16 *)(rec + 0x16) = *(u16 *)(rec + 0x2E); /* PS1-layout */
+                *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38); /* PS1-layout */
+            }
+        } else {
+            *(SVECTOR *)(rec + 0x14) = *(SVECTOR *)(rec + 0x2C); /* PS1-layout */
+            *(s32 *)(rec + 0x1C) = *(s32 *)(rec + 0x34); /* PS1-layout */
+            *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38); /* PS1-layout */
+            *(s32 *)(rec + 0x24) = *(s32 *)(rec + 0x3C); /* PS1-layout */
+            *(s32 *)(rec + 0x28) = *(s32 *)(rec + 0x40); /* PS1-layout */
+        }
```

### scoped-cache-y

Manual completion of the formlint cache control that its prologue insertion could not compile because ProbePoint is block-local. Put the cache in the actual y branch, after the real ProbePoint declaration, then use its one loaded signed halfword for both stores. Tests whether that field reread can be removed while retaining the linked match; production FAKEMATCH tokens are untouched.

Individual link: 6 / 315 / 428:440. Physical linked words different: 61.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1421 +1421 @@
-    u32 vec = *(u32 *)(rec + 0x78);
+    u32 vec = *(u32 *)(rec + 0x78); /* PS1-layout */
@@ -1428,45 +1428,51 @@
-    r = Map_collide_move((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag);
-    if (r == 0) {
-        return r;
-    }
-    if (r > 0) {
-        if (r & 0x300) {
-            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
-            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
-        }
-        if (r & 0xC00) {
-            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
-            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
-        }
-        if (r & 0x3000) {
-            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
-            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
-        }
-        if (*(s8 *)(rec + 0x74) != 2) {
-            rec[0x74] = SPAD8(0xF6);
-        }
-        return r;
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
+    r = Map_collide_move((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag); /* PS1-layout */
+    if (r != 0) {
+        if (r > 0) {
+            typedef struct { s16 x, y, z; } ProbePoint;
+            PS1_LAYOUT(ProbePoint, 6);
+            if (r & 0x300) {
+                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+                *(u16 *)(rec + 0x14) = probe->x; /* PS1-layout */
+                *(s32 *)(rec + 0x1C) = (s32)((u32)(s32)probe->x << 16); /* PS1-layout */
+            }
+            if (r & 0xC00) {
+                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+                *(u16 *)(rec + 0x18) = probe->z; /* PS1-layout */
+                *(s32 *)(rec + 0x24) = (s32)((u32)(s32)probe->z << 16); /* PS1-layout */
+            }
+            if (r & 0x3000) {
+                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
+                s16 corrected = probe->y;
+                *(u16 *)(rec + 0x16) = corrected; /* PS1-layout */
+                *(s32 *)(rec + 0x20) = (s32)((u32)(s32)corrected << 16); /* PS1-layout */
+            }
+            if (*(s8 *)(rec + 0x74) != 2) { /* PS1-layout */
+                rec[0x74] = SPAD8(0xF6);
+            }
+            return r;
+        }
+        if (flag != 0) {
+            /* PS1-layout: saved position +0x2C/+0x30, fixed words +0x34/+0x3C, mode +0x74. */
+            u32 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30); /* PS1-layout */
+            s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C); /* PS1-layout */
+            s32 mode = *(s8 *)(rec + 0x74); /* PS1-layout */
+
+            *(u16 *)(rec + 0x48) = 0; /* PS1-layout */
+            *(u16 *)(rec + 0x44) = 0; /* PS1-layout */
+            *(u16 *)(rec + 0x14) = h2C; /* PS1-layout */
+            *(u16 *)(rec + 0x18) = h30; /* PS1-layout */
+            *(s32 *)(rec + 0x1C) = w34; /* PS1-layout */
+            *(s32 *)(rec + 0x24) = w3C; /* PS1-layout */
+            if (mode != 0) {
+                rec[0x74] = 0;
+                *(u16 *)(rec + 0x46) = 0; /* PS1-layout */
+                *(u16 *)(rec + 0x16) = *(u16 *)(rec + 0x2E); /* PS1-layout */
+                *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38); /* PS1-layout */
+            }
+        } else {
+            *(SVECTOR *)(rec + 0x14) = *(SVECTOR *)(rec + 0x2C); /* PS1-layout */
+            *(s32 *)(rec + 0x1C) = *(s32 *)(rec + 0x34); /* PS1-layout */
+            *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38); /* PS1-layout */
+            *(s32 *)(rec + 0x24) = *(s32 *)(rec + 0x3C); /* PS1-layout */
+            *(s32 *)(rec + 0x28) = *(s32 *)(rec + 0x40); /* PS1-layout */
+        }
```

## Moji_frame_step

### volatile-phase-field

New explicit volatile access to phase byte for both switch and update; target 0x1327C/0x132A0 reads it twice. Existing PS1_ORDER barriers did not stop cc1 hoisting the update; this tests only the actual field accesses, not an extra read.

Individual link: 28 / 1920 / 300:304. Physical linked words different: 73.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -8370 +8370 @@
-    switch (slot->b7D) {
+    switch (((volatile MojiSlot *)slot)->b7D) {
@@ -8375 +8375 @@
-        slot->b7D += 2;
+        ((volatile MojiSlot *)slot)->b7D += 2;
```

### volatile-frame-record

New volatile qualification of the actual slot accesses throughout the frame update, instead of only phase. Target rereads script and hB4/hB6 between stores; preserve the original sequence and test full reload ownership without new inline assembly.

Individual link: 32 / 1335 / 316:304. Physical linked words different: 77.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -8370 +8370,2 @@
-    switch (slot->b7D) {
+    volatile MojiSlot *state = slot;
+    switch (state->b7D) {
@@ -8375,2 +8376,2 @@
-        slot->b7D += 2;
-        slot->flags |= 0x06000000;
+        state->b7D += 2;
+        state->flags |= 0x06000000;
@@ -8378 +8379 @@
-        t = PS1_P(u8, slot->w6C)[2];
+        t = PS1_P(u8, state->w6C)[2];
@@ -8380 +8381 @@
-        slot->w6C += 3;
+        state->w6C += 3;
@@ -8384,2 +8385,2 @@
-        slot->hB6 = t;
-        slot->hB4 = t;
+        state->hB6 = t;
+        state->hB4 = t;
@@ -8387 +8388 @@
-        hw0 = slot->hB4;
+        hw0 = state->hB4;
@@ -8391,2 +8392,2 @@
-        hh0 = slot->hB6;
-        wc0 = slot->wcells;
+        hh0 = state->hB6;
+        wc0 = state->wcells;
@@ -8394 +8395 @@
-        slot->quad[0] = -hw0;
+        state->quad[0] = -hw0;
@@ -8396 +8397 @@
-        slot->quad[1] = -hh0;
+        state->quad[1] = -hh0;
@@ -8398,2 +8399,2 @@
-        hw1 = slot->hB4;
-        hh1 = slot->hB6;
+        hw1 = state->hB4;
+        hh1 = state->hB6;
@@ -8401 +8402 @@
-        slot->quad[2] = hw1 + wc0 * 0xC;
+        state->quad[2] = hw1 + wc0 * 0xC;
@@ -8403 +8404 @@
-        hw2 = slot->hB4;
+        hw2 = state->hB4;
@@ -8405 +8406 @@
-        slot->quad[3] = -hh1;
+        state->quad[3] = -hh1;
@@ -8407 +8408 @@
-        hc0 = slot->hcells;
+        hc0 = state->hcells;
@@ -8409 +8410 @@
-        slot->quad[4] = -hw2;
+        state->quad[4] = -hw2;
@@ -8411,2 +8412,2 @@
-        hh2 = slot->hB6;
-        wc1 = slot->wcells;
+        hh2 = state->hB6;
+        wc1 = state->wcells;
@@ -8414 +8415 @@
-        slot->quad[5] = hh2 + hc0 * 0xC;
+        state->quad[5] = hh2 + hc0 * 0xC;
@@ -8416,2 +8417,2 @@
-        hw3 = slot->hB4;
-        hc1 = slot->hcells;
+        hw3 = state->hB4;
+        hc1 = state->hcells;
@@ -8419 +8420 @@
-        slot->quad[6] = hw3 + wc1 * 0xC;
+        state->quad[6] = hw3 + wc1 * 0xC;
@@ -8421 +8422 @@
-        hh3 = slot->hB6;
+        hh3 = state->hB6;
@@ -8423 +8424 @@
-        slot->quad[7] = hh3 + hc1 * 0xC;
+        state->quad[7] = hh3 + hc1 * 0xC;
@@ -8427 +8428 @@
-        slot->flags = (slot->flags | 0x10000000) & 0xF9FFFFFF;
+        state->flags = (state->flags | 0x10000000) & 0xF9FFFFFF;
```

### volatile-frame-operand-half

Combine full slot access sequencing with a constrained u16 copy of command byte +2 (0..255). Its use is two halfword stores; the target reloads those fields later rather than carrying an over-wide operand through them.

Individual link: 32 / 1335 / 316:304. Physical linked words different: 77.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -8370 +8370,2 @@
-    switch (slot->b7D) {
+    volatile MojiSlot *state = slot;
+    switch (state->b7D) {
@@ -8372 +8373,2 @@
-        u32 t, gp;
+        u16 t;
+        u32 gp;
@@ -8375,2 +8377,2 @@
-        slot->b7D += 2;
-        slot->flags |= 0x06000000;
+        state->b7D += 2;
+        state->flags |= 0x06000000;
@@ -8378 +8380 @@
-        t = PS1_P(u8, slot->w6C)[2];
+        t = PS1_P(u8, state->w6C)[2];
@@ -8380 +8382 @@
-        slot->w6C += 3;
+        state->w6C += 3;
@@ -8384,2 +8386,2 @@
-        slot->hB6 = t;
-        slot->hB4 = t;
+        state->hB6 = t;
+        state->hB4 = t;
@@ -8387 +8389 @@
-        hw0 = slot->hB4;
+        hw0 = state->hB4;
@@ -8391,2 +8393,2 @@
-        hh0 = slot->hB6;
-        wc0 = slot->wcells;
+        hh0 = state->hB6;
+        wc0 = state->wcells;
@@ -8394 +8396 @@
-        slot->quad[0] = -hw0;
+        state->quad[0] = -hw0;
@@ -8396 +8398 @@
-        slot->quad[1] = -hh0;
+        state->quad[1] = -hh0;
@@ -8398,2 +8400,2 @@
-        hw1 = slot->hB4;
-        hh1 = slot->hB6;
+        hw1 = state->hB4;
+        hh1 = state->hB6;
@@ -8401 +8403 @@
-        slot->quad[2] = hw1 + wc0 * 0xC;
+        state->quad[2] = hw1 + wc0 * 0xC;
@@ -8403 +8405 @@
-        hw2 = slot->hB4;
+        hw2 = state->hB4;
@@ -8405 +8407 @@
-        slot->quad[3] = -hh1;
+        state->quad[3] = -hh1;
@@ -8407 +8409 @@
-        hc0 = slot->hcells;
+        hc0 = state->hcells;
@@ -8409 +8411 @@
-        slot->quad[4] = -hw2;
+        state->quad[4] = -hw2;
@@ -8411,2 +8413,2 @@
-        hh2 = slot->hB6;
-        wc1 = slot->wcells;
+        hh2 = state->hB6;
+        wc1 = state->wcells;
@@ -8414 +8416 @@
-        slot->quad[5] = hh2 + hc0 * 0xC;
+        state->quad[5] = hh2 + hc0 * 0xC;
@@ -8416,2 +8418,2 @@
-        hw3 = slot->hB4;
-        hc1 = slot->hcells;
+        hw3 = state->hB4;
+        hc1 = state->hcells;
@@ -8419 +8421 @@
-        slot->quad[6] = hw3 + wc1 * 0xC;
+        state->quad[6] = hw3 + wc1 * 0xC;
@@ -8421 +8423 @@
-        hh3 = slot->hB6;
+        hh3 = state->hB6;
@@ -8423 +8425 @@
-        slot->quad[7] = hh3 + hc1 * 0xC;
+        state->quad[7] = hh3 + hc1 * 0xC;
@@ -8427 +8429 @@
-        slot->flags = (slot->flags | 0x10000000) & 0xF9FFFFFF;
+        state->flags = (state->flags | 0x10000000) & 0xF9FFFFFF;
```

## Mesh_draw_gouraud_quads

### named-gte-result-pair

New actual clip/depth aggregate for the two GTE spills. Target frame starts before mesh loads and uses an independent second-slot address; the prior pass changed vertex and colour pointers, not the result object.

Individual link: 31 / 1360 / 464:484. Physical linked words different: 119.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3627 +3627 @@
-    s32 t[2];
+    struct { s32 clip, depth; } result;
@@ -3657,2 +3657,2 @@
-                gte_swc2(24, &t[0], 0);
-                if (t[0] > 0) {
+                gte_swc2(24, &result.clip, 0);
+                if (result.clip > 0) {
@@ -3671,2 +3671,2 @@
-                    gte_swc2(7, &t[1], 0);
-                    p->tag = tag_len | ot[t[1] - D_80098550];
+                    gte_swc2(7, &result.depth, 0);
+                    p->tag = tag_len | ot[result.depth - D_80098550];
@@ -3674 +3674 @@
-                    ot[t[1] - D_80098550] = PS1_A(p) & addr_mask;
+                    ot[result.depth - D_80098550] = PS1_A(p) & addr_mask;
```

## Moji_cmd_E4_answer_swap

### volatile-text-snapshot

New volatile qualification of the actual text field load at the answered join, targeting the early s3 snapshot before flag writes. Preserve the one snapshot across both opaque text calls.

Individual link: 22 / 502 / 628:636. Physical linked words different: 157.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7716 +7716 @@
-            text = slot->w44;
+            text = ((volatile MojiSlot *)slot)->w44;
```

### volatile-text-halfword-replies

Combine the new early text snapshot with constrained u16 reply copies (both lbu sources 0..255). fnlmain6 tested u8 and s32 replies; target needs the text and both reply bytes in separate saved registers.

Individual link: 22 / 502 / 628:636. Physical linked words different: 157.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7685,2 +7685,2 @@
-    u8 a;
-    u8 b;
+    u16 a;
+    u16 b;
@@ -7716 +7716 @@
-            text = slot->w44;
+            text = ((volatile MojiSlot *)slot)->w44;
```

### ordered-text-and-flags-volatile

New pair of actual volatile events in the answered tail. Prior text-only volatile form still allowed ordinary independent stores/loads to move and let text reuse s0. Qualify the later flags RMW too, forcing text to be read before that event while slot remains live for flags and sC2 stores. Target 0x11458 loads text into s3 before the flags load, explaining the extra saved register/frame. Underlying object is normal, viewed through volatile qualification; no width view or ABI change.

Individual link: 34 / 209 / 636:636. Physical linked words different: 34.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7716 +7716 @@
-            text = slot->w44;
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7718 +7718 @@
-            slot->flags &= 0xFEFFFFFF;
+            ((volatile MojiSlot *)slot)->flags &= 0xFEFFFFFF;
```

### flags-rmw-volatile-control

Control of the new answered-tail flags RMW qualification alone, separating its alias/scheduling effect from the earlier volatile text read. It stays in source order and retains all decode loads around the two opaque script calls.

Individual link: 22 / 502 / 628:636. Physical linked words different: 157.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7718 +7718 @@
-            slot->flags &= 0xFEFFFFFF;
+            ((volatile MojiSlot *)slot)->flags &= 0xFEFFFFFF;
```

### ordered-text-and-answer-store-volatile

Alternative two-event boundary: volatile text read and the real answer-byte publication. Target retains slot after the text capture and publishes the byte before the script calls; this tests whether one observable later store suffices to force the extra s3 without constraining every w6C read or all flags accesses.

Individual link: 34 / 209 / 636:636. Physical linked words different: 34.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7716,2 +7716,2 @@
-            text = slot->w44;
-            slot->b79 = slot->b71;
+            text = ((volatile MojiSlot *)slot)->w44;
+            ((volatile MojiSlot *)slot)->b79 = slot->b71;
```

### ordered-events-explicit-record-owner

New explicit actual-record owner on the ordered-event form. That form has the complete target instruction sequence and size, but cycles saved-register allocation (slot s3 versus target s0, text s2 versus s3). Copy the incoming pointer into a real local used by the same fields/calls; this distinguishes parameter-owner allocation from the field-event lifetime without adding a fake use.

Individual link: 29 / 313 / 640:636. Physical linked words different: 150.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7683,0 +7684 @@
+    MojiSlot *record = slot;
@@ -7692,6 +7693,6 @@
-    if (!(slot->flags & 0x1000000)) {
-        slot->flags = (slot->flags | 0x1000000) & 0xFFFF7FFF;
-        slot->cnt = 5;
-        slot->b71 = slot->b79;
-    }
-    slot->flags &= 0xFFBFFFFF;
+    if (!(record->flags & 0x1000000)) {
+        record->flags = (record->flags | 0x1000000) & 0xFFFF7FFF;
+        record->cnt = 5;
+        record->b71 = record->b79;
+    }
+    record->flags &= 0xFFBFFFFF;
@@ -7701 +7702 @@
-    if (slot->cnt <= 0) {
+    if (record->cnt <= 0) {
@@ -7704 +7705 @@
-        if (slot->pad.w & 0x10080000) {
+        if (record->pad.w & 0x10080000) {
@@ -7708 +7709 @@
-        if (slot->pad.h.hBA & 0x4000) {
+        if (record->pad.h.hBA & 0x4000) {
@@ -7710 +7711 @@
-            entry = &Moji_scenario_list[slot->b71 + Moji_list_scroll];
+            entry = &Moji_scenario_list[record->b71 + Moji_list_scroll];
@@ -7716,3 +7717,3 @@
-            text = slot->w44;
-            slot->b79 = slot->b71;
-            slot->flags &= 0xFEFFFFFF;
+            text = ((volatile MojiSlot *)record)->w44;
+            record->b79 = record->b71;
+            ((volatile MojiSlot *)record)->flags &= 0xFEFFFFFF;
@@ -7720,4 +7721,4 @@
-            b = PS1_P(u8, slot->w6C)[4];
-            a = PS1_P(u8, slot->w6C)[3];
-            slot->sC2 = b;
-            func_8005382C(PS1_P(u8, slot->w6C)[1], text, PS1_P(u8, slot->w6C)[2]);
+            b = PS1_P(u8, record->w6C)[4];
+            a = PS1_P(u8, record->w6C)[3];
+            record->sC2 = b;
+            func_8005382C(PS1_P(u8, record->w6C)[1], text, PS1_P(u8, record->w6C)[2]);
@@ -7743 +7744 @@
-    slot->cnt--;
+    record->cnt--;
```

### ordered-events-halfword-replies

Combine the new two-event lifetime with P-Q1 halfword copies of the two byte-loaded replies, both provably 0..255. The earlier halfword trial lacked the missing fourth saved-register lifetime. Target reply registers are s2/s1, text s3; test whether widening these register-only copies restores that ownership.

Individual link: 34 / 209 / 636:636. Physical linked words different: 34.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7685,2 +7685,2 @@
-    u8 a;
-    u8 b;
+    u16 a;
+    u16 b;
@@ -7716 +7716 @@
-            text = slot->w44;
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7718 +7718 @@
-            slot->flags &= 0xFEFFFFFF;
+            ((volatile MojiSlot *)slot)->flags &= 0xFEFFFFFF;
```

### ordered-events-wide-replies

Full-width reply-owner control on the new exact-sequence form. Keeps real byte loads and sC2 store but removes local narrowing from allocation. If matching, the plain wider form is preferred over a narrow-copy device, subject to formlint.

Individual link: 34 / 209 / 636:636. Physical linked words different: 34.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7685,2 +7685,2 @@
-    u8 a;
-    u8 b;
+    u32 a;
+    u32 b;
@@ -7716 +7716 @@
-            text = slot->w44;
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7718 +7718 @@
-            slot->flags &= 0xFEFFFFFF;
+            ((volatile MojiSlot *)slot)->flags &= 0xFEFFFFFF;
```

### ordered-events-const-input-owner

New top-level const on the unchanged input pointer value (not on the record): function type/call ABI stays identical, and fields remain mutable. The exact-sequence ordered-event form cycles all saved registers; test whether an immutable parameter owner changes coalescing while preserving every instruction-level event.

Individual link: 34 / 209 / 636:636. Physical linked words different: 34.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7683 +7683 @@
-s32 Moji_cmd_E4_answer_swap(MojiSlot *slot) {
+s32 Moji_cmd_E4_answer_swap(MojiSlot *const slot) {
@@ -7716 +7716 @@
-            text = slot->w44;
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7718 +7718 @@
-            slot->flags &= 0xFEFFFFFF;
+            ((volatile MojiSlot *)slot)->flags &= 0xFEFFFFFF;
```

### ordered-events-answer-local-constant-text

New actual answered-tail scope for text, declared const at its single capture instead of as an outer mutable local. It remains captured before the volatile flags event and kept across both script calls. Target text s3 and slot s0 ownership differ only by allocation in the prior exact-sequence form; no parked literal or dummy use is added.

Individual link: 34 / 209 / 636:636. Physical linked words different: 34.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7684 +7683,0 @@
-    u32 text;
@@ -7715,2 +7714,2 @@
-        answered:
-            text = slot->w44;
+        answered: {
+            const u32 text = ((volatile MojiSlot *)slot)->w44;
@@ -7718 +7717 @@
-            slot->flags &= 0xFEFFFFFF;
+            ((volatile MojiSlot *)slot)->flags &= 0xFEFFFFFF;
@@ -7725,0 +7725 @@
+        }
```

### first-field-volatile-flags-owner

New genuine first-member flags pointer, at record offset zero, reused for the existing flag tests/RMWs across calls. The record pointer keeps its actual MojiSlot type; no function-type qualifier change. This targets s0 versus s3 input ownership while retaining the two volatile events that recover the missing text register. A zero-offset field owner needs no extra address instruction; classify its lifetime as D7 if matching.

Individual link: 63 / 2312 / 644:636. Physical linked words different: 158.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7683,0 +7684 @@
+    volatile u32 *flag_word = &slot->flags;
@@ -7692,2 +7693,2 @@
-    if (!(slot->flags & 0x1000000)) {
-        slot->flags = (slot->flags | 0x1000000) & 0xFFFF7FFF;
+    if (!((*flag_word) & 0x1000000)) {
+        (*flag_word) = ((*flag_word) | 0x1000000) & 0xFFFF7FFF;
@@ -7697 +7698 @@
-    slot->flags &= 0xFFBFFFFF;
+    (*flag_word) &= 0xFFBFFFFF;
@@ -7716 +7717 @@
-            text = slot->w44;
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7718 +7719 @@
-            slot->flags &= 0xFEFFFFFF;
+            *flag_word &= 0xFEFFFFFF;
```

### ordered-events-tail-local-replies

New answered-tail declaration scope and real initializers for the two byte replies. Their values exist only after script decode and across the first script call. The exact-sequence form has slot/text/reply register colours cyclically displaced; this changes those actual local owners, retaining the newly enforced text-before-flags events.

Not measured: source/context/link failed. compiling <scratch>/Moji_cmd_E4_answer_swap--ordered-events-tail-local-replies/candidate.c at -G32 failed: <scratch>/Moji_cmd_E4_answer_swap--ordered-events-tail-local-replies/candidate.c: In function `Moji_cmd_E4_answer_swap': <scratch>/Moji_cmd_E4_answer_swap--ordered-events-tail-local-replies/candidate.c:7721: parse error before `b' <scratch>/Moji_cmd_E4_answer_swap--ordered-events-tail-local-replies/candidate.c:7723: `b' undeclared (first use this function) <scratch>/Moji_cmd_E4_answer_swap--ordered-events-tail-local-replies/candidate.c:7723: (Each undeclared identifier is reported only once <scratch>/Moji_cmd_E4_answer_swap--ordered-even

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7685,2 +7684,0 @@
-    u8 a;
-    u8 b;
@@ -7715,2 +7713,2 @@
-        answered:
-            text = slot->w44;
+        answered: {
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7718 +7716 @@
-            slot->flags &= 0xFEFFFFFF;
+            ((volatile MojiSlot *)slot)->flags &= 0xFEFFFFFF;
@@ -7720,2 +7718,2 @@
-            b = PS1_P(u8, slot->w6C)[4];
-            a = PS1_P(u8, slot->w6C)[3];
+            u8 b = PS1_P(u8, slot->w6C)[4];
+            u8 a = PS1_P(u8, slot->w6C)[3];
@@ -7725,0 +7724 @@
+        }
```

### ordered-events-reply-pair

Combine the new fourth saved-register lifetime with one real pair of adjacent script reply bytes, retaining their b-then-a load order and independent field stores. Earlier fnlmain6 answer-pair lacked the paired volatile events and still allowed text to reuse the slot register. This tests the pair owner on the recovered exact sequence.

Individual link: 55 / 1670 / 644:636. Physical linked words different: 157.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7685,2 +7685 @@
-    u8 a;
-    u8 b;
+    struct { u8 a, b; } reply;
@@ -7716 +7715 @@
-            text = slot->w44;
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7718 +7717 @@
-            slot->flags &= 0xFEFFFFFF;
+            ((volatile MojiSlot *)slot)->flags &= 0xFEFFFFFF;
@@ -7720,3 +7719,3 @@
-            b = PS1_P(u8, slot->w6C)[4];
-            a = PS1_P(u8, slot->w6C)[3];
-            slot->sC2 = b;
+            reply.b = PS1_P(u8, slot->w6C)[4];
+            reply.a = PS1_P(u8, slot->w6C)[3];
+            slot->sC2 = reply.b;
@@ -7724 +7723 @@
-            func_8005382C(a, text, b);
+            func_8005382C(reply.a, text, reply.b);
```

### ordered-events-arm-local-text

Combine prior arm-local text capture with the new later volatile flags RMW. Each incoming arm reads text immediately after its last opaque sound/rebuild call, then enters the common answer stores. The resulting phi owner may restore target s3 while keeping slot s0; no text read crosses a callee and the observable event sequence is unchanged.

Individual link: 34 / 581 / 636:636. Physical linked words different: 37.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7705,0 +7706 @@
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7714,0 +7716 @@
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7716 +7717,0 @@
-            text = slot->w44;
@@ -7718 +7719 @@
-            slot->flags &= 0xFEFFFFFF;
+            ((volatile MojiSlot *)slot)->flags &= 0xFEFFFFFF;
```

### ordered-events-tail-local-replies-context

C89 context correction: begin a nested block exactly at the reply loads, with both real initializers before statements. The earlier mid-block declarations were rejected by the legacy compiler and are not measured. This source-owner scope retains the paired text/flags event ordering and b-then-a byte reads.

Individual link: 34 / 209 / 636:636. Physical linked words different: 34.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7685,2 +7684,0 @@
-    u8 a;
-    u8 b;
@@ -7716 +7714 @@
-            text = slot->w44;
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7718 +7716 @@
-            slot->flags &= 0xFEFFFFFF;
+            ((volatile MojiSlot *)slot)->flags &= 0xFEFFFFFF;
@@ -7720,2 +7718,3 @@
-            b = PS1_P(u8, slot->w6C)[4];
-            a = PS1_P(u8, slot->w6C)[3];
+            {
+            u8 b = PS1_P(u8, slot->w6C)[4];
+            u8 a = PS1_P(u8, slot->w6C)[3];
@@ -7725,0 +7725 @@
+            }
```

### defined-list-ram-addresses

New actual RAM-address walk for every list-table byte access and swap entry. Existing fixture exercises signed indices (-128..127) and byte selectors beyond the named 3/32-byte objects. Compute the PS1 address from the real symbol plus unsigned index arithmetic, then translate once to the arena byte; no out-of-array C pointer is formed and no fixed numeric address replaces a symbol. This repairs the native bounds issue rather than using a width/overlap view; call and load/store order is unchanged.

Individual link: 22 / 502 / 628:636. Physical linked words different: 157.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7698 +7698 @@
-    pad_low = Moji_scenario_short_list[D_800BB7ED[0]];
+    pad_low = (*PS1_P(u8, PS1_A(Moji_scenario_short_list) + (u32)(D_800BB7ED[0])));
@@ -7700 +7700 @@
-    D_80098B30 = pad_low | (Moji_scenario_list[Moji_list_scroll + D_800BB8B1[0]] << 8);
+    D_80098B30 = pad_low | ((*PS1_P(u8, PS1_A(Moji_scenario_list) + (u32)(Moji_list_scroll + D_800BB8B1[0]))) << 8);
@@ -7710 +7710 @@
-            entry = &Moji_scenario_list[slot->b71 + Moji_list_scroll];
+            entry = PS1_P(u8, PS1_A(Moji_scenario_list) + (u32)(slot->b71 + Moji_list_scroll));
@@ -7712,2 +7712,2 @@
-            *entry = Moji_scenario_short_list[((u8 *)&D_80098B2C)[1]];
-            Moji_scenario_short_list[((u8 *)&D_80098B2C)[1]] = old;
+            *entry = (*PS1_P(u8, PS1_A(Moji_scenario_short_list) + (u32)(((u8 *)&D_80098B2C)[1])));
+            (*PS1_P(u8, PS1_A(Moji_scenario_short_list) + (u32)(((u8 *)&D_80098B2C)[1]))) = old;
```

### defined-list-addresses-ordered-events

Combine the complete defined RAM-address list walk with the newly recovered paired volatile text/flags events. A codegen zero without repairing the negative/oversized named-array accesses would still be excluded by P5/RB3; this measures the corrected access form and the exact text-capture lifetime together.

Individual link: 34 / 209 / 636:636. Physical linked words different: 34.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7698 +7698 @@
-    pad_low = Moji_scenario_short_list[D_800BB7ED[0]];
+    pad_low = (*PS1_P(u8, PS1_A(Moji_scenario_short_list) + (u32)(D_800BB7ED[0])));
@@ -7700 +7700 @@
-    D_80098B30 = pad_low | (Moji_scenario_list[Moji_list_scroll + D_800BB8B1[0]] << 8);
+    D_80098B30 = pad_low | ((*PS1_P(u8, PS1_A(Moji_scenario_list) + (u32)(Moji_list_scroll + D_800BB8B1[0]))) << 8);
@@ -7710 +7710 @@
-            entry = &Moji_scenario_list[slot->b71 + Moji_list_scroll];
+            entry = PS1_P(u8, PS1_A(Moji_scenario_list) + (u32)(slot->b71 + Moji_list_scroll));
@@ -7712,2 +7712,2 @@
-            *entry = Moji_scenario_short_list[((u8 *)&D_80098B2C)[1]];
-            Moji_scenario_short_list[((u8 *)&D_80098B2C)[1]] = old;
+            *entry = (*PS1_P(u8, PS1_A(Moji_scenario_short_list) + (u32)(((u8 *)&D_80098B2C)[1])));
+            (*PS1_P(u8, PS1_A(Moji_scenario_short_list) + (u32)(((u8 *)&D_80098B2C)[1]))) = old;
@@ -7716 +7716 @@
-            text = slot->w44;
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7718 +7718 @@
-            slot->flags &= 0xFEFFFFFF;
+            ((volatile MojiSlot *)slot)->flags &= 0xFEFFFFFF;
```

### defined-lists-text-global-flag-events

New two-event ownership using the actual global flag word instead of a second qualified slot field. The global is a full u32; this is volatile qualification at identical width, not a narrow/wide field alias. Target reads text before the global flag RMW while slot remains live for the later script-address/C2 stores. Complete list accesses already use defined arena addresses, so bounds repair is retained.

Individual link: 35 / 419 / 636:636. Physical linked words different: 34.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7698 +7698 @@
-    pad_low = Moji_scenario_short_list[D_800BB7ED[0]];
+    pad_low = (*PS1_P(u8, PS1_A(Moji_scenario_short_list) + (u32)(D_800BB7ED[0])));
@@ -7700 +7700 @@
-    D_80098B30 = pad_low | (Moji_scenario_list[Moji_list_scroll + D_800BB8B1[0]] << 8);
+    D_80098B30 = pad_low | ((*PS1_P(u8, PS1_A(Moji_scenario_list) + (u32)(Moji_list_scroll + D_800BB8B1[0]))) << 8);
@@ -7710 +7710 @@
-            entry = &Moji_scenario_list[slot->b71 + Moji_list_scroll];
+            entry = PS1_P(u8, PS1_A(Moji_scenario_list) + (u32)(slot->b71 + Moji_list_scroll));
@@ -7712,2 +7712,2 @@
-            *entry = Moji_scenario_short_list[((u8 *)&D_80098B2C)[1]];
-            Moji_scenario_short_list[((u8 *)&D_80098B2C)[1]] = old;
+            *entry = (*PS1_P(u8, PS1_A(Moji_scenario_short_list) + (u32)(((u8 *)&D_80098B2C)[1])));
+            (*PS1_P(u8, PS1_A(Moji_scenario_short_list) + (u32)(((u8 *)&D_80098B2C)[1]))) = old;
@@ -7716 +7716 @@
-            text = slot->w44;
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7719 +7719 @@
-            D_80098A58 &= 0xFFFD7FFF;
+            *(volatile u32 *)&D_80098A58 &= 0xFFFD7FFF;
```

### defined-lists-text-command-store-events

New paired event at the actual sC2 halfword publication, after the two reply-byte loads. Text must be captured before this store and the slot still supplies the first call decode, preventing the old s0 text reuse. Only those two events are qualified; all actual field widths and the corrected list-address walk remain intact.

Individual link: 49 / 1169 / 640:636. Physical linked words different: 102.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7698 +7698 @@
-    pad_low = Moji_scenario_short_list[D_800BB7ED[0]];
+    pad_low = (*PS1_P(u8, PS1_A(Moji_scenario_short_list) + (u32)(D_800BB7ED[0])));
@@ -7700 +7700 @@
-    D_80098B30 = pad_low | (Moji_scenario_list[Moji_list_scroll + D_800BB8B1[0]] << 8);
+    D_80098B30 = pad_low | ((*PS1_P(u8, PS1_A(Moji_scenario_list) + (u32)(Moji_list_scroll + D_800BB8B1[0]))) << 8);
@@ -7710 +7710 @@
-            entry = &Moji_scenario_list[slot->b71 + Moji_list_scroll];
+            entry = PS1_P(u8, PS1_A(Moji_scenario_list) + (u32)(slot->b71 + Moji_list_scroll));
@@ -7712,2 +7712,2 @@
-            *entry = Moji_scenario_short_list[((u8 *)&D_80098B2C)[1]];
-            Moji_scenario_short_list[((u8 *)&D_80098B2C)[1]] = old;
+            *entry = (*PS1_P(u8, PS1_A(Moji_scenario_short_list) + (u32)(((u8 *)&D_80098B2C)[1])));
+            (*PS1_P(u8, PS1_A(Moji_scenario_short_list) + (u32)(((u8 *)&D_80098B2C)[1]))) = old;
@@ -7716 +7716 @@
-            text = slot->w44;
+            text = ((volatile MojiSlot *)slot)->w44;
@@ -7722 +7722 @@
-            slot->sC2 = b;
+            ((volatile MojiSlot *)slot)->sC2 = b;
```

## Map_trigger_lookup

### matrix-pairs-in-target-order

New registered half-pair and matrix-pad macros in the exact target word order 1,2,3,4,5,6,7,0; fnlmain6 grouped all five rotation words at once, moving word 0. All PC matrix halfwords and translations are defined; no new rotation-only view. Not a promotion while other hand views remain.

Individual link: 40 / 880 / 1144:1140. Physical linked words different: 102.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -3661 +3660,0 @@
-    u32 *mw = (u32 *)&m; /* PS1-layout: the identity is set a word at a time, as the asm does (the pad halfword after m[2][2] cleared with it) */
@@ -3667,8 +3666,8 @@
-    mw[1] = 0;
-    mw[2] = 0x1000;
-    mw[3] = 0;
-    mw[4] = 0x1000;
-    mw[5] = 0;
-    mw[6] = 0;
-    mw[7] = 0;
-    mw[0] = 0x1000;
+    PS1_SET_HALF_PAIR_WORD(m.m[0][2], m.m[1][0], 0);
+    PS1_SET_HALF_PAIR_WORD(m.m[1][1], m.m[1][2], 0x1000);
+    PS1_SET_HALF_PAIR_WORD(m.m[2][0], m.m[2][1], 0);
+    PS1_SET_MATRIX_PAD_WORD(m, 0x1000);
+    m.t[0] = 0;
+    m.t[1] = 0;
+    m.t[2] = 0;
+    PS1_SET_HALF_PAIR_WORD(m.m[0][0], m.m[0][1], 0x1000);
```

### matrix-pairs-point-record

Combine exact-order registered matrix stores with a real pair of live source/moved SVECTORs. The target stack store at 0x8FCC and s3/s4 point ownership are still different; test stack lifetime as an aggregate without pad locals.

Individual link: 40 / 880 / 1144:1140. Physical linked words different: 102.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -3654,2 +3654 @@
-    SVECTOR pos; /* the record's position as it is */
-    SVECTOR mov; /* the same moved along the heading */
+    struct { SVECTOR source, moved; } points;
@@ -3661 +3659,0 @@
-    u32 *mw = (u32 *)&m; /* PS1-layout: the identity is set a word at a time, as the asm does (the pad halfword after m[2][2] cleared with it) */
@@ -3664,11 +3662,11 @@
-    mov = *(SVECTOR *)(rec + 0x14); /* PS1-layout */
-    pos = mov;
-    n = Map_cells_around_point(&pos, 0);
-    mw[1] = 0;
-    mw[2] = 0x1000;
-    mw[3] = 0;
-    mw[4] = 0x1000;
-    mw[5] = 0;
-    mw[6] = 0;
-    mw[7] = 0;
-    mw[0] = 0x1000;
+    points.moved = *(SVECTOR *)(rec + 0x14); /* PS1-layout */
+    points.source = points.moved;
+    n = Map_cells_around_point(&points.source, 0);
+    PS1_SET_HALF_PAIR_WORD(m.m[0][2], m.m[1][0], 0);
+    PS1_SET_HALF_PAIR_WORD(m.m[1][1], m.m[1][2], 0x1000);
+    PS1_SET_HALF_PAIR_WORD(m.m[2][0], m.m[2][1], 0);
+    PS1_SET_MATRIX_PAD_WORD(m, 0x1000);
+    m.t[0] = 0;
+    m.t[1] = 0;
+    m.t[2] = 0;
+    PS1_SET_HALF_PAIR_WORD(m.m[0][0], m.m[0][1], 0x1000);
@@ -3680,2 +3678,2 @@
-    mov.vx = mov.vx + rot.vx;
-    mov.vz = mov.vz + rot.vz;
+    points.moved.vx = points.moved.vx + rot.vx;
+    points.moved.vz = points.moved.vz + rot.vz;
@@ -3727 +3725 @@
-                    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = mov;
+                    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = points.moved;
@@ -3729 +3727 @@
-                    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = pos;
+                    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = points.source;
```

## Moji_cmd_CE_name_entry

### completion-byte-latch

New admitted 0/1 completion latch (RB1): ret is cleared at entry and set only when committing the name. Target 0xFAD0 keeps completion state in s1; fnlmain6 varied when ret was assigned but retained s32.

Individual link: 36 / 793 / 1308:1316. Physical linked words different: 288.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6989 +6989 @@
-    s32 ret;
+    u8 ret;
```

### completion-halfword-latch

Constrained u16 completion copy control on the same 0/1 state transitions, keeping the public s32 return and all menu index types unchanged.

Individual link: 35 / 788 / 1308:1316. Physical linked words different: 288.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6989 +6989 @@
-    s32 ret;
+    u16 ret;
```

## Mesh_draw_gouraud_tris

### named-gte-result-pair

Triangle twin of the new actual GTE result pair: test address and frame lifetimes of MAC0 and OTZ separately from vertex/packet cursor changes.

Individual link: 49 / 1440 / 416:436. Physical linked words different: 107.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3556 +3556 @@
-    s32 t[2];
+    struct { s32 clip, depth; } result;
@@ -3589,2 +3589,2 @@
-                gte_swc2(24, &t[0], 0);
-                if (t[0] > 0) {
+                gte_swc2(24, &result.clip, 0);
+                if (result.clip > 0) {
@@ -3597,2 +3597,2 @@
-                    gte_swc2(7, &t[1], 0);
-                    p->tag = tag_len | ot[t[1] - D_80098550];
+                    gte_swc2(7, &result.depth, 0);
+                    p->tag = tag_len | ot[result.depth - D_80098550];
@@ -3600 +3600 @@
-                    ot[t[1] - D_80098550] = PS1_A(p) & addr_mask;
+                    ot[result.depth - D_80098550] = PS1_A(p) & addr_mask;
```

## Moji_build_window_prims

### allocator-post-cursor

New running allocation end cursor through both flat packets, preserving the original scratch/slot store order. The prior flat-cursor variant advanced only between slot publications; this advances on each allocator update.

Individual link: 60 / 3195 / 560:556. Physical linked words different: 91.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -8543,4 +8543,4 @@
-    *MOJI_PRIM_PTR = p + 0x18;
-    slot->prim[0] = p;
-    *MOJI_PRIM_PTR = p + 0x30;
-    slot->prim[1] = p + 0x18;
+    *MOJI_PRIM_PTR = (p += 0x18);
+    slot->prim[0] = p - 0x18;
+    *MOJI_PRIM_PTR = (p += 0x18);
+    slot->prim[1] = p - 0x18;
```

### second-allocation-f1

New single-statement F1 boundary on the second flat allocation update only. Targets the premature p+0x30 addition at 0x1371C; keeps all field writes, gradient indexing and packet allocation sizes.

Individual link: 52 / 2890 / 552:556. Physical linked words different: 102.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -8545 +8545 @@
-    *MOJI_PRIM_PTR = p + 0x30;
+    do { *MOJI_PRIM_PTR = p + 0x30; } while (0);
```

## Map_probe_trigger_part

### snapshot-split-proposal

New private split-macro proposal: PS1 direct eight-byte assignment, PC complete byte snapshot before stores, unlike the registered forward-copy view macro. Partial-overlap shapes remain excluded by P5/RB3; this is not an admitted promotion.

Individual link: 12 / 75 / 696:696. Physical linked words different: 12.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1252,0 +1253 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -1265,4 +1266 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
```

### snapshot-split-reload-proposal

The same new defined-PC snapshot macro plus the prior private one-iteration reload boundary after S+0x124. Keep this as ruling evidence only: overlap admission and the multi-statement wrapper are not inferred from exact bytes.

Individual link: 0 / 0 / 696:696. Physical linked words different: 0. Whole main binary equal: yes.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1252,0 +1253 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -1265,4 +1266 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
@@ -1270,0 +1269 @@
+    do {
@@ -1324,0 +1324 @@
+    } while (0);
```

### snapshot-split-one-loop-f1

Narrow the prior reload wrapper to exactly one while statement, keeping both zero stores outside it. Determine whether a new snapshot access shape alone needs a ruling or the larger wrapper also remains necessary.

Individual link: 0 / 0 / 696:696. Physical linked words different: 0. Whole main binary equal: yes.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1252,0 +1253 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -1265,4 +1266 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
@@ -1272,0 +1271 @@
+    do {
@@ -1324,0 +1324 @@
+    } while (0);
```

### snapshot-split-one-store-f1

New single-statement F1 at the first post-0x124 zero store, rather than a multi-statement wrapper. This isolates an admitted reload-boundary form while retaining the private overlap-safe split proposal.

Individual link: 12 / 75 / 696:696. Physical linked words different: 12.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1252,0 +1253 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -1265,4 +1266 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
@@ -1271 +1269 @@
-    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0;
+    do { *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0; } while (0);
```

## Map_edge_move

### typed-position-lifetime

New honest six-byte primary position view, used for X/Y/Z corrections across the actual probe calls. Targets s1/s2 ownership from 0x6E74 and store/reload ordering at 0x70C8; preserve the original pos/pos2 fallback call and all probe types.

Individual link: 67 / 1259 / 1148:1136. Physical linked words different: 274.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2718,0 +2719,3 @@
+    typedef struct { s16 x, y, z; } ContactPoint;
+    PS1_LAYOUT(ContactPoint, 6);
+    ContactPoint *point = (ContactPoint *)pos;
@@ -2756 +2759 @@
-            pos[2] += edge_delta[2];
+            point->z += edge_delta[2];
@@ -2766 +2769 @@
-            pos[0] += edge_delta[0];
+            point->x += edge_delta[0];
@@ -2770 +2773 @@
-    pos[1] += edge_delta[1];
+    point->y += edge_delta[1];
@@ -2775 +2778 @@
-        pos[1] += edge_delta[1];
+        point->y += edge_delta[1];
@@ -2782 +2785 @@
-        pos[0] += edge_delta[0];
+        point->x += edge_delta[0];
@@ -2789 +2792 @@
-    pos[2] += edge_delta[2];
+    point->z += edge_delta[2];
```

## Map_ground_height

### snapshot-split-proposal

New private overlap-safe PC snapshot shape applied to this row’s frame-spilling point copy. fnlmain6 measured safe C storage forms; this proposal uses original PS1 assignment with a defined PC full snapshot. P5/RB3 remains an exclusion, regardless of the linked score.

Individual link: 28 / 1003 / 560:572. Physical linked words different: 93.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -517,0 +518 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -534 +534,0 @@
-    StgPos point;
@@ -540,3 +540 @@
-    point = *(StgPos *)pos; /* snapshot before the potentially overlapping destination stores */
-    PS1_ORDER();
-    *(StgPos *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
```

## Hud_draw_weapon_gauge

### scoped-inner-x-copy

New lexical lifetime and const declaration for the actual narrow X copy, after offset selection and before the first sprite call. Unlike fnlmain6 prologue s16 local, its scope ends before the final outer sprite. Both defaults and signed-halfword reads fit s16; all variable shifts use the ruled PS1 macros.

Individual link: 26 / 838 / 516:520. Physical linked words different: 103.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -9114 +9114 @@
-    s32 x, y, h, v, x2;
+    s32 x, y, h, v;
@@ -9133 +9133,2 @@
-    x2 = x;
+    {
+    const s16 x2 = x;
@@ -9140 +9141 @@
-    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
+    r = PS1_SRAV((s32)((u32)(t + PS1_SRAV((s32)PS1_SLLV(1u, sh), 16)) << 16), sh);
@@ -9144 +9145 @@
-        v = (s32)((u32)v << 16) >> sh;
+        v = PS1_SRAV((s32)((u32)v << 16), sh);
@@ -9150,0 +9152 @@
+    }
```

### scoped-x-bottom

Combine the new scoped inner X with a bottom coordinate calculated after the first opaque sprite call. The old gauge-bottom pass precomputed a shared coordinate across calls; this keeps the target call boundary and tests the later y/h live ranges.

Individual link: 49 / 1583 / 492:520. Physical linked words different: 129.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -9114 +9114 @@
-    s32 x, y, h, v, x2;
+    s32 x, y, h, v;
@@ -9118 +9118 @@
-    s32 top;
+    s32 top, bottom;
@@ -9133 +9133,2 @@
-    x2 = x;
+    {
+    const s16 x2 = x;
@@ -9134,0 +9136 @@
+    bottom = y + h;
@@ -9140 +9142 @@
-    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
+    r = PS1_SRAV((s32)((u32)(t + PS1_SRAV((s32)PS1_SLLV(1u, sh), 16)) << 16), sh);
@@ -9142,3 +9144,3 @@
-        Hud_draw_sprite(Hud_weapon_gauge_unlimited_sprite, x2, (s16)(y + h), 0);
-    } else {
-        v = (s32)((u32)v << 16) >> sh;
+        Hud_draw_sprite(Hud_weapon_gauge_unlimited_sprite, x2, (s16)bottom, 0);
+    } else {
+        v = PS1_SRAV((s32)((u32)v << 16), sh);
@@ -9146 +9148 @@
-            top = (y + h) - r;
+            top = bottom - r;
@@ -9150,3 +9152,4 @@
-        Hud_draw_sprite(Hud_weapon_gauge_capacity_sprite, x2, (s16)((y + h) - v), (u16)(D_8008D668[0] | ((u32)v << 8)));
-    }
-    Hud_draw_sprite(Hud_weapon_gauge_top_sprite, x, (s16)((y + h) - v), 0);
+        Hud_draw_sprite(Hud_weapon_gauge_capacity_sprite, x2, (s16)(bottom - v), (u16)(D_8008D668[0] | ((u32)v << 8)));
+    }
+    }
+    Hud_draw_sprite(Hud_weapon_gauge_top_sprite, x, (s16)(bottom - v), 0);
```

## Contact_test_object

### missing-eight-byte-frame-pad

New admitted frame-pad study: target frame is 0xF8 versus 0xF0 with otherwise identical local aggregate offsets. A distinct unreferenced volatile eight-byte local immediately after rot/new_height tests whether the missing allocation accounts for the saved-register offsets, without inserting executed stores.

Individual link: 26 / 682 / 1568:1568. Physical linked words different: 21.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4082,0 +4083 @@
+    volatile u32 frame_pad[2]; /* private frame-pad device: target has eight extra frame bytes */
```

### release-height-carry-over-xz

New carry-temp load lifetime: sample the release height before the independent x/z writes, retain it to each height arm. Target at 0x9B08 assigns the stack move value and object halfword to opposite registers from cc1; distinct input lifetime may alter the pair without reordering overlapping stores.

Individual link: 66 / 1439 / 1576:1568. Physical linked words different: 276.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4081,0 +4082 @@
+    u16 saved_height;
@@ -4122,0 +4124 @@
+        saved_height = *(u16 *)(target_rec + 0x46);
@@ -4126 +4128 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy + saved_height; /* PS1-layout */
@@ -4128 +4130 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = saved_height - 0x200 + move.vy; /* PS1-layout */
```

### frame-pad-and-prior-saved-contact

Combine NEW eight-byte frame allocation with prior fnlmain6 saved-contact control. The pad fixes 40 baseline differing lines; original u32 incoming addresses avoid irrelevant host roundtrips and the contact load remains before owner publication as target. This is a new combination, not a counted repeat of the old saved-contact-only form.

Individual link: 18 / 587 / 1568:1568. Physical linked words different: 14.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4082,0 +4083 @@
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4089 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4145,2 +4146,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4157,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### frame-pad-contact-height-assignments

After missing frame and saved contact combine, split each height calculation into sequential assignments to favor the target move.vy-first/load-second schedule at 0x9B08 and the opposite order in its else arm. Equivalent unsigned-halfword arithmetic over bounded s16 inputs.

Individual link: 13 / 177 / 1568:1568. Physical linked words different: 12.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4082,0 +4083 @@
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4089 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4126 +4127,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4128 +4130,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4145,2 +4148,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4159,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### frame-pad-contact-height-store-f1

New exact one-store F1 at the release height publication, combined with missing frame and prior saved contact. Target materializes return 0x4000 after this store; cc1 currently does so before it. No multi-statement scheduler barrier.

Individual link: 17 / 572 / 1568:1568. Physical linked words different: 14.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4082,0 +4083 @@
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4089 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4130 +4131 @@
-        *(u16 *)(target_rec + 0x46) = new_height; /* PS1-layout */
+        do { *(u16 *)(target_rec + 0x46) = new_height; } while (0); /* PS1-layout: one-statement F1 */
@@ -4145,2 +4146,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4157,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### frame-pad-first-call-f1

Targeted one-call F1 at the first opaque call: target saves incoming obj,target,owner in that order; current cc1 saves owner first. The missing frame is now exact. Test whether the call statement boundary changes only that prologue copy/save order, with all ABI values unchanged.

Individual link: 42 / 1128 / 1568:1568. Physical linked words different: 38.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4082,0 +4083 @@
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4089 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    do { Contact_read_part_positions(obj, object_pos, object_prev, part_index); } while (0);
@@ -4126 +4127,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4128 +4130,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4145,2 +4148,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4159,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### frame-pad-release-return-f1

Targeted one-return F1 at the release return: target holds the height sum in v0 until its halfword publication, then materializes 0x4000. Current C allocates the sum to a0 and hoists the return constant. Tests a real terminal statement boundary, not an empty barrier.

Individual link: 148 / 2868 / 1588:1568. Physical linked words different: 382.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4082,0 +4083 @@
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4089 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4126 +4127,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4128 +4130,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4133 +4136 @@
-        return 0x4000;
+        do { return 0x4000; } while (0);
@@ -4145,2 +4148,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4159,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### frame-pad-u16-release-height

Narrow the release-height temporary to the exact stored halfword after the missing frame and prior saved-contact controls. Both arms are ultimately stored as u16; test whether the target v0 lifetime is tied to halfword result ownership rather than 32-bit return sharing.

Individual link: 11 / 152 / 1568:1568. Physical linked words different: 10.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4082 +4082,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4089 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4126 +4127,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4128 +4130,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4145,2 +4148,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4159,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### frame-pad-call-and-return-f1

Combine the two statement boundaries only if they address the independent entry save and terminal height-store/return sites; keeps the single-statement F1 forms separately measured above.

Individual link: 149 / 3716 / 1588:1568. Physical linked words different: 382.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4082,0 +4083 @@
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4089 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    do { Contact_read_part_positions(obj, object_pos, object_prev, part_index); } while (0);
@@ -4126 +4127,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4128 +4130,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4133 +4136 @@
-        return 0x4000;
+        do { return 0x4000; } while (0);
@@ -4145,2 +4148,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4159,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### frame-pad-explicit-owner-copy

New explicit local for all three input address identities, preserving the original owner integer including its KSEG bits. The target saves a0,a1,a2 in that order but current C treats a2 as a live parameter and saves it first. Unlike a PS1_A/PS1_P roundtrip this form cannot canonicalize an owner address.

REJECTED diagnostic: owner was accidentally initialized from itself (P5 unset local). Corrected separately; never a promotion candidate.

Individual link: 36 / 551 / 1564:1568. Physical linked words different: 387.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4076,0 +4077 @@
+    u32 owner = owner;
@@ -4082 +4083,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4090 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4093 +4095 @@
-        if (*(s8 *)(target_rec + 0x76) == 0 || obj2 != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
+        if (*(s8 *)(target_rec + 0x76) == 0 || owner != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
@@ -4126 +4128,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4128 +4131,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4145,2 +4149,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4160,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
@@ -4170 +4177 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+            *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
```

### frame-pad-height-if-f1

New single-if F1 boundary around the complete release-height choice, directly targeting the v0-versus-v1 result ownership before the final halfword store. Exactly one if statement is wrapped; independent x/z stores and the return are outside the wrapper.

Individual link: 35 / 1442 / 1580:1568. Physical linked words different: 309.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4082 +4082,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4089 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4124,0 +4126 @@
+        do {
@@ -4126 +4128,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4128,2 +4131,4 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
-        }
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
+        }
+        } while (0);
@@ -4145,2 +4150,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4161,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
```

### frame-pad-explicit-owner-copy-corrected

Corrected explicit owner copy: the prior diagnostic accidentally initialized owner from itself and is REJECTED UB, not an admissible result. Here initializer remains owner=obj2, with original owner bits preserved. Test target a0,a1,a2 save order after all three inputs have explicit locals.

Individual link: 11 / 181 / 1568:1568. Physical linked words different: 9.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4076,0 +4077 @@
+    u32 owner = obj2;
@@ -4082 +4083,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4090 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4093 +4095 @@
-        if (*(s8 *)(target_rec + 0x76) == 0 || obj2 != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
+        if (*(s8 *)(target_rec + 0x76) == 0 || owner != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
@@ -4126 +4128,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4128 +4131,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4145,2 +4149,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4160,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
@@ -4170 +4177 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+            *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
```

### frame-pad-owner-signed-height

New signed halfword height owner on corrected explicit-owner form. The only use is the u16 store, so truncation is identical for every s16 move plus unsigned object-height input; target sum remains in v0 until publication rather than the earlier u16 form v1.

Individual link: 11 / 181 / 1568:1568. Physical linked words different: 9.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4076,0 +4077 @@
+    u32 owner = obj2;
@@ -4082 +4083,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    s16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4090 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4093 +4095 @@
-        if (*(s8 *)(target_rec + 0x76) == 0 || obj2 != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
+        if (*(s8 *)(target_rec + 0x76) == 0 || owner != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
@@ -4126 +4128,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4128 +4131,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4145,2 +4149,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4160,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
@@ -4170 +4177 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+            *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
```

### frame-pad-owner-direct-height-stores

New combination of corrected owner, missing frame and branch-local height stores. Tests whether the real store in each arm releases the arithmetic value to v0 before the common 0x4000 return setup, preserving original height-load and store ordering. Prior pass direct-store attempts lacked the missing frame.

Individual link: 29 / 956 / 1580:1568. Physical linked words different: 273.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4076,0 +4077 @@
+    u32 owner = obj2;
@@ -4082 +4083,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4090 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4093 +4095 @@
-        if (*(s8 *)(target_rec + 0x76) == 0 || obj2 != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
+        if (*(s8 *)(target_rec + 0x76) == 0 || owner != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
@@ -4126 +4128 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            *(u16 *)(target_rec + 0x46) = move.vy + *(u16 *)(target_rec + 0x46);
@@ -4128,3 +4130,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
-        }
-        *(u16 *)(target_rec + 0x46) = new_height; /* PS1-layout */
+            *(u16 *)(target_rec + 0x46) = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy;
+        }
@@ -4145,2 +4146,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4157,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
@@ -4170 +4174 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+            *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
```

### frame-pad-owner-assignment-f1

New one-assignment F1 on the explicit incoming owner copy, before first call setup. Corrected copy fixes the first two incoming saves but gcc schedules object_pos base before owner. A real owner definition boundary tests that remaining prologue interleave; no uninitialized read occurs.

Individual link: 28 / 1151 / 1568:1568. Physical linked words different: 27.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4076,0 +4077 @@
+    u32 owner;
@@ -4082 +4083,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4090,2 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    do { owner = obj2; } while (0);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4093 +4096 @@
-        if (*(s8 *)(target_rec + 0x76) == 0 || obj2 != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
+        if (*(s8 *)(target_rec + 0x76) == 0 || owner != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
@@ -4126 +4129,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4128 +4132,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4145,2 +4150,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4161,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
@@ -4170 +4178 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+            *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
```

### frame-pad-height-addition-f1

New F1 on the real final arithmetic assignment in each release-height arm. Current C still computes the sum into v1 and preloads return 0x4000 before storing it; target sum is v0 until the store. This tests the value-defining statements rather than the previously unsuccessful final store/return boundaries.

Individual link: 31 / 686 / 1576:1568. Physical linked words different: 261.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4076,0 +4077 @@
+    u32 owner = obj2;
@@ -4082 +4083,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4090 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4093 +4095 @@
-        if (*(s8 *)(target_rec + 0x76) == 0 || obj2 != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
+        if (*(s8 *)(target_rec + 0x76) == 0 || owner != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
@@ -4126 +4128,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            do { new_height += *(u16 *)(target_rec + 0x46); } while (0);
@@ -4128 +4131,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            do { new_height += move.vy; } while (0);
@@ -4145,2 +4149,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4160,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
@@ -4170 +4177 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+            *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
```

### frame-pad-owner-and-height-definitions-f1

Combine the two independently targeted definition boundaries (owner input and release-height additions), retaining exact-one-statement wrappers and all memory/call sequencing. No empty barrier or inert predicate is introduced.

Individual link: 48 / 1656 / 1576:1568. Physical linked words different: 274.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4076,0 +4077 @@
+    u32 owner;
@@ -4082 +4083,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4090,2 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    do { owner = obj2; } while (0);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4093 +4096 @@
-        if (*(s8 *)(target_rec + 0x76) == 0 || obj2 != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
+        if (*(s8 *)(target_rec + 0x76) == 0 || owner != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
@@ -4126 +4129,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            do { new_height += *(u16 *)(target_rec + 0x46); } while (0);
@@ -4128 +4132,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            do { new_height += move.vy; } while (0);
@@ -4145,2 +4150,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4161,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
@@ -4170 +4178 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+            *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
```

### frame-pad-typed-working-array-pointers

New real array-address lifetimes before first call: name the current/previous four-word working arrays once, pass unchanged to the multiple existing typed callees and use them for displacement reads. Target copies owner to s6 before forming object_pos in s4; current corrected-owner form does the array setup first. This tests those exact input owners without a dummy dependency or changed call arguments.

Individual link: 12 / 381 / 1568:1568. Physical linked words different: 10.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4076,0 +4077 @@
+    u32 owner = obj2;
@@ -4082 +4083,3 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
+    s32 *working = object_pos, *previous_working = object_prev;
@@ -4088 +4091 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, working, previous_working, part_index);
@@ -4092,2 +4095,2 @@
-    if (Contact_probe_floor(PS1_A(target_rec), PS1_A(object_rec), object_pos, flag, flip) == 0) {
-        if (*(s8 *)(target_rec + 0x76) == 0 || obj2 != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
+    if (Contact_probe_floor(PS1_A(target_rec), PS1_A(object_rec), working, flag, flip) == 0) {
+        if (*(s8 *)(target_rec + 0x76) == 0 || owner != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
@@ -4126 +4129,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *(u16 *)(target_rec + 0x46);
@@ -4128 +4132,2 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
+            new_height = *(u16 *)(target_rec + 0x46) - 0x200;
+            new_height += move.vy;
@@ -4140,3 +4145,3 @@
-    rel[0] = (u32)object_pos[0] - (u32)object_prev[0];
-    rel[1] = (u32)object_pos[1] - (u32)object_prev[1];
-    rel[2] = (u32)object_pos[2] - (u32)object_prev[2];
+    rel[0] = (u32)working[0] - (u32)previous_working[0];
+    rel[1] = (u32)working[1] - (u32)previous_working[1];
+    rel[2] = (u32)working[2] - (u32)previous_working[2];
@@ -4145,2 +4150,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, working, previous_working, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, working, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4161,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
@@ -4164 +4172 @@
-    if (Contact_probe_floor(PS1_A(target_rec), PS1_A(object_rec), object_pos, flag, flip) != 0) {
+    if (Contact_probe_floor(PS1_A(target_rec), PS1_A(object_rec), working, flag, flip) != 0) {
@@ -4170 +4178 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+            *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
```

### frame-pad-release-field-address

New branch-local address owner for the real release halfword, used for input height and output publication. Target retains the arithmetic sum in v0 through its sh at 0x9B28 while cc1 currently selects v1. The field pointer tests that store owner, with no early value load or invented record width; classify D7 if necessary, never plain by declaration alone.

Individual link: 36 / 966 / 1580:1568. Physical linked words different: 280.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4076,0 +4077 @@
+    u32 owner = obj2;
@@ -4082 +4083,2 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
@@ -4088 +4090 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, object_pos, object_prev, part_index);
@@ -4093 +4095 @@
-        if (*(s8 *)(target_rec + 0x76) == 0 || obj2 != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
+        if (*(s8 *)(target_rec + 0x76) == 0 || owner != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
@@ -4124,0 +4127,2 @@
+        {
+        u16 *release_height = (u16 *)(target_rec + 0x46); /* PS1-layout: release halfword */
@@ -4126 +4130,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *release_height;
@@ -4128,3 +4133,5 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
-        }
-        *(u16 *)(target_rec + 0x46) = new_height; /* PS1-layout */
+            new_height = *release_height - 0x200;
+            new_height += move.vy;
+        }
+        *release_height = new_height; /* PS1-layout */
+        }
@@ -4145,2 +4152,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, object_pos, object_prev, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, object_pos, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4163,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
@@ -4170 +4180 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+            *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
```

### frame-pad-working-and-release-owners

Combine the two distinct actual-object address lifetimes (local working vectors before opaque calls and the release halfword within the release arm). Both were separately measured, and all original memory/call order stays unchanged.

Individual link: 37 / 1166 / 1580:1568. Physical linked words different: 280.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4076,0 +4077 @@
+    u32 owner = obj2;
@@ -4082 +4083,3 @@
-    s32 new_height; /* the new height halfword of the release */
+    u16 new_height; /* the new height halfword of the release */
+    volatile u32 frame_pad[2]; /* private frame-pad device: eight missing bytes */
+    s32 *working = object_pos, *previous_working = object_prev;
@@ -4088 +4091 @@
-    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
+    Contact_read_part_positions(obj, working, previous_working, part_index);
@@ -4092,2 +4095,2 @@
-    if (Contact_probe_floor(PS1_A(target_rec), PS1_A(object_rec), object_pos, flag, flip) == 0) {
-        if (*(s8 *)(target_rec + 0x76) == 0 || obj2 != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
+    if (Contact_probe_floor(PS1_A(target_rec), PS1_A(object_rec), working, flag, flip) == 0) {
+        if (*(s8 *)(target_rec + 0x76) == 0 || owner != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
@@ -4124,0 +4128,2 @@
+        {
+        u16 *release_height = (u16 *)(target_rec + 0x46); /* PS1-layout: release halfword */
@@ -4126 +4131,2 @@
-            new_height = move.vy + *(u16 *)(target_rec + 0x46); /* PS1-layout */
+            new_height = move.vy;
+            new_height += *release_height;
@@ -4128,3 +4134,5 @@
-            new_height = *(u16 *)(target_rec + 0x46) - 0x200 + move.vy; /* PS1-layout */
-        }
-        *(u16 *)(target_rec + 0x46) = new_height; /* PS1-layout */
+            new_height = *release_height - 0x200;
+            new_height += move.vy;
+        }
+        *release_height = new_height; /* PS1-layout */
+        }
@@ -4140,3 +4148,3 @@
-    rel[0] = (u32)object_pos[0] - (u32)object_prev[0];
-    rel[1] = (u32)object_pos[1] - (u32)object_prev[1];
-    rel[2] = (u32)object_pos[2] - (u32)object_prev[2];
+    rel[0] = (u32)working[0] - (u32)previous_working[0];
+    rel[1] = (u32)working[1] - (u32)previous_working[1];
+    rel[2] = (u32)working[2] - (u32)previous_working[2];
@@ -4145,2 +4153,2 @@
-    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
-    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
+    Contact_carry_position(obj, target, working, previous_working, &cur.vx, &sav.vx);
+    result = Contact_push_out(obj, working, &cur.vx, &sav.vx, flag, flip);
@@ -4156,2 +4164,5 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
-            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
+            {
+                u8 saved_contact = SPAD8(0xF7);
+                *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
+                target_rec[0x76] = saved_contact;
+            }
@@ -4164 +4175 @@
-    if (Contact_probe_floor(PS1_A(target_rec), PS1_A(object_rec), object_pos, flag, flip) != 0) {
+    if (Contact_probe_floor(PS1_A(target_rec), PS1_A(object_rec), working, flag, flip) != 0) {
@@ -4170 +4181 @@
-            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
+            *(u32 *)(target_rec + 0xC0) = owner; /* PS1-layout */
```

## func_80048EA4

### snapshot-split-proposal

New private overlap-safe PC snapshot shape applied to this row’s frame-spilling point copy. fnlmain6 measured safe C storage forms; this proposal uses original PS1 assignment with a defined PC full snapshot. P5/RB3 remains an exclusion, regardless of the linked score.

Individual link: 20 / 122 / 872:872. Physical linked words different: 20.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -412,0 +413 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -424,5 +425,2 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot before either potentially overlapping store */
-    PS1_ORDER();
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
```

### snapshot-typed-chain-full-bounds

Follow the 20-line private snapshot result with the full real box fields and separate chain/entry lifetimes. Target mask/load register reuse at 0x9FC and bounds/part registers at 0xA44; all extents are asserted, not rotation or overlapping position views.

Individual link: 37 / 240 / 872:872. Physical linked words different: 37.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -412,0 +413 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -416 +417,3 @@
-    typedef struct {u16 x0, x1, z0, z1;} Bounds;
+    typedef struct {u16 x0, x1, z0, z1; u32 parts; s32 count;} Bounds;
+    typedef struct {u32 header, primary, secondary;} Chain;
+    PS1_LAYOUT(Chain, 12);
@@ -419 +422 @@
-    PS1_LAYOUT(Bounds, 8);
+    PS1_LAYOUT(Bounds, 16);
@@ -424,5 +427,2 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot before either potentially overlapping store */
-    PS1_ORDER();
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
@@ -447,2 +447,2 @@
-                u8 *ent = PS1_KUSEG_P(u8, rec->chain & PSX_TAG_ADDR_MASK);
-
+                Chain *chain = PS1_KUSEG_P(Chain, rec->chain & PSX_TAG_ADDR_MASK);
+                u8 *ent;
@@ -450 +450 @@
-                    ent = PS1_P(u8, *(u32 *)(ent + 4));
+                    ent = PS1_P(u8, chain->primary);
@@ -452 +452 @@
-                    ent = PS1_P(u8, *(u32 *)(ent + 8));
+                    ent = PS1_P(u8, chain->secondary);
@@ -469 +469 @@
-                        part = PS1_P(Part, *(u32 *)(ent + 8));
+                        part = PS1_P(Part, bounds->parts);
@@ -472 +472 @@
-                            cnt = *(s32 *)(ent + 0xC); /* PS1-layout */
+                            cnt = bounds->count; /* PS1-layout */
```

### snapshot-typed-loop-state-pad

Explicit private frame-pad lever after typed records: the real loop count and previous bound surround one unused word, targeting count sp+0x28 and previous sp+0x30. A match would require frame-pad plus the still-unadmitted snapshot shape; no source is committed.

Individual link: 45 / 553 / 868:872. Physical linked words different: 187.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -412,0 +413 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -416 +417,3 @@
-    typedef struct {u16 x0, x1, z0, z1;} Bounds;
+    typedef struct {u16 x0, x1, z0, z1; u32 parts; s32 count;} Bounds;
+    typedef struct {u32 header, primary, secondary;} Chain;
+    PS1_LAYOUT(Chain, 12);
@@ -419 +422 @@
-    PS1_LAYOUT(Bounds, 8);
+    PS1_LAYOUT(Bounds, 16);
@@ -423,7 +426,5 @@
-    s32 prev, n, k, flip;
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot before either potentially overlapping store */
-    PS1_ORDER();
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
-    n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
+    s32 k, flip;
+    struct { s32 count, unused_pad, previous; } loop_state;
+
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
+    loop_state.count = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
@@ -433,2 +434,2 @@
-        prev = best;
-        k = n;
+        loop_state.previous = best;
+        k = loop_state.count;
@@ -447,2 +448,2 @@
-                u8 *ent = PS1_KUSEG_P(u8, rec->chain & PSX_TAG_ADDR_MASK);
-
+                Chain *chain = PS1_KUSEG_P(Chain, rec->chain & PSX_TAG_ADDR_MASK);
+                u8 *ent;
@@ -450 +451 @@
-                    ent = PS1_P(u8, *(u32 *)(ent + 4));
+                    ent = PS1_P(u8, chain->primary);
@@ -452 +453 @@
-                    ent = PS1_P(u8, *(u32 *)(ent + 8));
+                    ent = PS1_P(u8, chain->secondary);
@@ -469 +470 @@
-                        part = PS1_P(Part, *(u32 *)(ent + 8));
+                        part = PS1_P(Part, bounds->parts);
@@ -472 +473 @@
-                            cnt = *(s32 *)(ent + 0xC); /* PS1-layout */
+                            cnt = bounds->count; /* PS1-layout */
@@ -502 +503 @@
-    } while (best != prev);
+    } while (best != loop_state.previous);
```

## Moji_run_windows

### signed-layer-link-addresses

New use of the already-admitted signed PS1 layer-word calculation from the promoted window-background sibling. Each link reloads its buffer once; negative layers address the arena without indexing outside MojiDB.ot. Use libgpu setlen for the SPRT tag byte and mask native variable shifts.

Individual link: 46 / 2365 / 1976:1980. Physical linked words different: 307.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4862 +4862 @@
-            if ((D_80098A58 & 0x40000) == 0 && (D_80098A58 & (0x10000 >> r->idx)) == 0) {
+            if ((D_80098A58 & 0x40000) == 0 && (D_80098A58 & (0x10000u >> PS1_SHIFT_COUNT(r->idx))) == 0) {
@@ -4907 +4907 @@
-            MOJI_LINK_OWN(r->layer, area)
+            { u32 link_base = D_80098934; addPrim(PS1_P(u32, link_base + (u32)(0x70 + (r->layer) * 4)), area); }
@@ -4923 +4923 @@
-                        ((u8 *)spr)[3] = 4;
+                        setlen(spr, 4);
@@ -4935 +4935 @@
-                        MOJI_LINK_OWN(r->layer, spr)
+                        { u32 link_base = D_80098934; addPrim(PS1_P(u32, link_base + (u32)(0x70 + (r->layer) * 4)), spr); }
@@ -4952 +4952 @@
-            MOJI_LINK_OWN(r->layer, area)
+            { u32 link_base = D_80098934; addPrim(PS1_P(u32, link_base + (u32)(0x70 + (r->layer) * 4)), area); }
@@ -4957 +4957 @@
-            D_80098A58 &= ~(0x10000 >> r->idx);
+            D_80098A58 &= ~(0x10000u >> PS1_SHIFT_COUNT(r->idx));
@@ -4967 +4967 @@
-    MOJI_LINK_OWN(3, mode)
+    { u32 link_base = D_80098934; addPrim(PS1_P(u32, link_base + (u32)(0x70 + (3) * 4)), mode); }
```

### signed-layers-combined-publication

Combine the new valid signed-layer links with fnlmain6’s best flag publication form. This isolates link address ownership rather than repeating the prior mask-only trial; all display-buffer reads remain at their individual links.

Individual link: 47 / 2565 / 1976:1980. Physical linked words different: 307.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4860,3 +4860,2 @@
-            D_80098A58 |= 1u << 31;
-            D_80098A58 |= 0x8000000 >> (r - Moji_work);
-            if ((D_80098A58 & 0x40000) == 0 && (D_80098A58 & (0x10000 >> r->idx)) == 0) {
+            D_80098A58 |= 0x80000000u | (0x08000000u >> PS1_SHIFT_COUNT(r - Moji_work));
+            if ((D_80098A58 & 0x40000) == 0 && (D_80098A58 & (0x10000u >> PS1_SHIFT_COUNT(r->idx))) == 0) {
@@ -4907 +4906 @@
-            MOJI_LINK_OWN(r->layer, area)
+            { u32 link_base = D_80098934; addPrim(PS1_P(u32, link_base + (u32)(0x70 + (r->layer) * 4)), area); }
@@ -4923 +4922 @@
-                        ((u8 *)spr)[3] = 4;
+                        setlen(spr, 4);
@@ -4935 +4934 @@
-                        MOJI_LINK_OWN(r->layer, spr)
+                        { u32 link_base = D_80098934; addPrim(PS1_P(u32, link_base + (u32)(0x70 + (r->layer) * 4)), spr); }
@@ -4952 +4951 @@
-            MOJI_LINK_OWN(r->layer, area)
+            { u32 link_base = D_80098934; addPrim(PS1_P(u32, link_base + (u32)(0x70 + (r->layer) * 4)), area); }
@@ -4957 +4956 @@
-            D_80098A58 &= ~(0x10000 >> r->idx);
+            D_80098A58 &= ~(0x10000u >> PS1_SHIFT_COUNT(r->idx));
@@ -4967 +4966 @@
-    MOJI_LINK_OWN(3, mode)
+    { u32 link_base = D_80098934; addPrim(PS1_P(u32, link_base + (u32)(0x70 + (3) * 4)), mode); }
```

## Moji_cmd_B8_answer_list_build

### all-script-address-words

New full C1 address typing for text_base and text_pos as well as pos. fnlmain6 widened only the cursor pos; table addition and command-minus-count now use defined unsigned PS1 wrapping while public fields and return types stay unchanged.

Individual link: 69 / 2518 / 928:928. Physical linked words different: 215.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6365,2 +6365,2 @@
-    s32 text_base, text_pos;
-    s32 pos;
+    u32 text_base, text_pos;
+    u32 pos;
```

### text-offset-first-address

On the new unsigned address form, spell the script offset as the left operand of the actual address addition. Target e9ec/e9f4 separates the seven-byte skip from cursor publication; no numeric global or unchecked C array view is introduced.

Individual link: 70 / 2528 / 928:928. Physical linked words different: 215.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -6365,2 +6365,2 @@
-    s32 text_base, text_pos;
-    s32 pos;
+    u32 text_base, text_pos;
+    u32 pos;
@@ -6427 +6427 @@
-                    text_pos = text_base + *PS1_P(u16, text_base + entry * 2);
+                    text_pos = *PS1_P(u16, text_base + entry * 2) + text_base;
@@ -6449 +6449 @@
-                text_pos = text_base + *PS1_P(u16, text_base + entry * 2);
+                text_pos = *PS1_P(u16, text_base + entry * 2) + text_base;
```

## Contact_push_out

### owning-box-record-count

New outer sixteen-byte box record, unlike prior pass part-only record: named part address/count and four bounds extend the entry owner through the opaque box test and inner loop. Target at 0xA538/0xA700 saves the counter and rejection state in the opposite s6/s7 order. Honest full record avoids a single-use invented view.

Individual link: 100 / 2446 / 1616:1620. Physical linked words different: 316.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4392,0 +4393,2 @@
+    typedef struct { u16 x0, x1, z0, z1; u32 parts; s32 count; } ContactBox;
+    PS1_LAYOUT(ContactBox, 16);
@@ -4428,3 +4430,3 @@
-        u8 *ent; /* PS1-layout: sixteen-byte entries */
-
-        ent = PS1_P(u8, *(u32 *)PS1_P(u8, *(u32 *)(PS1_P(u8, obj) + 0x88)));
+        ContactBox *ent;
+
+        ent = PS1_P(ContactBox, *(u32 *)PS1_P(u8, *(u32 *)(PS1_P(u8, obj) + 0x88)));
@@ -4434 +4436 @@
-        if (*(u32 *)(ent + 8) != 0) {
+        if (ent->parts != 0) {
@@ -4440,5 +4442,5 @@
-                box[0] = SPAD16(0xE0) + *(u16 *)(ent + 0);
-                box[1] = SPAD16(0xE0) + *(u16 *)(ent + 2);
-                box[2] = SPAD16(0xE4) + *(u16 *)(ent + 4);
-                box[3] = SPAD16(0xE4) + *(u16 *)(ent + 6);
-                part = PS1_P(u8, *(u32 *)(ent + 8)); /* PS1-layout: the entry's part list at +8 */
+                box[0] = SPAD16(0xE0) + ent->x0;
+                box[1] = SPAD16(0xE0) + ent->x1;
+                box[2] = SPAD16(0xE4) + ent->z0;
+                box[3] = SPAD16(0xE4) + ent->z1;
+                part = PS1_P(u8, ent->parts); /* PS1-layout: the entry's part list at +8 */
@@ -4451 +4453 @@
-                    s32 cnt = *(s32 *)(ent + 0xC);
+                    s32 cnt = ent->count;
@@ -4466,2 +4468,2 @@
-                ent += 0x10; /* PS1-layout: the sixteen-byte box entries are walked by byte stride */
-            } while (*(u32 *)(ent + 8) != 0);
+                ent++; /* PS1-layout: the sixteen-byte box entries are walked by byte stride */
+            } while (ent->parts != 0);
```

### early-correction-values

New independent scratch correction loads before their three disjoint position publications. This targets the target repeated-base schedule at 0xA8C8 onward, retaining original X/Z/Y store order and all later previous/current correction transfers. Classified carry-temp if matching.

Individual link: 69 / 1116 / 1620:1620. Physical linked words different: 83.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -4472,3 +4472,6 @@
-        SPAD16(0xC0) += SPAD16(0x106);
-        SPAD16(0xC4) += SPAD16(0x10A);
-        SPAD16(0xC2) += SPAD16(0x108);
+        {
+            u16 corr_x = SPAD16(0x106), corr_z = SPAD16(0x10A), corr_y = SPAD16(0x108);
+            SPAD16(0xC0) += corr_x;
+            SPAD16(0xC4) += corr_z;
+            SPAD16(0xC2) += corr_y;
+        }
```

## func_80049C54

### ordered-snapshot-split-proposal

New private split snapshots for both source points, sequenced so the second reads the first copy when pos2 aliases C0/C4. The PC arm snapshots each source separately at that time; it does not prefetch both points. P5/RB3 still bars promotion.

Individual link: 15 / 90 / 1036:1036. Physical linked words different: 15.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -850,0 +851 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -855 +855,0 @@
-    Bytes8 point;
@@ -859,4 +859,2 @@
-    point = *(Bytes8 *)pos;
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
-    point = *(Bytes8 *)pos2;
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC8)) = point;
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC8)), pos2);
```

### snapshot-typed-chain-box-parts

Follow the 15-line private snapshot result with honest 12/16/8-byte chain, box and part types. Branch-local box loads let the chain address die before opaque calls, targeting v1 vs s4 at 0x18C4 and s1/s2 entry/part ownership at 0x190C. No overlap admission is inferred.

Individual link: 20 / 125 / 1036:1036. Physical linked words different: 20.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -850,0 +851 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -851,0 +853,6 @@
+    typedef struct { u32 header, primary, secondary; } Chain;
+    typedef struct { u16 x0, x1, z0, z1; u32 parts; s32 count; } Box;
+    typedef struct { u16 y0, y1, type, flags; } Part;
+    PS1_LAYOUT(Chain, 12);
+    PS1_LAYOUT(Box, 16);
+    PS1_LAYOUT(Part, 8);
@@ -855 +861,0 @@
-    Bytes8 point;
@@ -859,4 +865,2 @@
-    point = *(Bytes8 *)pos;
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
-    point = *(Bytes8 *)pos2;
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC8)) = point;
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC8)), pos2);
@@ -904,4 +908,4 @@
-            u8 *ent = PS1_KUSEG_P(u8, *(u32 *)(rec + 8) & PSX_TAG_ADDR_MASK); /* PS1-layout */
-
-            if (*(u16 *)(rec + 6) & 0xFFF) { /* PS1-layout */
-                ent = PS1_P(u8, *(u32 *)(ent + 4)); /* PS1-layout */
+            Chain *chain = PS1_KUSEG_P(Chain, *(u32 *)(rec + 8) & PSX_TAG_ADDR_MASK);
+            Box *ent;
+            if (*(u16 *)(rec + 6) & 0xFFF) {
+                ent = PS1_P(Box, chain->primary);
@@ -909 +913 @@
-                ent = PS1_P(u8, *(u32 *)(ent + 8)); /* PS1-layout */
+                ent = PS1_P(Box, chain->secondary);
@@ -914,2 +918,2 @@
-            for (; *(u32 *)(ent + 8) != 0; ent += 0x10) { /* PS1-layout */
-                u8 *part;
+            for (; ent->parts != 0; ent++) { /* PS1-layout */
+                Part *part;
@@ -918,6 +922,6 @@
-                box[0] = org[0] + *(u16 *)(ent + 0); /* PS1-layout */
-                box[1] = org[0] + *(u16 *)(ent + 2); /* PS1-layout */
-                box[2] = org[2] + *(u16 *)(ent + 4); /* PS1-layout */
-                box[3] = org[2] + *(u16 *)(ent + 6); /* PS1-layout */
-                part = PS1_P(u8, *(u32 *)(ent + 8)); /* PS1-layout */
-                type = *(u16 *)(part + 4); /* PS1-layout */
+                box[0] = org[0] + ent->x0; /* PS1-layout */
+                box[1] = org[0] + ent->x1; /* PS1-layout */
+                box[2] = org[2] + ent->z0; /* PS1-layout */
+                box[3] = org[2] + ent->z1; /* PS1-layout */
+                part = PS1_P(Part, ent->parts); /* PS1-layout */
+                type = part->type; /* PS1-layout */
@@ -925 +929 @@
-                    s32 cnt = *(s32 *)(ent + 0xC); /* PS1-layout */
+                    s32 cnt = ent->count; /* PS1-layout */
@@ -928 +932 @@
-                        u16 param = *(u16 *)(part + 6); /* PS1-layout */
+                        u16 param = part->flags; /* PS1-layout */
@@ -933,3 +937,3 @@
-                            box[4] = org[1] + *(u16 *)(part + 0); /* PS1-layout */
-                            box[5] = org[1] + *(u16 *)(part + 2); /* PS1-layout */
-                            Map_part_slope_height(box, *(u16 *)(part + 4)); /* PS1-layout */
+                            box[4] = org[1] + part->y0; /* PS1-layout */
+                            box[5] = org[1] + part->y1; /* PS1-layout */
+                            Map_part_slope_height(box, part->type); /* PS1-layout */
@@ -941 +945 @@
-                        part += 8;
+                        part++;
```

## Map_clip_diamond

### wide-low-word-products

New initial cross-product representation: signed 64-bit multiply followed by explicit low-word narrowing has the same PS1 wrap as original unsigned multiply. Target runs the complete first divide before the second midpoint; test whether gcc keeps that lifetime instead of starting the second product early. Distinct from fnlmain6 input snapshot/short-circuit forms.

Individual link: 87 / 4895 / 428:448. Physical linked words different: 111.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2567 +2567 @@
-    cx = (s32)((u32)d * (u32)(x1 - x0)) / dy;
+    cx = (s32)((long long)d * (long long)(x1 - x0)) / dy;
@@ -2575 +2575 @@
-    cy = (s32)((u32)d * (u32)(y1 - y0)) / dx;
+    cy = (s32)((long long)d * (long long)(y1 - y0)) / dx;
```

### wide-low-word-reverse-distance

Same new multiplication lifetime with reverse subtraction instead of unary negate in each negative arm, giving target 0x6A48/0x6AB0 operands explicitly. Midpoint and point are bounded halfword inputs so the distance subtraction is defined.

Individual link: 91 / 4660 / 428:448. Physical linked words different: 111.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2565,3 +2565,3 @@
-        d = -d;
-    }
-    cx = (s32)((u32)d * (u32)(x1 - x0)) / dy;
+        d = py - m;
+    }
+    cx = (s32)((long long)d * (long long)(x1 - x0)) / dy;
@@ -2573,3 +2573,3 @@
-        d = -d;
-    }
-    cy = (s32)((u32)d * (u32)(y1 - y0)) / dx;
+        d = px - m;
+    }
+    cy = (s32)((long long)d * (long long)(y1 - y0)) / dx;
```

## Hud_step

### separate-countdown-values

New explicit signed countdown value for each load/test/store, instead of prior fnlmain6 named extern aliases. Target 0x13CF4-0x13D10 forms the timer address independently for its load and store; the compound decrement currently retains a member pointer. No early read crosses the other countdown store.

Individual link: 159 / 2475 / 1132:1128. Physical linked words different: 234.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -8787,0 +8788 @@
+    s16 invulnerability, camouflage;
@@ -8792,5 +8793,7 @@
-    if (Hud_work[0].rec[0].count0 > 0) {
-        Hud_work[0].rec[0].count0 -= 1;
-    }
-    if (Hud_work[0].rec[0].count1 > 0) {
-        Hud_work[0].rec[0].count1 -= 1;
+    invulnerability = Hud_work[0].rec[0].count0;
+    if (invulnerability > 0) {
+        Hud_work[0].rec[0].count0 = invulnerability - 1;
+    }
+    camouflage = Hud_work[0].rec[0].count1;
+    if (camouflage > 0) {
+        Hud_work[0].rec[0].count1 = camouflage - 1;
```

## Map_probe_ceiling

### snapshot-split-proposal

New private overlap-safe PC snapshot shape applied to this row’s frame-spilling point copy. fnlmain6 measured safe C storage forms; this proposal uses original PS1 assignment with a defined PC full snapshot. P5/RB3 remains an exclusion, regardless of the linked score.

Individual link: 72 / 2628 / 736:764. Physical linked words different: 167.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -606,0 +607 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -620,4 +621,2 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot first: the caller may pass scratchpad 0xBC, which overlaps 0xC0 by four bytes */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
```

## Scene_draw_step

### early-draw-mode-pointer

New D7 early scratch mode address across opaque scene setup and VSync calls. Target 0x3528 holds scratch +0x75 before forming the +8 matrix argument. Prior pass changed the projected actor input; this independently targets the initial saved-base lifetime. Reads/writes remain byte-wide in original order.

Individual link: 107 / 4565 / 812:852. Physical linked words different: 207.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1432,0 +1433 @@
+    u8 *draw_mode = MEMMAP_PTR(SCRATCHPAD(0x75));
@@ -1446 +1447 @@
-    SP_U8(0x75) = D_800C0DE6[0];
+    (*draw_mode) = D_800C0DE6[0];
@@ -1451 +1452 @@
-    if (SP_U8(0x75) == 1) {
+    if ((*draw_mode) == 1) {
```

## Map_draw_tiles

### window-height-store-f1

New one-store F1 boundary at scratch +0x76. Target 0x8B8-0x8C8 publishes the table result before loading camera yaw; C loads the yaw first and retains the table result in v1. Prior fnlmain6 selected the table pointer, rather than addressing this publication boundary.

Individual link: 106 / 1462 / 1708:1700. Physical linked words different: 425.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -348 +348 @@
-    SP_S16(0x76) = k;
+    do { SP_S16(0x76) = k; } while (0);
```

## Player_draw_prepare

### projection-pad-residue

New registered residue for the upper VZ0 halfword. The target does not initialize it at entry; GTE consumes only low Z and no game callee receives this local vector. PC remains zero, preserving the existing fixture contract.

Individual link: 112 / 4585 / 856:932. Physical linked words different: 220.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3711 +3711 @@
-    v[3] = 0;
+    PS1_RESIDUE(v[3]);
```

### projection-vector-residue

Same new omitted-pad proof with the actual SVECTOR type instead of a halfword array. Test whether named components change the independent stack address at target 0x7BFC; no changes to table links, colour calls or input record reads.

Individual link: 112 / 4585 / 856:932. Physical linked words different: 220.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3703 +3703 @@
-    u16 v[4];
+    SVECTOR projection;
@@ -3708,4 +3708,4 @@
-    v[0] = *(u16 *)(pl + 0x3A8);
-    v[1] = *(u16 *)(pl + 0x3AA);
-    v[2] = *(u16 *)(pl + 0x3AC);
-    v[3] = 0;
+    projection.vx = *(u16 *)(pl + 0x3A8);
+    projection.vy = *(u16 *)(pl + 0x3AA);
+    projection.vz = *(u16 *)(pl + 0x3AC);
+    PS1_RESIDUE(projection.pad);
@@ -3715 +3715 @@
-    gte_ldv0(v);
+    gte_ldv0(&projection);
```

## Map_wall_probe

### snapshot-split-proposal

New private overlap-safe PC snapshot shape applied to this row’s frame-spilling point copy. fnlmain6 measured safe C storage forms; this proposal uses original PS1 assignment with a defined PC full snapshot. P5/RB3 remains an exclusion, regardless of the linked score.

Individual link: 87 / 1097 / 1120:1112. Physical linked words different: 233.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -727,0 +728 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -733,4 +734,2 @@
-    Bytes8 point;
-
-    point = *(Bytes8 *)pos; /* snapshot first: the test passes scratchpad 0xBC, which overlaps 0xC0 by four bytes */
-    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
+
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
```

## Map_collide_move

### count-before-pass-declaration

New exact spill-order lever: put the cell-count pseudos before pass/moved declarations. Target uses n at sp+0x38 and pass at sp+0x40; current C swaps them. Both versions otherwise have the same 0x70 frame and eight-byte spill spacing.

Individual link: 119 / 2600 / 1820:1820. Physical linked words different: 345.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1546,0 +1547 @@
+    s32 n, k;
@@ -1549 +1549,0 @@
-    s32 n, k;
```

### countdown-entry-and-spill-order

New countdown entry k=n; if(k--!=0), combined with declared spill order. Targets the addiu in the zero-count branch slot at 0x3234 and eliminates the duplicate n reload before the first cell. The reverse walk and retry reset remain exact.

Individual link: 116 / 2385 / 1808:1820. Physical linked words different: 307.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1546,0 +1547 @@
+    s32 n, k;
@@ -1549 +1549,0 @@
-    s32 n, k;
@@ -1573 +1573,2 @@
-    if (n != 0) {
+    k = n;
+    if (k-- != 0) {
@@ -1575,2 +1575,0 @@
-
-        k = n - 1;
```

### countdown-entry-control

Countdown-entry control without declaration reordering, separating the count reload/delay-slot effect from physical spill ownership.

Individual link: 121 / 2425 / 1808:1820. Physical linked words different: 310.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1573 +1573,2 @@
-    if (n != 0) {
+    k = n;
+    if (k-- != 0) {
@@ -1575,2 +1575,0 @@
-
-        k = n - 1;
```

### countdown-entry-snapshot-proposal

The new countdown/spill form with the private overlap-safe snapshot shape on both input copies, in the original dst-then-pos order. P5/RB3 still applies; this measures whether that source shape can preserve the recovered schedule.

Individual link: 116 / 2385 / 1808:1820. Physical linked words different: 307.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1535,0 +1536 @@
+#include "/home/chris/.cache/mml-tmp/fnlmain9/snapshot_proposal.h"
@@ -1546,0 +1548 @@
+    s32 n, k;
@@ -1549 +1550,0 @@
-    s32 n, k;
@@ -1553,2 +1554,2 @@
-    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC8)) = *dst;
-    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = *pos;
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC8)), dst);
+    FNL_SNAPSHOT8(MEMMAP_PTR(SCRATCHPAD(0xC0)), pos);
@@ -1573 +1574,2 @@
-    if (n != 0) {
+    k = n;
+    if (k-- != 0) {
@@ -1575,2 +1576,0 @@
-
-        k = n - 1;
```

## Model_draw_block_bounded

### packet-word-split-macros

New registered packet word macros for actual RGB/code, UV/attribute and XY fields. A local snapshots each face/fog RHS before native component stores so aliasing cannot re-evaluate it. Unlike fnlmain6 projection cursors, this targets the field-store alias class and colour/tag register liveness; no hand wide packet stores remain.

Not measured: source/context/link failed. /usr/bin/mipsel-linux-gnu-ld.bfd: warning: <scratch>/Model_draw_block_bounded--packet-word-split-macros/main.elf has a LOAD segment with RWX permissions /usr/bin/mipsel-linux-gnu-ld.bfd: <scratch>/Model_draw_block_bounded--packet-word-split-macros/candidate.o: in function `LM921': <scratch>/Model_draw_block_bounded--packet-word-split-macros/candidate.c:(.text+0x8830): undefined reference to `PS1_SET_BYTE_QUAD_WORD' /usr/bin/mipsel-linux-gnu-ld.bfd: <scratch>/Model_draw_block_bounded--packet-word-split-macros/candidate.o: in function `LM924': <scratch>/Model_draw_block_bounded--packet-word-split-macros/candidate.c:(.text+0x8854): undefined ref

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3931,4 +3931,8 @@
-            *(u32 *)&prim->r0 = colour_code;
-            *(u32 *)&prim->u0 = (texture_bits & 0xFFFF0000) | *(u16 *)(face + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0)); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u1 = (texture_bits << 16) | *(u16 *)(face + 2) | 0x200000; /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u2 = *(u16 *)(face + 4); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+            { u32 packet_word = colour_code;
+              PS1_SET_BYTE_QUAD_WORD(prim->r0, prim->g0, prim->b0, prim->code, packet_word); }
+            { u32 packet_word = (texture_bits & 0xFFFF0000) | *(u16 *)(face + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u0, prim->v0, prim->clut, packet_word); }
+            { u32 packet_word = (texture_bits << 16) | *(u16 *)(face + 2) | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u1, prim->v1, prim->tpage, packet_word); }
+            { u32 packet_word = *(u16 *)(face + 4);
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u2, prim->v2, prim->pad0, packet_word); }
@@ -3955 +3959,2 @@
-            *(u32 *)&prim->x3 = screen_xy[vertex_d];
+            { u32 packet_word = screen_xy[vertex_d];
+              PS1_SET_HALF_PAIR_WORD(prim->x3, prim->y3, packet_word); }
@@ -3964,5 +3969,10 @@
-            *(u32 *)&prim->r0 = colour_code;
-            *(u32 *)&prim->u0 = (texture_bits & 0xFFFF0000) | *(u16 *)(face + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0)); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u1 = (texture_bits << 16) | *(u16 *)(face + 2) | 0x200000; /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u2 = *(u16 *)(face + 4); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u3 = *(u16 *)(face + 6); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+            { u32 packet_word = colour_code;
+              PS1_SET_BYTE_QUAD_WORD(prim->r0, prim->g0, prim->b0, prim->code, packet_word); }
+            { u32 packet_word = (texture_bits & 0xFFFF0000) | *(u16 *)(face + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u0, prim->v0, prim->clut, packet_word); }
+            { u32 packet_word = (texture_bits << 16) | *(u16 *)(face + 2) | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u1, prim->v1, prim->tpage, packet_word); }
+            { u32 packet_word = *(u16 *)(face + 4);
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u2, prim->v2, prim->pad0, packet_word); }
+            { u32 packet_word = *(u16 *)(face + 6);
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u3, prim->v3, prim->pad1, packet_word); }
```

### typed-face-packet-words

Combine packet split macros with an asserted real Face record (four UV halfwords and index word). Target indexed address ownership after the projection loop and saved colour/tag state at 0x8604/0x926C; all accessed record fields are inside 12 bytes.

Not measured: source/context/link failed. /usr/bin/mipsel-linux-gnu-ld.bfd: warning: <scratch>/Model_draw_block_bounded--typed-face-packet-words/main.elf has a LOAD segment with RWX permissions /usr/bin/mipsel-linux-gnu-ld.bfd: <scratch>/Model_draw_block_bounded--typed-face-packet-words/candidate.o: in function `LM921': <scratch>/Model_draw_block_bounded--typed-face-packet-words/candidate.c:(.text+0x8830): undefined reference to `PS1_SET_BYTE_QUAD_WORD' /usr/bin/mipsel-linux-gnu-ld.bfd: <scratch>/Model_draw_block_bounded--typed-face-packet-words/candidate.o: in function `LM924': <scratch>/Model_draw_block_bounded--typed-face-packet-words/candidate.c:(.text+0x8854): undefined referenc

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3872,0 +3873,2 @@
+    typedef struct { u16 uv[4]; u32 indices; } Face;
+    PS1_LAYOUT(Face, 12);
@@ -3881 +3883 @@
-    u8 *face;
+    Face *face;
@@ -3906,3 +3908,3 @@
-    face = PS1_P(u8, head->tri);
-    for (faces_left = head->ntri; faces_left != 0; faces_left--, face += 0xC) { /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-        u32 indices = *(u32 *)(face + 8); /* PS1-layout */
+    face = PS1_P(Face, head->tri);
+    for (faces_left = head->ntri; faces_left != 0; faces_left--, face++) { /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+        u32 indices = face->indices; /* PS1-layout */
@@ -3931,4 +3933,8 @@
-            *(u32 *)&prim->r0 = colour_code;
-            *(u32 *)&prim->u0 = (texture_bits & 0xFFFF0000) | *(u16 *)(face + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0)); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u1 = (texture_bits << 16) | *(u16 *)(face + 2) | 0x200000; /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u2 = *(u16 *)(face + 4); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+            { u32 packet_word = colour_code;
+              PS1_SET_BYTE_QUAD_WORD(prim->r0, prim->g0, prim->b0, prim->code, packet_word); }
+            { u32 packet_word = (texture_bits & 0xFFFF0000) | face->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u0, prim->v0, prim->clut, packet_word); }
+            { u32 packet_word = (texture_bits << 16) | face->uv[1] | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u1, prim->v1, prim->tpage, packet_word); }
+            { u32 packet_word = face->uv[2];
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u2, prim->v2, prim->pad0, packet_word); }
@@ -3938,3 +3944,3 @@
-    face = PS1_P(u8, head->quad);
-    for (faces_left = head->nquad; faces_left != 0; faces_left--, face += 0xC) { /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-        u32 indices = *(u32 *)(face + 8); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+    face = PS1_P(Face, head->quad);
+    for (faces_left = head->nquad; faces_left != 0; faces_left--, face++) { /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+        u32 indices = face->indices; /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
@@ -3955 +3961,2 @@
-            *(u32 *)&prim->x3 = screen_xy[vertex_d];
+            { u32 packet_word = screen_xy[vertex_d];
+              PS1_SET_HALF_PAIR_WORD(prim->x3, prim->y3, packet_word); }
@@ -3964,5 +3971,10 @@
-            *(u32 *)&prim->r0 = colour_code;
-            *(u32 *)&prim->u0 = (texture_bits & 0xFFFF0000) | *(u16 *)(face + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0)); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u1 = (texture_bits << 16) | *(u16 *)(face + 2) | 0x200000; /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u2 = *(u16 *)(face + 4); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u3 = *(u16 *)(face + 6); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+            { u32 packet_word = colour_code;
+              PS1_SET_BYTE_QUAD_WORD(prim->r0, prim->g0, prim->b0, prim->code, packet_word); }
+            { u32 packet_word = (texture_bits & 0xFFFF0000) | face->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u0, prim->v0, prim->clut, packet_word); }
+            { u32 packet_word = (texture_bits << 16) | face->uv[1] | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u1, prim->v1, prim->tpage, packet_word); }
+            { u32 packet_word = face->uv[2];
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u2, prim->v2, prim->pad0, packet_word); }
+            { u32 packet_word = face->uv[3];
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u3, prim->v3, prim->pad1, packet_word); }
```

### packet-word-split-macros-context

New registered packet word macros for actual RGB/code, UV/attribute and XY fields. A local snapshots each face/fog RHS before native component stores so aliasing cannot re-evaluate it. Unlike fnlmain6 projection cursors, this targets the field-store alias class and colour/tag register liveness; no hand wide packet stores remain.

Individual link: 133 / 6233 / 1076:1088. Physical linked words different: 269.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3871,0 +3872 @@
+#include "ps1ops.h"
@@ -3931,4 +3932,8 @@
-            *(u32 *)&prim->r0 = colour_code;
-            *(u32 *)&prim->u0 = (texture_bits & 0xFFFF0000) | *(u16 *)(face + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0)); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u1 = (texture_bits << 16) | *(u16 *)(face + 2) | 0x200000; /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u2 = *(u16 *)(face + 4); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+            { u32 packet_word = colour_code;
+              PS1_SET_BYTE_QUAD_WORD(prim->r0, prim->g0, prim->b0, prim->code, packet_word); }
+            { u32 packet_word = (texture_bits & 0xFFFF0000) | *(u16 *)(face + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u0, prim->v0, prim->clut, packet_word); }
+            { u32 packet_word = (texture_bits << 16) | *(u16 *)(face + 2) | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u1, prim->v1, prim->tpage, packet_word); }
+            { u32 packet_word = *(u16 *)(face + 4);
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u2, prim->v2, prim->pad0, packet_word); }
@@ -3955 +3960,2 @@
-            *(u32 *)&prim->x3 = screen_xy[vertex_d];
+            { u32 packet_word = screen_xy[vertex_d];
+              PS1_SET_HALF_PAIR_WORD(prim->x3, prim->y3, packet_word); }
@@ -3964,5 +3970,10 @@
-            *(u32 *)&prim->r0 = colour_code;
-            *(u32 *)&prim->u0 = (texture_bits & 0xFFFF0000) | *(u16 *)(face + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0)); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u1 = (texture_bits << 16) | *(u16 *)(face + 2) | 0x200000; /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u2 = *(u16 *)(face + 4); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u3 = *(u16 *)(face + 6); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+            { u32 packet_word = colour_code;
+              PS1_SET_BYTE_QUAD_WORD(prim->r0, prim->g0, prim->b0, prim->code, packet_word); }
+            { u32 packet_word = (texture_bits & 0xFFFF0000) | *(u16 *)(face + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u0, prim->v0, prim->clut, packet_word); }
+            { u32 packet_word = (texture_bits << 16) | *(u16 *)(face + 2) | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u1, prim->v1, prim->tpage, packet_word); }
+            { u32 packet_word = *(u16 *)(face + 4);
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u2, prim->v2, prim->pad0, packet_word); }
+            { u32 packet_word = *(u16 *)(face + 6);
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u3, prim->v3, prim->pad1, packet_word); }
```

### typed-face-packet-words-context

Combine packet split macros with an asserted real Face record (four UV halfwords and index word). Target indexed address ownership after the projection loop and saved colour/tag state at 0x8604/0x926C; all accessed record fields are inside 12 bytes.

Individual link: 133 / 6233 / 1076:1088. Physical linked words different: 269.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3871,0 +3872 @@
+#include "ps1ops.h"
@@ -3872,0 +3874,2 @@
+    typedef struct { u16 uv[4]; u32 indices; } Face;
+    PS1_LAYOUT(Face, 12);
@@ -3881 +3884 @@
-    u8 *face;
+    Face *face;
@@ -3906,3 +3909,3 @@
-    face = PS1_P(u8, head->tri);
-    for (faces_left = head->ntri; faces_left != 0; faces_left--, face += 0xC) { /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-        u32 indices = *(u32 *)(face + 8); /* PS1-layout */
+    face = PS1_P(Face, head->tri);
+    for (faces_left = head->ntri; faces_left != 0; faces_left--, face++) { /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+        u32 indices = face->indices; /* PS1-layout */
@@ -3931,4 +3934,8 @@
-            *(u32 *)&prim->r0 = colour_code;
-            *(u32 *)&prim->u0 = (texture_bits & 0xFFFF0000) | *(u16 *)(face + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0)); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u1 = (texture_bits << 16) | *(u16 *)(face + 2) | 0x200000; /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u2 = *(u16 *)(face + 4); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+            { u32 packet_word = colour_code;
+              PS1_SET_BYTE_QUAD_WORD(prim->r0, prim->g0, prim->b0, prim->code, packet_word); }
+            { u32 packet_word = (texture_bits & 0xFFFF0000) | face->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u0, prim->v0, prim->clut, packet_word); }
+            { u32 packet_word = (texture_bits << 16) | face->uv[1] | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u1, prim->v1, prim->tpage, packet_word); }
+            { u32 packet_word = face->uv[2];
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u2, prim->v2, prim->pad0, packet_word); }
@@ -3938,3 +3945,3 @@
-    face = PS1_P(u8, head->quad);
-    for (faces_left = head->nquad; faces_left != 0; faces_left--, face += 0xC) { /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-        u32 indices = *(u32 *)(face + 8); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+    face = PS1_P(Face, head->quad);
+    for (faces_left = head->nquad; faces_left != 0; faces_left--, face++) { /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+        u32 indices = face->indices; /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
@@ -3955 +3962,2 @@
-            *(u32 *)&prim->x3 = screen_xy[vertex_d];
+            { u32 packet_word = screen_xy[vertex_d];
+              PS1_SET_HALF_PAIR_WORD(prim->x3, prim->y3, packet_word); }
@@ -3964,5 +3972,10 @@
-            *(u32 *)&prim->r0 = colour_code;
-            *(u32 *)&prim->u0 = (texture_bits & 0xFFFF0000) | *(u16 *)(face + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0)); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u1 = (texture_bits << 16) | *(u16 *)(face + 2) | 0x200000; /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u2 = *(u16 *)(face + 4); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
-            *(u32 *)&prim->u3 = *(u16 *)(face + 6); /* PS1-layout: 12-byte face; UV halfwords +0/+2/+4/+6, indices +8. */
+            { u32 packet_word = colour_code;
+              PS1_SET_BYTE_QUAD_WORD(prim->r0, prim->g0, prim->b0, prim->code, packet_word); }
+            { u32 packet_word = (texture_bits & 0xFFFF0000) | face->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u0, prim->v0, prim->clut, packet_word); }
+            { u32 packet_word = (texture_bits << 16) | face->uv[1] | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u1, prim->v1, prim->tpage, packet_word); }
+            { u32 packet_word = face->uv[2];
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u2, prim->v2, prim->pad0, packet_word); }
+            { u32 packet_word = face->uv[3];
+              PS1_SET_BYTE_BYTE_HALF_WORD(prim->u3, prim->v3, prim->pad1, packet_word); }
```

## Mesh_draw_textured

### owning-header-record

New full twenty-byte header record with both counts and both lists, word and vertex address; prior fnlmain6 changed only vertex pointer type. Target a344 retains the head in t4 while the original tint lives in saved s3, and reads vertices after the colour store. All field widths/offsets are asserted; no new extern or header edit.

Individual link: 135 / 3301 / 1128:1152. Physical linked words different: 278.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4593,4 +4593,7 @@
-    u32 n = mesh[0]; /* PS1-layout */
-    u16 *uv = PS1_P(u16, *(u32 *)(mesh + 4)); /* PS1-layout */
-    u32 w = *(u32 *)(mesh + 0xC); /* PS1-layout */
-    u8 *vtab = PS1_P(u8, *(u32 *)(mesh + 0x10)); /* PS1-layout */
+    typedef struct { u8 triangles, quads; u16 flags; u32 tri, quad, word, vertices; } MeshHeader;
+    PS1_LAYOUT(MeshHeader, 20);
+    MeshHeader *header = (MeshHeader *)mesh;
+    u32 n = header->triangles; /* PS1-layout */
+    u16 *uv = PS1_P(u16, header->tri); /* PS1-layout */
+    u32 w = header->word; /* PS1-layout */
+    u8 *vtab = PS1_P(u8, header->vertices); /* PS1-layout */
@@ -4652,2 +4655,2 @@
-    n = mesh[1]; /* PS1-layout */
-    uv = PS1_P(u16, *(u32 *)(mesh + 8)); /* PS1-layout */
+    n = header->quads; /* PS1-layout */
+    uv = PS1_P(u16, header->quad); /* PS1-layout */
```

## Map_clip_octagon

### wide-low-word-initial-products

New separate signed-wide low-word products before the divide, keeping the later 0x16A1 scale expression intact. Target serializes the two complete axis divisions, unlike current scheduled second-midpoint overlap. Raw low-word narrowing preserves existing 32-bit arithmetic behavior rather than relying on a new field view.

Individual link: 138 / 5965 / 700:764. Physical linked words different: 189.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2646 +2646 @@
-            cx = (((d * (x1 - x0)) / dy) * 0x16A1) >> 12;
+            cx = ((((s32)((long long)d * (long long)(x1 - x0))) / dy) * 0x16A1) >> 12;
@@ -2654 +2654 @@
-            cy = (((d * (y1 - y0)) / dx) * 0x16A1) >> 12;
+            cy = ((((s32)((long long)d * (long long)(y1 - y0))) / dx) * 0x16A1) >> 12;
```

## Effect_draw_radial_mesh

### owning-ft4-packet-fields

New real POLY_FT4 packet with registered RGB/code and tag initialization plus standard addPrim link operation; all eight XY and UV lanes name their actual fields. Prior pass changed only cursor advance. Target 0x70EC multiplication allocation depends on old/current direction and packet coordinate lifetimes, which byte-offset stores currently alias broadly. PS1 tag/command stores keep their word widths through named macros.

Individual link: 131 / 6054 / 908:936. Physical linked words different: 207.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3299,0 +3300,2 @@
+extern s16 D_800BAEB8[], D_800BBD00[];
+#include "ps1ops.h"
@@ -3311 +3313 @@
-            u8 *packet = PS1_P(u8, address);
+            POLY_FT4 *packet = PS1_P(POLY_FT4, address);
@@ -3314 +3316 @@
-            *(u32 *)packet = 0x09000000;
+            PS1_SET_TAG_WORD(packet->tag, 0x09000000u);
@@ -3316 +3318 @@
-            *(u32 *)(packet + 4) = 0x2C808080;
+            PS1_SET_BYTE_QUAD_WORD(packet->r0, packet->g0, packet->b0, packet->code, 0x2C808080u);
@@ -3320,9 +3322,9 @@
-            *(u16 *)(packet + 8) = (u32)((s32)((u32)old_x * previous_radius) >> 12) + (u32)x;
-            *(u16 *)(packet + 10) = (u32)((s32)((u32)old_y * previous_radius) >> 12) + (u32)y;
-            *(u16 *)(packet + 24) = (u32)((s32)((u32)old_x * radius) >> 12) + (u32)x;
-            *(u16 *)(packet + 26) = (u32)((s32)((u32)old_y * radius) >> 12) + (u32)y;
-            *(u16 *)(packet + 16) = (u32)((s32)((u32)dir_x * previous_radius) >> 12) + (u32)x;
-            *(u16 *)(packet + 18) = (u32)((s32)((u32)dir_y * previous_radius) >> 12) + (u32)y;
-            *(u16 *)(packet + 32) = (u32)((s32)((u32)dir_x * radius) >> 12) + (u32)x;
-            *(u16 *)(packet + 34) = (u32)((s32)((u32)dir_y * radius) >> 12) + (u32)y;
-            if (*(s16 *)(packet + 8) < 160) {
+            packet->x0 = (u32)((s32)((u32)old_x * previous_radius) >> 12) + (u32)x;
+            packet->y0 = (u32)((s32)((u32)old_y * previous_radius) >> 12) + (u32)y;
+            packet->x2 = (u32)((s32)((u32)old_x * radius) >> 12) + (u32)x;
+            packet->y2 = (u32)((s32)((u32)old_y * radius) >> 12) + (u32)y;
+            packet->x1 = (u32)((s32)((u32)dir_x * previous_radius) >> 12) + (u32)x;
+            packet->y1 = (u32)((s32)((u32)dir_y * previous_radius) >> 12) + (u32)y;
+            packet->x3 = (u32)((s32)((u32)dir_x * radius) >> 12) + (u32)x;
+            packet->y3 = (u32)((s32)((u32)dir_y * radius) >> 12) + (u32)y;
+            if (packet->x0 < 160) {
@@ -3330 +3332 @@
-                *(u16 *)(packet + 22) = (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) * 16) | 0x100; /* PS1-layout: quad texture page halfword +0x16. */
+                packet->tpage = (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) * 16) | 0x100; /* PS1-layout: quad texture page halfword +0x16. */
@@ -3333 +3335 @@
-                *(u16 *)(packet + 22) = (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) * 16) | 0x101; /* PS1-layout: quad texture page halfword +0x16. */
+                packet->tpage = (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) * 16) | 0x101; /* PS1-layout: quad texture page halfword +0x16. */
@@ -3337 +3339 @@
-            packet[12] = uv; /* PS1-layout: quad UV byte +0xc. */
+            packet->u0 = uv; /* PS1-layout: quad UV byte +0xc. */
@@ -3340 +3342 @@
-            packet[13] = uv; /* PS1-layout: quad UV byte +0xd. */
+            packet->v0 = uv; /* PS1-layout: quad UV byte +0xd. */
@@ -3343 +3345 @@
-            packet[20] = uv; /* PS1-layout: quad UV byte +0x14. */
+            packet->u1 = uv; /* PS1-layout: quad UV byte +0x14. */
@@ -3346 +3348 @@
-            packet[21] = uv; /* PS1-layout: quad UV byte +0x15. */
+            packet->v1 = uv; /* PS1-layout: quad UV byte +0x15. */
@@ -3349 +3351 @@
-            packet[28] = uv; /* PS1-layout: quad UV byte +0x1c. */
+            packet->u2 = uv; /* PS1-layout: quad UV byte +0x1c. */
@@ -3352 +3354 @@
-            packet[29] = uv; /* PS1-layout: quad UV byte +0x1d. */
+            packet->v2 = uv; /* PS1-layout: quad UV byte +0x1d. */
@@ -3355 +3357 @@
-            packet[36] = uv; /* PS1-layout: quad UV byte +0x24. */
+            packet->u3 = uv; /* PS1-layout: quad UV byte +0x24. */
@@ -3358 +3360 @@
-            packet[37] = uv; /* PS1-layout: quad UV byte +0x25. */
+            packet->v3 = uv; /* PS1-layout: quad UV byte +0x25. */
@@ -3361,2 +3363 @@
-                *(u32 *)packet = (*(u32 *)packet & ~(u32)PSX_TAG_ADDR_MASK) | (*slot & PSX_TAG_ADDR_MASK);
-                *slot = (*slot & ~(u32)PSX_TAG_ADDR_MASK) | PSX_LINK(packet);
+                addPrim(slot, packet);
```

## Model_draw_jointed_block

### packet-word-split-macros

New registered packet word macros for actual RGB/code, UV/attribute and XY fields. A local snapshots each face/fog RHS before native component stores so aliasing cannot re-evaluate it. Unlike fnlmain6 projection cursors, this targets the field-store alias class and colour/tag register liveness; no hand wide packet stores remain.

Not measured: source/context/link failed. /usr/bin/mipsel-linux-gnu-ld.bfd: warning: <scratch>/Model_draw_jointed_block--packet-word-split-macros/main.elf has a LOAD segment with RWX permissions /usr/bin/mipsel-linux-gnu-ld.bfd: <scratch>/Model_draw_jointed_block--packet-word-split-macros/candidate.o: in function `LM1002': <scratch>/Model_draw_jointed_block--packet-word-split-macros/candidate.c:(.text+0x948c): undefined reference to `PS1_SET_BYTE_QUAD_WORD' /usr/bin/mipsel-linux-gnu-ld.bfd: <scratch>/Model_draw_jointed_block--packet-word-split-macros/candidate.o: in function `LM1005': <scratch>/Model_draw_jointed_block--packet-word-split-macros/candidate.c:(.text+0x94b0): undefined r

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4178,4 +4178,8 @@
-            *(u32 *)&p->r0 = rgbc;
-            *(u32 *)&p->u0 = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
-            *(u32 *)&p->u1 = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
-            *(u32 *)&p->u2 = *(u16 *)(rec + 4);
+            { u32 packet_word = rgbc;
+              PS1_SET_BYTE_QUAD_WORD(p->r0, p->g0, p->b0, p->code, packet_word); }
+            { u32 packet_word = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u0, p->v0, p->clut, packet_word); }
+            { u32 packet_word = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u1, p->v1, p->tpage, packet_word); }
+            { u32 packet_word = *(u16 *)(rec + 4);
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u2, p->v2, p->pad0, packet_word); }
@@ -4202 +4206,2 @@
-            *(u32 *)&p->x3 = sxy[vd];
+            { u32 packet_word = sxy[vd];
+              PS1_SET_HALF_PAIR_WORD(p->x3, p->y3, packet_word); }
@@ -4209,5 +4214,10 @@
-            *(u32 *)&p->r0 = rgbc;
-            *(u32 *)&p->u0 = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
-            *(u32 *)&p->u1 = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
-            *(u32 *)&p->u2 = *(u16 *)(rec + 4);
-            *(u32 *)&p->u3 = *(u16 *)(rec + 6);
+            { u32 packet_word = rgbc;
+              PS1_SET_BYTE_QUAD_WORD(p->r0, p->g0, p->b0, p->code, packet_word); }
+            { u32 packet_word = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u0, p->v0, p->clut, packet_word); }
+            { u32 packet_word = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u1, p->v1, p->tpage, packet_word); }
+            { u32 packet_word = *(u16 *)(rec + 4);
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u2, p->v2, p->pad0, packet_word); }
+            { u32 packet_word = *(u16 *)(rec + 6);
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u3, p->v3, p->pad1, packet_word); }
```

### typed-face-packet-words

Combine packet split macros with an asserted real Face record (four UV halfwords and index word). Target indexed address ownership after the projection loop and saved colour/tag state at 0x8604/0x926C; all accessed record fields are inside 12 bytes.

Not measured: source/context/link failed. /usr/bin/mipsel-linux-gnu-ld.bfd: warning: <scratch>/Model_draw_jointed_block--typed-face-packet-words/main.elf has a LOAD segment with RWX permissions /usr/bin/mipsel-linux-gnu-ld.bfd: <scratch>/Model_draw_jointed_block--typed-face-packet-words/candidate.o: in function `LM1002': <scratch>/Model_draw_jointed_block--typed-face-packet-words/candidate.c:(.text+0x948c): undefined reference to `PS1_SET_BYTE_QUAD_WORD' /usr/bin/mipsel-linux-gnu-ld.bfd: <scratch>/Model_draw_jointed_block--typed-face-packet-words/candidate.o: in function `LM1005': <scratch>/Model_draw_jointed_block--typed-face-packet-words/candidate.c:(.text+0x94b0): undefined refere

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4121,0 +4122,2 @@
+    typedef struct { u16 uv[4]; u32 indices; } Face;
+    PS1_LAYOUT(Face, 12);
@@ -4130 +4132 @@
-    u8 *rec;
+    Face *rec;
@@ -4155,3 +4157,3 @@
-    rec = PS1_P(u8, head->tri);
-    for (n = head->ntri; n != 0; n--, rec += 0xC) {
-        u32 idx = *(u32 *)(rec + 8); /* PS1-layout */
+    rec = PS1_P(Face, head->tri);
+    for (n = head->ntri; n != 0; n--, rec++) {
+        u32 idx = rec->indices; /* PS1-layout */
@@ -4178,4 +4180,8 @@
-            *(u32 *)&p->r0 = rgbc;
-            *(u32 *)&p->u0 = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
-            *(u32 *)&p->u1 = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
-            *(u32 *)&p->u2 = *(u16 *)(rec + 4);
+            { u32 packet_word = rgbc;
+              PS1_SET_BYTE_QUAD_WORD(p->r0, p->g0, p->b0, p->code, packet_word); }
+            { u32 packet_word = (w & 0xFFFF0000) | rec->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u0, p->v0, p->clut, packet_word); }
+            { u32 packet_word = (w << 16) | rec->uv[1] | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u1, p->v1, p->tpage, packet_word); }
+            { u32 packet_word = rec->uv[2];
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u2, p->v2, p->pad0, packet_word); }
@@ -4185,3 +4191,3 @@
-    rec = PS1_P(u8, head->quad);
-    for (n = head->nquad; n != 0; n--, rec += 0xC) {
-        u32 idx = *(u32 *)(rec + 8);
+    rec = PS1_P(Face, head->quad);
+    for (n = head->nquad; n != 0; n--, rec++) {
+        u32 idx = rec->indices;
@@ -4202 +4208,2 @@
-            *(u32 *)&p->x3 = sxy[vd];
+            { u32 packet_word = sxy[vd];
+              PS1_SET_HALF_PAIR_WORD(p->x3, p->y3, packet_word); }
@@ -4209,5 +4216,10 @@
-            *(u32 *)&p->r0 = rgbc;
-            *(u32 *)&p->u0 = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
-            *(u32 *)&p->u1 = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
-            *(u32 *)&p->u2 = *(u16 *)(rec + 4);
-            *(u32 *)&p->u3 = *(u16 *)(rec + 6);
+            { u32 packet_word = rgbc;
+              PS1_SET_BYTE_QUAD_WORD(p->r0, p->g0, p->b0, p->code, packet_word); }
+            { u32 packet_word = (w & 0xFFFF0000) | rec->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u0, p->v0, p->clut, packet_word); }
+            { u32 packet_word = (w << 16) | rec->uv[1] | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u1, p->v1, p->tpage, packet_word); }
+            { u32 packet_word = rec->uv[2];
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u2, p->v2, p->pad0, packet_word); }
+            { u32 packet_word = rec->uv[3];
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u3, p->v3, p->pad1, packet_word); }
```

### packet-word-split-macros-context

New registered packet word macros for actual RGB/code, UV/attribute and XY fields. A local snapshots each face/fog RHS before native component stores so aliasing cannot re-evaluate it. Unlike fnlmain6 projection cursors, this targets the field-store alias class and colour/tag register liveness; no hand wide packet stores remain.

Individual link: 147 / 4417 / 1052:1072. Physical linked words different: 263.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4120,0 +4121 @@
+#include "ps1ops.h"
@@ -4178,4 +4179,8 @@
-            *(u32 *)&p->r0 = rgbc;
-            *(u32 *)&p->u0 = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
-            *(u32 *)&p->u1 = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
-            *(u32 *)&p->u2 = *(u16 *)(rec + 4);
+            { u32 packet_word = rgbc;
+              PS1_SET_BYTE_QUAD_WORD(p->r0, p->g0, p->b0, p->code, packet_word); }
+            { u32 packet_word = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u0, p->v0, p->clut, packet_word); }
+            { u32 packet_word = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u1, p->v1, p->tpage, packet_word); }
+            { u32 packet_word = *(u16 *)(rec + 4);
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u2, p->v2, p->pad0, packet_word); }
@@ -4202 +4207,2 @@
-            *(u32 *)&p->x3 = sxy[vd];
+            { u32 packet_word = sxy[vd];
+              PS1_SET_HALF_PAIR_WORD(p->x3, p->y3, packet_word); }
@@ -4209,5 +4215,10 @@
-            *(u32 *)&p->r0 = rgbc;
-            *(u32 *)&p->u0 = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
-            *(u32 *)&p->u1 = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
-            *(u32 *)&p->u2 = *(u16 *)(rec + 4);
-            *(u32 *)&p->u3 = *(u16 *)(rec + 6);
+            { u32 packet_word = rgbc;
+              PS1_SET_BYTE_QUAD_WORD(p->r0, p->g0, p->b0, p->code, packet_word); }
+            { u32 packet_word = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u0, p->v0, p->clut, packet_word); }
+            { u32 packet_word = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u1, p->v1, p->tpage, packet_word); }
+            { u32 packet_word = *(u16 *)(rec + 4);
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u2, p->v2, p->pad0, packet_word); }
+            { u32 packet_word = *(u16 *)(rec + 6);
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u3, p->v3, p->pad1, packet_word); }
```

### typed-face-packet-words-context

Combine packet split macros with an asserted real Face record (four UV halfwords and index word). Target indexed address ownership after the projection loop and saved colour/tag state at 0x8604/0x926C; all accessed record fields are inside 12 bytes.

Individual link: 147 / 4417 / 1052:1072. Physical linked words different: 263.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4120,0 +4121 @@
+#include "ps1ops.h"
@@ -4121,0 +4123,2 @@
+    typedef struct { u16 uv[4]; u32 indices; } Face;
+    PS1_LAYOUT(Face, 12);
@@ -4130 +4133 @@
-    u8 *rec;
+    Face *rec;
@@ -4155,3 +4158,3 @@
-    rec = PS1_P(u8, head->tri);
-    for (n = head->ntri; n != 0; n--, rec += 0xC) {
-        u32 idx = *(u32 *)(rec + 8); /* PS1-layout */
+    rec = PS1_P(Face, head->tri);
+    for (n = head->ntri; n != 0; n--, rec++) {
+        u32 idx = rec->indices; /* PS1-layout */
@@ -4178,4 +4181,8 @@
-            *(u32 *)&p->r0 = rgbc;
-            *(u32 *)&p->u0 = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
-            *(u32 *)&p->u1 = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
-            *(u32 *)&p->u2 = *(u16 *)(rec + 4);
+            { u32 packet_word = rgbc;
+              PS1_SET_BYTE_QUAD_WORD(p->r0, p->g0, p->b0, p->code, packet_word); }
+            { u32 packet_word = (w & 0xFFFF0000) | rec->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u0, p->v0, p->clut, packet_word); }
+            { u32 packet_word = (w << 16) | rec->uv[1] | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u1, p->v1, p->tpage, packet_word); }
+            { u32 packet_word = rec->uv[2];
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u2, p->v2, p->pad0, packet_word); }
@@ -4185,3 +4192,3 @@
-    rec = PS1_P(u8, head->quad);
-    for (n = head->nquad; n != 0; n--, rec += 0xC) {
-        u32 idx = *(u32 *)(rec + 8);
+    rec = PS1_P(Face, head->quad);
+    for (n = head->nquad; n != 0; n--, rec++) {
+        u32 idx = rec->indices;
@@ -4202 +4209,2 @@
-            *(u32 *)&p->x3 = sxy[vd];
+            { u32 packet_word = sxy[vd];
+              PS1_SET_HALF_PAIR_WORD(p->x3, p->y3, packet_word); }
@@ -4209,5 +4217,10 @@
-            *(u32 *)&p->r0 = rgbc;
-            *(u32 *)&p->u0 = (w & 0xFFFF0000) | *(u16 *)(rec + 0) | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
-            *(u32 *)&p->u1 = (w << 16) | *(u16 *)(rec + 2) | 0x200000;
-            *(u32 *)&p->u2 = *(u16 *)(rec + 4);
-            *(u32 *)&p->u3 = *(u16 *)(rec + 6);
+            { u32 packet_word = rgbc;
+              PS1_SET_BYTE_QUAD_WORD(p->r0, p->g0, p->b0, p->code, packet_word); }
+            { u32 packet_word = (w & 0xFFFF0000) | rec->uv[0] | *(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u0, p->v0, p->clut, packet_word); }
+            { u32 packet_word = (w << 16) | rec->uv[1] | 0x200000;
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u1, p->v1, p->tpage, packet_word); }
+            { u32 packet_word = rec->uv[2];
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u2, p->v2, p->pad0, packet_word); }
+            { u32 packet_word = rec->uv[3];
+              PS1_SET_BYTE_BYTE_HALF_WORD(p->u3, p->v3, p->pad1, packet_word); }
```

## Mesh_draw_colour_attributes

### owning-header-record

New full twenty-byte header record with both counts and both lists, word and vertex address; prior fnlmain6 changed only vertex pointer type. Target ab40 retains the input head in t6 independently from the attribute cursor in t4; current code assigns head t4 and cursor t3. All field widths/offsets are asserted; no new extern or header edit.

Individual link: 151 / 3201 / 996:996. Physical linked words different: 236.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4791 +4791,3 @@
-    u8 *head = PS1_P(u8, list);
+    typedef struct { u8 triangles, quads; u16 flags; u32 tri, quad, word, vertices; } MeshHeader;
+    PS1_LAYOUT(MeshHeader, 20);
+    MeshHeader *head = PS1_P(MeshHeader, list);
@@ -4802,2 +4804,2 @@
-    n = head[0];
-    rec = PS1_P(u8, *(u32 *)(head + 4));
+    n = head->triangles;
+    rec = PS1_P(u8, head->tri);
@@ -4805 +4807 @@
-    table = PS1_P(u8, *(u32 *)(head + 0x10));
+    table = PS1_P(u8, head->vertices);
@@ -4853,2 +4855,2 @@
-        n = head[1];
-        rec = PS1_P(u8, *(u32 *)(head + 8));
+        n = head->quads;
+        rec = PS1_P(u8, head->quad);
```

## Model_draw_entry_mode1

### base-register-gte-loads

New registered GTE load interface: use the base-register/memory-clobber gte_lwc2 rather than the exact-memory-operand gte_lwc2_m for the same six first-corner transfers and subsequent transfers. Native arms are identical; target keeps an independent scratch vertex address through projection, whereas current exact-memory operands fold it into offsets. Prior fnlmain6 changed face origins, not GTE operand ownership. No new inline assembly or shared header edit.

Individual link: 151 / 5587 / 2088:2072. Physical linked words different: 262.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2227,6 +2227,6 @@
-        gte_lwc2_m(0, wk->v[0], 0);
-        gte_lwc2_m(1, wk->v[0], 4);
-        gte_lwc2_m(2, wk->v[0], 8);
-        gte_lwc2_m(3, wk->v[0], 12);
-        gte_lwc2_m(4, wk->v[0], 16);
-        gte_lwc2_m(5, wk->v[0], 20);
+        gte_lwc2(0, wk->v[0], 0);
+        gte_lwc2(1, wk->v[0], 4);
+        gte_lwc2(2, wk->v[0], 8);
+        gte_lwc2(3, wk->v[0], 12);
+        gte_lwc2(4, wk->v[0], 16);
+        gte_lwc2(5, wk->v[0], 20);
```

## Moji_cmd_E9_number_entry

### u16-completion-latch

New narrow completion latch inferred from target halfword completion test and existing explicit (u16)ret check. Ret is assigned only zero/one, so its source domain is exact; target frame shrinks relative to C by sixteen bytes. Distinct from prior initial-flag load trial.

Individual link: 151 / 5163 / 1824:1828. Physical linked words different: 448.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7844 +7844 @@
-    s32 ret;
+    u16 ret;
```

### full-width-digit-loop-index

New full-width loop-index lifetime: every index is bounded by ten or signed b72<=127, and comparisons to signed b72 explicitly stay signed, including negative b72. This removes recurrent halfword truncations while preserving empty-loop behavior. Targets digit-loop schedule near 0x119B8 and frame spills.

Individual link: 215 / 10783 / 1760:1828. Physical linked words different: 421.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -7843 +7843 @@
-    u16 i;
+    u32 i;
@@ -7860 +7860 @@
-        for (i = 0; i < (s8)slot->b72; i++)
+        for (i = 0; (s32)i < (s8)slot->b72; i++)
@@ -7929 +7929 @@
-        for (i = 0; i < (s8)slot->b72; i++)
+        for (i = 0; (s32)i < (s8)slot->b72; i++)
@@ -7938 +7938 @@
-        for (i = 0; i < (s8)slot->b72 - 1; i++)
+        for (i = 0; (s32)i < (s8)slot->b72 - 1; i++)
@@ -7943 +7943 @@
-            for (i = 0; i < (s8)slot->b72 - 1; i++)
+            for (i = 0; (s32)i < (s8)slot->b72 - 1; i++)
@@ -7950 +7950 @@
-        for (i = 0; i < (s8)slot->b72 - 1; i++)
+        for (i = 0; (s32)i < (s8)slot->b72 - 1; i++)
@@ -7952 +7952 @@
-        for (i = 0; i < (s8)slot->b72; i++)
+        for (i = 0; (s32)i < (s8)slot->b72; i++)
```

## Model_draw_entry_mode2

### base-register-gte-loads

New registered GTE load interface: use the base-register/memory-clobber gte_lwc2 rather than the exact-memory-operand gte_lwc2_m for the same six first-corner transfers and subsequent transfers. Native arms are identical; target keeps an independent scratch vertex address through projection, whereas current exact-memory operands fold it into offsets. Prior fnlmain6 changed face origins, not GTE operand ownership. No new inline assembly or shared header edit.

Individual link: 166 / 5477 / 2440:2412. Physical linked words different: 584.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -2564,6 +2564,6 @@
-        gte_lwc2_m(0, &wk->v, 0);
-        gte_lwc2_m(1, &wk->v, 4);
-        gte_lwc2_m(2, &wk->v, 8);
-        gte_lwc2_m(3, &wk->v, 12);
-        gte_lwc2_m(4, &wk->v, 16);
-        gte_lwc2_m(5, &wk->v, 20);
+        gte_lwc2(0, &wk->v, 0);
+        gte_lwc2(1, &wk->v, 4);
+        gte_lwc2(2, &wk->v, 8);
+        gte_lwc2(3, &wk->v, 12);
+        gte_lwc2(4, &wk->v, 16);
+        gte_lwc2(5, &wk->v, 20);
```

## Backdrop_draw_layers

### two-real-position-blocks

New real sixteen-byte position block ownership for the two declared camera blocks, using X and Z independently. Target 0x2DDC assigns the camera base s5 and keeps the XZ products across SquareRoot0; current code chooses s6 and different product destinations. Prior pass only changed the square arithmetic. Raw CAM accesses elsewhere remain a promotion audit item; this is a private C form only.

Individual link: 171 / 4654 / 1316:1320. Physical linked words different: 307.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1226,0 +1227,4 @@
+    typedef struct { s32 x, y, z, pad; } PositionBlock;
+    PS1_LAYOUT(PositionBlock, 16);
+    const PositionBlock *camera = (const PositionBlock *)D_800A39F0;
+    const PositionBlock *previous = (const PositionBlock *)D_800A3A00;
@@ -1235,2 +1239,2 @@
-    dx = D_800A39F0[0] - D_800A3A00[0];
-    dz = D_800A39F0[2] - D_800A3A00[2];
+    dx = camera->x - previous->x;
+    dz = camera->z - previous->z;
```

## Model_draw_entry_mode0

### base-register-gte-loads

New registered GTE load interface: use the base-register/memory-clobber gte_lwc2 rather than the exact-memory-operand gte_lwc2_m for the same six first-corner transfers and subsequent transfers. Native arms are identical; target keeps an independent scratch vertex address through projection, whereas current exact-memory operands fold it into offsets. Prior fnlmain6 changed face origins, not GTE operand ownership. No new inline assembly or shared header edit.

Individual link: 177 / 5318 / 2004:1988. Physical linked words different: 255.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1704,6 +1704,6 @@
-        gte_lwc2_m(0, wk->v[0], 0);
-        gte_lwc2_m(1, wk->v[0], 4);
-        gte_lwc2_m(2, wk->v[0], 8);
-        gte_lwc2_m(3, wk->v[0], 12);
-        gte_lwc2_m(4, wk->v[0], 16);
-        gte_lwc2_m(5, wk->v[0], 20);
+        gte_lwc2(0, wk->v[0], 0);
+        gte_lwc2(1, wk->v[0], 4);
+        gte_lwc2(2, wk->v[0], 8);
+        gte_lwc2(3, wk->v[0], 12);
+        gte_lwc2(4, wk->v[0], 16);
+        gte_lwc2(5, wk->v[0], 20);
```

## Model_draw_entry_mode3

### base-register-gte-loads

New registered GTE load interface: use the base-register/memory-clobber gte_lwc2 rather than the exact-memory-operand gte_lwc2_m for the same six first-corner transfers and subsequent transfers. Native arms are identical; target keeps an independent scratch vertex address through projection, whereas current exact-memory operands fold it into offsets. Prior fnlmain6 changed face origins, not GTE operand ownership. No new inline assembly or shared header edit.

Individual link: 195 / 7184 / 2012:1988. Physical linked words different: 452.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3120,6 +3120,6 @@
-        gte_lwc2_m(0, work->v[0], 0);
-        gte_lwc2_m(1, work->v[0], 4);
-        gte_lwc2_m(2, work->v[0], 8);
-        gte_lwc2_m(3, work->v[0], 12);
-        gte_lwc2_m(4, work->v[0], 16);
-        gte_lwc2_m(5, work->v[0], 20);
+        gte_lwc2(0, work->v[0], 0);
+        gte_lwc2(1, work->v[0], 4);
+        gte_lwc2(2, work->v[0], 8);
+        gte_lwc2(3, work->v[0], 12);
+        gte_lwc2(4, work->v[0], 16);
+        gte_lwc2(5, work->v[0], 20);
```

## Stage_trigger_test

### volatile-hit-record-reloads

New whole hit-record reload control, qualified only in this private caller; the opaque producer still receives its original Stg_hit pointer. Target 0x878C and 0x8858 reloads saved signed halfwords from stack while current C keeps some positions as scalar values. Prior fnlmain6 changed only gate-byte ownership. This is admitted volatile scheduling if matching, with all actual field extents unchanged; raw body accesses would still need audit.

REJECTED diagnostic: producer receives an unqualified pointer to a volatile-defined local. The corrected normal object plus volatile read view is measured separately.

Individual link: 270 / 8720 / 2340:2256. Physical linked words different: 550.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -3392 +3392 @@
-    Stg_hit h;
+    volatile Stg_hit h;
@@ -3399 +3399 @@
-    if (Map_trigger_lookup(rec, *(u32 *)(rec + 0x78), &h) == 0) {
+    if (Map_trigger_lookup(rec, *(u32 *)(rec + 0x78), (Stg_hit *)&h) == 0) {
```

### volatile-view-of-real-hit

Corrected volatile reload control: h itself retains its normal declared type for Map_trigger_lookup to populate, and a volatile-qualified view is used for subsequent field reads. This avoids the prior diagnostic dropping qualification on a volatile-defined output object. Targets target saved-halfword reloads near 0x878C/0x8858 with unchanged real layout.

Individual link: 328 / 9561 / 2352:2256. Physical linked words different: 575.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -3392,0 +3393 @@
+    volatile Stg_hit *observed = &h;
@@ -3409,2 +3410,2 @@
-    type = h.type;
-    par = h.param;
+    type = observed->type;
+    par = observed->param;
@@ -3417 +3418 @@
-            if (h.pos[0] == ent->pos[0] && h.pos[1] == ent->pos[1] && h.pos[2] == ent->pos[2]) {
+            if (observed->pos[0] == ent->pos[0] && observed->pos[1] == ent->pos[1] && observed->pos[2] == ent->pos[2]) {
@@ -3430,2 +3431,2 @@
-            if (h.pos[0] == ent->pos[0] && h.pos[1] == ent->pos[1] && h.pos[2] == ent->pos[2] &&
-                (((h.pos[3] - ent->pos[3]) + 0x200) & 0xFFF) < 0x401) {
+            if (observed->pos[0] == ent->pos[0] && observed->pos[1] == ent->pos[1] && observed->pos[2] == ent->pos[2] &&
+                (((observed->pos[3] - ent->pos[3]) + 0x200) & 0xFFF) < 0x401) {
@@ -3456,2 +3457,2 @@
-        hit_x = h.pos[0];
-        hit_z = h.pos[2];
+        hit_x = observed->pos[0];
+        hit_z = observed->pos[2];
@@ -3461 +3462 @@
-            if (hit_x != ent->pos[0] || h.pos[1] != ent->pos[1] || hit_z != ent->pos[2]) {
+            if (hit_x != ent->pos[0] || observed->pos[1] != ent->pos[1] || hit_z != ent->pos[2]) {
@@ -3464 +3465 @@
-            if ((((h.pos[3] - ent->pos[3]) + 0x200) & 0x400) != 0) {
+            if ((((observed->pos[3] - ent->pos[3]) + 0x200) & 0x400) != 0) {
@@ -3467 +3468 @@
-            q = (((h.pos[3] + 0x200) / 1024)) & 3;
+            q = (((observed->pos[3] + 0x200) / 1024)) & 3;
@@ -3496 +3497 @@
-            if (h.pos[0] == ent->pos[0] && h.pos[1] == ent->pos[1] && h.pos[2] == ent->pos[2]) {
+            if (observed->pos[0] == ent->pos[0] && observed->pos[1] == ent->pos[1] && observed->pos[2] == ent->pos[2]) {
@@ -3613 +3614 @@
-        *(Stg_quad *)Stage_request[0].pos = *(Stg_quad *)h.pos;
+        *(Stg_quad *)Stage_request[0].pos = *(Stg_quad *)observed->pos;
```

## Model_draw_billboard

### three-projection-vectors-residue

New honest three-SVECTOR projection array with each unused GTE VZ upper half declared as registered residue. Target keeps a vector base separate from incoming record and current C uses a twelve-halfword array; named XYZ ownership may change the input/scratch allocation at 0x9874 and scaled vertex lifetime near 0x9A28. Native pad zeroing is explicit; no wider field is read through a narrow cast.

Individual link: 210 / 15080 / 1416:1344. Physical linked words different: 350.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4318,0 +4319 @@
+#include "ps1ops.h"
@@ -4323 +4324 @@
-    s16 vh[12];
+    SVECTOR projected[3];
@@ -4374,5 +4375,8 @@
-        vh[0] = (u32)(s32)*(s16 *)(rec + 8) << shift;
-        vh[1] = (u32)(s32)*(s16 *)(rec + 0xA) << shift;
-        vh[2] = (u32)(s32)*(s16 *)(rec + 0xC) << shift;
-        gte_lwc2(0, vh, 0);
-        gte_lwc2(1, vh, 4);
+        projected[0].vx = (u32)(s32)*(s16 *)(rec + 8) << shift;
+        projected[0].vy = (u32)(s32)*(s16 *)(rec + 0xA) << shift;
+        projected[0].vz = (u32)(s32)*(s16 *)(rec + 0xC) << shift;
+        PS1_RESIDUE(projected[0].pad);
+    PS1_RESIDUE(projected[1].pad);
+    PS1_RESIDUE(projected[2].pad);
+    gte_lwc2(0, projected, 0);
+        gte_lwc2(1, projected, 4);
@@ -4406,4 +4410,4 @@
-        vh[0] = mac[0] - cs + sn;
-        vh[1] = mac[1] - cs - sn;
-        vh[4] = mac[0] + cs + sn;
-        vh[5] = mac[1] - cs + sn;
+        projected[0].vx = mac[0] - cs + sn;
+        projected[0].vy = mac[1] - cs - sn;
+        projected[1].vx = mac[0] + cs + sn;
+        projected[1].vy = mac[1] - cs + sn;
@@ -4411,16 +4415,19 @@
-        vh[0] = mac[0] - size;
-        vh[1] = mac[1] - size;
-        vh[4] = mac[0] + size;
-        vh[5] = mac[1] - size;
-    }
-    vh[8] = mac[0];
-    vh[2] = depth;
-    vh[6] = depth;
-    vh[10] = depth;
-    vh[9] = mac[1];
-    gte_lwc2(0, vh, 0);
-    gte_lwc2(1, vh, 4);
-    gte_lwc2(2, vh, 8);
-    gte_lwc2(3, vh, 12);
-    gte_lwc2(4, vh, 16);
-    gte_lwc2(5, vh, 20);
+        projected[0].vx = mac[0] - size;
+        projected[0].vy = mac[1] - size;
+        projected[1].vx = mac[0] + size;
+        projected[1].vy = mac[1] - size;
+    }
+    projected[2].vx = mac[0];
+    projected[0].vz = depth;
+    projected[1].vz = depth;
+    projected[2].vz = depth;
+    projected[2].vy = mac[1];
+    PS1_RESIDUE(projected[0].pad);
+    PS1_RESIDUE(projected[1].pad);
+    PS1_RESIDUE(projected[2].pad);
+    gte_lwc2(0, projected, 0);
+    gte_lwc2(1, projected, 4);
+    gte_lwc2(2, projected, 8);
+    gte_lwc2(3, projected, 12);
+    gte_lwc2(4, projected, 16);
+    gte_lwc2(5, projected, 20);
```

### projection-vectors-variable-shifts

Combine new projection storage with registered PS1_SRLV/PS1_SLLV for data-driven shifts. Keeps R3000 low-five-bit behavior on PC without changing PS1 tokens beyond the existing macro interface. Prior fnlmain6 studied scale placement, not these three vector records.

Not measured: source/context/link failed. /usr/bin/mipsel-linux-gnu-ld.bfd: warning: <scratch>/Model_draw_billboard--projection-vectors-variable-shifts/main.elf has a LOAD segment with RWX permissions /usr/bin/mipsel-linux-gnu-ld.bfd: <scratch>/Model_draw_billboard--projection-vectors-variable-shifts/candidate.o: in function `LM1036': <scratch>/Model_draw_billboard--projection-vectors-variable-shifts/candidate.c:(.text+0x9a3c): undefined reference to `PS1_SRLV'

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4318,0 +4319 @@
+#include "ps1ops.h"
@@ -4323 +4324 @@
-    s16 vh[12];
+    SVECTOR projected[3];
@@ -4367 +4368 @@
-        if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < (0xC0 >> shift)) {
+        if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < (PS1_SRLV(0xC0u, shift))) {
@@ -4374,5 +4375,8 @@
-        vh[0] = (u32)(s32)*(s16 *)(rec + 8) << shift;
-        vh[1] = (u32)(s32)*(s16 *)(rec + 0xA) << shift;
-        vh[2] = (u32)(s32)*(s16 *)(rec + 0xC) << shift;
-        gte_lwc2(0, vh, 0);
-        gte_lwc2(1, vh, 4);
+        projected[0].vx = (u32)(s32)*(s16 *)(rec + 8) << shift;
+        projected[0].vy = (u32)(s32)*(s16 *)(rec + 0xA) << shift;
+        projected[0].vz = (u32)(s32)*(s16 *)(rec + 0xC) << shift;
+        PS1_RESIDUE(projected[0].pad);
+    PS1_RESIDUE(projected[1].pad);
+    PS1_RESIDUE(projected[2].pad);
+    gte_lwc2(0, projected, 0);
+        gte_lwc2(1, projected, 4);
@@ -4387 +4391 @@
-        size = (u32)*(u16 *)(rec + 0x10) << *(u8 *)SPAD(0x74); /* PS1-layout */
+        size = PS1_SLLV((u32)*(u16 *)(rec + 0x10), *(u8 *)SPAD(0x74)); /* PS1-layout */
@@ -4406,4 +4410,4 @@
-        vh[0] = mac[0] - cs + sn;
-        vh[1] = mac[1] - cs - sn;
-        vh[4] = mac[0] + cs + sn;
-        vh[5] = mac[1] - cs + sn;
+        projected[0].vx = mac[0] - cs + sn;
+        projected[0].vy = mac[1] - cs - sn;
+        projected[1].vx = mac[0] + cs + sn;
+        projected[1].vy = mac[1] - cs + sn;
@@ -4411,16 +4415,19 @@
-        vh[0] = mac[0] - size;
-        vh[1] = mac[1] - size;
-        vh[4] = mac[0] + size;
-        vh[5] = mac[1] - size;
-    }
-    vh[8] = mac[0];
-    vh[2] = depth;
-    vh[6] = depth;
-    vh[10] = depth;
-    vh[9] = mac[1];
-    gte_lwc2(0, vh, 0);
-    gte_lwc2(1, vh, 4);
-    gte_lwc2(2, vh, 8);
-    gte_lwc2(3, vh, 12);
-    gte_lwc2(4, vh, 16);
-    gte_lwc2(5, vh, 20);
+        projected[0].vx = mac[0] - size;
+        projected[0].vy = mac[1] - size;
+        projected[1].vx = mac[0] + size;
+        projected[1].vy = mac[1] - size;
+    }
+    projected[2].vx = mac[0];
+    projected[0].vz = depth;
+    projected[1].vz = depth;
+    projected[2].vz = depth;
+    projected[2].vy = mac[1];
+    PS1_RESIDUE(projected[0].pad);
+    PS1_RESIDUE(projected[1].pad);
+    PS1_RESIDUE(projected[2].pad);
+    gte_lwc2(0, projected, 0);
+    gte_lwc2(1, projected, 4);
+    gte_lwc2(2, projected, 8);
+    gte_lwc2(3, projected, 12);
+    gte_lwc2(4, projected, 16);
+    gte_lwc2(5, projected, 20);
```

### projection-vectors-variable-shifts-context

Context correction for the new billboard projection storage: use existing PS1_SRAV with unsigned 0xC0 for logical right shift and PS1_SLLV for the size shift. Previous spelling PS1_SRLV did not exist and failed the private link; only this corrected form is a measured retry.

Individual link: 209 / 15610 / 1416:1344. Physical linked words different: 350.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4318,0 +4319 @@
+#include "ps1ops.h"
@@ -4323 +4324 @@
-    s16 vh[12];
+    SVECTOR projected[3];
@@ -4367 +4368 @@
-        if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < (0xC0 >> shift)) {
+        if ((s32)(*(u16 *)SPAD(6) << 2) < mac[2] || mac[2] < (PS1_SRAV(0xC0u, shift))) {
@@ -4374,5 +4375,8 @@
-        vh[0] = (u32)(s32)*(s16 *)(rec + 8) << shift;
-        vh[1] = (u32)(s32)*(s16 *)(rec + 0xA) << shift;
-        vh[2] = (u32)(s32)*(s16 *)(rec + 0xC) << shift;
-        gte_lwc2(0, vh, 0);
-        gte_lwc2(1, vh, 4);
+        projected[0].vx = (u32)(s32)*(s16 *)(rec + 8) << shift;
+        projected[0].vy = (u32)(s32)*(s16 *)(rec + 0xA) << shift;
+        projected[0].vz = (u32)(s32)*(s16 *)(rec + 0xC) << shift;
+        PS1_RESIDUE(projected[0].pad);
+    PS1_RESIDUE(projected[1].pad);
+    PS1_RESIDUE(projected[2].pad);
+    gte_lwc2(0, projected, 0);
+        gte_lwc2(1, projected, 4);
@@ -4387 +4391 @@
-        size = (u32)*(u16 *)(rec + 0x10) << *(u8 *)SPAD(0x74); /* PS1-layout */
+        size = PS1_SLLV((u32)*(u16 *)(rec + 0x10), *(u8 *)SPAD(0x74)); /* PS1-layout */
@@ -4406,4 +4410,4 @@
-        vh[0] = mac[0] - cs + sn;
-        vh[1] = mac[1] - cs - sn;
-        vh[4] = mac[0] + cs + sn;
-        vh[5] = mac[1] - cs + sn;
+        projected[0].vx = mac[0] - cs + sn;
+        projected[0].vy = mac[1] - cs - sn;
+        projected[1].vx = mac[0] + cs + sn;
+        projected[1].vy = mac[1] - cs + sn;
@@ -4411,16 +4415,19 @@
-        vh[0] = mac[0] - size;
-        vh[1] = mac[1] - size;
-        vh[4] = mac[0] + size;
-        vh[5] = mac[1] - size;
-    }
-    vh[8] = mac[0];
-    vh[2] = depth;
-    vh[6] = depth;
-    vh[10] = depth;
-    vh[9] = mac[1];
-    gte_lwc2(0, vh, 0);
-    gte_lwc2(1, vh, 4);
-    gte_lwc2(2, vh, 8);
-    gte_lwc2(3, vh, 12);
-    gte_lwc2(4, vh, 16);
-    gte_lwc2(5, vh, 20);
+        projected[0].vx = mac[0] - size;
+        projected[0].vy = mac[1] - size;
+        projected[1].vx = mac[0] + size;
+        projected[1].vy = mac[1] - size;
+    }
+    projected[2].vx = mac[0];
+    projected[0].vz = depth;
+    projected[1].vz = depth;
+    projected[2].vz = depth;
+    projected[2].vy = mac[1];
+    PS1_RESIDUE(projected[0].pad);
+    PS1_RESIDUE(projected[1].pad);
+    PS1_RESIDUE(projected[2].pad);
+    gte_lwc2(0, projected, 0);
+    gte_lwc2(1, projected, 4);
+    gte_lwc2(2, projected, 8);
+    gte_lwc2(3, projected, 12);
+    gte_lwc2(4, projected, 16);
+    gte_lwc2(5, projected, 20);
```

## Mesh_draw_sequential_colours

### owning-header-record

New full twenty-byte header record with both counts and both lists, word and vertex address; prior fnlmain6 changed only vertex pointer type. Target bd2c-bd34 saves quad length in s5 before scratch and input setup, whereas current head byte accesses remain tied to the face walk. All field widths/offsets are asserted; no new extern or header edit.

Individual link: 279 / 7960 / 1656:1744. Physical linked words different: 429.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -5172 +5172,3 @@
-    u8 *head = PS1_P(u8, list);
+    typedef struct { u8 triangles, quads; u16 flags; u32 tri, quad, word, vertices; } MeshHeader;
+    PS1_LAYOUT(MeshHeader, 20);
+    MeshHeader *head = PS1_P(MeshHeader, list);
@@ -5174,2 +5176,2 @@
-    u8 *vtab = PS1_P(u8, *(u32 *)(head + 0x10)); /* PS1-layout: 8-byte vertex records, indexed by byte in the loops below */
-    u32 w = *(u32 *)(head + 0xC); /* PS1-layout: the list header: counts at +0 (triangles) and +1 (quads), record pointers at +4 (triangles) and +8 (quads), the head word at +0xC, the vertex pointer at +0x10 */
+    u8 *vtab = PS1_P(u8, head->vertices); /* PS1-layout: 8-byte vertex records, indexed by byte in the loops below */
+    u32 w = head->word; /* PS1-layout: the list header: counts at +0 (triangles) and +1 (quads), record pointers at +4 (triangles) and +8 (quads), the head word at +0xC, the vertex pointer at +0x10 */
@@ -5179,2 +5181,2 @@
-    u32 n = head[0]; /* PS1-layout: the list header's triangle count (+0) */
-    u16 *rec = PS1_P(u16, *(u32 *)(head + 4)); /* PS1-layout: the list header's triangle record pointer (+4) */
+    u32 n = head->triangles; /* PS1-layout: the list header's triangle count (+0) */
+    u16 *rec = PS1_P(u16, head->tri); /* PS1-layout: the list header's triangle record pointer (+4) */
@@ -5229,2 +5231,2 @@
-    n = head[1]; /* PS1-layout: the list header's quad count (+1) */
-    rec = PS1_P(u16, *(u32 *)(head + 8)); /* PS1-layout: the list header's quad record pointer (+8) */
+    n = head->quads; /* PS1-layout: the list header's quad count (+1) */
+    rec = PS1_P(u16, head->quad); /* PS1-layout: the list header's quad record pointer (+8) */
```

## Tile_split_quad

### corner-loads-before-colour-clear

New carry-temp snapshot of twelve real corner coordinates before the independent scratch colour clear. Target 0x2708-0x2750 preloads ten of those halfwords before store 0x2768, while C interleaves them with mid stores. Prior fnlmain6 only changed index-loop counting. The source corner and colour-clear ranges are disjoint; no padding halfword is read.

Individual link: 294 / 20852 / 1548:1344. Physical linked words different: 387.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -1022,0 +1023,13 @@
+    s16 c0x = corner[0].vx;
+    s16 c0y = corner[0].vy;
+    s16 c0z = corner[0].vz;
+    s16 c1x = corner[1].vx;
+    s16 c1y = corner[1].vy;
+    s16 c1z = corner[1].vz;
+    s16 c2x = corner[2].vx;
+    s16 c2y = corner[2].vy;
+    s16 c2z = corner[2].vz;
+    s16 c3x = corner[3].vx;
+    s16 c3y = corner[3].vy;
+    s16 c3z = corner[3].vz;
+
@@ -1024,9 +1037,9 @@
-    mid[0].vx = (corner[0].vx + corner[1].vx) >> 1; /* M01 */
-    mid[0].vy = (corner[0].vy + corner[1].vy) >> 1;
-    mid[0].vz = (corner[0].vz + corner[1].vz) >> 1;
-    mid[1].vx = (corner[0].vx + corner[2].vx) >> 1; /* M02 */
-    mid[1].vy = (corner[0].vy + corner[2].vy) >> 1;
-    mid[1].vz = (corner[0].vz + corner[2].vz) >> 1;
-    mid[2].vx = (corner[3].vx + corner[1].vx) >> 1; /* M13 */
-    mid[2].vy = (corner[3].vy + corner[1].vy) >> 1;
-    mid[2].vz = (corner[3].vz + corner[1].vz) >> 1;
+    mid[0].vx = (c0x + c1x) >> 1; /* M01 */
+    mid[0].vy = (c0y + c1y) >> 1;
+    mid[0].vz = (c0z + c1z) >> 1;
+    mid[1].vx = (c0x + c2x) >> 1; /* M02 */
+    mid[1].vy = (c0y + c2y) >> 1;
+    mid[1].vz = (c0z + c2z) >> 1;
+    mid[2].vx = (c3x + c1x) >> 1; /* M13 */
+    mid[2].vy = (c3y + c1y) >> 1;
+    mid[2].vz = (c3z + c1z) >> 1;
@@ -1045,3 +1058,3 @@
-    mid[1].vx = (corner[3].vx + corner[2].vx) >> 1;
-    mid[1].vy = (corner[3].vy + corner[2].vy) >> 1;
-    mid[1].vz = (corner[3].vz + corner[2].vz) >> 1;
+    mid[1].vx = (c3x + c2x) >> 1;
+    mid[1].vy = (c3y + c2y) >> 1;
+    mid[1].vz = (c3z + c2z) >> 1;
```

## Map_part_slope_height

### low-byte-type-owner

New exact low-byte type owner for both dispatch and ramp store index. Target 0x1A88-0x1A8C copies the masked type into t9; current C retains full incoming part_type in t8 merely for its bit-4 store selection. All high argument bits are unused by both operations, so one u8 owner is exact. Prior fnlmain6 changed the destination expression, not the input owner width.

Individual link: 320 / 6165 / 3132:3116. Physical linked words different: 750.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -984 +984 @@
-    s32 type = part_type & 0xFF;
+    u8 type = part_type;
@@ -1014 +1014 @@
-        box[4 + ((part_type >> 4) & 1)] = height;
+        box[4 + ((type >> 4) & 1)] = height;
```

### post-switch-ramp-type-bands

New placement of the real two ramp-store bands outside the switch, as target common tail 0x264C-0x266C: low-byte types 8..B write box[4], 10..13 write box[5], all others preserve their earlier case result. Prior fnlmain6 changed only the destination expression at the in-switch store_ramp label. This keeps masked type live into the actual shared tail, targeting missing t9 owner and the common range-test structure together.

Historical control only: historical 343/2170 source-comment control. Excluded from new hand-form counts; the initial lever description above was superseded by this audit.

Individual link: 343 / 2170 / 3112:3116. Physical linked words different: 765.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -1001 +1001 @@
-        goto store_ramp;
+        break;
@@ -1005 +1005 @@
-        goto store_ramp;
+        break;
@@ -1009 +1009 @@
-        goto store_ramp;
+        break;
@@ -1013,2 +1012,0 @@
-    store_ramp:
-        box[4 + ((part_type >> 4) & 1)] = height;
@@ -1133,0 +1132,6 @@
+    }
+    if ((u32)(type - 8) < 4) {
+        box[4] = height;
+    }
+    if ((u32)(type - 0x10) < 4) {
+        box[5] = height;
```

### post-switch-byte-type-owner

Same newly recovered post-switch band stores with exact u8 owner. All dispatch and post-switch uses read the masked low byte; this isolates whether target t9 ownership follows type width or the common-tail lifetime. Full incoming high bits cannot alter either band.

Historical control only: historical u8 owner control described in the source comment. Excluded from new hand-form counts; the initial lever description above was superseded by this audit.

Individual link: 354 / 3495 / 3116:3116. Physical linked words different: 758.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -984 +984 @@
-    s32 type = part_type & 0xFF;
+    u8 type = part_type;
@@ -1001 +1001 @@
-        goto store_ramp;
+        break;
@@ -1005 +1005 @@
-        goto store_ramp;
+        break;
@@ -1009 +1009 @@
-        goto store_ramp;
+        break;
@@ -1013,2 +1012,0 @@
-    store_ramp:
-        box[4 + ((part_type >> 4) & 1)] = height;
@@ -1133,0 +1132,6 @@
+    }
+    if ((u32)(type - 8) < 4) {
+        box[4] = height;
+    }
+    if ((u32)(type - 0x10) < 4) {
+        box[5] = height;
```

### post-switch-u16-type-owner

NEW width on the restored historical common-tail control: u16 owner of an explicitly masked byte, provably 0..255. Source comment already records u8/u32/s32 owners, so those restored forms are controls, not new work. Target 0x1A8C keeps the low-byte owner and 0x1A94 uses its separate u16 switch value; this tests the one unrecorded register-only narrow width under P-Q1.

Individual link: 354 / 3550 / 3116:3116. Physical linked words different: 758.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -984 +984 @@
-    s32 type = part_type & 0xFF;
+    u16 type = part_type & 0xFF;
@@ -1001 +1001 @@
-        goto store_ramp;
+        break;
@@ -1005 +1005 @@
-        goto store_ramp;
+        break;
@@ -1009 +1009 @@
-        goto store_ramp;
+        break;
@@ -1013,2 +1012,0 @@
-    store_ramp:
-        box[4 + ((part_type >> 4) & 1)] = height;
@@ -1133,0 +1132,6 @@
+    }
+    if ((u32)(type - 8) < 4) {
+        box[4] = height;
+    }
+    if ((u32)(type - 0x10) < 4) {
+        box[5] = height;
```

### post-switch-wide-owner-halfword-dispatch

New distinct owners for the actual target roles: retain masked s32 type for the shared range tail, assign that bounded byte to the existing u16 parameter for switch dispatch. Target copies its low byte into t9 before normalizing the u16 index in a1. The original high bits are unused after masking, and signature/call ABI stay unchanged.

Individual link: 343 / 2170 / 3112:3116. Physical linked words different: 765.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -997 +997,2 @@
-    switch (type) {
+    part_type = type;
+    switch (part_type) {
@@ -1001 +1002 @@
-        goto store_ramp;
+        break;
@@ -1005 +1006 @@
-        goto store_ramp;
+        break;
@@ -1009 +1010 @@
-        goto store_ramp;
+        break;
@@ -1013,2 +1013,0 @@
-    store_ramp:
-        box[4 + ((part_type >> 4) & 1)] = height;
@@ -1133,0 +1133,6 @@
+    }
+    if ((u32)(type - 8) < 4) {
+        box[4] = height;
+    }
+    if ((u32)(type - 0x10) < 4) {
+        box[5] = height;
```

### post-switch-separate-u16-dispatch

New block-local u16 dispatch copy, retaining the full-width masked type for common band stores. This separates the callee parameter from the target index owner and tests the t9/a1 split without overwriting the parameter, unlike the preceding form. Both copies fit exactly and are register-only candidates pending assembly inspection.

Individual link: 343 / 2170 / 3112:3116. Physical linked words different: 765.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -997 +997,2 @@
-    switch (type) {
+    { u16 dispatch_type = type;
+    switch (dispatch_type) {
@@ -1001 +1002 @@
-        goto store_ramp;
+        break;
@@ -1005 +1006 @@
-        goto store_ramp;
+        break;
@@ -1009 +1010 @@
-        goto store_ramp;
+        break;
@@ -1013,2 +1013,0 @@
-    store_ramp:
-        box[4 + ((part_type >> 4) & 1)] = height;
@@ -1133,0 +1133,7 @@
+    }
+    }
+    if ((u32)(type - 8) < 4) {
+        box[4] = height;
+    }
+    if ((u32)(type - 0x10) < 4) {
+        box[5] = height;
```

## Mesh_draw_indexed_colours

### owning-header-record

New full twenty-byte header record with both counts and both lists, word and vertex address; prior fnlmain6 changed only vertex pointer type. Target b2b4-b2c4 owns the quad length and mask before scratch initialization; separate typed head field alias information may end its initial loads earlier. All field widths/offsets are asserted; no new extern or header edit.

Individual link: 297 / 7563 / 1728:1796. Physical linked words different: 443.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -4989 +4989,3 @@
-    u8 *head = PS1_P(u8, list);
+    typedef struct { u8 triangles, quads; u16 flags; u32 tri, quad, word, vertices; } MeshHeader;
+    PS1_LAYOUT(MeshHeader, 20);
+    MeshHeader *head = PS1_P(MeshHeader, list);
@@ -4991,2 +4993,2 @@
-    u8 *vtab = PS1_P(u8, *(u32 *)(head + 0x10)); /* PS1-layout: 8-byte vertex records (SVECTOR), indexed by byte in the loops below */
-    u32 w = *(u32 *)(head + 0xC) & ~0x60u;
+    u8 *vtab = PS1_P(u8, head->vertices); /* PS1-layout: 8-byte vertex records (SVECTOR), indexed by byte in the loops below */
+    u32 w = head->word & ~0x60u;
@@ -4996,2 +4998,2 @@
-    u32 n = head[0];
-    u16 *rec = PS1_P(u16, *(u32 *)(head + 4));
+    u32 n = head->triangles;
+    u16 *rec = PS1_P(u16, head->tri);
@@ -5048,2 +5050,2 @@
-    n = head[1];
-    rec = PS1_P(u16, *(u32 *)(head + 8));
+    n = head->quads;
+    rec = PS1_P(u16, head->quad);
```

## Tile_draw

### explicit-depth-spill-body

New per-function explicit face loop with direct SWC2 depth spills and no shared-helper edit. Earlier passes changed the shared helper or corner walk; isolate the triangle/quad GTE depth stores at 0x1B34/0x23DC in the actual FUNCTIONAL body. Constant sub selects only this wrapper behavior.

Individual link: 425 / 36954 / 1360:1740. Physical linked words different: 432.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -923 +923,180 @@
-    Tile_faces(src, pos, flags, 0);
+    const s32 sub = 0;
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
+    u32 (*projected)[4] = sub ? MEMMAP_PTR(SCRATCHPAD(0x150)) : NULL;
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
+            p = PS1_P(TilePacket, (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))));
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
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))) = (face_flags & 0x3FFFFFF) | 0x24000000;
+                gte_swc2(17, zs, 0);
+                gte_swc2(18, zs, 4);
+                gte_swc2(19, zs, 8);
+                zs[3] = zs[2];
+            } else {
+                len = 9;
+                gte_lwc2(0, V, 24);
+                gte_lwc2(1, V, 28);
+                gte_ld_wait();
+                gte_rtps();
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))) = (face_flags & 0x3FFFFFF) | 0x2C000000;
+                gte_swc2(14, p, 0x20);
+                if (sub) {
+                    gte_swc2(14, projected, 12);
+                }
+                gte_swc2(16, zs, 0);
+                gte_swc2(17, zs, 4);
+                gte_swc2(18, zs, 8);
+                gte_swc2(19, zs, 12);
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
```

## Tile_draw_subdivided

### explicit-depth-spill-body

New per-function explicit face loop with direct SWC2 depth spills and no shared-helper edit. Earlier passes changed the shared helper or corner walk; isolate the triangle/quad GTE depth stores at 0x1B34/0x23DC in the actual FUNCTIONAL body. Constant sub selects only this wrapper behavior.

Individual link: 431 / 41777 / 1476:1848. Physical linked words different: 458.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -993 +993,180 @@
-    Tile_faces(src, pos, flags, 1);
+    const s32 sub = 1;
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
+    u32 (*projected)[4] = sub ? MEMMAP_PTR(SCRATCHPAD(0x150)) : NULL;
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
+            p = PS1_P(TilePacket, (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70))));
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
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))) = (face_flags & 0x3FFFFFF) | 0x24000000;
+                gte_swc2(17, zs, 0);
+                gte_swc2(18, zs, 4);
+                gte_swc2(19, zs, 8);
+                zs[3] = zs[2];
+            } else {
+                len = 9;
+                gte_lwc2(0, V, 24);
+                gte_lwc2(1, V, 28);
+                gte_ld_wait();
+                gte_rtps();
+                (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x144))) = (face_flags & 0x3FFFFFF) | 0x2C000000;
+                gte_swc2(14, p, 0x20);
+                if (sub) {
+                    gte_swc2(14, projected, 12);
+                }
+                gte_swc2(16, zs, 0);
+                gte_swc2(17, zs, 4);
+                gte_swc2(18, zs, 8);
+                gte_swc2(19, zs, 12);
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
```

## Map_part_collide

### low-byte-to-halfword-type

New low-byte then halfword type lifetime matching entry 0x37F8-0x3800, where target masks to a byte, preserves t9 and narrows to halfword for dispatch. Current u32 t only emits one mask and selects a different helper-expanded live range. The masked type is always 0..255; this is a defined narrow-latch control, unlike prior fnlmain6 prefilter-before-bounds trial.

Individual link: 1718 / 97068 / 9084:9532. Physical linked words different: 2301.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2070 +2070 @@
-    u32 t = type & 0xFF;
+    u16 t = (u8)type;
```

### explicit-slope-dispatch-blocks

New explicit expansion of the 27 outer slope/diagonal tail calls within this FUNCTIONAL body. Copy each real argument once into a uniquely named same-type parameter local before its block; retain leaf helper calls as the control. Target frame is 0xC8, current 0x40, and baseline still calls Bdc8_near/step/finish at target inlined regions. Prior passes only changed entry filtering/type locals; shared helper definitions remain untouched.

Individual link: 2492 / 172461 / 12836:9532. Physical linked words different: 3123.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2170 +2170,30 @@
-        return Bdc8_dwall(t, SPAD16S(0x126) + (d8 < 0 ? -d8 : d8), (dc < 0 ? -dc : dc) - SPAD16S(0x128), x0, x1, z0, z1, 1, 0, 8, 0);
+        {
+        u32 fnl1_t = (t);
+        s32 fnl1_a = (SPAD16S(0x126) + (d8 < 0 ? -d8 : d8));
+        s32 fnl1_b = ((dc < 0 ? -dc : dc) - SPAD16S(0x128));
+        s32 fnl1_x0 = (x0);
+        s32 fnl1_x1 = (x1);
+        s32 fnl1_z0 = (z0);
+        s32 fnl1_z1 = (z1);
+        s32 fnl1_m1 = (1);
+        s32 fnl1_w1 = (0);
+        s32 fnl1_m2 = (8);
+        s32 fnl1_w2 = (0);
+
+    s32 p1 = fnl1_a * (fnl1_x1 - fnl1_x0);
+    s32 p2 = fnl1_b * (fnl1_z1 - fnl1_z0);
+
+    if (p2 < p1) {
+        if ((SPAD8(0xFF) & fnl1_m1) != 0) {
+            Bdc8_after_wall(Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl1_w1));
+            return 1;
+        }
+    } else if (p1 < p2) {
+        if ((SPAD8(0xFF) & fnl1_m2) != 0) {
+            Bdc8_after_wall(Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl1_w2));
+            return 1;
+        }
+    }
+    return Bdc8_ff14(fnl1_t);
+
+    }
@@ -2180 +2209,30 @@
-        return Bdc8_dwall(t, (d8 < 0 ? -d8 : d8) - SPAD16S(0x124), (dc < 0 ? -dc : dc) - SPAD16S(0x128), x0, x1, z0, z1, 2, 0, 8, 1);
+        {
+        u32 fnl2_t = (t);
+        s32 fnl2_a = ((d8 < 0 ? -d8 : d8) - SPAD16S(0x124));
+        s32 fnl2_b = ((dc < 0 ? -dc : dc) - SPAD16S(0x128));
+        s32 fnl2_x0 = (x0);
+        s32 fnl2_x1 = (x1);
+        s32 fnl2_z0 = (z0);
+        s32 fnl2_z1 = (z1);
+        s32 fnl2_m1 = (2);
+        s32 fnl2_w1 = (0);
+        s32 fnl2_m2 = (8);
+        s32 fnl2_w2 = (1);
+
+    s32 p1 = fnl2_a * (fnl2_x1 - fnl2_x0);
+    s32 p2 = fnl2_b * (fnl2_z1 - fnl2_z0);
+
+    if (p2 < p1) {
+        if ((SPAD8(0xFF) & fnl2_m1) != 0) {
+            Bdc8_after_wall(Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl2_w1));
+            return 1;
+        }
+    } else if (p1 < p2) {
+        if ((SPAD8(0xFF) & fnl2_m2) != 0) {
+            Bdc8_after_wall(Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl2_w2));
+            return 1;
+        }
+    }
+    return Bdc8_ff14(fnl2_t);
+
+    }
@@ -2190 +2248,30 @@
-        return Bdc8_dwall(t, SPAD16S(0x126) + (d8 < 0 ? -d8 : d8), SPAD16S(0x12A) + (dc < 0 ? -dc : dc), x0, x1, z0, z1, 1, 1, 4, 0);
+        {
+        u32 fnl3_t = (t);
+        s32 fnl3_a = (SPAD16S(0x126) + (d8 < 0 ? -d8 : d8));
+        s32 fnl3_b = (SPAD16S(0x12A) + (dc < 0 ? -dc : dc));
+        s32 fnl3_x0 = (x0);
+        s32 fnl3_x1 = (x1);
+        s32 fnl3_z0 = (z0);
+        s32 fnl3_z1 = (z1);
+        s32 fnl3_m1 = (1);
+        s32 fnl3_w1 = (1);
+        s32 fnl3_m2 = (4);
+        s32 fnl3_w2 = (0);
+
+    s32 p1 = fnl3_a * (fnl3_x1 - fnl3_x0);
+    s32 p2 = fnl3_b * (fnl3_z1 - fnl3_z0);
+
+    if (p2 < p1) {
+        if ((SPAD8(0xFF) & fnl3_m1) != 0) {
+            Bdc8_after_wall(Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl3_w1));
+            return 1;
+        }
+    } else if (p1 < p2) {
+        if ((SPAD8(0xFF) & fnl3_m2) != 0) {
+            Bdc8_after_wall(Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl3_w2));
+            return 1;
+        }
+    }
+    return Bdc8_ff14(fnl3_t);
+
+    }
@@ -2200 +2287,30 @@
-        return Bdc8_dwall(t, SPAD16S(0x126) + (d8 < 0 ? -d8 : d8), (dc < 0 ? -dc : dc) - SPAD16S(0x128), x0, x1, z0, z1, 2, 1, 4, 1);
+        {
+        u32 fnl4_t = (t);
+        s32 fnl4_a = (SPAD16S(0x126) + (d8 < 0 ? -d8 : d8));
+        s32 fnl4_b = ((dc < 0 ? -dc : dc) - SPAD16S(0x128));
+        s32 fnl4_x0 = (x0);
+        s32 fnl4_x1 = (x1);
+        s32 fnl4_z0 = (z0);
+        s32 fnl4_z1 = (z1);
+        s32 fnl4_m1 = (2);
+        s32 fnl4_w1 = (1);
+        s32 fnl4_m2 = (4);
+        s32 fnl4_w2 = (1);
+
+    s32 p1 = fnl4_a * (fnl4_x1 - fnl4_x0);
+    s32 p2 = fnl4_b * (fnl4_z1 - fnl4_z0);
+
+    if (p2 < p1) {
+        if ((SPAD8(0xFF) & fnl4_m1) != 0) {
+            Bdc8_after_wall(Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl4_w1));
+            return 1;
+        }
+    } else if (p1 < p2) {
+        if ((SPAD8(0xFF) & fnl4_m2) != 0) {
+            Bdc8_after_wall(Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl4_w2));
+            return 1;
+        }
+    }
+    return Bdc8_ff14(fnl4_t);
+
+    }
@@ -2218 +2334,39 @@
-        return Bdc8_slope(lo, hi, ya, yb, z0, z1, 8, 1, 1);
+        {
+        s32 fnl5_lo = (lo);
+        s32 fnl5_hi = (hi);
+        s32 fnl5_ya = (ya);
+        s32 fnl5_yb = (yb);
+        s32 fnl5_c0 = (z0);
+        s32 fnl5_c1 = (z1);
+        s32 fnl5_mask = (8);
+        int fnl5_z = (1);
+        int fnl5_sg = (1);
+
+    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
+    s32 eo;
+
+    if (Bdc8_near(fnl5_mask, fnl5_lo)) {
+        return Bdc8_step(fnl5_lo, fnl5_hi);
+    }
+    s = fnl5_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a2 = fnl5_c1 - fnl5_c0;
+    q = ((fnl5_yb - fnl5_ya) * s) / a2;
+    c = fnl5_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl5_ya - q;
+    t1 = fnl5_yb - a3;
+    v = fnl5_sg > 0 ? fnl5_c1 - c : c - fnl5_c0;
+    q2 = (t1 * v) / a2;
+    eo = fnl5_z ? (fnl5_sg > 0 ? 0xF4 : 0xFC) : (fnl5_sg > 0 ? 0xF0 : 0xF8);
+    e = SPAD16S(eo);
+    lim = fnl5_sg > 0 ? c - e : e - c;
+    t0 = a3 + q2;
+    if (t0 < fnl5_ya) {
+        t0 = fnl5_ya;
+    }
+    q3 = (a2 * (fnl5_yb - SPAD16S(0xC2))) / t1;
+    if (q3 > 0) {
+        SPAD16(eo) = fnl5_sg > 0 ? e + q3 : e - q3;
+    }
+    return Bdc8_finish(t0, lim, fnl5_z ? 0x20 : 0x10, fnl5_lo, fnl5_hi);
+
+    }
@@ -2220 +2374,39 @@
-        return Bdc8_slope(lo, hi, ya, yb, z0, z1, 4, 1, -1);
+        {
+        s32 fnl6_lo = (lo);
+        s32 fnl6_hi = (hi);
+        s32 fnl6_ya = (ya);
+        s32 fnl6_yb = (yb);
+        s32 fnl6_c0 = (z0);
+        s32 fnl6_c1 = (z1);
+        s32 fnl6_mask = (4);
+        int fnl6_z = (1);
+        int fnl6_sg = (-1);
+
+    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
+    s32 eo;
+
+    if (Bdc8_near(fnl6_mask, fnl6_lo)) {
+        return Bdc8_step(fnl6_lo, fnl6_hi);
+    }
+    s = fnl6_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a2 = fnl6_c1 - fnl6_c0;
+    q = ((fnl6_yb - fnl6_ya) * s) / a2;
+    c = fnl6_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl6_ya - q;
+    t1 = fnl6_yb - a3;
+    v = fnl6_sg > 0 ? fnl6_c1 - c : c - fnl6_c0;
+    q2 = (t1 * v) / a2;
+    eo = fnl6_z ? (fnl6_sg > 0 ? 0xF4 : 0xFC) : (fnl6_sg > 0 ? 0xF0 : 0xF8);
+    e = SPAD16S(eo);
+    lim = fnl6_sg > 0 ? c - e : e - c;
+    t0 = a3 + q2;
+    if (t0 < fnl6_ya) {
+        t0 = fnl6_ya;
+    }
+    q3 = (a2 * (fnl6_yb - SPAD16S(0xC2))) / t1;
+    if (q3 > 0) {
+        SPAD16(eo) = fnl6_sg > 0 ? e + q3 : e - q3;
+    }
+    return Bdc8_finish(t0, lim, fnl6_z ? 0x20 : 0x10, fnl6_lo, fnl6_hi);
+
+    }
@@ -2222 +2414,39 @@
-        return Bdc8_slope(lo, hi, ya, yb, x0, x1, 1, 0, -1);
+        {
+        s32 fnl7_lo = (lo);
+        s32 fnl7_hi = (hi);
+        s32 fnl7_ya = (ya);
+        s32 fnl7_yb = (yb);
+        s32 fnl7_c0 = (x0);
+        s32 fnl7_c1 = (x1);
+        s32 fnl7_mask = (1);
+        int fnl7_z = (0);
+        int fnl7_sg = (-1);
+
+    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
+    s32 eo;
+
+    if (Bdc8_near(fnl7_mask, fnl7_lo)) {
+        return Bdc8_step(fnl7_lo, fnl7_hi);
+    }
+    s = fnl7_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a2 = fnl7_c1 - fnl7_c0;
+    q = ((fnl7_yb - fnl7_ya) * s) / a2;
+    c = fnl7_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl7_ya - q;
+    t1 = fnl7_yb - a3;
+    v = fnl7_sg > 0 ? fnl7_c1 - c : c - fnl7_c0;
+    q2 = (t1 * v) / a2;
+    eo = fnl7_z ? (fnl7_sg > 0 ? 0xF4 : 0xFC) : (fnl7_sg > 0 ? 0xF0 : 0xF8);
+    e = SPAD16S(eo);
+    lim = fnl7_sg > 0 ? c - e : e - c;
+    t0 = a3 + q2;
+    if (t0 < fnl7_ya) {
+        t0 = fnl7_ya;
+    }
+    q3 = (a2 * (fnl7_yb - SPAD16S(0xC2))) / t1;
+    if (q3 > 0) {
+        SPAD16(eo) = fnl7_sg > 0 ? e + q3 : e - q3;
+    }
+    return Bdc8_finish(t0, lim, fnl7_z ? 0x20 : 0x10, fnl7_lo, fnl7_hi);
+
+    }
@@ -2224 +2454,39 @@
-        return Bdc8_slope(lo, hi, ya, yb, x0, x1, 2, 0, 1);
+        {
+        s32 fnl8_lo = (lo);
+        s32 fnl8_hi = (hi);
+        s32 fnl8_ya = (ya);
+        s32 fnl8_yb = (yb);
+        s32 fnl8_c0 = (x0);
+        s32 fnl8_c1 = (x1);
+        s32 fnl8_mask = (2);
+        int fnl8_z = (0);
+        int fnl8_sg = (1);
+
+    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
+    s32 eo;
+
+    if (Bdc8_near(fnl8_mask, fnl8_lo)) {
+        return Bdc8_step(fnl8_lo, fnl8_hi);
+    }
+    s = fnl8_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a2 = fnl8_c1 - fnl8_c0;
+    q = ((fnl8_yb - fnl8_ya) * s) / a2;
+    c = fnl8_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl8_ya - q;
+    t1 = fnl8_yb - a3;
+    v = fnl8_sg > 0 ? fnl8_c1 - c : c - fnl8_c0;
+    q2 = (t1 * v) / a2;
+    eo = fnl8_z ? (fnl8_sg > 0 ? 0xF4 : 0xFC) : (fnl8_sg > 0 ? 0xF0 : 0xF8);
+    e = SPAD16S(eo);
+    lim = fnl8_sg > 0 ? c - e : e - c;
+    t0 = a3 + q2;
+    if (t0 < fnl8_ya) {
+        t0 = fnl8_ya;
+    }
+    q3 = (a2 * (fnl8_yb - SPAD16S(0xC2))) / t1;
+    if (q3 > 0) {
+        SPAD16(eo) = fnl8_sg > 0 ? e + q3 : e - q3;
+    }
+    return Bdc8_finish(t0, lim, fnl8_z ? 0x20 : 0x10, fnl8_lo, fnl8_hi);
+
+    }
@@ -2226 +2494,55 @@
-        return Bdc8_mid(lo, hi, ya, yb, z0, z1, 1);
+        {
+        s32 fnl9_lo = (lo);
+        s32 fnl9_hi = (hi);
+        s32 fnl9_ya = (ya);
+        s32 fnl9_yb = (yb);
+        s32 fnl9_c0 = (z0);
+        s32 fnl9_c1 = (z1);
+        int fnl9_z = (1);
+
+    s32 s, a1, q, a3, a0, c, t0, n, lim;
+
+    s = fnl9_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a1 = fnl9_c1 - fnl9_c0;
+    q = ((fnl9_yb - fnl9_ya) * s) / a1;
+    c = fnl9_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl9_ya + (fnl9_ya - fnl9_yb - q);
+    a0 = fnl9_yb - a3;
+    if (fnl9_z ? c < fnl9_c0 + a1 / 2 : fnl9_c0 + a1 / 2 < c) {
+        t0 = a3 + (a0 * (fnl9_z ? fnl9_c1 - c : c - fnl9_c0)) / a1;
+        if (t0 < fnl9_ya) {
+            t0 = fnl9_ya;
+        }
+        n = (a1 * (fnl9_yb - SPAD16S(0xC2))) / a0;
+        if (fnl9_z) {
+            if (n > 0) {
+                SPAD16(0xF4) = SPAD16(0xF4) + n;
+            }
+            lim = c - SPAD16S(0xF4);
+        } else {
+            if (n > 0) {
+                SPAD16(0xF8) = SPAD16(0xF8) - n;
+            }
+            lim = SPAD16S(0xF8) - SPAD16S(0xC0);
+        }
+    } else {
+        t0 = a3 + (a0 * (fnl9_z ? c - fnl9_c0 : fnl9_c1 - c)) / a1;
+        if (t0 < fnl9_ya) {
+            t0 = fnl9_ya;
+        }
+        n = (a1 * (fnl9_yb - SPAD16S(0xC2))) / a0;
+        if (fnl9_z) {
+            if (n > 0) {
+                SPAD16(0xFC) = SPAD16(0xFC) - n;
+            }
+            lim = SPAD16S(0xFC) - c;
+        } else {
+            if (n > 0) {
+                SPAD16(0xF0) = SPAD16(0xF0) + n;
+            }
+            lim = SPAD16S(0xC0) - SPAD16S(0xF0);
+        }
+    }
+    return Bdc8_finish(t0, lim, fnl9_z ? 0x20 : 0x10, fnl9_lo, fnl9_hi);
+
+    }
@@ -2228 +2550,55 @@
-        return Bdc8_mid(lo, hi, ya, yb, x0, x1, 0);
+        {
+        s32 fnl10_lo = (lo);
+        s32 fnl10_hi = (hi);
+        s32 fnl10_ya = (ya);
+        s32 fnl10_yb = (yb);
+        s32 fnl10_c0 = (x0);
+        s32 fnl10_c1 = (x1);
+        int fnl10_z = (0);
+
+    s32 s, a1, q, a3, a0, c, t0, n, lim;
+
+    s = fnl10_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a1 = fnl10_c1 - fnl10_c0;
+    q = ((fnl10_yb - fnl10_ya) * s) / a1;
+    c = fnl10_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl10_ya + (fnl10_ya - fnl10_yb - q);
+    a0 = fnl10_yb - a3;
+    if (fnl10_z ? c < fnl10_c0 + a1 / 2 : fnl10_c0 + a1 / 2 < c) {
+        t0 = a3 + (a0 * (fnl10_z ? fnl10_c1 - c : c - fnl10_c0)) / a1;
+        if (t0 < fnl10_ya) {
+            t0 = fnl10_ya;
+        }
+        n = (a1 * (fnl10_yb - SPAD16S(0xC2))) / a0;
+        if (fnl10_z) {
+            if (n > 0) {
+                SPAD16(0xF4) = SPAD16(0xF4) + n;
+            }
+            lim = c - SPAD16S(0xF4);
+        } else {
+            if (n > 0) {
+                SPAD16(0xF8) = SPAD16(0xF8) - n;
+            }
+            lim = SPAD16S(0xF8) - SPAD16S(0xC0);
+        }
+    } else {
+        t0 = a3 + (a0 * (fnl10_z ? c - fnl10_c0 : fnl10_c1 - c)) / a1;
+        if (t0 < fnl10_ya) {
+            t0 = fnl10_ya;
+        }
+        n = (a1 * (fnl10_yb - SPAD16S(0xC2))) / a0;
+        if (fnl10_z) {
+            if (n > 0) {
+                SPAD16(0xFC) = SPAD16(0xFC) - n;
+            }
+            lim = SPAD16S(0xFC) - c;
+        } else {
+            if (n > 0) {
+                SPAD16(0xF0) = SPAD16(0xF0) + n;
+            }
+            lim = SPAD16S(0xC0) - SPAD16S(0xF0);
+        }
+    }
+    return Bdc8_finish(t0, lim, fnl10_z ? 0x20 : 0x10, fnl10_lo, fnl10_hi);
+
+    }
@@ -2230 +2606,59 @@
-        return Bdc8_diag14(lo, hi, ya, yb, x0, x1, z0, z1);
+        {
+        s32 fnl11_lo = (lo);
+        s32 fnl11_hi = (hi);
+        s32 fnl11_ya = (ya);
+        s32 fnl11_yb = (yb);
+        s32 fnl11_x0 = (x0);
+        s32 fnl11_x1 = (x1);
+        s32 fnl11_z0 = (z0);
+        s32 fnl11_z1 = (z1);
+
+    s32 cz = SPAD16S(0xC4);
+    s32 w = fnl11_x1 - fnl11_x0, s1 = cz - fnl11_z0, a2 = fnl11_z1 - fnl11_z0;
+    s32 p1 = (s1 * w) / a2;
+    s32 p2 = ((fnl11_z1 - cz) * w) / a2;
+    s32 cx = SPAD16S(0xC0);
+    s32 a3 = fnl11_ya + (fnl11_ya - fnl11_yb);
+    s32 sel = ((cx < fnl11_x0 + p1) << 1) | (cx < fnl11_x0 + p2);
+    s32 v1 = fnl11_yb - a3, q, n, t0, a1;
+
+    switch (sel) {
+    case 0:
+        q = (v1 * (cx - fnl11_x0)) / w;
+        n = (w * (fnl11_yb - SPAD16S(0xC2))) / v1;
+        t0 = a3 + q;
+        if (n > 0) {
+            SPAD16(0xF8) = SPAD16(0xF8) - n;
+        }
+        a1 = SPAD16S(0xF8) - SPAD16S(0xC4);
+        return Bdc8_finish(t0, a1, 0x10, fnl11_lo, fnl11_hi);
+    case 1:
+        q = (v1 * (fnl11_z1 - cz)) / a2;
+        n = (a2 * (fnl11_yb - SPAD16S(0xC2))) / v1;
+        t0 = a3 + q;
+        if (n > 0) {
+            SPAD16(0xF4) = SPAD16(0xF4) + n;
+        }
+        a1 = cz - SPAD16S(0xF4);
+        return Bdc8_finish(t0, a1, 0x20, fnl11_lo, fnl11_hi);
+    case 2:
+        q = (v1 * s1) / a2;
+        n = (a2 * (fnl11_yb - SPAD16S(0xC2))) / v1;
+        t0 = a3 + q;
+        if (n > 0) {
+            SPAD16(0xFC) = SPAD16(0xFC) - n;
+        }
+        a1 = cz + SPAD16S(0xFC);
+        return Bdc8_finish(t0, a1, 0x20, fnl11_lo, fnl11_hi);
+    default:
+        q = (v1 * (fnl11_x1 - cx)) / w;
+        n = (w * (fnl11_yb - SPAD16S(0xC2))) / v1;
+        t0 = a3 + q;
+        if (n > 0) {
+            SPAD16(0xF0) = SPAD16(0xF0) + n;
+        }
+        a1 = SPAD16S(0xC0) - SPAD16S(0xF0);
+        return Bdc8_finish(t0, a1, 0x10, fnl11_lo, fnl11_hi);
+    }
+
+    }
@@ -2232 +2666,22 @@
-        return Bdc8_ramp(lo, ya, yb, z0, z1, 1, 1);
+        {
+        s32 fnl12_lo = (lo);
+        s32 fnl12_ya = (ya);
+        s32 fnl12_yb = (yb);
+        s32 fnl12_c0 = (z0);
+        s32 fnl12_c1 = (z1);
+        int fnl12_z = (1);
+        int fnl12_far = (1);
+
+    s32 s = fnl12_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s32 den = fnl12_c1 - fnl12_c0;
+    s32 a3 = fnl12_ya + ((fnl12_yb - fnl12_ya) * s) / den;
+    s32 c = fnl12_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = fnl12_far ? fnl12_c1 - c : c - fnl12_c0;
+    s32 t0 = a3 + ((fnl12_yb - a3) * v) / den;
+
+    if (fnl12_yb < t0) {
+        t0 = fnl12_yb;
+    }
+    return Bdc8_ramp_end(t0, fnl12_lo);
+
+    }
@@ -2234 +2689,22 @@
-        return Bdc8_ramp(lo, ya, yb, z0, z1, 1, 0);
+        {
+        s32 fnl13_lo = (lo);
+        s32 fnl13_ya = (ya);
+        s32 fnl13_yb = (yb);
+        s32 fnl13_c0 = (z0);
+        s32 fnl13_c1 = (z1);
+        int fnl13_z = (1);
+        int fnl13_far = (0);
+
+    s32 s = fnl13_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s32 den = fnl13_c1 - fnl13_c0;
+    s32 a3 = fnl13_ya + ((fnl13_yb - fnl13_ya) * s) / den;
+    s32 c = fnl13_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = fnl13_far ? fnl13_c1 - c : c - fnl13_c0;
+    s32 t0 = a3 + ((fnl13_yb - a3) * v) / den;
+
+    if (fnl13_yb < t0) {
+        t0 = fnl13_yb;
+    }
+    return Bdc8_ramp_end(t0, fnl13_lo);
+
+    }
@@ -2236 +2712,22 @@
-        return Bdc8_ramp(lo, ya, yb, x0, x1, 0, 0);
+        {
+        s32 fnl14_lo = (lo);
+        s32 fnl14_ya = (ya);
+        s32 fnl14_yb = (yb);
+        s32 fnl14_c0 = (x0);
+        s32 fnl14_c1 = (x1);
+        int fnl14_z = (0);
+        int fnl14_far = (0);
+
+    s32 s = fnl14_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s32 den = fnl14_c1 - fnl14_c0;
+    s32 a3 = fnl14_ya + ((fnl14_yb - fnl14_ya) * s) / den;
+    s32 c = fnl14_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = fnl14_far ? fnl14_c1 - c : c - fnl14_c0;
+    s32 t0 = a3 + ((fnl14_yb - a3) * v) / den;
+
+    if (fnl14_yb < t0) {
+        t0 = fnl14_yb;
+    }
+    return Bdc8_ramp_end(t0, fnl14_lo);
+
+    }
@@ -2238 +2735,22 @@
-        return Bdc8_ramp(lo, ya, yb, x0, x1, 0, 1);
+        {
+        s32 fnl15_lo = (lo);
+        s32 fnl15_ya = (ya);
+        s32 fnl15_yb = (yb);
+        s32 fnl15_c0 = (x0);
+        s32 fnl15_c1 = (x1);
+        int fnl15_z = (0);
+        int fnl15_far = (1);
+
+    s32 s = fnl15_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s32 den = fnl15_c1 - fnl15_c0;
+    s32 a3 = fnl15_ya + ((fnl15_yb - fnl15_ya) * s) / den;
+    s32 c = fnl15_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = fnl15_far ? fnl15_c1 - c : c - fnl15_c0;
+    s32 t0 = a3 + ((fnl15_yb - a3) * v) / den;
+
+    if (fnl15_yb < t0) {
+        t0 = fnl15_yb;
+    }
+    return Bdc8_ramp_end(t0, fnl15_lo);
+
+    }
@@ -2240 +2758,50 @@
-        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 9, 0, 0, 0);
+        {
+        int fnl16_skip = (1);
+        s32 fnl16_lo = (lo);
+        s32 fnl16_hi = (hi);
+        s32 fnl16_ya = (ya);
+        s32 fnl16_yb = (yb);
+        s32 fnl16_x0 = (x0);
+        s32 fnl16_x1 = (x1);
+        s32 fnl16_z0 = (z0);
+        s32 fnl16_z1 = (z1);
+        s32 fnl16_mask = (9);
+        int fnl16_xs = (0);
+        int fnl16_zs = (0);
+        int fnl16_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl16_xs ? 0xF0 : 0xF8, zo = fnl16_zs ? 0xFC : 0xF4;
+
+    if (Bdc8_near(fnl16_mask, fnl16_lo)) {
+        return Bdc8_step(fnl16_lo, fnl16_hi);
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl16_xs ? cx - xe : xe - cx;
+    a0 = fnl16_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl16_yb - fnl16_ya;
+    num = a2 * ((fnl16_xs ? fnl16_x1 - cx : cx - fnl16_x0) + (fnl16_zs ? cz - fnl16_z0 : fnl16_z1 - cz));
+    w = fnl16_x1 - fnl16_x0;
+    q = num / w;
+    t0 = fnl16_up ? fnl16_yb - q : fnl16_ya + q;
+    if (fnl16_skip) {
+        return Bdc8_finish(t0, lim, 0x30, fnl16_lo, fnl16_hi);
+    }
+    a3 = fnl16_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl16_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl16_z1 - fnl16_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl16_zs ? ze - q3 : ze + q3;
+    }
+    return Bdc8_finish(t0, lim, 0x30, fnl16_lo, fnl16_hi);
+
+    }
@@ -2242 +2809,50 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 9, 0, 0, 0);
+        {
+        int fnl17_skip = (0);
+        s32 fnl17_lo = (lo);
+        s32 fnl17_hi = (hi);
+        s32 fnl17_ya = (ya);
+        s32 fnl17_yb = (yb);
+        s32 fnl17_x0 = (x0);
+        s32 fnl17_x1 = (x1);
+        s32 fnl17_z0 = (z0);
+        s32 fnl17_z1 = (z1);
+        s32 fnl17_mask = (9);
+        int fnl17_xs = (0);
+        int fnl17_zs = (0);
+        int fnl17_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl17_xs ? 0xF0 : 0xF8, zo = fnl17_zs ? 0xFC : 0xF4;
+
+    if (Bdc8_near(fnl17_mask, fnl17_lo)) {
+        return Bdc8_step(fnl17_lo, fnl17_hi);
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl17_xs ? cx - xe : xe - cx;
+    a0 = fnl17_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl17_yb - fnl17_ya;
+    num = a2 * ((fnl17_xs ? fnl17_x1 - cx : cx - fnl17_x0) + (fnl17_zs ? cz - fnl17_z0 : fnl17_z1 - cz));
+    w = fnl17_x1 - fnl17_x0;
+    q = num / w;
+    t0 = fnl17_up ? fnl17_yb - q : fnl17_ya + q;
+    if (fnl17_skip) {
+        return Bdc8_finish(t0, lim, 0x30, fnl17_lo, fnl17_hi);
+    }
+    a3 = fnl17_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl17_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl17_z1 - fnl17_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl17_zs ? ze - q3 : ze + q3;
+    }
+    return Bdc8_finish(t0, lim, 0x30, fnl17_lo, fnl17_hi);
+
+    }
@@ -2244 +2860,50 @@
-        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 0xA, 1, 0, 0);
+        {
+        int fnl18_skip = (1);
+        s32 fnl18_lo = (lo);
+        s32 fnl18_hi = (hi);
+        s32 fnl18_ya = (ya);
+        s32 fnl18_yb = (yb);
+        s32 fnl18_x0 = (x0);
+        s32 fnl18_x1 = (x1);
+        s32 fnl18_z0 = (z0);
+        s32 fnl18_z1 = (z1);
+        s32 fnl18_mask = (0xA);
+        int fnl18_xs = (1);
+        int fnl18_zs = (0);
+        int fnl18_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl18_xs ? 0xF0 : 0xF8, zo = fnl18_zs ? 0xFC : 0xF4;
+
+    if (Bdc8_near(fnl18_mask, fnl18_lo)) {
+        return Bdc8_step(fnl18_lo, fnl18_hi);
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl18_xs ? cx - xe : xe - cx;
+    a0 = fnl18_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl18_yb - fnl18_ya;
+    num = a2 * ((fnl18_xs ? fnl18_x1 - cx : cx - fnl18_x0) + (fnl18_zs ? cz - fnl18_z0 : fnl18_z1 - cz));
+    w = fnl18_x1 - fnl18_x0;
+    q = num / w;
+    t0 = fnl18_up ? fnl18_yb - q : fnl18_ya + q;
+    if (fnl18_skip) {
+        return Bdc8_finish(t0, lim, 0x30, fnl18_lo, fnl18_hi);
+    }
+    a3 = fnl18_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl18_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl18_z1 - fnl18_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl18_zs ? ze - q3 : ze + q3;
+    }
+    return Bdc8_finish(t0, lim, 0x30, fnl18_lo, fnl18_hi);
+
+    }
@@ -2246 +2911,50 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 0xA, 1, 0, 0);
+        {
+        int fnl19_skip = (0);
+        s32 fnl19_lo = (lo);
+        s32 fnl19_hi = (hi);
+        s32 fnl19_ya = (ya);
+        s32 fnl19_yb = (yb);
+        s32 fnl19_x0 = (x0);
+        s32 fnl19_x1 = (x1);
+        s32 fnl19_z0 = (z0);
+        s32 fnl19_z1 = (z1);
+        s32 fnl19_mask = (0xA);
+        int fnl19_xs = (1);
+        int fnl19_zs = (0);
+        int fnl19_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl19_xs ? 0xF0 : 0xF8, zo = fnl19_zs ? 0xFC : 0xF4;
+
+    if (Bdc8_near(fnl19_mask, fnl19_lo)) {
+        return Bdc8_step(fnl19_lo, fnl19_hi);
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl19_xs ? cx - xe : xe - cx;
+    a0 = fnl19_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl19_yb - fnl19_ya;
+    num = a2 * ((fnl19_xs ? fnl19_x1 - cx : cx - fnl19_x0) + (fnl19_zs ? cz - fnl19_z0 : fnl19_z1 - cz));
+    w = fnl19_x1 - fnl19_x0;
+    q = num / w;
+    t0 = fnl19_up ? fnl19_yb - q : fnl19_ya + q;
+    if (fnl19_skip) {
+        return Bdc8_finish(t0, lim, 0x30, fnl19_lo, fnl19_hi);
+    }
+    a3 = fnl19_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl19_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl19_z1 - fnl19_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl19_zs ? ze - q3 : ze + q3;
+    }
+    return Bdc8_finish(t0, lim, 0x30, fnl19_lo, fnl19_hi);
+
+    }
@@ -2248 +2962,50 @@
-        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 5, 0, 1, 0);
+        {
+        int fnl20_skip = (1);
+        s32 fnl20_lo = (lo);
+        s32 fnl20_hi = (hi);
+        s32 fnl20_ya = (ya);
+        s32 fnl20_yb = (yb);
+        s32 fnl20_x0 = (x0);
+        s32 fnl20_x1 = (x1);
+        s32 fnl20_z0 = (z0);
+        s32 fnl20_z1 = (z1);
+        s32 fnl20_mask = (5);
+        int fnl20_xs = (0);
+        int fnl20_zs = (1);
+        int fnl20_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl20_xs ? 0xF0 : 0xF8, zo = fnl20_zs ? 0xFC : 0xF4;
+
+    if (Bdc8_near(fnl20_mask, fnl20_lo)) {
+        return Bdc8_step(fnl20_lo, fnl20_hi);
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl20_xs ? cx - xe : xe - cx;
+    a0 = fnl20_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl20_yb - fnl20_ya;
+    num = a2 * ((fnl20_xs ? fnl20_x1 - cx : cx - fnl20_x0) + (fnl20_zs ? cz - fnl20_z0 : fnl20_z1 - cz));
+    w = fnl20_x1 - fnl20_x0;
+    q = num / w;
+    t0 = fnl20_up ? fnl20_yb - q : fnl20_ya + q;
+    if (fnl20_skip) {
+        return Bdc8_finish(t0, lim, 0x30, fnl20_lo, fnl20_hi);
+    }
+    a3 = fnl20_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl20_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl20_z1 - fnl20_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl20_zs ? ze - q3 : ze + q3;
+    }
+    return Bdc8_finish(t0, lim, 0x30, fnl20_lo, fnl20_hi);
+
+    }
@@ -2250 +3013,50 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 5, 0, 1, 0);
+        {
+        int fnl21_skip = (0);
+        s32 fnl21_lo = (lo);
+        s32 fnl21_hi = (hi);
+        s32 fnl21_ya = (ya);
+        s32 fnl21_yb = (yb);
+        s32 fnl21_x0 = (x0);
+        s32 fnl21_x1 = (x1);
+        s32 fnl21_z0 = (z0);
+        s32 fnl21_z1 = (z1);
+        s32 fnl21_mask = (5);
+        int fnl21_xs = (0);
+        int fnl21_zs = (1);
+        int fnl21_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl21_xs ? 0xF0 : 0xF8, zo = fnl21_zs ? 0xFC : 0xF4;
+
+    if (Bdc8_near(fnl21_mask, fnl21_lo)) {
+        return Bdc8_step(fnl21_lo, fnl21_hi);
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl21_xs ? cx - xe : xe - cx;
+    a0 = fnl21_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl21_yb - fnl21_ya;
+    num = a2 * ((fnl21_xs ? fnl21_x1 - cx : cx - fnl21_x0) + (fnl21_zs ? cz - fnl21_z0 : fnl21_z1 - cz));
+    w = fnl21_x1 - fnl21_x0;
+    q = num / w;
+    t0 = fnl21_up ? fnl21_yb - q : fnl21_ya + q;
+    if (fnl21_skip) {
+        return Bdc8_finish(t0, lim, 0x30, fnl21_lo, fnl21_hi);
+    }
+    a3 = fnl21_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl21_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl21_z1 - fnl21_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl21_zs ? ze - q3 : ze + q3;
+    }
+    return Bdc8_finish(t0, lim, 0x30, fnl21_lo, fnl21_hi);
+
+    }
@@ -2252 +3064,50 @@
-        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 6, 1, 1, 0);
+        {
+        int fnl22_skip = (1);
+        s32 fnl22_lo = (lo);
+        s32 fnl22_hi = (hi);
+        s32 fnl22_ya = (ya);
+        s32 fnl22_yb = (yb);
+        s32 fnl22_x0 = (x0);
+        s32 fnl22_x1 = (x1);
+        s32 fnl22_z0 = (z0);
+        s32 fnl22_z1 = (z1);
+        s32 fnl22_mask = (6);
+        int fnl22_xs = (1);
+        int fnl22_zs = (1);
+        int fnl22_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl22_xs ? 0xF0 : 0xF8, zo = fnl22_zs ? 0xFC : 0xF4;
+
+    if (Bdc8_near(fnl22_mask, fnl22_lo)) {
+        return Bdc8_step(fnl22_lo, fnl22_hi);
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl22_xs ? cx - xe : xe - cx;
+    a0 = fnl22_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl22_yb - fnl22_ya;
+    num = a2 * ((fnl22_xs ? fnl22_x1 - cx : cx - fnl22_x0) + (fnl22_zs ? cz - fnl22_z0 : fnl22_z1 - cz));
+    w = fnl22_x1 - fnl22_x0;
+    q = num / w;
+    t0 = fnl22_up ? fnl22_yb - q : fnl22_ya + q;
+    if (fnl22_skip) {
+        return Bdc8_finish(t0, lim, 0x30, fnl22_lo, fnl22_hi);
+    }
+    a3 = fnl22_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl22_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl22_z1 - fnl22_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl22_zs ? ze - q3 : ze + q3;
+    }
+    return Bdc8_finish(t0, lim, 0x30, fnl22_lo, fnl22_hi);
+
+    }
@@ -2254 +3115,50 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 6, 1, 1, 0);
+        {
+        int fnl23_skip = (0);
+        s32 fnl23_lo = (lo);
+        s32 fnl23_hi = (hi);
+        s32 fnl23_ya = (ya);
+        s32 fnl23_yb = (yb);
+        s32 fnl23_x0 = (x0);
+        s32 fnl23_x1 = (x1);
+        s32 fnl23_z0 = (z0);
+        s32 fnl23_z1 = (z1);
+        s32 fnl23_mask = (6);
+        int fnl23_xs = (1);
+        int fnl23_zs = (1);
+        int fnl23_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl23_xs ? 0xF0 : 0xF8, zo = fnl23_zs ? 0xFC : 0xF4;
+
+    if (Bdc8_near(fnl23_mask, fnl23_lo)) {
+        return Bdc8_step(fnl23_lo, fnl23_hi);
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl23_xs ? cx - xe : xe - cx;
+    a0 = fnl23_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl23_yb - fnl23_ya;
+    num = a2 * ((fnl23_xs ? fnl23_x1 - cx : cx - fnl23_x0) + (fnl23_zs ? cz - fnl23_z0 : fnl23_z1 - cz));
+    w = fnl23_x1 - fnl23_x0;
+    q = num / w;
+    t0 = fnl23_up ? fnl23_yb - q : fnl23_ya + q;
+    if (fnl23_skip) {
+        return Bdc8_finish(t0, lim, 0x30, fnl23_lo, fnl23_hi);
+    }
+    a3 = fnl23_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl23_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl23_z1 - fnl23_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl23_zs ? ze - q3 : ze + q3;
+    }
+    return Bdc8_finish(t0, lim, 0x30, fnl23_lo, fnl23_hi);
+
+    }
@@ -2256 +3166,50 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 6, 0, 0, 1);
+        {
+        int fnl24_skip = (0);
+        s32 fnl24_lo = (lo);
+        s32 fnl24_hi = (hi);
+        s32 fnl24_ya = (ya);
+        s32 fnl24_yb = (yb);
+        s32 fnl24_x0 = (x0);
+        s32 fnl24_x1 = (x1);
+        s32 fnl24_z0 = (z0);
+        s32 fnl24_z1 = (z1);
+        s32 fnl24_mask = (6);
+        int fnl24_xs = (0);
+        int fnl24_zs = (0);
+        int fnl24_up = (1);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl24_xs ? 0xF0 : 0xF8, zo = fnl24_zs ? 0xFC : 0xF4;
+
+    if (Bdc8_near(fnl24_mask, fnl24_lo)) {
+        return Bdc8_step(fnl24_lo, fnl24_hi);
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl24_xs ? cx - xe : xe - cx;
+    a0 = fnl24_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl24_yb - fnl24_ya;
+    num = a2 * ((fnl24_xs ? fnl24_x1 - cx : cx - fnl24_x0) + (fnl24_zs ? cz - fnl24_z0 : fnl24_z1 - cz));
+    w = fnl24_x1 - fnl24_x0;
+    q = num / w;
+    t0 = fnl24_up ? fnl24_yb - q : fnl24_ya + q;
+    if (fnl24_skip) {
+        return Bdc8_finish(t0, lim, 0x30, fnl24_lo, fnl24_hi);
+    }
+    a3 = fnl24_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl24_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl24_z1 - fnl24_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl24_zs ? ze - q3 : ze + q3;
+    }
+    return Bdc8_finish(t0, lim, 0x30, fnl24_lo, fnl24_hi);
+
+    }
@@ -2258 +3217,50 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 5, 1, 0, 1);
+        {
+        int fnl25_skip = (0);
+        s32 fnl25_lo = (lo);
+        s32 fnl25_hi = (hi);
+        s32 fnl25_ya = (ya);
+        s32 fnl25_yb = (yb);
+        s32 fnl25_x0 = (x0);
+        s32 fnl25_x1 = (x1);
+        s32 fnl25_z0 = (z0);
+        s32 fnl25_z1 = (z1);
+        s32 fnl25_mask = (5);
+        int fnl25_xs = (1);
+        int fnl25_zs = (0);
+        int fnl25_up = (1);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl25_xs ? 0xF0 : 0xF8, zo = fnl25_zs ? 0xFC : 0xF4;
+
+    if (Bdc8_near(fnl25_mask, fnl25_lo)) {
+        return Bdc8_step(fnl25_lo, fnl25_hi);
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl25_xs ? cx - xe : xe - cx;
+    a0 = fnl25_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl25_yb - fnl25_ya;
+    num = a2 * ((fnl25_xs ? fnl25_x1 - cx : cx - fnl25_x0) + (fnl25_zs ? cz - fnl25_z0 : fnl25_z1 - cz));
+    w = fnl25_x1 - fnl25_x0;
+    q = num / w;
+    t0 = fnl25_up ? fnl25_yb - q : fnl25_ya + q;
+    if (fnl25_skip) {
+        return Bdc8_finish(t0, lim, 0x30, fnl25_lo, fnl25_hi);
+    }
+    a3 = fnl25_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl25_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl25_z1 - fnl25_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl25_zs ? ze - q3 : ze + q3;
+    }
+    return Bdc8_finish(t0, lim, 0x30, fnl25_lo, fnl25_hi);
+
+    }
@@ -2260 +3268,50 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 0xA, 0, 1, 1);
+        {
+        int fnl26_skip = (0);
+        s32 fnl26_lo = (lo);
+        s32 fnl26_hi = (hi);
+        s32 fnl26_ya = (ya);
+        s32 fnl26_yb = (yb);
+        s32 fnl26_x0 = (x0);
+        s32 fnl26_x1 = (x1);
+        s32 fnl26_z0 = (z0);
+        s32 fnl26_z1 = (z1);
+        s32 fnl26_mask = (0xA);
+        int fnl26_xs = (0);
+        int fnl26_zs = (1);
+        int fnl26_up = (1);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl26_xs ? 0xF0 : 0xF8, zo = fnl26_zs ? 0xFC : 0xF4;
+
+    if (Bdc8_near(fnl26_mask, fnl26_lo)) {
+        return Bdc8_step(fnl26_lo, fnl26_hi);
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl26_xs ? cx - xe : xe - cx;
+    a0 = fnl26_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl26_yb - fnl26_ya;
+    num = a2 * ((fnl26_xs ? fnl26_x1 - cx : cx - fnl26_x0) + (fnl26_zs ? cz - fnl26_z0 : fnl26_z1 - cz));
+    w = fnl26_x1 - fnl26_x0;
+    q = num / w;
+    t0 = fnl26_up ? fnl26_yb - q : fnl26_ya + q;
+    if (fnl26_skip) {
+        return Bdc8_finish(t0, lim, 0x30, fnl26_lo, fnl26_hi);
+    }
+    a3 = fnl26_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl26_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl26_z1 - fnl26_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl26_zs ? ze - q3 : ze + q3;
+    }
+    return Bdc8_finish(t0, lim, 0x30, fnl26_lo, fnl26_hi);
+
+    }
@@ -2262 +3319,50 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 9, 1, 1, 1);
+        {
+        int fnl27_skip = (0);
+        s32 fnl27_lo = (lo);
+        s32 fnl27_hi = (hi);
+        s32 fnl27_ya = (ya);
+        s32 fnl27_yb = (yb);
+        s32 fnl27_x0 = (x0);
+        s32 fnl27_x1 = (x1);
+        s32 fnl27_z0 = (z0);
+        s32 fnl27_z1 = (z1);
+        s32 fnl27_mask = (9);
+        int fnl27_xs = (1);
+        int fnl27_zs = (1);
+        int fnl27_up = (1);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl27_xs ? 0xF0 : 0xF8, zo = fnl27_zs ? 0xFC : 0xF4;
+
+    if (Bdc8_near(fnl27_mask, fnl27_lo)) {
+        return Bdc8_step(fnl27_lo, fnl27_hi);
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl27_xs ? cx - xe : xe - cx;
+    a0 = fnl27_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl27_yb - fnl27_ya;
+    num = a2 * ((fnl27_xs ? fnl27_x1 - cx : cx - fnl27_x0) + (fnl27_zs ? cz - fnl27_z0 : fnl27_z1 - cz));
+    w = fnl27_x1 - fnl27_x0;
+    q = num / w;
+    t0 = fnl27_up ? fnl27_yb - q : fnl27_ya + q;
+    if (fnl27_skip) {
+        return Bdc8_finish(t0, lim, 0x30, fnl27_lo, fnl27_hi);
+    }
+    a3 = fnl27_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl27_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl27_z1 - fnl27_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl27_zs ? ze - q3 : ze + q3;
+    }
+    return Bdc8_finish(t0, lim, 0x30, fnl27_lo, fnl27_hi);
+
+    }
```

### explicit-all-helper-control-flow

Expand all 170 helper sites recursively into the actual switch body, including the near predicate, clear stores, step/finish and ramp tails. This removes the baseline Bdc8 helper jals that have no target counterparts and exposes the target blockwise local lifetimes/frame allocation. Actual Map_edge_move/wall resolver calls stay opaque, in order; each argument is evaluated once before its helper body. No compiler flag/attribute or shared helper edit.

Individual link: 3810 / 281358 / 18480:9532. Physical linked words different: 4556.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2093 +2093,8 @@
-            Bdc8_clear();
+            {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
@@ -2096 +2103,18 @@
-        Bdc8_after(Map_edge_move(SPADP(0xC0), SPADP(0xC8), 1));
+        {
+        s32 fnl2_r = (Map_edge_move(SPADP(0xC0), SPADP(0xC8), 1));
+
+    if (fnl2_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+
+    }
@@ -2104 +2128,18 @@
-        Bdc8_after(Map_edge_move(SPADP(0xC0), SPADP(0xC8), 0));
+        {
+        s32 fnl4_r = (Map_edge_move(SPADP(0xC0), SPADP(0xC8), 0));
+
+    if (fnl4_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+
+    }
@@ -2116 +2157,8 @@
-            Bdc8_clear();
+            {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
@@ -2120 +2168,8 @@
-            Bdc8_clear();
+            {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
@@ -2130 +2185,8 @@
-        Bdc8_clear();
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
@@ -2139 +2201,13 @@
-        Bdc8_after_wall(Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), t - 4));
+        {
+        s32 fnl9_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), t - 4));
+
+    if (fnl9_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
@@ -2148 +2222,13 @@
-        Bdc8_after_wall(Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), t - 6));
+        {
+        s32 fnl10_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), t - 6));
+
+    if (fnl10_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
@@ -2159 +2245,18 @@
-        Bdc8_after(Map_wall_resolve_corner(SPADP(0xC0), t - 0x1C));
+        {
+        s32 fnl11_r = (Map_wall_resolve_corner(SPADP(0xC0), t - 0x1C));
+
+    if (fnl11_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+
+    }
@@ -2170 +2273,77 @@
-        return Bdc8_dwall(t, SPAD16S(0x126) + (d8 < 0 ? -d8 : d8), (dc < 0 ? -dc : dc) - SPAD16S(0x128), x0, x1, z0, z1, 1, 0, 8, 0);
+        {
+        u32 fnl13_t = (t);
+        s32 fnl13_a = (SPAD16S(0x126) + (d8 < 0 ? -d8 : d8));
+        s32 fnl13_b = ((dc < 0 ? -dc : dc) - SPAD16S(0x128));
+        s32 fnl13_x0 = (x0);
+        s32 fnl13_x1 = (x1);
+        s32 fnl13_z0 = (z0);
+        s32 fnl13_z1 = (z1);
+        s32 fnl13_m1 = (1);
+        s32 fnl13_w1 = (0);
+        s32 fnl13_m2 = (8);
+        s32 fnl13_w2 = (0);
+
+    s32 p1 = fnl13_a * (fnl13_x1 - fnl13_x0);
+    s32 p2 = fnl13_b * (fnl13_z1 - fnl13_z0);
+
+    if (p2 < p1) {
+        if ((SPAD8(0xFF) & fnl13_m1) != 0) {
+            {
+        s32 fnl14_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl13_w1));
+
+    if (fnl14_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    } else if (p1 < p2) {
+        if ((SPAD8(0xFF) & fnl13_m2) != 0) {
+            {
+        s32 fnl15_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl13_w2));
+
+    if (fnl15_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    }
+    {
+        u32 fnl16_t = (fnl13_t);
+
+    {
+        s32 fnl17_r = (Map_wall_resolve_diagonal(SPADP(0xC0), (s32)(fnl16_t >> 4) - 2));
+
+    if (fnl17_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+
+    }
+    return 1;
+
+    }
+
+    }
@@ -2180 +2359,77 @@
-        return Bdc8_dwall(t, (d8 < 0 ? -d8 : d8) - SPAD16S(0x124), (dc < 0 ? -dc : dc) - SPAD16S(0x128), x0, x1, z0, z1, 2, 0, 8, 1);
+        {
+        u32 fnl19_t = (t);
+        s32 fnl19_a = ((d8 < 0 ? -d8 : d8) - SPAD16S(0x124));
+        s32 fnl19_b = ((dc < 0 ? -dc : dc) - SPAD16S(0x128));
+        s32 fnl19_x0 = (x0);
+        s32 fnl19_x1 = (x1);
+        s32 fnl19_z0 = (z0);
+        s32 fnl19_z1 = (z1);
+        s32 fnl19_m1 = (2);
+        s32 fnl19_w1 = (0);
+        s32 fnl19_m2 = (8);
+        s32 fnl19_w2 = (1);
+
+    s32 p1 = fnl19_a * (fnl19_x1 - fnl19_x0);
+    s32 p2 = fnl19_b * (fnl19_z1 - fnl19_z0);
+
+    if (p2 < p1) {
+        if ((SPAD8(0xFF) & fnl19_m1) != 0) {
+            {
+        s32 fnl20_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl19_w1));
+
+    if (fnl20_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    } else if (p1 < p2) {
+        if ((SPAD8(0xFF) & fnl19_m2) != 0) {
+            {
+        s32 fnl21_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl19_w2));
+
+    if (fnl21_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    }
+    {
+        u32 fnl22_t = (fnl19_t);
+
+    {
+        s32 fnl23_r = (Map_wall_resolve_diagonal(SPADP(0xC0), (s32)(fnl22_t >> 4) - 2));
+
+    if (fnl23_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+
+    }
+    return 1;
+
+    }
+
+    }
@@ -2190 +2445,77 @@
-        return Bdc8_dwall(t, SPAD16S(0x126) + (d8 < 0 ? -d8 : d8), SPAD16S(0x12A) + (dc < 0 ? -dc : dc), x0, x1, z0, z1, 1, 1, 4, 0);
+        {
+        u32 fnl25_t = (t);
+        s32 fnl25_a = (SPAD16S(0x126) + (d8 < 0 ? -d8 : d8));
+        s32 fnl25_b = (SPAD16S(0x12A) + (dc < 0 ? -dc : dc));
+        s32 fnl25_x0 = (x0);
+        s32 fnl25_x1 = (x1);
+        s32 fnl25_z0 = (z0);
+        s32 fnl25_z1 = (z1);
+        s32 fnl25_m1 = (1);
+        s32 fnl25_w1 = (1);
+        s32 fnl25_m2 = (4);
+        s32 fnl25_w2 = (0);
+
+    s32 p1 = fnl25_a * (fnl25_x1 - fnl25_x0);
+    s32 p2 = fnl25_b * (fnl25_z1 - fnl25_z0);
+
+    if (p2 < p1) {
+        if ((SPAD8(0xFF) & fnl25_m1) != 0) {
+            {
+        s32 fnl26_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl25_w1));
+
+    if (fnl26_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    } else if (p1 < p2) {
+        if ((SPAD8(0xFF) & fnl25_m2) != 0) {
+            {
+        s32 fnl27_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl25_w2));
+
+    if (fnl27_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    }
+    {
+        u32 fnl28_t = (fnl25_t);
+
+    {
+        s32 fnl29_r = (Map_wall_resolve_diagonal(SPADP(0xC0), (s32)(fnl28_t >> 4) - 2));
+
+    if (fnl29_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+
+    }
+    return 1;
+
+    }
+
+    }
@@ -2200 +2531,77 @@
-        return Bdc8_dwall(t, SPAD16S(0x126) + (d8 < 0 ? -d8 : d8), (dc < 0 ? -dc : dc) - SPAD16S(0x128), x0, x1, z0, z1, 2, 1, 4, 1);
+        {
+        u32 fnl31_t = (t);
+        s32 fnl31_a = (SPAD16S(0x126) + (d8 < 0 ? -d8 : d8));
+        s32 fnl31_b = ((dc < 0 ? -dc : dc) - SPAD16S(0x128));
+        s32 fnl31_x0 = (x0);
+        s32 fnl31_x1 = (x1);
+        s32 fnl31_z0 = (z0);
+        s32 fnl31_z1 = (z1);
+        s32 fnl31_m1 = (2);
+        s32 fnl31_w1 = (1);
+        s32 fnl31_m2 = (4);
+        s32 fnl31_w2 = (1);
+
+    s32 p1 = fnl31_a * (fnl31_x1 - fnl31_x0);
+    s32 p2 = fnl31_b * (fnl31_z1 - fnl31_z0);
+
+    if (p2 < p1) {
+        if ((SPAD8(0xFF) & fnl31_m1) != 0) {
+            {
+        s32 fnl32_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl31_w1));
+
+    if (fnl32_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    } else if (p1 < p2) {
+        if ((SPAD8(0xFF) & fnl31_m2) != 0) {
+            {
+        s32 fnl33_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl31_w2));
+
+    if (fnl33_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    }
+    {
+        u32 fnl34_t = (fnl31_t);
+
+    {
+        s32 fnl35_r = (Map_wall_resolve_diagonal(SPADP(0xC0), (s32)(fnl34_t >> 4) - 2));
+
+    if (fnl35_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+
+    }
+    return 1;
+
+    }
+
+    }
@@ -2212 +2619,24 @@
-            return Bdc8_ff14(t);
+            {
+        u32 fnl37_t = (t);
+
+    {
+        s32 fnl38_r = (Map_wall_resolve_diagonal(SPADP(0xC0), (s32)(fnl37_t >> 4) - 2));
+
+    if (fnl38_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+
+    }
+    return 1;
+
+    }
@@ -2218 +2648,94 @@
-        return Bdc8_slope(lo, hi, ya, yb, z0, z1, 8, 1, 1);
+        {
+        s32 fnl40_lo = (lo);
+        s32 fnl40_hi = (hi);
+        s32 fnl40_ya = (ya);
+        s32 fnl40_yb = (yb);
+        s32 fnl40_c0 = (z0);
+        s32 fnl40_c1 = (z1);
+        s32 fnl40_mask = (8);
+        int fnl40_z = (1);
+        int fnl40_sg = (1);
+
+    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
+    s32 eo;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl40_mask)) != 0 && SPAD16S(0xC2) - (fnl40_lo) < 0x20)) {
+        {
+        s32 fnl42_lo = (fnl40_lo);
+        s32 fnl42_hi = (fnl40_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl42_lo < cy) || !(cy < fnl42_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl42_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    s = fnl40_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a2 = fnl40_c1 - fnl40_c0;
+    q = ((fnl40_yb - fnl40_ya) * s) / a2;
+    c = fnl40_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl40_ya - q;
+    t1 = fnl40_yb - a3;
+    v = fnl40_sg > 0 ? fnl40_c1 - c : c - fnl40_c0;
+    q2 = (t1 * v) / a2;
+    eo = fnl40_z ? (fnl40_sg > 0 ? 0xF4 : 0xFC) : (fnl40_sg > 0 ? 0xF0 : 0xF8);
+    e = SPAD16S(eo);
+    lim = fnl40_sg > 0 ? c - e : e - c;
+    t0 = a3 + q2;
+    if (t0 < fnl40_ya) {
+        t0 = fnl40_ya;
+    }
+    q3 = (a2 * (fnl40_yb - SPAD16S(0xC2))) / t1;
+    if (q3 > 0) {
+        SPAD16(eo) = fnl40_sg > 0 ? e + q3 : e - q3;
+    }
+    {
+        s32 fnl43_y = (t0);
+        s32 fnl43_lim = (lim);
+        s32 fnl43_flag = (fnl40_z ? 0x20 : 0x10);
+        s32 fnl43_lo = (fnl40_lo);
+        s32 fnl43_hi = (fnl40_hi);
+
+    s32 cy;
+
+    fnl43_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl43_y < cy) || !(cy < fnl43_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl43_y < 0x20 && cy - fnl43_lo < fnl43_lim) {
+        SPAD16(0xC2) = fnl43_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl43_y;
+    SPAD16(0xFA) = fnl43_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl43_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2220 +2743,94 @@
-        return Bdc8_slope(lo, hi, ya, yb, z0, z1, 4, 1, -1);
+        {
+        s32 fnl45_lo = (lo);
+        s32 fnl45_hi = (hi);
+        s32 fnl45_ya = (ya);
+        s32 fnl45_yb = (yb);
+        s32 fnl45_c0 = (z0);
+        s32 fnl45_c1 = (z1);
+        s32 fnl45_mask = (4);
+        int fnl45_z = (1);
+        int fnl45_sg = (-1);
+
+    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
+    s32 eo;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl45_mask)) != 0 && SPAD16S(0xC2) - (fnl45_lo) < 0x20)) {
+        {
+        s32 fnl47_lo = (fnl45_lo);
+        s32 fnl47_hi = (fnl45_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl47_lo < cy) || !(cy < fnl47_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl47_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    s = fnl45_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a2 = fnl45_c1 - fnl45_c0;
+    q = ((fnl45_yb - fnl45_ya) * s) / a2;
+    c = fnl45_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl45_ya - q;
+    t1 = fnl45_yb - a3;
+    v = fnl45_sg > 0 ? fnl45_c1 - c : c - fnl45_c0;
+    q2 = (t1 * v) / a2;
+    eo = fnl45_z ? (fnl45_sg > 0 ? 0xF4 : 0xFC) : (fnl45_sg > 0 ? 0xF0 : 0xF8);
+    e = SPAD16S(eo);
+    lim = fnl45_sg > 0 ? c - e : e - c;
+    t0 = a3 + q2;
+    if (t0 < fnl45_ya) {
+        t0 = fnl45_ya;
+    }
+    q3 = (a2 * (fnl45_yb - SPAD16S(0xC2))) / t1;
+    if (q3 > 0) {
+        SPAD16(eo) = fnl45_sg > 0 ? e + q3 : e - q3;
+    }
+    {
+        s32 fnl48_y = (t0);
+        s32 fnl48_lim = (lim);
+        s32 fnl48_flag = (fnl45_z ? 0x20 : 0x10);
+        s32 fnl48_lo = (fnl45_lo);
+        s32 fnl48_hi = (fnl45_hi);
+
+    s32 cy;
+
+    fnl48_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl48_y < cy) || !(cy < fnl48_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl48_y < 0x20 && cy - fnl48_lo < fnl48_lim) {
+        SPAD16(0xC2) = fnl48_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl48_y;
+    SPAD16(0xFA) = fnl48_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl48_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2222 +2838,94 @@
-        return Bdc8_slope(lo, hi, ya, yb, x0, x1, 1, 0, -1);
+        {
+        s32 fnl50_lo = (lo);
+        s32 fnl50_hi = (hi);
+        s32 fnl50_ya = (ya);
+        s32 fnl50_yb = (yb);
+        s32 fnl50_c0 = (x0);
+        s32 fnl50_c1 = (x1);
+        s32 fnl50_mask = (1);
+        int fnl50_z = (0);
+        int fnl50_sg = (-1);
+
+    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
+    s32 eo;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl50_mask)) != 0 && SPAD16S(0xC2) - (fnl50_lo) < 0x20)) {
+        {
+        s32 fnl52_lo = (fnl50_lo);
+        s32 fnl52_hi = (fnl50_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl52_lo < cy) || !(cy < fnl52_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl52_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    s = fnl50_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a2 = fnl50_c1 - fnl50_c0;
+    q = ((fnl50_yb - fnl50_ya) * s) / a2;
+    c = fnl50_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl50_ya - q;
+    t1 = fnl50_yb - a3;
+    v = fnl50_sg > 0 ? fnl50_c1 - c : c - fnl50_c0;
+    q2 = (t1 * v) / a2;
+    eo = fnl50_z ? (fnl50_sg > 0 ? 0xF4 : 0xFC) : (fnl50_sg > 0 ? 0xF0 : 0xF8);
+    e = SPAD16S(eo);
+    lim = fnl50_sg > 0 ? c - e : e - c;
+    t0 = a3 + q2;
+    if (t0 < fnl50_ya) {
+        t0 = fnl50_ya;
+    }
+    q3 = (a2 * (fnl50_yb - SPAD16S(0xC2))) / t1;
+    if (q3 > 0) {
+        SPAD16(eo) = fnl50_sg > 0 ? e + q3 : e - q3;
+    }
+    {
+        s32 fnl53_y = (t0);
+        s32 fnl53_lim = (lim);
+        s32 fnl53_flag = (fnl50_z ? 0x20 : 0x10);
+        s32 fnl53_lo = (fnl50_lo);
+        s32 fnl53_hi = (fnl50_hi);
+
+    s32 cy;
+
+    fnl53_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl53_y < cy) || !(cy < fnl53_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl53_y < 0x20 && cy - fnl53_lo < fnl53_lim) {
+        SPAD16(0xC2) = fnl53_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl53_y;
+    SPAD16(0xFA) = fnl53_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl53_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2224 +2933,94 @@
-        return Bdc8_slope(lo, hi, ya, yb, x0, x1, 2, 0, 1);
+        {
+        s32 fnl55_lo = (lo);
+        s32 fnl55_hi = (hi);
+        s32 fnl55_ya = (ya);
+        s32 fnl55_yb = (yb);
+        s32 fnl55_c0 = (x0);
+        s32 fnl55_c1 = (x1);
+        s32 fnl55_mask = (2);
+        int fnl55_z = (0);
+        int fnl55_sg = (1);
+
+    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
+    s32 eo;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl55_mask)) != 0 && SPAD16S(0xC2) - (fnl55_lo) < 0x20)) {
+        {
+        s32 fnl57_lo = (fnl55_lo);
+        s32 fnl57_hi = (fnl55_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl57_lo < cy) || !(cy < fnl57_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl57_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    s = fnl55_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a2 = fnl55_c1 - fnl55_c0;
+    q = ((fnl55_yb - fnl55_ya) * s) / a2;
+    c = fnl55_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl55_ya - q;
+    t1 = fnl55_yb - a3;
+    v = fnl55_sg > 0 ? fnl55_c1 - c : c - fnl55_c0;
+    q2 = (t1 * v) / a2;
+    eo = fnl55_z ? (fnl55_sg > 0 ? 0xF4 : 0xFC) : (fnl55_sg > 0 ? 0xF0 : 0xF8);
+    e = SPAD16S(eo);
+    lim = fnl55_sg > 0 ? c - e : e - c;
+    t0 = a3 + q2;
+    if (t0 < fnl55_ya) {
+        t0 = fnl55_ya;
+    }
+    q3 = (a2 * (fnl55_yb - SPAD16S(0xC2))) / t1;
+    if (q3 > 0) {
+        SPAD16(eo) = fnl55_sg > 0 ? e + q3 : e - q3;
+    }
+    {
+        s32 fnl58_y = (t0);
+        s32 fnl58_lim = (lim);
+        s32 fnl58_flag = (fnl55_z ? 0x20 : 0x10);
+        s32 fnl58_lo = (fnl55_lo);
+        s32 fnl58_hi = (fnl55_hi);
+
+    s32 cy;
+
+    fnl58_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl58_y < cy) || !(cy < fnl58_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl58_y < 0x20 && cy - fnl58_lo < fnl58_lim) {
+        SPAD16(0xC2) = fnl58_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl58_y;
+    SPAD16(0xFA) = fnl58_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl58_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2226 +3028,91 @@
-        return Bdc8_mid(lo, hi, ya, yb, z0, z1, 1);
+        {
+        s32 fnl60_lo = (lo);
+        s32 fnl60_hi = (hi);
+        s32 fnl60_ya = (ya);
+        s32 fnl60_yb = (yb);
+        s32 fnl60_c0 = (z0);
+        s32 fnl60_c1 = (z1);
+        int fnl60_z = (1);
+
+    s32 s, a1, q, a3, a0, c, t0, n, lim;
+
+    s = fnl60_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a1 = fnl60_c1 - fnl60_c0;
+    q = ((fnl60_yb - fnl60_ya) * s) / a1;
+    c = fnl60_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl60_ya + (fnl60_ya - fnl60_yb - q);
+    a0 = fnl60_yb - a3;
+    if (fnl60_z ? c < fnl60_c0 + a1 / 2 : fnl60_c0 + a1 / 2 < c) {
+        t0 = a3 + (a0 * (fnl60_z ? fnl60_c1 - c : c - fnl60_c0)) / a1;
+        if (t0 < fnl60_ya) {
+            t0 = fnl60_ya;
+        }
+        n = (a1 * (fnl60_yb - SPAD16S(0xC2))) / a0;
+        if (fnl60_z) {
+            if (n > 0) {
+                SPAD16(0xF4) = SPAD16(0xF4) + n;
+            }
+            lim = c - SPAD16S(0xF4);
+        } else {
+            if (n > 0) {
+                SPAD16(0xF8) = SPAD16(0xF8) - n;
+            }
+            lim = SPAD16S(0xF8) - SPAD16S(0xC0);
+        }
+    } else {
+        t0 = a3 + (a0 * (fnl60_z ? c - fnl60_c0 : fnl60_c1 - c)) / a1;
+        if (t0 < fnl60_ya) {
+            t0 = fnl60_ya;
+        }
+        n = (a1 * (fnl60_yb - SPAD16S(0xC2))) / a0;
+        if (fnl60_z) {
+            if (n > 0) {
+                SPAD16(0xFC) = SPAD16(0xFC) - n;
+            }
+            lim = SPAD16S(0xFC) - c;
+        } else {
+            if (n > 0) {
+                SPAD16(0xF0) = SPAD16(0xF0) + n;
+            }
+            lim = SPAD16S(0xC0) - SPAD16S(0xF0);
+        }
+    }
+    {
+        s32 fnl61_y = (t0);
+        s32 fnl61_lim = (lim);
+        s32 fnl61_flag = (fnl60_z ? 0x20 : 0x10);
+        s32 fnl61_lo = (fnl60_lo);
+        s32 fnl61_hi = (fnl60_hi);
+
+    s32 cy;
+
+    fnl61_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl61_y < cy) || !(cy < fnl61_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl61_y < 0x20 && cy - fnl61_lo < fnl61_lim) {
+        SPAD16(0xC2) = fnl61_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl61_y;
+    SPAD16(0xFA) = fnl61_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl61_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2228 +3120,91 @@
-        return Bdc8_mid(lo, hi, ya, yb, x0, x1, 0);
+        {
+        s32 fnl63_lo = (lo);
+        s32 fnl63_hi = (hi);
+        s32 fnl63_ya = (ya);
+        s32 fnl63_yb = (yb);
+        s32 fnl63_c0 = (x0);
+        s32 fnl63_c1 = (x1);
+        int fnl63_z = (0);
+
+    s32 s, a1, q, a3, a0, c, t0, n, lim;
+
+    s = fnl63_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a1 = fnl63_c1 - fnl63_c0;
+    q = ((fnl63_yb - fnl63_ya) * s) / a1;
+    c = fnl63_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl63_ya + (fnl63_ya - fnl63_yb - q);
+    a0 = fnl63_yb - a3;
+    if (fnl63_z ? c < fnl63_c0 + a1 / 2 : fnl63_c0 + a1 / 2 < c) {
+        t0 = a3 + (a0 * (fnl63_z ? fnl63_c1 - c : c - fnl63_c0)) / a1;
+        if (t0 < fnl63_ya) {
+            t0 = fnl63_ya;
+        }
+        n = (a1 * (fnl63_yb - SPAD16S(0xC2))) / a0;
+        if (fnl63_z) {
+            if (n > 0) {
+                SPAD16(0xF4) = SPAD16(0xF4) + n;
+            }
+            lim = c - SPAD16S(0xF4);
+        } else {
+            if (n > 0) {
+                SPAD16(0xF8) = SPAD16(0xF8) - n;
+            }
+            lim = SPAD16S(0xF8) - SPAD16S(0xC0);
+        }
+    } else {
+        t0 = a3 + (a0 * (fnl63_z ? c - fnl63_c0 : fnl63_c1 - c)) / a1;
+        if (t0 < fnl63_ya) {
+            t0 = fnl63_ya;
+        }
+        n = (a1 * (fnl63_yb - SPAD16S(0xC2))) / a0;
+        if (fnl63_z) {
+            if (n > 0) {
+                SPAD16(0xFC) = SPAD16(0xFC) - n;
+            }
+            lim = SPAD16S(0xFC) - c;
+        } else {
+            if (n > 0) {
+                SPAD16(0xF0) = SPAD16(0xF0) + n;
+            }
+            lim = SPAD16S(0xC0) - SPAD16S(0xF0);
+        }
+    }
+    {
+        s32 fnl64_y = (t0);
+        s32 fnl64_lim = (lim);
+        s32 fnl64_flag = (fnl63_z ? 0x20 : 0x10);
+        s32 fnl64_lo = (fnl63_lo);
+        s32 fnl64_hi = (fnl63_hi);
+
+    s32 cy;
+
+    fnl64_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl64_y < cy) || !(cy < fnl64_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl64_y < 0x20 && cy - fnl64_lo < fnl64_lim) {
+        SPAD16(0xC2) = fnl64_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl64_y;
+    SPAD16(0xFA) = fnl64_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl64_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2230 +3212,203 @@
-        return Bdc8_diag14(lo, hi, ya, yb, x0, x1, z0, z1);
+        {
+        s32 fnl66_lo = (lo);
+        s32 fnl66_hi = (hi);
+        s32 fnl66_ya = (ya);
+        s32 fnl66_yb = (yb);
+        s32 fnl66_x0 = (x0);
+        s32 fnl66_x1 = (x1);
+        s32 fnl66_z0 = (z0);
+        s32 fnl66_z1 = (z1);
+
+    s32 cz = SPAD16S(0xC4);
+    s32 w = fnl66_x1 - fnl66_x0, s1 = cz - fnl66_z0, a2 = fnl66_z1 - fnl66_z0;
+    s32 p1 = (s1 * w) / a2;
+    s32 p2 = ((fnl66_z1 - cz) * w) / a2;
+    s32 cx = SPAD16S(0xC0);
+    s32 a3 = fnl66_ya + (fnl66_ya - fnl66_yb);
+    s32 sel = ((cx < fnl66_x0 + p1) << 1) | (cx < fnl66_x0 + p2);
+    s32 v1 = fnl66_yb - a3, q, n, t0, a1;
+
+    switch (sel) {
+    case 0:
+        q = (v1 * (cx - fnl66_x0)) / w;
+        n = (w * (fnl66_yb - SPAD16S(0xC2))) / v1;
+        t0 = a3 + q;
+        if (n > 0) {
+            SPAD16(0xF8) = SPAD16(0xF8) - n;
+        }
+        a1 = SPAD16S(0xF8) - SPAD16S(0xC4);
+        {
+        s32 fnl67_y = (t0);
+        s32 fnl67_lim = (a1);
+        s32 fnl67_flag = (0x10);
+        s32 fnl67_lo = (fnl66_lo);
+        s32 fnl67_hi = (fnl66_hi);
+
+    s32 cy;
+
+    fnl67_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl67_y < cy) || !(cy < fnl67_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl67_y < 0x20 && cy - fnl67_lo < fnl67_lim) {
+        SPAD16(0xC2) = fnl67_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl67_y;
+    SPAD16(0xFA) = fnl67_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl67_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    case 1:
+        q = (v1 * (fnl66_z1 - cz)) / a2;
+        n = (a2 * (fnl66_yb - SPAD16S(0xC2))) / v1;
+        t0 = a3 + q;
+        if (n > 0) {
+            SPAD16(0xF4) = SPAD16(0xF4) + n;
+        }
+        a1 = cz - SPAD16S(0xF4);
+        {
+        s32 fnl69_y = (t0);
+        s32 fnl69_lim = (a1);
+        s32 fnl69_flag = (0x20);
+        s32 fnl69_lo = (fnl66_lo);
+        s32 fnl69_hi = (fnl66_hi);
+
+    s32 cy;
+
+    fnl69_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl69_y < cy) || !(cy < fnl69_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl69_y < 0x20 && cy - fnl69_lo < fnl69_lim) {
+        SPAD16(0xC2) = fnl69_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl69_y;
+    SPAD16(0xFA) = fnl69_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl69_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    case 2:
+        q = (v1 * s1) / a2;
+        n = (a2 * (fnl66_yb - SPAD16S(0xC2))) / v1;
+        t0 = a3 + q;
+        if (n > 0) {
+            SPAD16(0xFC) = SPAD16(0xFC) - n;
+        }
+        a1 = cz + SPAD16S(0xFC);
+        {
+        s32 fnl71_y = (t0);
+        s32 fnl71_lim = (a1);
+        s32 fnl71_flag = (0x20);
+        s32 fnl71_lo = (fnl66_lo);
+        s32 fnl71_hi = (fnl66_hi);
+
+    s32 cy;
+
+    fnl71_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl71_y < cy) || !(cy < fnl71_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl71_y < 0x20 && cy - fnl71_lo < fnl71_lim) {
+        SPAD16(0xC2) = fnl71_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl71_y;
+    SPAD16(0xFA) = fnl71_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl71_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    default:
+        q = (v1 * (fnl66_x1 - cx)) / w;
+        n = (w * (fnl66_yb - SPAD16S(0xC2))) / v1;
+        t0 = a3 + q;
+        if (n > 0) {
+            SPAD16(0xF0) = SPAD16(0xF0) + n;
+        }
+        a1 = SPAD16S(0xC0) - SPAD16S(0xF0);
+        {
+        s32 fnl73_y = (t0);
+        s32 fnl73_lim = (a1);
+        s32 fnl73_flag = (0x10);
+        s32 fnl73_lo = (fnl66_lo);
+        s32 fnl73_hi = (fnl66_hi);
+
+    s32 cy;
+
+    fnl73_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl73_y < cy) || !(cy < fnl73_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl73_y < 0x20 && cy - fnl73_lo < fnl73_lim) {
+        SPAD16(0xC2) = fnl73_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl73_y;
+    SPAD16(0xFA) = fnl73_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl73_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+
+    }
@@ -2232 +3416,44 @@
-        return Bdc8_ramp(lo, ya, yb, z0, z1, 1, 1);
+        {
+        s32 fnl75_lo = (lo);
+        s32 fnl75_ya = (ya);
+        s32 fnl75_yb = (yb);
+        s32 fnl75_c0 = (z0);
+        s32 fnl75_c1 = (z1);
+        int fnl75_z = (1);
+        int fnl75_far = (1);
+
+    s32 s = fnl75_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s32 den = fnl75_c1 - fnl75_c0;
+    s32 a3 = fnl75_ya + ((fnl75_yb - fnl75_ya) * s) / den;
+    s32 c = fnl75_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = fnl75_far ? fnl75_c1 - c : c - fnl75_c0;
+    s32 t0 = a3 + ((fnl75_yb - a3) * v) / den;
+
+    if (fnl75_yb < t0) {
+        t0 = fnl75_yb;
+    }
+    {
+        s32 fnl76_y = (t0);
+        s32 fnl76_lo = (fnl75_lo);
+
+    s32 cy;
+
+    fnl76_y -= SPAD16S(0x12C);
+    cy = SPAD16S(0xC2);
+    if (!(fnl76_lo < cy) || !(cy < fnl76_y)) {
+        return 0;
+    }
+    SPAD16(0xC2) = fnl76_y + 1;
+    {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    return 1;
+
+    }
+
+    }
@@ -2234 +3461,44 @@
-        return Bdc8_ramp(lo, ya, yb, z0, z1, 1, 0);
+        {
+        s32 fnl78_lo = (lo);
+        s32 fnl78_ya = (ya);
+        s32 fnl78_yb = (yb);
+        s32 fnl78_c0 = (z0);
+        s32 fnl78_c1 = (z1);
+        int fnl78_z = (1);
+        int fnl78_far = (0);
+
+    s32 s = fnl78_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s32 den = fnl78_c1 - fnl78_c0;
+    s32 a3 = fnl78_ya + ((fnl78_yb - fnl78_ya) * s) / den;
+    s32 c = fnl78_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = fnl78_far ? fnl78_c1 - c : c - fnl78_c0;
+    s32 t0 = a3 + ((fnl78_yb - a3) * v) / den;
+
+    if (fnl78_yb < t0) {
+        t0 = fnl78_yb;
+    }
+    {
+        s32 fnl79_y = (t0);
+        s32 fnl79_lo = (fnl78_lo);
+
+    s32 cy;
+
+    fnl79_y -= SPAD16S(0x12C);
+    cy = SPAD16S(0xC2);
+    if (!(fnl79_lo < cy) || !(cy < fnl79_y)) {
+        return 0;
+    }
+    SPAD16(0xC2) = fnl79_y + 1;
+    {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    return 1;
+
+    }
+
+    }
@@ -2236 +3506,44 @@
-        return Bdc8_ramp(lo, ya, yb, x0, x1, 0, 0);
+        {
+        s32 fnl81_lo = (lo);
+        s32 fnl81_ya = (ya);
+        s32 fnl81_yb = (yb);
+        s32 fnl81_c0 = (x0);
+        s32 fnl81_c1 = (x1);
+        int fnl81_z = (0);
+        int fnl81_far = (0);
+
+    s32 s = fnl81_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s32 den = fnl81_c1 - fnl81_c0;
+    s32 a3 = fnl81_ya + ((fnl81_yb - fnl81_ya) * s) / den;
+    s32 c = fnl81_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = fnl81_far ? fnl81_c1 - c : c - fnl81_c0;
+    s32 t0 = a3 + ((fnl81_yb - a3) * v) / den;
+
+    if (fnl81_yb < t0) {
+        t0 = fnl81_yb;
+    }
+    {
+        s32 fnl82_y = (t0);
+        s32 fnl82_lo = (fnl81_lo);
+
+    s32 cy;
+
+    fnl82_y -= SPAD16S(0x12C);
+    cy = SPAD16S(0xC2);
+    if (!(fnl82_lo < cy) || !(cy < fnl82_y)) {
+        return 0;
+    }
+    SPAD16(0xC2) = fnl82_y + 1;
+    {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    return 1;
+
+    }
+
+    }
@@ -2238 +3551,44 @@
-        return Bdc8_ramp(lo, ya, yb, x0, x1, 0, 1);
+        {
+        s32 fnl84_lo = (lo);
+        s32 fnl84_ya = (ya);
+        s32 fnl84_yb = (yb);
+        s32 fnl84_c0 = (x0);
+        s32 fnl84_c1 = (x1);
+        int fnl84_z = (0);
+        int fnl84_far = (1);
+
+    s32 s = fnl84_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s32 den = fnl84_c1 - fnl84_c0;
+    s32 a3 = fnl84_ya + ((fnl84_yb - fnl84_ya) * s) / den;
+    s32 c = fnl84_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = fnl84_far ? fnl84_c1 - c : c - fnl84_c0;
+    s32 t0 = a3 + ((fnl84_yb - a3) * v) / den;
+
+    if (fnl84_yb < t0) {
+        t0 = fnl84_yb;
+    }
+    {
+        s32 fnl85_y = (t0);
+        s32 fnl85_lo = (fnl84_lo);
+
+    s32 cy;
+
+    fnl85_y -= SPAD16S(0x12C);
+    cy = SPAD16S(0xC2);
+    if (!(fnl85_lo < cy) || !(cy < fnl85_y)) {
+        return 0;
+    }
+    SPAD16(0xC2) = fnl85_y + 1;
+    {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    return 1;
+
+    }
+
+    }
@@ -2240 +3596,141 @@
-        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 9, 0, 0, 0);
+        {
+        int fnl87_skip = (1);
+        s32 fnl87_lo = (lo);
+        s32 fnl87_hi = (hi);
+        s32 fnl87_ya = (ya);
+        s32 fnl87_yb = (yb);
+        s32 fnl87_x0 = (x0);
+        s32 fnl87_x1 = (x1);
+        s32 fnl87_z0 = (z0);
+        s32 fnl87_z1 = (z1);
+        s32 fnl87_mask = (9);
+        int fnl87_xs = (0);
+        int fnl87_zs = (0);
+        int fnl87_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl87_xs ? 0xF0 : 0xF8, zo = fnl87_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl87_mask)) != 0 && SPAD16S(0xC2) - (fnl87_lo) < 0x20)) {
+        {
+        s32 fnl89_lo = (fnl87_lo);
+        s32 fnl89_hi = (fnl87_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl89_lo < cy) || !(cy < fnl89_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl89_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl87_xs ? cx - xe : xe - cx;
+    a0 = fnl87_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl87_yb - fnl87_ya;
+    num = a2 * ((fnl87_xs ? fnl87_x1 - cx : cx - fnl87_x0) + (fnl87_zs ? cz - fnl87_z0 : fnl87_z1 - cz));
+    w = fnl87_x1 - fnl87_x0;
+    q = num / w;
+    t0 = fnl87_up ? fnl87_yb - q : fnl87_ya + q;
+    if (fnl87_skip) {
+        {
+        s32 fnl90_y = (t0);
+        s32 fnl90_lim = (lim);
+        s32 fnl90_flag = (0x30);
+        s32 fnl90_lo = (fnl87_lo);
+        s32 fnl90_hi = (fnl87_hi);
+
+    s32 cy;
+
+    fnl90_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl90_y < cy) || !(cy < fnl90_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl90_y < 0x20 && cy - fnl90_lo < fnl90_lim) {
+        SPAD16(0xC2) = fnl90_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl90_y;
+    SPAD16(0xFA) = fnl90_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl90_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+    a3 = fnl87_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl87_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl87_z1 - fnl87_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl87_zs ? ze - q3 : ze + q3;
+    }
+    {
+        s32 fnl92_y = (t0);
+        s32 fnl92_lim = (lim);
+        s32 fnl92_flag = (0x30);
+        s32 fnl92_lo = (fnl87_lo);
+        s32 fnl92_hi = (fnl87_hi);
+
+    s32 cy;
+
+    fnl92_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl92_y < cy) || !(cy < fnl92_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl92_y < 0x20 && cy - fnl92_lo < fnl92_lim) {
+        SPAD16(0xC2) = fnl92_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl92_y;
+    SPAD16(0xFA) = fnl92_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl92_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2242 +3738,141 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 9, 0, 0, 0);
+        {
+        int fnl94_skip = (0);
+        s32 fnl94_lo = (lo);
+        s32 fnl94_hi = (hi);
+        s32 fnl94_ya = (ya);
+        s32 fnl94_yb = (yb);
+        s32 fnl94_x0 = (x0);
+        s32 fnl94_x1 = (x1);
+        s32 fnl94_z0 = (z0);
+        s32 fnl94_z1 = (z1);
+        s32 fnl94_mask = (9);
+        int fnl94_xs = (0);
+        int fnl94_zs = (0);
+        int fnl94_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl94_xs ? 0xF0 : 0xF8, zo = fnl94_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl94_mask)) != 0 && SPAD16S(0xC2) - (fnl94_lo) < 0x20)) {
+        {
+        s32 fnl96_lo = (fnl94_lo);
+        s32 fnl96_hi = (fnl94_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl96_lo < cy) || !(cy < fnl96_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl96_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl94_xs ? cx - xe : xe - cx;
+    a0 = fnl94_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl94_yb - fnl94_ya;
+    num = a2 * ((fnl94_xs ? fnl94_x1 - cx : cx - fnl94_x0) + (fnl94_zs ? cz - fnl94_z0 : fnl94_z1 - cz));
+    w = fnl94_x1 - fnl94_x0;
+    q = num / w;
+    t0 = fnl94_up ? fnl94_yb - q : fnl94_ya + q;
+    if (fnl94_skip) {
+        {
+        s32 fnl97_y = (t0);
+        s32 fnl97_lim = (lim);
+        s32 fnl97_flag = (0x30);
+        s32 fnl97_lo = (fnl94_lo);
+        s32 fnl97_hi = (fnl94_hi);
+
+    s32 cy;
+
+    fnl97_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl97_y < cy) || !(cy < fnl97_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl97_y < 0x20 && cy - fnl97_lo < fnl97_lim) {
+        SPAD16(0xC2) = fnl97_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl97_y;
+    SPAD16(0xFA) = fnl97_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl97_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+    a3 = fnl94_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl94_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl94_z1 - fnl94_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl94_zs ? ze - q3 : ze + q3;
+    }
+    {
+        s32 fnl99_y = (t0);
+        s32 fnl99_lim = (lim);
+        s32 fnl99_flag = (0x30);
+        s32 fnl99_lo = (fnl94_lo);
+        s32 fnl99_hi = (fnl94_hi);
+
+    s32 cy;
+
+    fnl99_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl99_y < cy) || !(cy < fnl99_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl99_y < 0x20 && cy - fnl99_lo < fnl99_lim) {
+        SPAD16(0xC2) = fnl99_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl99_y;
+    SPAD16(0xFA) = fnl99_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl99_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2244 +3880,141 @@
-        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 0xA, 1, 0, 0);
+        {
+        int fnl101_skip = (1);
+        s32 fnl101_lo = (lo);
+        s32 fnl101_hi = (hi);
+        s32 fnl101_ya = (ya);
+        s32 fnl101_yb = (yb);
+        s32 fnl101_x0 = (x0);
+        s32 fnl101_x1 = (x1);
+        s32 fnl101_z0 = (z0);
+        s32 fnl101_z1 = (z1);
+        s32 fnl101_mask = (0xA);
+        int fnl101_xs = (1);
+        int fnl101_zs = (0);
+        int fnl101_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl101_xs ? 0xF0 : 0xF8, zo = fnl101_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl101_mask)) != 0 && SPAD16S(0xC2) - (fnl101_lo) < 0x20)) {
+        {
+        s32 fnl103_lo = (fnl101_lo);
+        s32 fnl103_hi = (fnl101_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl103_lo < cy) || !(cy < fnl103_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl103_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl101_xs ? cx - xe : xe - cx;
+    a0 = fnl101_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl101_yb - fnl101_ya;
+    num = a2 * ((fnl101_xs ? fnl101_x1 - cx : cx - fnl101_x0) + (fnl101_zs ? cz - fnl101_z0 : fnl101_z1 - cz));
+    w = fnl101_x1 - fnl101_x0;
+    q = num / w;
+    t0 = fnl101_up ? fnl101_yb - q : fnl101_ya + q;
+    if (fnl101_skip) {
+        {
+        s32 fnl104_y = (t0);
+        s32 fnl104_lim = (lim);
+        s32 fnl104_flag = (0x30);
+        s32 fnl104_lo = (fnl101_lo);
+        s32 fnl104_hi = (fnl101_hi);
+
+    s32 cy;
+
+    fnl104_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl104_y < cy) || !(cy < fnl104_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl104_y < 0x20 && cy - fnl104_lo < fnl104_lim) {
+        SPAD16(0xC2) = fnl104_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl104_y;
+    SPAD16(0xFA) = fnl104_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl104_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+    a3 = fnl101_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl101_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl101_z1 - fnl101_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl101_zs ? ze - q3 : ze + q3;
+    }
+    {
+        s32 fnl106_y = (t0);
+        s32 fnl106_lim = (lim);
+        s32 fnl106_flag = (0x30);
+        s32 fnl106_lo = (fnl101_lo);
+        s32 fnl106_hi = (fnl101_hi);
+
+    s32 cy;
+
+    fnl106_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl106_y < cy) || !(cy < fnl106_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl106_y < 0x20 && cy - fnl106_lo < fnl106_lim) {
+        SPAD16(0xC2) = fnl106_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl106_y;
+    SPAD16(0xFA) = fnl106_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl106_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2246 +4022,141 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 0xA, 1, 0, 0);
+        {
+        int fnl108_skip = (0);
+        s32 fnl108_lo = (lo);
+        s32 fnl108_hi = (hi);
+        s32 fnl108_ya = (ya);
+        s32 fnl108_yb = (yb);
+        s32 fnl108_x0 = (x0);
+        s32 fnl108_x1 = (x1);
+        s32 fnl108_z0 = (z0);
+        s32 fnl108_z1 = (z1);
+        s32 fnl108_mask = (0xA);
+        int fnl108_xs = (1);
+        int fnl108_zs = (0);
+        int fnl108_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl108_xs ? 0xF0 : 0xF8, zo = fnl108_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl108_mask)) != 0 && SPAD16S(0xC2) - (fnl108_lo) < 0x20)) {
+        {
+        s32 fnl110_lo = (fnl108_lo);
+        s32 fnl110_hi = (fnl108_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl110_lo < cy) || !(cy < fnl110_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl110_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl108_xs ? cx - xe : xe - cx;
+    a0 = fnl108_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl108_yb - fnl108_ya;
+    num = a2 * ((fnl108_xs ? fnl108_x1 - cx : cx - fnl108_x0) + (fnl108_zs ? cz - fnl108_z0 : fnl108_z1 - cz));
+    w = fnl108_x1 - fnl108_x0;
+    q = num / w;
+    t0 = fnl108_up ? fnl108_yb - q : fnl108_ya + q;
+    if (fnl108_skip) {
+        {
+        s32 fnl111_y = (t0);
+        s32 fnl111_lim = (lim);
+        s32 fnl111_flag = (0x30);
+        s32 fnl111_lo = (fnl108_lo);
+        s32 fnl111_hi = (fnl108_hi);
+
+    s32 cy;
+
+    fnl111_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl111_y < cy) || !(cy < fnl111_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl111_y < 0x20 && cy - fnl111_lo < fnl111_lim) {
+        SPAD16(0xC2) = fnl111_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl111_y;
+    SPAD16(0xFA) = fnl111_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl111_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+    a3 = fnl108_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl108_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl108_z1 - fnl108_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl108_zs ? ze - q3 : ze + q3;
+    }
+    {
+        s32 fnl113_y = (t0);
+        s32 fnl113_lim = (lim);
+        s32 fnl113_flag = (0x30);
+        s32 fnl113_lo = (fnl108_lo);
+        s32 fnl113_hi = (fnl108_hi);
+
+    s32 cy;
+
+    fnl113_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl113_y < cy) || !(cy < fnl113_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl113_y < 0x20 && cy - fnl113_lo < fnl113_lim) {
+        SPAD16(0xC2) = fnl113_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl113_y;
+    SPAD16(0xFA) = fnl113_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl113_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2248 +4164,141 @@
-        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 5, 0, 1, 0);
+        {
+        int fnl115_skip = (1);
+        s32 fnl115_lo = (lo);
+        s32 fnl115_hi = (hi);
+        s32 fnl115_ya = (ya);
+        s32 fnl115_yb = (yb);
+        s32 fnl115_x0 = (x0);
+        s32 fnl115_x1 = (x1);
+        s32 fnl115_z0 = (z0);
+        s32 fnl115_z1 = (z1);
+        s32 fnl115_mask = (5);
+        int fnl115_xs = (0);
+        int fnl115_zs = (1);
+        int fnl115_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl115_xs ? 0xF0 : 0xF8, zo = fnl115_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl115_mask)) != 0 && SPAD16S(0xC2) - (fnl115_lo) < 0x20)) {
+        {
+        s32 fnl117_lo = (fnl115_lo);
+        s32 fnl117_hi = (fnl115_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl117_lo < cy) || !(cy < fnl117_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl117_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl115_xs ? cx - xe : xe - cx;
+    a0 = fnl115_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl115_yb - fnl115_ya;
+    num = a2 * ((fnl115_xs ? fnl115_x1 - cx : cx - fnl115_x0) + (fnl115_zs ? cz - fnl115_z0 : fnl115_z1 - cz));
+    w = fnl115_x1 - fnl115_x0;
+    q = num / w;
+    t0 = fnl115_up ? fnl115_yb - q : fnl115_ya + q;
+    if (fnl115_skip) {
+        {
+        s32 fnl118_y = (t0);
+        s32 fnl118_lim = (lim);
+        s32 fnl118_flag = (0x30);
+        s32 fnl118_lo = (fnl115_lo);
+        s32 fnl118_hi = (fnl115_hi);
+
+    s32 cy;
+
+    fnl118_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl118_y < cy) || !(cy < fnl118_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl118_y < 0x20 && cy - fnl118_lo < fnl118_lim) {
+        SPAD16(0xC2) = fnl118_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl118_y;
+    SPAD16(0xFA) = fnl118_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl118_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+    a3 = fnl115_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl115_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl115_z1 - fnl115_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl115_zs ? ze - q3 : ze + q3;
+    }
+    {
+        s32 fnl120_y = (t0);
+        s32 fnl120_lim = (lim);
+        s32 fnl120_flag = (0x30);
+        s32 fnl120_lo = (fnl115_lo);
+        s32 fnl120_hi = (fnl115_hi);
+
+    s32 cy;
+
+    fnl120_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl120_y < cy) || !(cy < fnl120_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl120_y < 0x20 && cy - fnl120_lo < fnl120_lim) {
+        SPAD16(0xC2) = fnl120_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl120_y;
+    SPAD16(0xFA) = fnl120_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl120_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2250 +4306,141 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 5, 0, 1, 0);
+        {
+        int fnl122_skip = (0);
+        s32 fnl122_lo = (lo);
+        s32 fnl122_hi = (hi);
+        s32 fnl122_ya = (ya);
+        s32 fnl122_yb = (yb);
+        s32 fnl122_x0 = (x0);
+        s32 fnl122_x1 = (x1);
+        s32 fnl122_z0 = (z0);
+        s32 fnl122_z1 = (z1);
+        s32 fnl122_mask = (5);
+        int fnl122_xs = (0);
+        int fnl122_zs = (1);
+        int fnl122_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl122_xs ? 0xF0 : 0xF8, zo = fnl122_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl122_mask)) != 0 && SPAD16S(0xC2) - (fnl122_lo) < 0x20)) {
+        {
+        s32 fnl124_lo = (fnl122_lo);
+        s32 fnl124_hi = (fnl122_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl124_lo < cy) || !(cy < fnl124_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl124_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl122_xs ? cx - xe : xe - cx;
+    a0 = fnl122_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl122_yb - fnl122_ya;
+    num = a2 * ((fnl122_xs ? fnl122_x1 - cx : cx - fnl122_x0) + (fnl122_zs ? cz - fnl122_z0 : fnl122_z1 - cz));
+    w = fnl122_x1 - fnl122_x0;
+    q = num / w;
+    t0 = fnl122_up ? fnl122_yb - q : fnl122_ya + q;
+    if (fnl122_skip) {
+        {
+        s32 fnl125_y = (t0);
+        s32 fnl125_lim = (lim);
+        s32 fnl125_flag = (0x30);
+        s32 fnl125_lo = (fnl122_lo);
+        s32 fnl125_hi = (fnl122_hi);
+
+    s32 cy;
+
+    fnl125_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl125_y < cy) || !(cy < fnl125_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl125_y < 0x20 && cy - fnl125_lo < fnl125_lim) {
+        SPAD16(0xC2) = fnl125_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl125_y;
+    SPAD16(0xFA) = fnl125_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl125_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+    a3 = fnl122_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl122_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl122_z1 - fnl122_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl122_zs ? ze - q3 : ze + q3;
+    }
+    {
+        s32 fnl127_y = (t0);
+        s32 fnl127_lim = (lim);
+        s32 fnl127_flag = (0x30);
+        s32 fnl127_lo = (fnl122_lo);
+        s32 fnl127_hi = (fnl122_hi);
+
+    s32 cy;
+
+    fnl127_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl127_y < cy) || !(cy < fnl127_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl127_y < 0x20 && cy - fnl127_lo < fnl127_lim) {
+        SPAD16(0xC2) = fnl127_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl127_y;
+    SPAD16(0xFA) = fnl127_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl127_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2252 +4448,141 @@
-        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 6, 1, 1, 0);
+        {
+        int fnl129_skip = (1);
+        s32 fnl129_lo = (lo);
+        s32 fnl129_hi = (hi);
+        s32 fnl129_ya = (ya);
+        s32 fnl129_yb = (yb);
+        s32 fnl129_x0 = (x0);
+        s32 fnl129_x1 = (x1);
+        s32 fnl129_z0 = (z0);
+        s32 fnl129_z1 = (z1);
+        s32 fnl129_mask = (6);
+        int fnl129_xs = (1);
+        int fnl129_zs = (1);
+        int fnl129_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl129_xs ? 0xF0 : 0xF8, zo = fnl129_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl129_mask)) != 0 && SPAD16S(0xC2) - (fnl129_lo) < 0x20)) {
+        {
+        s32 fnl131_lo = (fnl129_lo);
+        s32 fnl131_hi = (fnl129_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl131_lo < cy) || !(cy < fnl131_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl131_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl129_xs ? cx - xe : xe - cx;
+    a0 = fnl129_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl129_yb - fnl129_ya;
+    num = a2 * ((fnl129_xs ? fnl129_x1 - cx : cx - fnl129_x0) + (fnl129_zs ? cz - fnl129_z0 : fnl129_z1 - cz));
+    w = fnl129_x1 - fnl129_x0;
+    q = num / w;
+    t0 = fnl129_up ? fnl129_yb - q : fnl129_ya + q;
+    if (fnl129_skip) {
+        {
+        s32 fnl132_y = (t0);
+        s32 fnl132_lim = (lim);
+        s32 fnl132_flag = (0x30);
+        s32 fnl132_lo = (fnl129_lo);
+        s32 fnl132_hi = (fnl129_hi);
+
+    s32 cy;
+
+    fnl132_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl132_y < cy) || !(cy < fnl132_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl132_y < 0x20 && cy - fnl132_lo < fnl132_lim) {
+        SPAD16(0xC2) = fnl132_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl132_y;
+    SPAD16(0xFA) = fnl132_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl132_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+    a3 = fnl129_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl129_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl129_z1 - fnl129_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl129_zs ? ze - q3 : ze + q3;
+    }
+    {
+        s32 fnl134_y = (t0);
+        s32 fnl134_lim = (lim);
+        s32 fnl134_flag = (0x30);
+        s32 fnl134_lo = (fnl129_lo);
+        s32 fnl134_hi = (fnl129_hi);
+
+    s32 cy;
+
+    fnl134_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl134_y < cy) || !(cy < fnl134_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl134_y < 0x20 && cy - fnl134_lo < fnl134_lim) {
+        SPAD16(0xC2) = fnl134_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl134_y;
+    SPAD16(0xFA) = fnl134_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl134_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2254 +4590,141 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 6, 1, 1, 0);
+        {
+        int fnl136_skip = (0);
+        s32 fnl136_lo = (lo);
+        s32 fnl136_hi = (hi);
+        s32 fnl136_ya = (ya);
+        s32 fnl136_yb = (yb);
+        s32 fnl136_x0 = (x0);
+        s32 fnl136_x1 = (x1);
+        s32 fnl136_z0 = (z0);
+        s32 fnl136_z1 = (z1);
+        s32 fnl136_mask = (6);
+        int fnl136_xs = (1);
+        int fnl136_zs = (1);
+        int fnl136_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl136_xs ? 0xF0 : 0xF8, zo = fnl136_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl136_mask)) != 0 && SPAD16S(0xC2) - (fnl136_lo) < 0x20)) {
+        {
+        s32 fnl138_lo = (fnl136_lo);
+        s32 fnl138_hi = (fnl136_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl138_lo < cy) || !(cy < fnl138_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl138_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl136_xs ? cx - xe : xe - cx;
+    a0 = fnl136_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl136_yb - fnl136_ya;
+    num = a2 * ((fnl136_xs ? fnl136_x1 - cx : cx - fnl136_x0) + (fnl136_zs ? cz - fnl136_z0 : fnl136_z1 - cz));
+    w = fnl136_x1 - fnl136_x0;
+    q = num / w;
+    t0 = fnl136_up ? fnl136_yb - q : fnl136_ya + q;
+    if (fnl136_skip) {
+        {
+        s32 fnl139_y = (t0);
+        s32 fnl139_lim = (lim);
+        s32 fnl139_flag = (0x30);
+        s32 fnl139_lo = (fnl136_lo);
+        s32 fnl139_hi = (fnl136_hi);
+
+    s32 cy;
+
+    fnl139_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl139_y < cy) || !(cy < fnl139_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl139_y < 0x20 && cy - fnl139_lo < fnl139_lim) {
+        SPAD16(0xC2) = fnl139_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl139_y;
+    SPAD16(0xFA) = fnl139_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl139_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+    a3 = fnl136_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl136_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl136_z1 - fnl136_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl136_zs ? ze - q3 : ze + q3;
+    }
+    {
+        s32 fnl141_y = (t0);
+        s32 fnl141_lim = (lim);
+        s32 fnl141_flag = (0x30);
+        s32 fnl141_lo = (fnl136_lo);
+        s32 fnl141_hi = (fnl136_hi);
+
+    s32 cy;
+
+    fnl141_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl141_y < cy) || !(cy < fnl141_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl141_y < 0x20 && cy - fnl141_lo < fnl141_lim) {
+        SPAD16(0xC2) = fnl141_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl141_y;
+    SPAD16(0xFA) = fnl141_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl141_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2256 +4732,141 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 6, 0, 0, 1);
+        {
+        int fnl143_skip = (0);
+        s32 fnl143_lo = (lo);
+        s32 fnl143_hi = (hi);
+        s32 fnl143_ya = (ya);
+        s32 fnl143_yb = (yb);
+        s32 fnl143_x0 = (x0);
+        s32 fnl143_x1 = (x1);
+        s32 fnl143_z0 = (z0);
+        s32 fnl143_z1 = (z1);
+        s32 fnl143_mask = (6);
+        int fnl143_xs = (0);
+        int fnl143_zs = (0);
+        int fnl143_up = (1);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl143_xs ? 0xF0 : 0xF8, zo = fnl143_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl143_mask)) != 0 && SPAD16S(0xC2) - (fnl143_lo) < 0x20)) {
+        {
+        s32 fnl145_lo = (fnl143_lo);
+        s32 fnl145_hi = (fnl143_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl145_lo < cy) || !(cy < fnl145_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl145_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl143_xs ? cx - xe : xe - cx;
+    a0 = fnl143_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl143_yb - fnl143_ya;
+    num = a2 * ((fnl143_xs ? fnl143_x1 - cx : cx - fnl143_x0) + (fnl143_zs ? cz - fnl143_z0 : fnl143_z1 - cz));
+    w = fnl143_x1 - fnl143_x0;
+    q = num / w;
+    t0 = fnl143_up ? fnl143_yb - q : fnl143_ya + q;
+    if (fnl143_skip) {
+        {
+        s32 fnl146_y = (t0);
+        s32 fnl146_lim = (lim);
+        s32 fnl146_flag = (0x30);
+        s32 fnl146_lo = (fnl143_lo);
+        s32 fnl146_hi = (fnl143_hi);
+
+    s32 cy;
+
+    fnl146_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl146_y < cy) || !(cy < fnl146_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl146_y < 0x20 && cy - fnl146_lo < fnl146_lim) {
+        SPAD16(0xC2) = fnl146_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl146_y;
+    SPAD16(0xFA) = fnl146_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl146_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+    a3 = fnl143_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl143_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl143_z1 - fnl143_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl143_zs ? ze - q3 : ze + q3;
+    }
+    {
+        s32 fnl148_y = (t0);
+        s32 fnl148_lim = (lim);
+        s32 fnl148_flag = (0x30);
+        s32 fnl148_lo = (fnl143_lo);
+        s32 fnl148_hi = (fnl143_hi);
+
+    s32 cy;
+
+    fnl148_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl148_y < cy) || !(cy < fnl148_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl148_y < 0x20 && cy - fnl148_lo < fnl148_lim) {
+        SPAD16(0xC2) = fnl148_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl148_y;
+    SPAD16(0xFA) = fnl148_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl148_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2258 +4874,141 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 5, 1, 0, 1);
+        {
+        int fnl150_skip = (0);
+        s32 fnl150_lo = (lo);
+        s32 fnl150_hi = (hi);
+        s32 fnl150_ya = (ya);
+        s32 fnl150_yb = (yb);
+        s32 fnl150_x0 = (x0);
+        s32 fnl150_x1 = (x1);
+        s32 fnl150_z0 = (z0);
+        s32 fnl150_z1 = (z1);
+        s32 fnl150_mask = (5);
+        int fnl150_xs = (1);
+        int fnl150_zs = (0);
+        int fnl150_up = (1);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl150_xs ? 0xF0 : 0xF8, zo = fnl150_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl150_mask)) != 0 && SPAD16S(0xC2) - (fnl150_lo) < 0x20)) {
+        {
+        s32 fnl152_lo = (fnl150_lo);
+        s32 fnl152_hi = (fnl150_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl152_lo < cy) || !(cy < fnl152_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl152_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl150_xs ? cx - xe : xe - cx;
+    a0 = fnl150_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl150_yb - fnl150_ya;
+    num = a2 * ((fnl150_xs ? fnl150_x1 - cx : cx - fnl150_x0) + (fnl150_zs ? cz - fnl150_z0 : fnl150_z1 - cz));
+    w = fnl150_x1 - fnl150_x0;
+    q = num / w;
+    t0 = fnl150_up ? fnl150_yb - q : fnl150_ya + q;
+    if (fnl150_skip) {
+        {
+        s32 fnl153_y = (t0);
+        s32 fnl153_lim = (lim);
+        s32 fnl153_flag = (0x30);
+        s32 fnl153_lo = (fnl150_lo);
+        s32 fnl153_hi = (fnl150_hi);
+
+    s32 cy;
+
+    fnl153_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl153_y < cy) || !(cy < fnl153_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl153_y < 0x20 && cy - fnl153_lo < fnl153_lim) {
+        SPAD16(0xC2) = fnl153_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl153_y;
+    SPAD16(0xFA) = fnl153_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl153_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+    a3 = fnl150_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl150_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl150_z1 - fnl150_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl150_zs ? ze - q3 : ze + q3;
+    }
+    {
+        s32 fnl155_y = (t0);
+        s32 fnl155_lim = (lim);
+        s32 fnl155_flag = (0x30);
+        s32 fnl155_lo = (fnl150_lo);
+        s32 fnl155_hi = (fnl150_hi);
+
+    s32 cy;
+
+    fnl155_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl155_y < cy) || !(cy < fnl155_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl155_y < 0x20 && cy - fnl155_lo < fnl155_lim) {
+        SPAD16(0xC2) = fnl155_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl155_y;
+    SPAD16(0xFA) = fnl155_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl155_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2260 +5016,141 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 0xA, 0, 1, 1);
+        {
+        int fnl157_skip = (0);
+        s32 fnl157_lo = (lo);
+        s32 fnl157_hi = (hi);
+        s32 fnl157_ya = (ya);
+        s32 fnl157_yb = (yb);
+        s32 fnl157_x0 = (x0);
+        s32 fnl157_x1 = (x1);
+        s32 fnl157_z0 = (z0);
+        s32 fnl157_z1 = (z1);
+        s32 fnl157_mask = (0xA);
+        int fnl157_xs = (0);
+        int fnl157_zs = (1);
+        int fnl157_up = (1);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl157_xs ? 0xF0 : 0xF8, zo = fnl157_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl157_mask)) != 0 && SPAD16S(0xC2) - (fnl157_lo) < 0x20)) {
+        {
+        s32 fnl159_lo = (fnl157_lo);
+        s32 fnl159_hi = (fnl157_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl159_lo < cy) || !(cy < fnl159_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl159_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl157_xs ? cx - xe : xe - cx;
+    a0 = fnl157_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl157_yb - fnl157_ya;
+    num = a2 * ((fnl157_xs ? fnl157_x1 - cx : cx - fnl157_x0) + (fnl157_zs ? cz - fnl157_z0 : fnl157_z1 - cz));
+    w = fnl157_x1 - fnl157_x0;
+    q = num / w;
+    t0 = fnl157_up ? fnl157_yb - q : fnl157_ya + q;
+    if (fnl157_skip) {
+        {
+        s32 fnl160_y = (t0);
+        s32 fnl160_lim = (lim);
+        s32 fnl160_flag = (0x30);
+        s32 fnl160_lo = (fnl157_lo);
+        s32 fnl160_hi = (fnl157_hi);
+
+    s32 cy;
+
+    fnl160_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl160_y < cy) || !(cy < fnl160_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl160_y < 0x20 && cy - fnl160_lo < fnl160_lim) {
+        SPAD16(0xC2) = fnl160_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl160_y;
+    SPAD16(0xFA) = fnl160_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl160_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+    a3 = fnl157_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl157_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl157_z1 - fnl157_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl157_zs ? ze - q3 : ze + q3;
+    }
+    {
+        s32 fnl162_y = (t0);
+        s32 fnl162_lim = (lim);
+        s32 fnl162_flag = (0x30);
+        s32 fnl162_lo = (fnl157_lo);
+        s32 fnl162_hi = (fnl157_hi);
+
+    s32 cy;
+
+    fnl162_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl162_y < cy) || !(cy < fnl162_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl162_y < 0x20 && cy - fnl162_lo < fnl162_lim) {
+        SPAD16(0xC2) = fnl162_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl162_y;
+    SPAD16(0xFA) = fnl162_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl162_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
@@ -2262 +5158,141 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 9, 1, 1, 1);
+        {
+        int fnl164_skip = (0);
+        s32 fnl164_lo = (lo);
+        s32 fnl164_hi = (hi);
+        s32 fnl164_ya = (ya);
+        s32 fnl164_yb = (yb);
+        s32 fnl164_x0 = (x0);
+        s32 fnl164_x1 = (x1);
+        s32 fnl164_z0 = (z0);
+        s32 fnl164_z1 = (z1);
+        s32 fnl164_mask = (9);
+        int fnl164_xs = (1);
+        int fnl164_zs = (1);
+        int fnl164_up = (1);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl164_xs ? 0xF0 : 0xF8, zo = fnl164_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl164_mask)) != 0 && SPAD16S(0xC2) - (fnl164_lo) < 0x20)) {
+        {
+        s32 fnl166_lo = (fnl164_lo);
+        s32 fnl166_hi = (fnl164_hi);
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl166_lo < cy) || !(cy < fnl166_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl166_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl164_xs ? cx - xe : xe - cx;
+    a0 = fnl164_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl164_yb - fnl164_ya;
+    num = a2 * ((fnl164_xs ? fnl164_x1 - cx : cx - fnl164_x0) + (fnl164_zs ? cz - fnl164_z0 : fnl164_z1 - cz));
+    w = fnl164_x1 - fnl164_x0;
+    q = num / w;
+    t0 = fnl164_up ? fnl164_yb - q : fnl164_ya + q;
+    if (fnl164_skip) {
+        {
+        s32 fnl167_y = (t0);
+        s32 fnl167_lim = (lim);
+        s32 fnl167_flag = (0x30);
+        s32 fnl167_lo = (fnl164_lo);
+        s32 fnl167_hi = (fnl164_hi);
+
+    s32 cy;
+
+    fnl167_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl167_y < cy) || !(cy < fnl167_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl167_y < 0x20 && cy - fnl167_lo < fnl167_lim) {
+        SPAD16(0xC2) = fnl167_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl167_y;
+    SPAD16(0xFA) = fnl167_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl167_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+    }
+    a3 = fnl164_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl164_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl164_z1 - fnl164_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl164_zs ? ze - q3 : ze + q3;
+    }
+    {
+        s32 fnl169_y = (t0);
+        s32 fnl169_lim = (lim);
+        s32 fnl169_flag = (0x30);
+        s32 fnl169_lo = (fnl164_lo);
+        s32 fnl169_hi = (fnl164_hi);
+
+    s32 cy;
+
+    fnl169_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl169_y < cy) || !(cy < fnl169_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl169_y < 0x20 && cy - fnl169_lo < fnl169_lim) {
+        SPAD16(0xC2) = fnl169_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl169_y;
+    SPAD16(0xFA) = fnl169_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl169_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+
+    }
```

### explicit-control-shared-terminal-labels

New target-shaped shared terminals after fully exposing the switch: the target documents common step .L8004E118, finish .L8004E1B8, ramp end .L8004E294 and diagonal-wall finish. Route their actual computed arguments to one same-function label apiece, instead of either out-of-line calls or repeated copies of each body. Every route initializes every terminal parameter before goto; no continuation selector, dummy condition or helper edit. This specifically addresses the duplicated 18,480-byte full-inline control versus the target 9,532-byte common-tail graph.

Individual link: 2789 / 189683 / 14740:9532. Physical linked words different: 3598.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2066,0 +2067,10 @@
+    s32 fnl_shared_step_lo;
+    s32 fnl_shared_step_hi;
+    s32 fnl_shared_finish_y;
+    s32 fnl_shared_finish_lim;
+    s32 fnl_shared_finish_flag;
+    s32 fnl_shared_finish_lo;
+    s32 fnl_shared_finish_hi;
+    s32 fnl_shared_ramp_end_y;
+    s32 fnl_shared_ramp_end_lo;
+    u32 fnl_shared_ff14_t;
@@ -2093 +2103,8 @@
-            Bdc8_clear();
+            {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
@@ -2096 +2113,18 @@
-        Bdc8_after(Map_edge_move(SPADP(0xC0), SPADP(0xC8), 1));
+        {
+        s32 fnl2_r = (Map_edge_move(SPADP(0xC0), SPADP(0xC8), 1));
+
+    if (fnl2_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+
+    }
@@ -2104 +2138,18 @@
-        Bdc8_after(Map_edge_move(SPADP(0xC0), SPADP(0xC8), 0));
+        {
+        s32 fnl4_r = (Map_edge_move(SPADP(0xC0), SPADP(0xC8), 0));
+
+    if (fnl4_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+
+    }
@@ -2116 +2167,8 @@
-            Bdc8_clear();
+            {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
@@ -2120 +2178,8 @@
-            Bdc8_clear();
+            {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
@@ -2130 +2195,8 @@
-        Bdc8_clear();
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
@@ -2139 +2211,13 @@
-        Bdc8_after_wall(Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), t - 4));
+        {
+        s32 fnl9_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), t - 4));
+
+    if (fnl9_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
@@ -2148 +2232,13 @@
-        Bdc8_after_wall(Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), t - 6));
+        {
+        s32 fnl10_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), t - 6));
+
+    if (fnl10_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
@@ -2159 +2255,18 @@
-        Bdc8_after(Map_wall_resolve_corner(SPADP(0xC0), t - 0x1C));
+        {
+        s32 fnl11_r = (Map_wall_resolve_corner(SPADP(0xC0), t - 0x1C));
+
+    if (fnl11_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+
+    }
@@ -2170 +2283,57 @@
-        return Bdc8_dwall(t, SPAD16S(0x126) + (d8 < 0 ? -d8 : d8), (dc < 0 ? -dc : dc) - SPAD16S(0x128), x0, x1, z0, z1, 1, 0, 8, 0);
+        {
+        u32 fnl13_t = (t);
+        s32 fnl13_a = (SPAD16S(0x126) + (d8 < 0 ? -d8 : d8));
+        s32 fnl13_b = ((dc < 0 ? -dc : dc) - SPAD16S(0x128));
+        s32 fnl13_x0 = (x0);
+        s32 fnl13_x1 = (x1);
+        s32 fnl13_z0 = (z0);
+        s32 fnl13_z1 = (z1);
+        s32 fnl13_m1 = (1);
+        s32 fnl13_w1 = (0);
+        s32 fnl13_m2 = (8);
+        s32 fnl13_w2 = (0);
+
+    s32 p1 = fnl13_a * (fnl13_x1 - fnl13_x0);
+    s32 p2 = fnl13_b * (fnl13_z1 - fnl13_z0);
+
+    if (p2 < p1) {
+        if ((SPAD8(0xFF) & fnl13_m1) != 0) {
+            {
+        s32 fnl14_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl13_w1));
+
+    if (fnl14_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    } else if (p1 < p2) {
+        if ((SPAD8(0xFF) & fnl13_m2) != 0) {
+            {
+        s32 fnl15_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl13_w2));
+
+    if (fnl15_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    }
+    {
+        fnl_shared_ff14_t = (fnl13_t);
+        goto fnl_tail_Bdc8_ff14;
+    }
+
+    }
@@ -2180 +2349,57 @@
-        return Bdc8_dwall(t, (d8 < 0 ? -d8 : d8) - SPAD16S(0x124), (dc < 0 ? -dc : dc) - SPAD16S(0x128), x0, x1, z0, z1, 2, 0, 8, 1);
+        {
+        u32 fnl16_t = (t);
+        s32 fnl16_a = ((d8 < 0 ? -d8 : d8) - SPAD16S(0x124));
+        s32 fnl16_b = ((dc < 0 ? -dc : dc) - SPAD16S(0x128));
+        s32 fnl16_x0 = (x0);
+        s32 fnl16_x1 = (x1);
+        s32 fnl16_z0 = (z0);
+        s32 fnl16_z1 = (z1);
+        s32 fnl16_m1 = (2);
+        s32 fnl16_w1 = (0);
+        s32 fnl16_m2 = (8);
+        s32 fnl16_w2 = (1);
+
+    s32 p1 = fnl16_a * (fnl16_x1 - fnl16_x0);
+    s32 p2 = fnl16_b * (fnl16_z1 - fnl16_z0);
+
+    if (p2 < p1) {
+        if ((SPAD8(0xFF) & fnl16_m1) != 0) {
+            {
+        s32 fnl17_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl16_w1));
+
+    if (fnl17_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    } else if (p1 < p2) {
+        if ((SPAD8(0xFF) & fnl16_m2) != 0) {
+            {
+        s32 fnl18_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl16_w2));
+
+    if (fnl18_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    }
+    {
+        fnl_shared_ff14_t = (fnl16_t);
+        goto fnl_tail_Bdc8_ff14;
+    }
+
+    }
@@ -2190 +2415,57 @@
-        return Bdc8_dwall(t, SPAD16S(0x126) + (d8 < 0 ? -d8 : d8), SPAD16S(0x12A) + (dc < 0 ? -dc : dc), x0, x1, z0, z1, 1, 1, 4, 0);
+        {
+        u32 fnl19_t = (t);
+        s32 fnl19_a = (SPAD16S(0x126) + (d8 < 0 ? -d8 : d8));
+        s32 fnl19_b = (SPAD16S(0x12A) + (dc < 0 ? -dc : dc));
+        s32 fnl19_x0 = (x0);
+        s32 fnl19_x1 = (x1);
+        s32 fnl19_z0 = (z0);
+        s32 fnl19_z1 = (z1);
+        s32 fnl19_m1 = (1);
+        s32 fnl19_w1 = (1);
+        s32 fnl19_m2 = (4);
+        s32 fnl19_w2 = (0);
+
+    s32 p1 = fnl19_a * (fnl19_x1 - fnl19_x0);
+    s32 p2 = fnl19_b * (fnl19_z1 - fnl19_z0);
+
+    if (p2 < p1) {
+        if ((SPAD8(0xFF) & fnl19_m1) != 0) {
+            {
+        s32 fnl20_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl19_w1));
+
+    if (fnl20_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    } else if (p1 < p2) {
+        if ((SPAD8(0xFF) & fnl19_m2) != 0) {
+            {
+        s32 fnl21_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl19_w2));
+
+    if (fnl21_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    }
+    {
+        fnl_shared_ff14_t = (fnl19_t);
+        goto fnl_tail_Bdc8_ff14;
+    }
+
+    }
@@ -2200 +2481,57 @@
-        return Bdc8_dwall(t, SPAD16S(0x126) + (d8 < 0 ? -d8 : d8), (dc < 0 ? -dc : dc) - SPAD16S(0x128), x0, x1, z0, z1, 2, 1, 4, 1);
+        {
+        u32 fnl22_t = (t);
+        s32 fnl22_a = (SPAD16S(0x126) + (d8 < 0 ? -d8 : d8));
+        s32 fnl22_b = ((dc < 0 ? -dc : dc) - SPAD16S(0x128));
+        s32 fnl22_x0 = (x0);
+        s32 fnl22_x1 = (x1);
+        s32 fnl22_z0 = (z0);
+        s32 fnl22_z1 = (z1);
+        s32 fnl22_m1 = (2);
+        s32 fnl22_w1 = (1);
+        s32 fnl22_m2 = (4);
+        s32 fnl22_w2 = (1);
+
+    s32 p1 = fnl22_a * (fnl22_x1 - fnl22_x0);
+    s32 p2 = fnl22_b * (fnl22_z1 - fnl22_z0);
+
+    if (p2 < p1) {
+        if ((SPAD8(0xFF) & fnl22_m1) != 0) {
+            {
+        s32 fnl23_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl22_w1));
+
+    if (fnl23_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    } else if (p1 < p2) {
+        if ((SPAD8(0xFF) & fnl22_m2) != 0) {
+            {
+        s32 fnl24_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl22_w2));
+
+    if (fnl24_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        SPAD16(0x108) = 0;
+    }
+    SPAD16(0x106) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+            return 1;
+        }
+    }
+    {
+        fnl_shared_ff14_t = (fnl22_t);
+        goto fnl_tail_Bdc8_ff14;
+    }
+
+    }
@@ -2212 +2549,4 @@
-            return Bdc8_ff14(t);
+            {
+        fnl_shared_ff14_t = (t);
+        goto fnl_tail_Bdc8_ff14;
+    }
@@ -2218 +2558,50 @@
-        return Bdc8_slope(lo, hi, ya, yb, z0, z1, 8, 1, 1);
+        {
+        s32 fnl25_lo = (lo);
+        s32 fnl25_hi = (hi);
+        s32 fnl25_ya = (ya);
+        s32 fnl25_yb = (yb);
+        s32 fnl25_c0 = (z0);
+        s32 fnl25_c1 = (z1);
+        s32 fnl25_mask = (8);
+        int fnl25_z = (1);
+        int fnl25_sg = (1);
+
+    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
+    s32 eo;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl25_mask)) != 0 && SPAD16S(0xC2) - (fnl25_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl25_lo);
+        fnl_shared_step_hi = (fnl25_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    s = fnl25_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a2 = fnl25_c1 - fnl25_c0;
+    q = ((fnl25_yb - fnl25_ya) * s) / a2;
+    c = fnl25_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl25_ya - q;
+    t1 = fnl25_yb - a3;
+    v = fnl25_sg > 0 ? fnl25_c1 - c : c - fnl25_c0;
+    q2 = (t1 * v) / a2;
+    eo = fnl25_z ? (fnl25_sg > 0 ? 0xF4 : 0xFC) : (fnl25_sg > 0 ? 0xF0 : 0xF8);
+    e = SPAD16S(eo);
+    lim = fnl25_sg > 0 ? c - e : e - c;
+    t0 = a3 + q2;
+    if (t0 < fnl25_ya) {
+        t0 = fnl25_ya;
+    }
+    q3 = (a2 * (fnl25_yb - SPAD16S(0xC2))) / t1;
+    if (q3 > 0) {
+        SPAD16(eo) = fnl25_sg > 0 ? e + q3 : e - q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (fnl25_z ? 0x20 : 0x10);
+        fnl_shared_finish_lo = (fnl25_lo);
+        fnl_shared_finish_hi = (fnl25_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2220 +2609,50 @@
-        return Bdc8_slope(lo, hi, ya, yb, z0, z1, 4, 1, -1);
+        {
+        s32 fnl27_lo = (lo);
+        s32 fnl27_hi = (hi);
+        s32 fnl27_ya = (ya);
+        s32 fnl27_yb = (yb);
+        s32 fnl27_c0 = (z0);
+        s32 fnl27_c1 = (z1);
+        s32 fnl27_mask = (4);
+        int fnl27_z = (1);
+        int fnl27_sg = (-1);
+
+    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
+    s32 eo;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl27_mask)) != 0 && SPAD16S(0xC2) - (fnl27_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl27_lo);
+        fnl_shared_step_hi = (fnl27_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    s = fnl27_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a2 = fnl27_c1 - fnl27_c0;
+    q = ((fnl27_yb - fnl27_ya) * s) / a2;
+    c = fnl27_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl27_ya - q;
+    t1 = fnl27_yb - a3;
+    v = fnl27_sg > 0 ? fnl27_c1 - c : c - fnl27_c0;
+    q2 = (t1 * v) / a2;
+    eo = fnl27_z ? (fnl27_sg > 0 ? 0xF4 : 0xFC) : (fnl27_sg > 0 ? 0xF0 : 0xF8);
+    e = SPAD16S(eo);
+    lim = fnl27_sg > 0 ? c - e : e - c;
+    t0 = a3 + q2;
+    if (t0 < fnl27_ya) {
+        t0 = fnl27_ya;
+    }
+    q3 = (a2 * (fnl27_yb - SPAD16S(0xC2))) / t1;
+    if (q3 > 0) {
+        SPAD16(eo) = fnl27_sg > 0 ? e + q3 : e - q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (fnl27_z ? 0x20 : 0x10);
+        fnl_shared_finish_lo = (fnl27_lo);
+        fnl_shared_finish_hi = (fnl27_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2222 +2660,50 @@
-        return Bdc8_slope(lo, hi, ya, yb, x0, x1, 1, 0, -1);
+        {
+        s32 fnl29_lo = (lo);
+        s32 fnl29_hi = (hi);
+        s32 fnl29_ya = (ya);
+        s32 fnl29_yb = (yb);
+        s32 fnl29_c0 = (x0);
+        s32 fnl29_c1 = (x1);
+        s32 fnl29_mask = (1);
+        int fnl29_z = (0);
+        int fnl29_sg = (-1);
+
+    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
+    s32 eo;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl29_mask)) != 0 && SPAD16S(0xC2) - (fnl29_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl29_lo);
+        fnl_shared_step_hi = (fnl29_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    s = fnl29_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a2 = fnl29_c1 - fnl29_c0;
+    q = ((fnl29_yb - fnl29_ya) * s) / a2;
+    c = fnl29_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl29_ya - q;
+    t1 = fnl29_yb - a3;
+    v = fnl29_sg > 0 ? fnl29_c1 - c : c - fnl29_c0;
+    q2 = (t1 * v) / a2;
+    eo = fnl29_z ? (fnl29_sg > 0 ? 0xF4 : 0xFC) : (fnl29_sg > 0 ? 0xF0 : 0xF8);
+    e = SPAD16S(eo);
+    lim = fnl29_sg > 0 ? c - e : e - c;
+    t0 = a3 + q2;
+    if (t0 < fnl29_ya) {
+        t0 = fnl29_ya;
+    }
+    q3 = (a2 * (fnl29_yb - SPAD16S(0xC2))) / t1;
+    if (q3 > 0) {
+        SPAD16(eo) = fnl29_sg > 0 ? e + q3 : e - q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (fnl29_z ? 0x20 : 0x10);
+        fnl_shared_finish_lo = (fnl29_lo);
+        fnl_shared_finish_hi = (fnl29_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2224 +2711,50 @@
-        return Bdc8_slope(lo, hi, ya, yb, x0, x1, 2, 0, 1);
+        {
+        s32 fnl31_lo = (lo);
+        s32 fnl31_hi = (hi);
+        s32 fnl31_ya = (ya);
+        s32 fnl31_yb = (yb);
+        s32 fnl31_c0 = (x0);
+        s32 fnl31_c1 = (x1);
+        s32 fnl31_mask = (2);
+        int fnl31_z = (0);
+        int fnl31_sg = (1);
+
+    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
+    s32 eo;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl31_mask)) != 0 && SPAD16S(0xC2) - (fnl31_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl31_lo);
+        fnl_shared_step_hi = (fnl31_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    s = fnl31_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a2 = fnl31_c1 - fnl31_c0;
+    q = ((fnl31_yb - fnl31_ya) * s) / a2;
+    c = fnl31_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl31_ya - q;
+    t1 = fnl31_yb - a3;
+    v = fnl31_sg > 0 ? fnl31_c1 - c : c - fnl31_c0;
+    q2 = (t1 * v) / a2;
+    eo = fnl31_z ? (fnl31_sg > 0 ? 0xF4 : 0xFC) : (fnl31_sg > 0 ? 0xF0 : 0xF8);
+    e = SPAD16S(eo);
+    lim = fnl31_sg > 0 ? c - e : e - c;
+    t0 = a3 + q2;
+    if (t0 < fnl31_ya) {
+        t0 = fnl31_ya;
+    }
+    q3 = (a2 * (fnl31_yb - SPAD16S(0xC2))) / t1;
+    if (q3 > 0) {
+        SPAD16(eo) = fnl31_sg > 0 ? e + q3 : e - q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (fnl31_z ? 0x20 : 0x10);
+        fnl_shared_finish_lo = (fnl31_lo);
+        fnl_shared_finish_hi = (fnl31_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2226 +2762,62 @@
-        return Bdc8_mid(lo, hi, ya, yb, z0, z1, 1);
+        {
+        s32 fnl33_lo = (lo);
+        s32 fnl33_hi = (hi);
+        s32 fnl33_ya = (ya);
+        s32 fnl33_yb = (yb);
+        s32 fnl33_c0 = (z0);
+        s32 fnl33_c1 = (z1);
+        int fnl33_z = (1);
+
+    s32 s, a1, q, a3, a0, c, t0, n, lim;
+
+    s = fnl33_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a1 = fnl33_c1 - fnl33_c0;
+    q = ((fnl33_yb - fnl33_ya) * s) / a1;
+    c = fnl33_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl33_ya + (fnl33_ya - fnl33_yb - q);
+    a0 = fnl33_yb - a3;
+    if (fnl33_z ? c < fnl33_c0 + a1 / 2 : fnl33_c0 + a1 / 2 < c) {
+        t0 = a3 + (a0 * (fnl33_z ? fnl33_c1 - c : c - fnl33_c0)) / a1;
+        if (t0 < fnl33_ya) {
+            t0 = fnl33_ya;
+        }
+        n = (a1 * (fnl33_yb - SPAD16S(0xC2))) / a0;
+        if (fnl33_z) {
+            if (n > 0) {
+                SPAD16(0xF4) = SPAD16(0xF4) + n;
+            }
+            lim = c - SPAD16S(0xF4);
+        } else {
+            if (n > 0) {
+                SPAD16(0xF8) = SPAD16(0xF8) - n;
+            }
+            lim = SPAD16S(0xF8) - SPAD16S(0xC0);
+        }
+    } else {
+        t0 = a3 + (a0 * (fnl33_z ? c - fnl33_c0 : fnl33_c1 - c)) / a1;
+        if (t0 < fnl33_ya) {
+            t0 = fnl33_ya;
+        }
+        n = (a1 * (fnl33_yb - SPAD16S(0xC2))) / a0;
+        if (fnl33_z) {
+            if (n > 0) {
+                SPAD16(0xFC) = SPAD16(0xFC) - n;
+            }
+            lim = SPAD16S(0xFC) - c;
+        } else {
+            if (n > 0) {
+                SPAD16(0xF0) = SPAD16(0xF0) + n;
+            }
+            lim = SPAD16S(0xC0) - SPAD16S(0xF0);
+        }
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (fnl33_z ? 0x20 : 0x10);
+        fnl_shared_finish_lo = (fnl33_lo);
+        fnl_shared_finish_hi = (fnl33_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2228 +2825,62 @@
-        return Bdc8_mid(lo, hi, ya, yb, x0, x1, 0);
+        {
+        s32 fnl34_lo = (lo);
+        s32 fnl34_hi = (hi);
+        s32 fnl34_ya = (ya);
+        s32 fnl34_yb = (yb);
+        s32 fnl34_c0 = (x0);
+        s32 fnl34_c1 = (x1);
+        int fnl34_z = (0);
+
+    s32 s, a1, q, a3, a0, c, t0, n, lim;
+
+    s = fnl34_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    a1 = fnl34_c1 - fnl34_c0;
+    q = ((fnl34_yb - fnl34_ya) * s) / a1;
+    c = fnl34_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    a3 = fnl34_ya + (fnl34_ya - fnl34_yb - q);
+    a0 = fnl34_yb - a3;
+    if (fnl34_z ? c < fnl34_c0 + a1 / 2 : fnl34_c0 + a1 / 2 < c) {
+        t0 = a3 + (a0 * (fnl34_z ? fnl34_c1 - c : c - fnl34_c0)) / a1;
+        if (t0 < fnl34_ya) {
+            t0 = fnl34_ya;
+        }
+        n = (a1 * (fnl34_yb - SPAD16S(0xC2))) / a0;
+        if (fnl34_z) {
+            if (n > 0) {
+                SPAD16(0xF4) = SPAD16(0xF4) + n;
+            }
+            lim = c - SPAD16S(0xF4);
+        } else {
+            if (n > 0) {
+                SPAD16(0xF8) = SPAD16(0xF8) - n;
+            }
+            lim = SPAD16S(0xF8) - SPAD16S(0xC0);
+        }
+    } else {
+        t0 = a3 + (a0 * (fnl34_z ? c - fnl34_c0 : fnl34_c1 - c)) / a1;
+        if (t0 < fnl34_ya) {
+            t0 = fnl34_ya;
+        }
+        n = (a1 * (fnl34_yb - SPAD16S(0xC2))) / a0;
+        if (fnl34_z) {
+            if (n > 0) {
+                SPAD16(0xFC) = SPAD16(0xFC) - n;
+            }
+            lim = SPAD16S(0xFC) - c;
+        } else {
+            if (n > 0) {
+                SPAD16(0xF0) = SPAD16(0xF0) + n;
+            }
+            lim = SPAD16S(0xC0) - SPAD16S(0xF0);
+        }
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (fnl34_z ? 0x20 : 0x10);
+        fnl_shared_finish_lo = (fnl34_lo);
+        fnl_shared_finish_hi = (fnl34_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2230 +2888,87 @@
-        return Bdc8_diag14(lo, hi, ya, yb, x0, x1, z0, z1);
+        {
+        s32 fnl35_lo = (lo);
+        s32 fnl35_hi = (hi);
+        s32 fnl35_ya = (ya);
+        s32 fnl35_yb = (yb);
+        s32 fnl35_x0 = (x0);
+        s32 fnl35_x1 = (x1);
+        s32 fnl35_z0 = (z0);
+        s32 fnl35_z1 = (z1);
+
+    s32 cz = SPAD16S(0xC4);
+    s32 w = fnl35_x1 - fnl35_x0, s1 = cz - fnl35_z0, a2 = fnl35_z1 - fnl35_z0;
+    s32 p1 = (s1 * w) / a2;
+    s32 p2 = ((fnl35_z1 - cz) * w) / a2;
+    s32 cx = SPAD16S(0xC0);
+    s32 a3 = fnl35_ya + (fnl35_ya - fnl35_yb);
+    s32 sel = ((cx < fnl35_x0 + p1) << 1) | (cx < fnl35_x0 + p2);
+    s32 v1 = fnl35_yb - a3, q, n, t0, a1;
+
+    switch (sel) {
+    case 0:
+        q = (v1 * (cx - fnl35_x0)) / w;
+        n = (w * (fnl35_yb - SPAD16S(0xC2))) / v1;
+        t0 = a3 + q;
+        if (n > 0) {
+            SPAD16(0xF8) = SPAD16(0xF8) - n;
+        }
+        a1 = SPAD16S(0xF8) - SPAD16S(0xC4);
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (a1);
+        fnl_shared_finish_flag = (0x10);
+        fnl_shared_finish_lo = (fnl35_lo);
+        fnl_shared_finish_hi = (fnl35_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    case 1:
+        q = (v1 * (fnl35_z1 - cz)) / a2;
+        n = (a2 * (fnl35_yb - SPAD16S(0xC2))) / v1;
+        t0 = a3 + q;
+        if (n > 0) {
+            SPAD16(0xF4) = SPAD16(0xF4) + n;
+        }
+        a1 = cz - SPAD16S(0xF4);
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (a1);
+        fnl_shared_finish_flag = (0x20);
+        fnl_shared_finish_lo = (fnl35_lo);
+        fnl_shared_finish_hi = (fnl35_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    case 2:
+        q = (v1 * s1) / a2;
+        n = (a2 * (fnl35_yb - SPAD16S(0xC2))) / v1;
+        t0 = a3 + q;
+        if (n > 0) {
+            SPAD16(0xFC) = SPAD16(0xFC) - n;
+        }
+        a1 = cz + SPAD16S(0xFC);
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (a1);
+        fnl_shared_finish_flag = (0x20);
+        fnl_shared_finish_lo = (fnl35_lo);
+        fnl_shared_finish_hi = (fnl35_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    default:
+        q = (v1 * (fnl35_x1 - cx)) / w;
+        n = (w * (fnl35_yb - SPAD16S(0xC2))) / v1;
+        t0 = a3 + q;
+        if (n > 0) {
+            SPAD16(0xF0) = SPAD16(0xF0) + n;
+        }
+        a1 = SPAD16S(0xC0) - SPAD16S(0xF0);
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (a1);
+        fnl_shared_finish_flag = (0x10);
+        fnl_shared_finish_lo = (fnl35_lo);
+        fnl_shared_finish_hi = (fnl35_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+
+    }
@@ -2232 +2976,26 @@
-        return Bdc8_ramp(lo, ya, yb, z0, z1, 1, 1);
+        {
+        s32 fnl36_lo = (lo);
+        s32 fnl36_ya = (ya);
+        s32 fnl36_yb = (yb);
+        s32 fnl36_c0 = (z0);
+        s32 fnl36_c1 = (z1);
+        int fnl36_z = (1);
+        int fnl36_far = (1);
+
+    s32 s = fnl36_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s32 den = fnl36_c1 - fnl36_c0;
+    s32 a3 = fnl36_ya + ((fnl36_yb - fnl36_ya) * s) / den;
+    s32 c = fnl36_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = fnl36_far ? fnl36_c1 - c : c - fnl36_c0;
+    s32 t0 = a3 + ((fnl36_yb - a3) * v) / den;
+
+    if (fnl36_yb < t0) {
+        t0 = fnl36_yb;
+    }
+    {
+        fnl_shared_ramp_end_y = (t0);
+        fnl_shared_ramp_end_lo = (fnl36_lo);
+        goto fnl_tail_Bdc8_ramp_end;
+    }
+
+    }
@@ -2234 +3003,26 @@
-        return Bdc8_ramp(lo, ya, yb, z0, z1, 1, 0);
+        {
+        s32 fnl37_lo = (lo);
+        s32 fnl37_ya = (ya);
+        s32 fnl37_yb = (yb);
+        s32 fnl37_c0 = (z0);
+        s32 fnl37_c1 = (z1);
+        int fnl37_z = (1);
+        int fnl37_far = (0);
+
+    s32 s = fnl37_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s32 den = fnl37_c1 - fnl37_c0;
+    s32 a3 = fnl37_ya + ((fnl37_yb - fnl37_ya) * s) / den;
+    s32 c = fnl37_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = fnl37_far ? fnl37_c1 - c : c - fnl37_c0;
+    s32 t0 = a3 + ((fnl37_yb - a3) * v) / den;
+
+    if (fnl37_yb < t0) {
+        t0 = fnl37_yb;
+    }
+    {
+        fnl_shared_ramp_end_y = (t0);
+        fnl_shared_ramp_end_lo = (fnl37_lo);
+        goto fnl_tail_Bdc8_ramp_end;
+    }
+
+    }
@@ -2236 +3030,26 @@
-        return Bdc8_ramp(lo, ya, yb, x0, x1, 0, 0);
+        {
+        s32 fnl38_lo = (lo);
+        s32 fnl38_ya = (ya);
+        s32 fnl38_yb = (yb);
+        s32 fnl38_c0 = (x0);
+        s32 fnl38_c1 = (x1);
+        int fnl38_z = (0);
+        int fnl38_far = (0);
+
+    s32 s = fnl38_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s32 den = fnl38_c1 - fnl38_c0;
+    s32 a3 = fnl38_ya + ((fnl38_yb - fnl38_ya) * s) / den;
+    s32 c = fnl38_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = fnl38_far ? fnl38_c1 - c : c - fnl38_c0;
+    s32 t0 = a3 + ((fnl38_yb - a3) * v) / den;
+
+    if (fnl38_yb < t0) {
+        t0 = fnl38_yb;
+    }
+    {
+        fnl_shared_ramp_end_y = (t0);
+        fnl_shared_ramp_end_lo = (fnl38_lo);
+        goto fnl_tail_Bdc8_ramp_end;
+    }
+
+    }
@@ -2238 +3057,26 @@
-        return Bdc8_ramp(lo, ya, yb, x0, x1, 0, 1);
+        {
+        s32 fnl39_lo = (lo);
+        s32 fnl39_ya = (ya);
+        s32 fnl39_yb = (yb);
+        s32 fnl39_c0 = (x0);
+        s32 fnl39_c1 = (x1);
+        int fnl39_z = (0);
+        int fnl39_far = (1);
+
+    s32 s = fnl39_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s32 den = fnl39_c1 - fnl39_c0;
+    s32 a3 = fnl39_ya + ((fnl39_yb - fnl39_ya) * s) / den;
+    s32 c = fnl39_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = fnl39_far ? fnl39_c1 - c : c - fnl39_c0;
+    s32 t0 = a3 + ((fnl39_yb - a3) * v) / den;
+
+    if (fnl39_yb < t0) {
+        t0 = fnl39_yb;
+    }
+    {
+        fnl_shared_ramp_end_y = (t0);
+        fnl_shared_ramp_end_lo = (fnl39_lo);
+        goto fnl_tail_Bdc8_ramp_end;
+    }
+
+    }
@@ -2240 +3084,68 @@
-        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 9, 0, 0, 0);
+        {
+        int fnl40_skip = (1);
+        s32 fnl40_lo = (lo);
+        s32 fnl40_hi = (hi);
+        s32 fnl40_ya = (ya);
+        s32 fnl40_yb = (yb);
+        s32 fnl40_x0 = (x0);
+        s32 fnl40_x1 = (x1);
+        s32 fnl40_z0 = (z0);
+        s32 fnl40_z1 = (z1);
+        s32 fnl40_mask = (9);
+        int fnl40_xs = (0);
+        int fnl40_zs = (0);
+        int fnl40_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl40_xs ? 0xF0 : 0xF8, zo = fnl40_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl40_mask)) != 0 && SPAD16S(0xC2) - (fnl40_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl40_lo);
+        fnl_shared_step_hi = (fnl40_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl40_xs ? cx - xe : xe - cx;
+    a0 = fnl40_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl40_yb - fnl40_ya;
+    num = a2 * ((fnl40_xs ? fnl40_x1 - cx : cx - fnl40_x0) + (fnl40_zs ? cz - fnl40_z0 : fnl40_z1 - cz));
+    w = fnl40_x1 - fnl40_x0;
+    q = num / w;
+    t0 = fnl40_up ? fnl40_yb - q : fnl40_ya + q;
+    if (fnl40_skip) {
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl40_lo);
+        fnl_shared_finish_hi = (fnl40_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+    a3 = fnl40_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl40_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl40_z1 - fnl40_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl40_zs ? ze - q3 : ze + q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl40_lo);
+        fnl_shared_finish_hi = (fnl40_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2242 +3153,68 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 9, 0, 0, 0);
+        {
+        int fnl42_skip = (0);
+        s32 fnl42_lo = (lo);
+        s32 fnl42_hi = (hi);
+        s32 fnl42_ya = (ya);
+        s32 fnl42_yb = (yb);
+        s32 fnl42_x0 = (x0);
+        s32 fnl42_x1 = (x1);
+        s32 fnl42_z0 = (z0);
+        s32 fnl42_z1 = (z1);
+        s32 fnl42_mask = (9);
+        int fnl42_xs = (0);
+        int fnl42_zs = (0);
+        int fnl42_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl42_xs ? 0xF0 : 0xF8, zo = fnl42_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl42_mask)) != 0 && SPAD16S(0xC2) - (fnl42_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl42_lo);
+        fnl_shared_step_hi = (fnl42_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl42_xs ? cx - xe : xe - cx;
+    a0 = fnl42_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl42_yb - fnl42_ya;
+    num = a2 * ((fnl42_xs ? fnl42_x1 - cx : cx - fnl42_x0) + (fnl42_zs ? cz - fnl42_z0 : fnl42_z1 - cz));
+    w = fnl42_x1 - fnl42_x0;
+    q = num / w;
+    t0 = fnl42_up ? fnl42_yb - q : fnl42_ya + q;
+    if (fnl42_skip) {
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl42_lo);
+        fnl_shared_finish_hi = (fnl42_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+    a3 = fnl42_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl42_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl42_z1 - fnl42_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl42_zs ? ze - q3 : ze + q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl42_lo);
+        fnl_shared_finish_hi = (fnl42_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2244 +3222,68 @@
-        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 0xA, 1, 0, 0);
+        {
+        int fnl44_skip = (1);
+        s32 fnl44_lo = (lo);
+        s32 fnl44_hi = (hi);
+        s32 fnl44_ya = (ya);
+        s32 fnl44_yb = (yb);
+        s32 fnl44_x0 = (x0);
+        s32 fnl44_x1 = (x1);
+        s32 fnl44_z0 = (z0);
+        s32 fnl44_z1 = (z1);
+        s32 fnl44_mask = (0xA);
+        int fnl44_xs = (1);
+        int fnl44_zs = (0);
+        int fnl44_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl44_xs ? 0xF0 : 0xF8, zo = fnl44_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl44_mask)) != 0 && SPAD16S(0xC2) - (fnl44_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl44_lo);
+        fnl_shared_step_hi = (fnl44_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl44_xs ? cx - xe : xe - cx;
+    a0 = fnl44_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl44_yb - fnl44_ya;
+    num = a2 * ((fnl44_xs ? fnl44_x1 - cx : cx - fnl44_x0) + (fnl44_zs ? cz - fnl44_z0 : fnl44_z1 - cz));
+    w = fnl44_x1 - fnl44_x0;
+    q = num / w;
+    t0 = fnl44_up ? fnl44_yb - q : fnl44_ya + q;
+    if (fnl44_skip) {
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl44_lo);
+        fnl_shared_finish_hi = (fnl44_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+    a3 = fnl44_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl44_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl44_z1 - fnl44_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl44_zs ? ze - q3 : ze + q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl44_lo);
+        fnl_shared_finish_hi = (fnl44_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2246 +3291,68 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 0xA, 1, 0, 0);
+        {
+        int fnl46_skip = (0);
+        s32 fnl46_lo = (lo);
+        s32 fnl46_hi = (hi);
+        s32 fnl46_ya = (ya);
+        s32 fnl46_yb = (yb);
+        s32 fnl46_x0 = (x0);
+        s32 fnl46_x1 = (x1);
+        s32 fnl46_z0 = (z0);
+        s32 fnl46_z1 = (z1);
+        s32 fnl46_mask = (0xA);
+        int fnl46_xs = (1);
+        int fnl46_zs = (0);
+        int fnl46_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl46_xs ? 0xF0 : 0xF8, zo = fnl46_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl46_mask)) != 0 && SPAD16S(0xC2) - (fnl46_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl46_lo);
+        fnl_shared_step_hi = (fnl46_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl46_xs ? cx - xe : xe - cx;
+    a0 = fnl46_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl46_yb - fnl46_ya;
+    num = a2 * ((fnl46_xs ? fnl46_x1 - cx : cx - fnl46_x0) + (fnl46_zs ? cz - fnl46_z0 : fnl46_z1 - cz));
+    w = fnl46_x1 - fnl46_x0;
+    q = num / w;
+    t0 = fnl46_up ? fnl46_yb - q : fnl46_ya + q;
+    if (fnl46_skip) {
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl46_lo);
+        fnl_shared_finish_hi = (fnl46_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+    a3 = fnl46_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl46_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl46_z1 - fnl46_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl46_zs ? ze - q3 : ze + q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl46_lo);
+        fnl_shared_finish_hi = (fnl46_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2248 +3360,68 @@
-        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 5, 0, 1, 0);
+        {
+        int fnl48_skip = (1);
+        s32 fnl48_lo = (lo);
+        s32 fnl48_hi = (hi);
+        s32 fnl48_ya = (ya);
+        s32 fnl48_yb = (yb);
+        s32 fnl48_x0 = (x0);
+        s32 fnl48_x1 = (x1);
+        s32 fnl48_z0 = (z0);
+        s32 fnl48_z1 = (z1);
+        s32 fnl48_mask = (5);
+        int fnl48_xs = (0);
+        int fnl48_zs = (1);
+        int fnl48_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl48_xs ? 0xF0 : 0xF8, zo = fnl48_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl48_mask)) != 0 && SPAD16S(0xC2) - (fnl48_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl48_lo);
+        fnl_shared_step_hi = (fnl48_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl48_xs ? cx - xe : xe - cx;
+    a0 = fnl48_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl48_yb - fnl48_ya;
+    num = a2 * ((fnl48_xs ? fnl48_x1 - cx : cx - fnl48_x0) + (fnl48_zs ? cz - fnl48_z0 : fnl48_z1 - cz));
+    w = fnl48_x1 - fnl48_x0;
+    q = num / w;
+    t0 = fnl48_up ? fnl48_yb - q : fnl48_ya + q;
+    if (fnl48_skip) {
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl48_lo);
+        fnl_shared_finish_hi = (fnl48_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+    a3 = fnl48_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl48_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl48_z1 - fnl48_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl48_zs ? ze - q3 : ze + q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl48_lo);
+        fnl_shared_finish_hi = (fnl48_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2250 +3429,68 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 5, 0, 1, 0);
+        {
+        int fnl50_skip = (0);
+        s32 fnl50_lo = (lo);
+        s32 fnl50_hi = (hi);
+        s32 fnl50_ya = (ya);
+        s32 fnl50_yb = (yb);
+        s32 fnl50_x0 = (x0);
+        s32 fnl50_x1 = (x1);
+        s32 fnl50_z0 = (z0);
+        s32 fnl50_z1 = (z1);
+        s32 fnl50_mask = (5);
+        int fnl50_xs = (0);
+        int fnl50_zs = (1);
+        int fnl50_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl50_xs ? 0xF0 : 0xF8, zo = fnl50_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl50_mask)) != 0 && SPAD16S(0xC2) - (fnl50_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl50_lo);
+        fnl_shared_step_hi = (fnl50_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl50_xs ? cx - xe : xe - cx;
+    a0 = fnl50_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl50_yb - fnl50_ya;
+    num = a2 * ((fnl50_xs ? fnl50_x1 - cx : cx - fnl50_x0) + (fnl50_zs ? cz - fnl50_z0 : fnl50_z1 - cz));
+    w = fnl50_x1 - fnl50_x0;
+    q = num / w;
+    t0 = fnl50_up ? fnl50_yb - q : fnl50_ya + q;
+    if (fnl50_skip) {
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl50_lo);
+        fnl_shared_finish_hi = (fnl50_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+    a3 = fnl50_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl50_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl50_z1 - fnl50_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl50_zs ? ze - q3 : ze + q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl50_lo);
+        fnl_shared_finish_hi = (fnl50_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2252 +3498,68 @@
-        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 6, 1, 1, 0);
+        {
+        int fnl52_skip = (1);
+        s32 fnl52_lo = (lo);
+        s32 fnl52_hi = (hi);
+        s32 fnl52_ya = (ya);
+        s32 fnl52_yb = (yb);
+        s32 fnl52_x0 = (x0);
+        s32 fnl52_x1 = (x1);
+        s32 fnl52_z0 = (z0);
+        s32 fnl52_z1 = (z1);
+        s32 fnl52_mask = (6);
+        int fnl52_xs = (1);
+        int fnl52_zs = (1);
+        int fnl52_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl52_xs ? 0xF0 : 0xF8, zo = fnl52_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl52_mask)) != 0 && SPAD16S(0xC2) - (fnl52_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl52_lo);
+        fnl_shared_step_hi = (fnl52_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl52_xs ? cx - xe : xe - cx;
+    a0 = fnl52_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl52_yb - fnl52_ya;
+    num = a2 * ((fnl52_xs ? fnl52_x1 - cx : cx - fnl52_x0) + (fnl52_zs ? cz - fnl52_z0 : fnl52_z1 - cz));
+    w = fnl52_x1 - fnl52_x0;
+    q = num / w;
+    t0 = fnl52_up ? fnl52_yb - q : fnl52_ya + q;
+    if (fnl52_skip) {
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl52_lo);
+        fnl_shared_finish_hi = (fnl52_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+    a3 = fnl52_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl52_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl52_z1 - fnl52_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl52_zs ? ze - q3 : ze + q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl52_lo);
+        fnl_shared_finish_hi = (fnl52_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2254 +3567,68 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 6, 1, 1, 0);
+        {
+        int fnl54_skip = (0);
+        s32 fnl54_lo = (lo);
+        s32 fnl54_hi = (hi);
+        s32 fnl54_ya = (ya);
+        s32 fnl54_yb = (yb);
+        s32 fnl54_x0 = (x0);
+        s32 fnl54_x1 = (x1);
+        s32 fnl54_z0 = (z0);
+        s32 fnl54_z1 = (z1);
+        s32 fnl54_mask = (6);
+        int fnl54_xs = (1);
+        int fnl54_zs = (1);
+        int fnl54_up = (0);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl54_xs ? 0xF0 : 0xF8, zo = fnl54_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl54_mask)) != 0 && SPAD16S(0xC2) - (fnl54_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl54_lo);
+        fnl_shared_step_hi = (fnl54_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl54_xs ? cx - xe : xe - cx;
+    a0 = fnl54_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl54_yb - fnl54_ya;
+    num = a2 * ((fnl54_xs ? fnl54_x1 - cx : cx - fnl54_x0) + (fnl54_zs ? cz - fnl54_z0 : fnl54_z1 - cz));
+    w = fnl54_x1 - fnl54_x0;
+    q = num / w;
+    t0 = fnl54_up ? fnl54_yb - q : fnl54_ya + q;
+    if (fnl54_skip) {
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl54_lo);
+        fnl_shared_finish_hi = (fnl54_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+    a3 = fnl54_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl54_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl54_z1 - fnl54_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl54_zs ? ze - q3 : ze + q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl54_lo);
+        fnl_shared_finish_hi = (fnl54_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2256 +3636,68 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 6, 0, 0, 1);
+        {
+        int fnl56_skip = (0);
+        s32 fnl56_lo = (lo);
+        s32 fnl56_hi = (hi);
+        s32 fnl56_ya = (ya);
+        s32 fnl56_yb = (yb);
+        s32 fnl56_x0 = (x0);
+        s32 fnl56_x1 = (x1);
+        s32 fnl56_z0 = (z0);
+        s32 fnl56_z1 = (z1);
+        s32 fnl56_mask = (6);
+        int fnl56_xs = (0);
+        int fnl56_zs = (0);
+        int fnl56_up = (1);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl56_xs ? 0xF0 : 0xF8, zo = fnl56_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl56_mask)) != 0 && SPAD16S(0xC2) - (fnl56_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl56_lo);
+        fnl_shared_step_hi = (fnl56_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl56_xs ? cx - xe : xe - cx;
+    a0 = fnl56_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl56_yb - fnl56_ya;
+    num = a2 * ((fnl56_xs ? fnl56_x1 - cx : cx - fnl56_x0) + (fnl56_zs ? cz - fnl56_z0 : fnl56_z1 - cz));
+    w = fnl56_x1 - fnl56_x0;
+    q = num / w;
+    t0 = fnl56_up ? fnl56_yb - q : fnl56_ya + q;
+    if (fnl56_skip) {
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl56_lo);
+        fnl_shared_finish_hi = (fnl56_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+    a3 = fnl56_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl56_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl56_z1 - fnl56_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl56_zs ? ze - q3 : ze + q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl56_lo);
+        fnl_shared_finish_hi = (fnl56_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2258 +3705,68 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 5, 1, 0, 1);
+        {
+        int fnl58_skip = (0);
+        s32 fnl58_lo = (lo);
+        s32 fnl58_hi = (hi);
+        s32 fnl58_ya = (ya);
+        s32 fnl58_yb = (yb);
+        s32 fnl58_x0 = (x0);
+        s32 fnl58_x1 = (x1);
+        s32 fnl58_z0 = (z0);
+        s32 fnl58_z1 = (z1);
+        s32 fnl58_mask = (5);
+        int fnl58_xs = (1);
+        int fnl58_zs = (0);
+        int fnl58_up = (1);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl58_xs ? 0xF0 : 0xF8, zo = fnl58_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl58_mask)) != 0 && SPAD16S(0xC2) - (fnl58_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl58_lo);
+        fnl_shared_step_hi = (fnl58_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl58_xs ? cx - xe : xe - cx;
+    a0 = fnl58_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl58_yb - fnl58_ya;
+    num = a2 * ((fnl58_xs ? fnl58_x1 - cx : cx - fnl58_x0) + (fnl58_zs ? cz - fnl58_z0 : fnl58_z1 - cz));
+    w = fnl58_x1 - fnl58_x0;
+    q = num / w;
+    t0 = fnl58_up ? fnl58_yb - q : fnl58_ya + q;
+    if (fnl58_skip) {
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl58_lo);
+        fnl_shared_finish_hi = (fnl58_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+    a3 = fnl58_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl58_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl58_z1 - fnl58_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl58_zs ? ze - q3 : ze + q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl58_lo);
+        fnl_shared_finish_hi = (fnl58_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2260 +3774,68 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 0xA, 0, 1, 1);
+        {
+        int fnl60_skip = (0);
+        s32 fnl60_lo = (lo);
+        s32 fnl60_hi = (hi);
+        s32 fnl60_ya = (ya);
+        s32 fnl60_yb = (yb);
+        s32 fnl60_x0 = (x0);
+        s32 fnl60_x1 = (x1);
+        s32 fnl60_z0 = (z0);
+        s32 fnl60_z1 = (z1);
+        s32 fnl60_mask = (0xA);
+        int fnl60_xs = (0);
+        int fnl60_zs = (1);
+        int fnl60_up = (1);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl60_xs ? 0xF0 : 0xF8, zo = fnl60_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl60_mask)) != 0 && SPAD16S(0xC2) - (fnl60_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl60_lo);
+        fnl_shared_step_hi = (fnl60_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl60_xs ? cx - xe : xe - cx;
+    a0 = fnl60_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl60_yb - fnl60_ya;
+    num = a2 * ((fnl60_xs ? fnl60_x1 - cx : cx - fnl60_x0) + (fnl60_zs ? cz - fnl60_z0 : fnl60_z1 - cz));
+    w = fnl60_x1 - fnl60_x0;
+    q = num / w;
+    t0 = fnl60_up ? fnl60_yb - q : fnl60_ya + q;
+    if (fnl60_skip) {
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl60_lo);
+        fnl_shared_finish_hi = (fnl60_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+    a3 = fnl60_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl60_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl60_z1 - fnl60_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl60_zs ? ze - q3 : ze + q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl60_lo);
+        fnl_shared_finish_hi = (fnl60_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2262 +3843,68 @@
-        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 9, 1, 1, 1);
+        {
+        int fnl62_skip = (0);
+        s32 fnl62_lo = (lo);
+        s32 fnl62_hi = (hi);
+        s32 fnl62_ya = (ya);
+        s32 fnl62_yb = (yb);
+        s32 fnl62_x0 = (x0);
+        s32 fnl62_x1 = (x1);
+        s32 fnl62_z0 = (z0);
+        s32 fnl62_z1 = (z1);
+        s32 fnl62_mask = (9);
+        int fnl62_xs = (1);
+        int fnl62_zs = (1);
+        int fnl62_up = (1);
+
+    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
+    s32 xo = fnl62_xs ? 0xF0 : 0xF8, zo = fnl62_zs ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl62_mask)) != 0 && SPAD16S(0xC2) - (fnl62_lo) < 0x20)) {
+        {
+        fnl_shared_step_lo = (fnl62_lo);
+        fnl_shared_step_hi = (fnl62_hi);
+        goto fnl_tail_Bdc8_step;
+    }
+    }
+    xe = SPAD16S(xo);
+    cx = SPAD16S(0xC0);
+    ze = SPAD16S(zo);
+    cz = SPAD16S(0xC4);
+    lim = fnl62_xs ? cx - xe : xe - cx;
+    a0 = fnl62_zs ? ze - cz : cz - ze;
+    if (a0 < lim) {
+        lim = a0;
+    }
+    a2 = fnl62_yb - fnl62_ya;
+    num = a2 * ((fnl62_xs ? fnl62_x1 - cx : cx - fnl62_x0) + (fnl62_zs ? cz - fnl62_z0 : fnl62_z1 - cz));
+    w = fnl62_x1 - fnl62_x0;
+    q = num / w;
+    t0 = fnl62_up ? fnl62_yb - q : fnl62_ya + q;
+    if (fnl62_skip) {
+        {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl62_lo);
+        fnl_shared_finish_hi = (fnl62_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+    }
+    a3 = fnl62_yb - SPAD16S(0xC2);
+    q2 = (w * a3) / a2;
+    if (q2 > 0) {
+        SPAD16(xo) = fnl62_xs ? xe + q2 : xe - q2;
+    }
+    q3 = ((fnl62_z1 - fnl62_z0) * a3) / a2;
+    if (q3 > 0) {
+        SPAD16(zo) = fnl62_zs ? ze - q3 : ze + q3;
+    }
+    {
+        fnl_shared_finish_y = (t0);
+        fnl_shared_finish_lim = (lim);
+        fnl_shared_finish_flag = (0x30);
+        fnl_shared_finish_lo = (fnl62_lo);
+        fnl_shared_finish_hi = (fnl62_hi);
+        goto fnl_tail_Bdc8_finish;
+    }
+
+    }
@@ -2264,0 +3913,95 @@
+    }
+
+fnl_tail_Bdc8_step: {
+
+    s32 cy = SPAD16S(0xC2);
+    u16 a, b;
+
+    if (!(fnl_shared_step_lo < cy) || !(cy < fnl_shared_step_hi)) {
+        return 0;
+    }
+    a = SPAD16(0x112);
+    b = SPAD16(0x116);
+    SPAD16(0xC2) = fnl_shared_step_lo;
+    SPAD16(0x108) = 0;
+    SPAD8(0xFF) = 0x20;
+    SPAD16(0x106) = a;
+    SPAD16(0x10A) = b;
+    return 1;
+
+    }
+fnl_tail_Bdc8_finish: {
+
+    s32 cy;
+
+    fnl_shared_finish_y -= SPAD16S(0x12E);
+    cy = SPAD16S(0xC2);
+    if (!(fnl_shared_finish_y < cy) || !(cy < fnl_shared_finish_hi)) {
+        return 0;
+    }
+    if (SPAD8(0xF6) == 0 && cy - fnl_shared_finish_y < 0x20 && cy - fnl_shared_finish_lo < fnl_shared_finish_lim) {
+        SPAD16(0xC2) = fnl_shared_finish_y;
+        SPAD16(0x108) = 0;
+        return 1;
+    }
+    SPAD16(0xF2) = fnl_shared_finish_y;
+    SPAD16(0xFA) = fnl_shared_finish_hi;
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl_shared_finish_flag | 0x43) != 0) {
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+    if (SPAD16S(0xD2) >= 0) {
+        SPAD16(0xF6) = 0x100;
+    }
+    return 1;
+
+    }
+fnl_tail_Bdc8_ramp_end: {
+
+    s32 cy;
+
+    fnl_shared_ramp_end_y -= SPAD16S(0x12C);
+    cy = SPAD16S(0xC2);
+    if (!(fnl_shared_ramp_end_lo < cy) || !(cy < fnl_shared_ramp_end_y)) {
+        return 0;
+    }
+    SPAD16(0xC2) = fnl_shared_ramp_end_y + 1;
+    {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    return 1;
+
+    }
+fnl_tail_Bdc8_ff14: {
+
+    {
+        s32 fnl1_r = (Map_wall_resolve_diagonal(SPADP(0xC0), (s32)(fnl_shared_ff14_t >> 4) - 2));
+
+    if (fnl1_r != 0) {
+        if (SPAD16S(0xD2) >= 0) {
+            SPAD16(0xF6) = 0x100;
+        }
+        {
+
+
+    SPAD16(0x106) = 0;
+    SPAD16(0x108) = 0;
+    SPAD16(0x10A) = 0;
+
+    }
+    }
+
+    }
+    return 1;
+
```

### specialized-helper-constant-axes

New explicit source specialization of helper axis/sign/mask literals while expanding the switch. The prior full-inline control declared locals z=0/1 and sg=+/-1, leaving old gcc to remove their type-axis alternatives late; the target contains fixed per-type axes and no runtime axis selector. Substitute literal arguments directly (no evaluation to preserve) and capture every nonliteral once. No per-function flags or shared helper edit.

Individual link: 2852 / 196610 / 14876:9532. Physical linked words different: 3656.

Patch base: earlier `explicit-all-helper-control-flow` form of this function (apply its patch first). Figures still compare with the original expected code.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2281,4 +2280,0 @@
-        s32 fnl13_m1 = (1);
-        s32 fnl13_w1 = (0);
-        s32 fnl13_m2 = (8);
-        s32 fnl13_w2 = (0);
@@ -2290 +2286 @@
-        if ((SPAD8(0xFF) & fnl13_m1) != 0) {
+        if ((SPAD8(0xFF) & (1)) != 0) {
@@ -2292 +2288 @@
-        s32 fnl14_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl13_w1));
+        s32 fnl14_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), (0)));
@@ -2307 +2303 @@
-        if ((SPAD8(0xFF) & fnl13_m2) != 0) {
+        if ((SPAD8(0xFF) & (8)) != 0) {
@@ -2309 +2305 @@
-        s32 fnl15_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl13_w2));
+        s32 fnl15_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), (0)));
@@ -2367,4 +2362,0 @@
-        s32 fnl19_m1 = (2);
-        s32 fnl19_w1 = (0);
-        s32 fnl19_m2 = (8);
-        s32 fnl19_w2 = (1);
@@ -2376 +2368 @@
-        if ((SPAD8(0xFF) & fnl19_m1) != 0) {
+        if ((SPAD8(0xFF) & (2)) != 0) {
@@ -2378 +2370 @@
-        s32 fnl20_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl19_w1));
+        s32 fnl20_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), (0)));
@@ -2393 +2385 @@
-        if ((SPAD8(0xFF) & fnl19_m2) != 0) {
+        if ((SPAD8(0xFF) & (8)) != 0) {
@@ -2395 +2387 @@
-        s32 fnl21_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl19_w2));
+        s32 fnl21_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), (1)));
@@ -2453,4 +2444,0 @@
-        s32 fnl25_m1 = (1);
-        s32 fnl25_w1 = (1);
-        s32 fnl25_m2 = (4);
-        s32 fnl25_w2 = (0);
@@ -2462 +2450 @@
-        if ((SPAD8(0xFF) & fnl25_m1) != 0) {
+        if ((SPAD8(0xFF) & (1)) != 0) {
@@ -2464 +2452 @@
-        s32 fnl26_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl25_w1));
+        s32 fnl26_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), (1)));
@@ -2479 +2467 @@
-        if ((SPAD8(0xFF) & fnl25_m2) != 0) {
+        if ((SPAD8(0xFF) & (4)) != 0) {
@@ -2481 +2469 @@
-        s32 fnl27_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl25_w2));
+        s32 fnl27_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), (0)));
@@ -2539,4 +2526,0 @@
-        s32 fnl31_m1 = (2);
-        s32 fnl31_w1 = (1);
-        s32 fnl31_m2 = (4);
-        s32 fnl31_w2 = (1);
@@ -2548 +2532 @@
-        if ((SPAD8(0xFF) & fnl31_m1) != 0) {
+        if ((SPAD8(0xFF) & (2)) != 0) {
@@ -2550 +2534 @@
-        s32 fnl32_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl31_w1));
+        s32 fnl32_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), (1)));
@@ -2565 +2549 @@
-        if ((SPAD8(0xFF) & fnl31_m2) != 0) {
+        if ((SPAD8(0xFF) & (4)) != 0) {
@@ -2567 +2551 @@
-        s32 fnl33_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl31_w2));
+        s32 fnl33_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), (1)));
@@ -2655,3 +2638,0 @@
-        s32 fnl40_mask = (8);
-        int fnl40_z = (1);
-        int fnl40_sg = (1);
@@ -2662 +2643 @@
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl40_mask)) != 0 && SPAD16S(0xC2) - (fnl40_lo) < 0x20)) {
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (8)) != 0 && SPAD16S(0xC2) - (fnl40_lo) < 0x20)) {
@@ -2684 +2665 @@
-    s = fnl40_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s = (1) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -2687 +2668 @@
-    c = fnl40_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    c = (1) ? SPAD16S(0xC4) : SPAD16S(0xC0);
@@ -2690 +2671 @@
-    v = fnl40_sg > 0 ? fnl40_c1 - c : c - fnl40_c0;
+    v = (1) > 0 ? fnl40_c1 - c : c - fnl40_c0;
@@ -2692 +2673 @@
-    eo = fnl40_z ? (fnl40_sg > 0 ? 0xF4 : 0xFC) : (fnl40_sg > 0 ? 0xF0 : 0xF8);
+    eo = (1) ? ((1) > 0 ? 0xF4 : 0xFC) : ((1) > 0 ? 0xF0 : 0xF8);
@@ -2694 +2675 @@
-    lim = fnl40_sg > 0 ? c - e : e - c;
+    lim = (1) > 0 ? c - e : e - c;
@@ -2701 +2682 @@
-        SPAD16(eo) = fnl40_sg > 0 ? e + q3 : e - q3;
+        SPAD16(eo) = (1) > 0 ? e + q3 : e - q3;
@@ -2706 +2687 @@
-        s32 fnl43_flag = (fnl40_z ? 0x20 : 0x10);
+        s32 fnl43_flag = ((1) ? 0x20 : 0x10);
@@ -2750,3 +2730,0 @@
-        s32 fnl45_mask = (4);
-        int fnl45_z = (1);
-        int fnl45_sg = (-1);
@@ -2757 +2735 @@
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl45_mask)) != 0 && SPAD16S(0xC2) - (fnl45_lo) < 0x20)) {
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (4)) != 0 && SPAD16S(0xC2) - (fnl45_lo) < 0x20)) {
@@ -2779 +2757 @@
-    s = fnl45_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s = (1) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -2782 +2760 @@
-    c = fnl45_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    c = (1) ? SPAD16S(0xC4) : SPAD16S(0xC0);
@@ -2785 +2763 @@
-    v = fnl45_sg > 0 ? fnl45_c1 - c : c - fnl45_c0;
+    v = (-1) > 0 ? fnl45_c1 - c : c - fnl45_c0;
@@ -2787 +2765 @@
-    eo = fnl45_z ? (fnl45_sg > 0 ? 0xF4 : 0xFC) : (fnl45_sg > 0 ? 0xF0 : 0xF8);
+    eo = (1) ? ((-1) > 0 ? 0xF4 : 0xFC) : ((-1) > 0 ? 0xF0 : 0xF8);
@@ -2789 +2767 @@
-    lim = fnl45_sg > 0 ? c - e : e - c;
+    lim = (-1) > 0 ? c - e : e - c;
@@ -2796 +2774 @@
-        SPAD16(eo) = fnl45_sg > 0 ? e + q3 : e - q3;
+        SPAD16(eo) = (-1) > 0 ? e + q3 : e - q3;
@@ -2801 +2779 @@
-        s32 fnl48_flag = (fnl45_z ? 0x20 : 0x10);
+        s32 fnl48_flag = ((1) ? 0x20 : 0x10);
@@ -2845,3 +2822,0 @@
-        s32 fnl50_mask = (1);
-        int fnl50_z = (0);
-        int fnl50_sg = (-1);
@@ -2852 +2827 @@
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl50_mask)) != 0 && SPAD16S(0xC2) - (fnl50_lo) < 0x20)) {
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (1)) != 0 && SPAD16S(0xC2) - (fnl50_lo) < 0x20)) {
@@ -2874 +2849 @@
-    s = fnl50_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s = (0) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -2877 +2852 @@
-    c = fnl50_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    c = (0) ? SPAD16S(0xC4) : SPAD16S(0xC0);
@@ -2880 +2855 @@
-    v = fnl50_sg > 0 ? fnl50_c1 - c : c - fnl50_c0;
+    v = (-1) > 0 ? fnl50_c1 - c : c - fnl50_c0;
@@ -2882 +2857 @@
-    eo = fnl50_z ? (fnl50_sg > 0 ? 0xF4 : 0xFC) : (fnl50_sg > 0 ? 0xF0 : 0xF8);
+    eo = (0) ? ((-1) > 0 ? 0xF4 : 0xFC) : ((-1) > 0 ? 0xF0 : 0xF8);
@@ -2884 +2859 @@
-    lim = fnl50_sg > 0 ? c - e : e - c;
+    lim = (-1) > 0 ? c - e : e - c;
@@ -2891 +2866 @@
-        SPAD16(eo) = fnl50_sg > 0 ? e + q3 : e - q3;
+        SPAD16(eo) = (-1) > 0 ? e + q3 : e - q3;
@@ -2896 +2871 @@
-        s32 fnl53_flag = (fnl50_z ? 0x20 : 0x10);
+        s32 fnl53_flag = ((0) ? 0x20 : 0x10);
@@ -2940,3 +2914,0 @@
-        s32 fnl55_mask = (2);
-        int fnl55_z = (0);
-        int fnl55_sg = (1);
@@ -2947 +2919 @@
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl55_mask)) != 0 && SPAD16S(0xC2) - (fnl55_lo) < 0x20)) {
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (2)) != 0 && SPAD16S(0xC2) - (fnl55_lo) < 0x20)) {
@@ -2969 +2941 @@
-    s = fnl55_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s = (0) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -2972 +2944 @@
-    c = fnl55_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    c = (0) ? SPAD16S(0xC4) : SPAD16S(0xC0);
@@ -2975 +2947 @@
-    v = fnl55_sg > 0 ? fnl55_c1 - c : c - fnl55_c0;
+    v = (1) > 0 ? fnl55_c1 - c : c - fnl55_c0;
@@ -2977 +2949 @@
-    eo = fnl55_z ? (fnl55_sg > 0 ? 0xF4 : 0xFC) : (fnl55_sg > 0 ? 0xF0 : 0xF8);
+    eo = (0) ? ((1) > 0 ? 0xF4 : 0xFC) : ((1) > 0 ? 0xF0 : 0xF8);
@@ -2979 +2951 @@
-    lim = fnl55_sg > 0 ? c - e : e - c;
+    lim = (1) > 0 ? c - e : e - c;
@@ -2986 +2958 @@
-        SPAD16(eo) = fnl55_sg > 0 ? e + q3 : e - q3;
+        SPAD16(eo) = (1) > 0 ? e + q3 : e - q3;
@@ -2991 +2963 @@
-        s32 fnl58_flag = (fnl55_z ? 0x20 : 0x10);
+        s32 fnl58_flag = ((0) ? 0x20 : 0x10);
@@ -3035 +3006,0 @@
-        int fnl60_z = (1);
@@ -3039 +3010 @@
-    s = fnl60_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s = (1) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -3042 +3013 @@
-    c = fnl60_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    c = (1) ? SPAD16S(0xC4) : SPAD16S(0xC0);
@@ -3045,2 +3016,2 @@
-    if (fnl60_z ? c < fnl60_c0 + a1 / 2 : fnl60_c0 + a1 / 2 < c) {
-        t0 = a3 + (a0 * (fnl60_z ? fnl60_c1 - c : c - fnl60_c0)) / a1;
+    if ((1) ? c < fnl60_c0 + a1 / 2 : fnl60_c0 + a1 / 2 < c) {
+        t0 = a3 + (a0 * ((1) ? fnl60_c1 - c : c - fnl60_c0)) / a1;
@@ -3051 +3022 @@
-        if (fnl60_z) {
+        if ((1)) {
@@ -3063 +3034 @@
-        t0 = a3 + (a0 * (fnl60_z ? c - fnl60_c0 : fnl60_c1 - c)) / a1;
+        t0 = a3 + (a0 * ((1) ? c - fnl60_c0 : fnl60_c1 - c)) / a1;
@@ -3068 +3039 @@
-        if (fnl60_z) {
+        if ((1)) {
@@ -3083 +3054 @@
-        s32 fnl61_flag = (fnl60_z ? 0x20 : 0x10);
+        s32 fnl61_flag = ((1) ? 0x20 : 0x10);
@@ -3127 +3097,0 @@
-        int fnl63_z = (0);
@@ -3131 +3101 @@
-    s = fnl63_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s = (0) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -3134 +3104 @@
-    c = fnl63_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    c = (0) ? SPAD16S(0xC4) : SPAD16S(0xC0);
@@ -3137,2 +3107,2 @@
-    if (fnl63_z ? c < fnl63_c0 + a1 / 2 : fnl63_c0 + a1 / 2 < c) {
-        t0 = a3 + (a0 * (fnl63_z ? fnl63_c1 - c : c - fnl63_c0)) / a1;
+    if ((0) ? c < fnl63_c0 + a1 / 2 : fnl63_c0 + a1 / 2 < c) {
+        t0 = a3 + (a0 * ((0) ? fnl63_c1 - c : c - fnl63_c0)) / a1;
@@ -3143 +3113 @@
-        if (fnl63_z) {
+        if ((0)) {
@@ -3155 +3125 @@
-        t0 = a3 + (a0 * (fnl63_z ? c - fnl63_c0 : fnl63_c1 - c)) / a1;
+        t0 = a3 + (a0 * ((0) ? c - fnl63_c0 : fnl63_c1 - c)) / a1;
@@ -3160 +3130 @@
-        if (fnl63_z) {
+        if ((0)) {
@@ -3175 +3145 @@
-        s32 fnl64_flag = (fnl63_z ? 0x20 : 0x10);
+        s32 fnl64_flag = ((0) ? 0x20 : 0x10);
@@ -3243 +3212,0 @@
-        s32 fnl67_flag = (0x10);
@@ -3261 +3230 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl67_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x10) | 0x43) != 0) {
@@ -3288 +3256,0 @@
-        s32 fnl69_flag = (0x20);
@@ -3306 +3274 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl69_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x20) | 0x43) != 0) {
@@ -3333 +3300,0 @@
-        s32 fnl71_flag = (0x20);
@@ -3351 +3318 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl71_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x20) | 0x43) != 0) {
@@ -3378 +3344,0 @@
-        s32 fnl73_flag = (0x10);
@@ -3396 +3362 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl73_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x10) | 0x43) != 0) {
@@ -3422,4 +3388,2 @@
-        int fnl75_z = (1);
-        int fnl75_far = (1);
-
-    s32 s = fnl75_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+
+    s32 s = (1) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -3428,2 +3392,2 @@
-    s32 c = fnl75_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
-    s32 v = fnl75_far ? fnl75_c1 - c : c - fnl75_c0;
+    s32 c = (1) ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = (1) ? fnl75_c1 - c : c - fnl75_c0;
@@ -3467,4 +3431,2 @@
-        int fnl78_z = (1);
-        int fnl78_far = (0);
-
-    s32 s = fnl78_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+
+    s32 s = (1) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -3473,2 +3435,2 @@
-    s32 c = fnl78_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
-    s32 v = fnl78_far ? fnl78_c1 - c : c - fnl78_c0;
+    s32 c = (1) ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = (0) ? fnl78_c1 - c : c - fnl78_c0;
@@ -3512,4 +3474,2 @@
-        int fnl81_z = (0);
-        int fnl81_far = (0);
-
-    s32 s = fnl81_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+
+    s32 s = (0) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -3518,2 +3478,2 @@
-    s32 c = fnl81_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
-    s32 v = fnl81_far ? fnl81_c1 - c : c - fnl81_c0;
+    s32 c = (0) ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = (0) ? fnl81_c1 - c : c - fnl81_c0;
@@ -3557,4 +3517,2 @@
-        int fnl84_z = (0);
-        int fnl84_far = (1);
-
-    s32 s = fnl84_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+
+    s32 s = (0) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -3563,2 +3521,2 @@
-    s32 c = fnl84_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
-    s32 v = fnl84_far ? fnl84_c1 - c : c - fnl84_c0;
+    s32 c = (0) ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = (1) ? fnl84_c1 - c : c - fnl84_c0;
@@ -3597 +3554,0 @@
-        int fnl87_skip = (1);
@@ -3606,4 +3562,0 @@
-        s32 fnl87_mask = (9);
-        int fnl87_xs = (0);
-        int fnl87_zs = (0);
-        int fnl87_up = (0);
@@ -3612,3 +3565,3 @@
-    s32 xo = fnl87_xs ? 0xF0 : 0xF8, zo = fnl87_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl87_mask)) != 0 && SPAD16S(0xC2) - (fnl87_lo) < 0x20)) {
+    s32 xo = (0) ? 0xF0 : 0xF8, zo = (0) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (9)) != 0 && SPAD16S(0xC2) - (fnl87_lo) < 0x20)) {
@@ -3640,2 +3593,2 @@
-    lim = fnl87_xs ? cx - xe : xe - cx;
-    a0 = fnl87_zs ? ze - cz : cz - ze;
+    lim = (0) ? cx - xe : xe - cx;
+    a0 = (0) ? ze - cz : cz - ze;
@@ -3646 +3599 @@
-    num = a2 * ((fnl87_xs ? fnl87_x1 - cx : cx - fnl87_x0) + (fnl87_zs ? cz - fnl87_z0 : fnl87_z1 - cz));
+    num = a2 * (((0) ? fnl87_x1 - cx : cx - fnl87_x0) + ((0) ? cz - fnl87_z0 : fnl87_z1 - cz));
@@ -3649,2 +3602,2 @@
-    t0 = fnl87_up ? fnl87_yb - q : fnl87_ya + q;
-    if (fnl87_skip) {
+    t0 = (0) ? fnl87_yb - q : fnl87_ya + q;
+    if ((1)) {
@@ -3654 +3606,0 @@
-        s32 fnl90_flag = (0x30);
@@ -3672 +3624 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl90_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -3692 +3644 @@
-        SPAD16(xo) = fnl87_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (0) ? xe + q2 : xe - q2;
@@ -3696 +3648 @@
-        SPAD16(zo) = fnl87_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (0) ? ze - q3 : ze + q3;
@@ -3701 +3652,0 @@
-        s32 fnl92_flag = (0x30);
@@ -3719 +3670 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl92_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -3739 +3689,0 @@
-        int fnl94_skip = (0);
@@ -3748,4 +3697,0 @@
-        s32 fnl94_mask = (9);
-        int fnl94_xs = (0);
-        int fnl94_zs = (0);
-        int fnl94_up = (0);
@@ -3754,3 +3700,3 @@
-    s32 xo = fnl94_xs ? 0xF0 : 0xF8, zo = fnl94_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl94_mask)) != 0 && SPAD16S(0xC2) - (fnl94_lo) < 0x20)) {
+    s32 xo = (0) ? 0xF0 : 0xF8, zo = (0) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (9)) != 0 && SPAD16S(0xC2) - (fnl94_lo) < 0x20)) {
@@ -3782,2 +3728,2 @@
-    lim = fnl94_xs ? cx - xe : xe - cx;
-    a0 = fnl94_zs ? ze - cz : cz - ze;
+    lim = (0) ? cx - xe : xe - cx;
+    a0 = (0) ? ze - cz : cz - ze;
@@ -3788 +3734 @@
-    num = a2 * ((fnl94_xs ? fnl94_x1 - cx : cx - fnl94_x0) + (fnl94_zs ? cz - fnl94_z0 : fnl94_z1 - cz));
+    num = a2 * (((0) ? fnl94_x1 - cx : cx - fnl94_x0) + ((0) ? cz - fnl94_z0 : fnl94_z1 - cz));
@@ -3791,2 +3737,2 @@
-    t0 = fnl94_up ? fnl94_yb - q : fnl94_ya + q;
-    if (fnl94_skip) {
+    t0 = (0) ? fnl94_yb - q : fnl94_ya + q;
+    if ((0)) {
@@ -3796 +3741,0 @@
-        s32 fnl97_flag = (0x30);
@@ -3814 +3759 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl97_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -3834 +3779 @@
-        SPAD16(xo) = fnl94_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (0) ? xe + q2 : xe - q2;
@@ -3838 +3783 @@
-        SPAD16(zo) = fnl94_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (0) ? ze - q3 : ze + q3;
@@ -3843 +3787,0 @@
-        s32 fnl99_flag = (0x30);
@@ -3861 +3805 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl99_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -3881 +3824,0 @@
-        int fnl101_skip = (1);
@@ -3890,4 +3832,0 @@
-        s32 fnl101_mask = (0xA);
-        int fnl101_xs = (1);
-        int fnl101_zs = (0);
-        int fnl101_up = (0);
@@ -3896,3 +3835,3 @@
-    s32 xo = fnl101_xs ? 0xF0 : 0xF8, zo = fnl101_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl101_mask)) != 0 && SPAD16S(0xC2) - (fnl101_lo) < 0x20)) {
+    s32 xo = (1) ? 0xF0 : 0xF8, zo = (0) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (0xA)) != 0 && SPAD16S(0xC2) - (fnl101_lo) < 0x20)) {
@@ -3924,2 +3863,2 @@
-    lim = fnl101_xs ? cx - xe : xe - cx;
-    a0 = fnl101_zs ? ze - cz : cz - ze;
+    lim = (1) ? cx - xe : xe - cx;
+    a0 = (0) ? ze - cz : cz - ze;
@@ -3930 +3869 @@
-    num = a2 * ((fnl101_xs ? fnl101_x1 - cx : cx - fnl101_x0) + (fnl101_zs ? cz - fnl101_z0 : fnl101_z1 - cz));
+    num = a2 * (((1) ? fnl101_x1 - cx : cx - fnl101_x0) + ((0) ? cz - fnl101_z0 : fnl101_z1 - cz));
@@ -3933,2 +3872,2 @@
-    t0 = fnl101_up ? fnl101_yb - q : fnl101_ya + q;
-    if (fnl101_skip) {
+    t0 = (0) ? fnl101_yb - q : fnl101_ya + q;
+    if ((1)) {
@@ -3938 +3876,0 @@
-        s32 fnl104_flag = (0x30);
@@ -3956 +3894 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl104_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -3976 +3914 @@
-        SPAD16(xo) = fnl101_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (1) ? xe + q2 : xe - q2;
@@ -3980 +3918 @@
-        SPAD16(zo) = fnl101_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (0) ? ze - q3 : ze + q3;
@@ -3985 +3922,0 @@
-        s32 fnl106_flag = (0x30);
@@ -4003 +3940 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl106_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4023 +3959,0 @@
-        int fnl108_skip = (0);
@@ -4032,4 +3967,0 @@
-        s32 fnl108_mask = (0xA);
-        int fnl108_xs = (1);
-        int fnl108_zs = (0);
-        int fnl108_up = (0);
@@ -4038,3 +3970,3 @@
-    s32 xo = fnl108_xs ? 0xF0 : 0xF8, zo = fnl108_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl108_mask)) != 0 && SPAD16S(0xC2) - (fnl108_lo) < 0x20)) {
+    s32 xo = (1) ? 0xF0 : 0xF8, zo = (0) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (0xA)) != 0 && SPAD16S(0xC2) - (fnl108_lo) < 0x20)) {
@@ -4066,2 +3998,2 @@
-    lim = fnl108_xs ? cx - xe : xe - cx;
-    a0 = fnl108_zs ? ze - cz : cz - ze;
+    lim = (1) ? cx - xe : xe - cx;
+    a0 = (0) ? ze - cz : cz - ze;
@@ -4072 +4004 @@
-    num = a2 * ((fnl108_xs ? fnl108_x1 - cx : cx - fnl108_x0) + (fnl108_zs ? cz - fnl108_z0 : fnl108_z1 - cz));
+    num = a2 * (((1) ? fnl108_x1 - cx : cx - fnl108_x0) + ((0) ? cz - fnl108_z0 : fnl108_z1 - cz));
@@ -4075,2 +4007,2 @@
-    t0 = fnl108_up ? fnl108_yb - q : fnl108_ya + q;
-    if (fnl108_skip) {
+    t0 = (0) ? fnl108_yb - q : fnl108_ya + q;
+    if ((0)) {
@@ -4080 +4011,0 @@
-        s32 fnl111_flag = (0x30);
@@ -4098 +4029 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl111_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4118 +4049 @@
-        SPAD16(xo) = fnl108_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (1) ? xe + q2 : xe - q2;
@@ -4122 +4053 @@
-        SPAD16(zo) = fnl108_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (0) ? ze - q3 : ze + q3;
@@ -4127 +4057,0 @@
-        s32 fnl113_flag = (0x30);
@@ -4145 +4075 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl113_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4165 +4094,0 @@
-        int fnl115_skip = (1);
@@ -4174,4 +4102,0 @@
-        s32 fnl115_mask = (5);
-        int fnl115_xs = (0);
-        int fnl115_zs = (1);
-        int fnl115_up = (0);
@@ -4180,3 +4105,3 @@
-    s32 xo = fnl115_xs ? 0xF0 : 0xF8, zo = fnl115_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl115_mask)) != 0 && SPAD16S(0xC2) - (fnl115_lo) < 0x20)) {
+    s32 xo = (0) ? 0xF0 : 0xF8, zo = (1) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (5)) != 0 && SPAD16S(0xC2) - (fnl115_lo) < 0x20)) {
@@ -4208,2 +4133,2 @@
-    lim = fnl115_xs ? cx - xe : xe - cx;
-    a0 = fnl115_zs ? ze - cz : cz - ze;
+    lim = (0) ? cx - xe : xe - cx;
+    a0 = (1) ? ze - cz : cz - ze;
@@ -4214 +4139 @@
-    num = a2 * ((fnl115_xs ? fnl115_x1 - cx : cx - fnl115_x0) + (fnl115_zs ? cz - fnl115_z0 : fnl115_z1 - cz));
+    num = a2 * (((0) ? fnl115_x1 - cx : cx - fnl115_x0) + ((1) ? cz - fnl115_z0 : fnl115_z1 - cz));
@@ -4217,2 +4142,2 @@
-    t0 = fnl115_up ? fnl115_yb - q : fnl115_ya + q;
-    if (fnl115_skip) {
+    t0 = (0) ? fnl115_yb - q : fnl115_ya + q;
+    if ((1)) {
@@ -4222 +4146,0 @@
-        s32 fnl118_flag = (0x30);
@@ -4240 +4164 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl118_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4260 +4184 @@
-        SPAD16(xo) = fnl115_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (0) ? xe + q2 : xe - q2;
@@ -4264 +4188 @@
-        SPAD16(zo) = fnl115_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (1) ? ze - q3 : ze + q3;
@@ -4269 +4192,0 @@
-        s32 fnl120_flag = (0x30);
@@ -4287 +4210 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl120_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4307 +4229,0 @@
-        int fnl122_skip = (0);
@@ -4316,4 +4237,0 @@
-        s32 fnl122_mask = (5);
-        int fnl122_xs = (0);
-        int fnl122_zs = (1);
-        int fnl122_up = (0);
@@ -4322,3 +4240,3 @@
-    s32 xo = fnl122_xs ? 0xF0 : 0xF8, zo = fnl122_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl122_mask)) != 0 && SPAD16S(0xC2) - (fnl122_lo) < 0x20)) {
+    s32 xo = (0) ? 0xF0 : 0xF8, zo = (1) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (5)) != 0 && SPAD16S(0xC2) - (fnl122_lo) < 0x20)) {
@@ -4350,2 +4268,2 @@
-    lim = fnl122_xs ? cx - xe : xe - cx;
-    a0 = fnl122_zs ? ze - cz : cz - ze;
+    lim = (0) ? cx - xe : xe - cx;
+    a0 = (1) ? ze - cz : cz - ze;
@@ -4356 +4274 @@
-    num = a2 * ((fnl122_xs ? fnl122_x1 - cx : cx - fnl122_x0) + (fnl122_zs ? cz - fnl122_z0 : fnl122_z1 - cz));
+    num = a2 * (((0) ? fnl122_x1 - cx : cx - fnl122_x0) + ((1) ? cz - fnl122_z0 : fnl122_z1 - cz));
@@ -4359,2 +4277,2 @@
-    t0 = fnl122_up ? fnl122_yb - q : fnl122_ya + q;
-    if (fnl122_skip) {
+    t0 = (0) ? fnl122_yb - q : fnl122_ya + q;
+    if ((0)) {
@@ -4364 +4281,0 @@
-        s32 fnl125_flag = (0x30);
@@ -4382 +4299 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl125_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4402 +4319 @@
-        SPAD16(xo) = fnl122_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (0) ? xe + q2 : xe - q2;
@@ -4406 +4323 @@
-        SPAD16(zo) = fnl122_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (1) ? ze - q3 : ze + q3;
@@ -4411 +4327,0 @@
-        s32 fnl127_flag = (0x30);
@@ -4429 +4345 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl127_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4449 +4364,0 @@
-        int fnl129_skip = (1);
@@ -4458,4 +4372,0 @@
-        s32 fnl129_mask = (6);
-        int fnl129_xs = (1);
-        int fnl129_zs = (1);
-        int fnl129_up = (0);
@@ -4464,3 +4375,3 @@
-    s32 xo = fnl129_xs ? 0xF0 : 0xF8, zo = fnl129_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl129_mask)) != 0 && SPAD16S(0xC2) - (fnl129_lo) < 0x20)) {
+    s32 xo = (1) ? 0xF0 : 0xF8, zo = (1) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (6)) != 0 && SPAD16S(0xC2) - (fnl129_lo) < 0x20)) {
@@ -4492,2 +4403,2 @@
-    lim = fnl129_xs ? cx - xe : xe - cx;
-    a0 = fnl129_zs ? ze - cz : cz - ze;
+    lim = (1) ? cx - xe : xe - cx;
+    a0 = (1) ? ze - cz : cz - ze;
@@ -4498 +4409 @@
-    num = a2 * ((fnl129_xs ? fnl129_x1 - cx : cx - fnl129_x0) + (fnl129_zs ? cz - fnl129_z0 : fnl129_z1 - cz));
+    num = a2 * (((1) ? fnl129_x1 - cx : cx - fnl129_x0) + ((1) ? cz - fnl129_z0 : fnl129_z1 - cz));
@@ -4501,2 +4412,2 @@
-    t0 = fnl129_up ? fnl129_yb - q : fnl129_ya + q;
-    if (fnl129_skip) {
+    t0 = (0) ? fnl129_yb - q : fnl129_ya + q;
+    if ((1)) {
@@ -4506 +4416,0 @@
-        s32 fnl132_flag = (0x30);
@@ -4524 +4434 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl132_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4544 +4454 @@
-        SPAD16(xo) = fnl129_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (1) ? xe + q2 : xe - q2;
@@ -4548 +4458 @@
-        SPAD16(zo) = fnl129_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (1) ? ze - q3 : ze + q3;
@@ -4553 +4462,0 @@
-        s32 fnl134_flag = (0x30);
@@ -4571 +4480 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl134_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4591 +4499,0 @@
-        int fnl136_skip = (0);
@@ -4600,4 +4507,0 @@
-        s32 fnl136_mask = (6);
-        int fnl136_xs = (1);
-        int fnl136_zs = (1);
-        int fnl136_up = (0);
@@ -4606,3 +4510,3 @@
-    s32 xo = fnl136_xs ? 0xF0 : 0xF8, zo = fnl136_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl136_mask)) != 0 && SPAD16S(0xC2) - (fnl136_lo) < 0x20)) {
+    s32 xo = (1) ? 0xF0 : 0xF8, zo = (1) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (6)) != 0 && SPAD16S(0xC2) - (fnl136_lo) < 0x20)) {
@@ -4634,2 +4538,2 @@
-    lim = fnl136_xs ? cx - xe : xe - cx;
-    a0 = fnl136_zs ? ze - cz : cz - ze;
+    lim = (1) ? cx - xe : xe - cx;
+    a0 = (1) ? ze - cz : cz - ze;
@@ -4640 +4544 @@
-    num = a2 * ((fnl136_xs ? fnl136_x1 - cx : cx - fnl136_x0) + (fnl136_zs ? cz - fnl136_z0 : fnl136_z1 - cz));
+    num = a2 * (((1) ? fnl136_x1 - cx : cx - fnl136_x0) + ((1) ? cz - fnl136_z0 : fnl136_z1 - cz));
@@ -4643,2 +4547,2 @@
-    t0 = fnl136_up ? fnl136_yb - q : fnl136_ya + q;
-    if (fnl136_skip) {
+    t0 = (0) ? fnl136_yb - q : fnl136_ya + q;
+    if ((0)) {
@@ -4648 +4551,0 @@
-        s32 fnl139_flag = (0x30);
@@ -4666 +4569 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl139_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4686 +4589 @@
-        SPAD16(xo) = fnl136_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (1) ? xe + q2 : xe - q2;
@@ -4690 +4593 @@
-        SPAD16(zo) = fnl136_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (1) ? ze - q3 : ze + q3;
@@ -4695 +4597,0 @@
-        s32 fnl141_flag = (0x30);
@@ -4713 +4615 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl141_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4733 +4634,0 @@
-        int fnl143_skip = (0);
@@ -4742,4 +4642,0 @@
-        s32 fnl143_mask = (6);
-        int fnl143_xs = (0);
-        int fnl143_zs = (0);
-        int fnl143_up = (1);
@@ -4748,3 +4645,3 @@
-    s32 xo = fnl143_xs ? 0xF0 : 0xF8, zo = fnl143_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl143_mask)) != 0 && SPAD16S(0xC2) - (fnl143_lo) < 0x20)) {
+    s32 xo = (0) ? 0xF0 : 0xF8, zo = (0) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (6)) != 0 && SPAD16S(0xC2) - (fnl143_lo) < 0x20)) {
@@ -4776,2 +4673,2 @@
-    lim = fnl143_xs ? cx - xe : xe - cx;
-    a0 = fnl143_zs ? ze - cz : cz - ze;
+    lim = (0) ? cx - xe : xe - cx;
+    a0 = (0) ? ze - cz : cz - ze;
@@ -4782 +4679 @@
-    num = a2 * ((fnl143_xs ? fnl143_x1 - cx : cx - fnl143_x0) + (fnl143_zs ? cz - fnl143_z0 : fnl143_z1 - cz));
+    num = a2 * (((0) ? fnl143_x1 - cx : cx - fnl143_x0) + ((0) ? cz - fnl143_z0 : fnl143_z1 - cz));
@@ -4785,2 +4682,2 @@
-    t0 = fnl143_up ? fnl143_yb - q : fnl143_ya + q;
-    if (fnl143_skip) {
+    t0 = (1) ? fnl143_yb - q : fnl143_ya + q;
+    if ((0)) {
@@ -4790 +4686,0 @@
-        s32 fnl146_flag = (0x30);
@@ -4808 +4704 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl146_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4828 +4724 @@
-        SPAD16(xo) = fnl143_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (0) ? xe + q2 : xe - q2;
@@ -4832 +4728 @@
-        SPAD16(zo) = fnl143_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (0) ? ze - q3 : ze + q3;
@@ -4837 +4732,0 @@
-        s32 fnl148_flag = (0x30);
@@ -4855 +4750 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl148_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4875 +4769,0 @@
-        int fnl150_skip = (0);
@@ -4884,4 +4777,0 @@
-        s32 fnl150_mask = (5);
-        int fnl150_xs = (1);
-        int fnl150_zs = (0);
-        int fnl150_up = (1);
@@ -4890,3 +4780,3 @@
-    s32 xo = fnl150_xs ? 0xF0 : 0xF8, zo = fnl150_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl150_mask)) != 0 && SPAD16S(0xC2) - (fnl150_lo) < 0x20)) {
+    s32 xo = (1) ? 0xF0 : 0xF8, zo = (0) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (5)) != 0 && SPAD16S(0xC2) - (fnl150_lo) < 0x20)) {
@@ -4918,2 +4808,2 @@
-    lim = fnl150_xs ? cx - xe : xe - cx;
-    a0 = fnl150_zs ? ze - cz : cz - ze;
+    lim = (1) ? cx - xe : xe - cx;
+    a0 = (0) ? ze - cz : cz - ze;
@@ -4924 +4814 @@
-    num = a2 * ((fnl150_xs ? fnl150_x1 - cx : cx - fnl150_x0) + (fnl150_zs ? cz - fnl150_z0 : fnl150_z1 - cz));
+    num = a2 * (((1) ? fnl150_x1 - cx : cx - fnl150_x0) + ((0) ? cz - fnl150_z0 : fnl150_z1 - cz));
@@ -4927,2 +4817,2 @@
-    t0 = fnl150_up ? fnl150_yb - q : fnl150_ya + q;
-    if (fnl150_skip) {
+    t0 = (1) ? fnl150_yb - q : fnl150_ya + q;
+    if ((0)) {
@@ -4932 +4821,0 @@
-        s32 fnl153_flag = (0x30);
@@ -4950 +4839 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl153_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -4970 +4859 @@
-        SPAD16(xo) = fnl150_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (1) ? xe + q2 : xe - q2;
@@ -4974 +4863 @@
-        SPAD16(zo) = fnl150_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (0) ? ze - q3 : ze + q3;
@@ -4979 +4867,0 @@
-        s32 fnl155_flag = (0x30);
@@ -4997 +4885 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl155_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -5017 +4904,0 @@
-        int fnl157_skip = (0);
@@ -5026,4 +4912,0 @@
-        s32 fnl157_mask = (0xA);
-        int fnl157_xs = (0);
-        int fnl157_zs = (1);
-        int fnl157_up = (1);
@@ -5032,3 +4915,3 @@
-    s32 xo = fnl157_xs ? 0xF0 : 0xF8, zo = fnl157_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl157_mask)) != 0 && SPAD16S(0xC2) - (fnl157_lo) < 0x20)) {
+    s32 xo = (0) ? 0xF0 : 0xF8, zo = (1) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (0xA)) != 0 && SPAD16S(0xC2) - (fnl157_lo) < 0x20)) {
@@ -5060,2 +4943,2 @@
-    lim = fnl157_xs ? cx - xe : xe - cx;
-    a0 = fnl157_zs ? ze - cz : cz - ze;
+    lim = (0) ? cx - xe : xe - cx;
+    a0 = (1) ? ze - cz : cz - ze;
@@ -5066 +4949 @@
-    num = a2 * ((fnl157_xs ? fnl157_x1 - cx : cx - fnl157_x0) + (fnl157_zs ? cz - fnl157_z0 : fnl157_z1 - cz));
+    num = a2 * (((0) ? fnl157_x1 - cx : cx - fnl157_x0) + ((1) ? cz - fnl157_z0 : fnl157_z1 - cz));
@@ -5069,2 +4952,2 @@
-    t0 = fnl157_up ? fnl157_yb - q : fnl157_ya + q;
-    if (fnl157_skip) {
+    t0 = (1) ? fnl157_yb - q : fnl157_ya + q;
+    if ((0)) {
@@ -5074 +4956,0 @@
-        s32 fnl160_flag = (0x30);
@@ -5092 +4974 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl160_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -5112 +4994 @@
-        SPAD16(xo) = fnl157_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (0) ? xe + q2 : xe - q2;
@@ -5116 +4998 @@
-        SPAD16(zo) = fnl157_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (1) ? ze - q3 : ze + q3;
@@ -5121 +5002,0 @@
-        s32 fnl162_flag = (0x30);
@@ -5139 +5020 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl162_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -5159 +5039,0 @@
-        int fnl164_skip = (0);
@@ -5168,4 +5047,0 @@
-        s32 fnl164_mask = (9);
-        int fnl164_xs = (1);
-        int fnl164_zs = (1);
-        int fnl164_up = (1);
@@ -5174,3 +5050,3 @@
-    s32 xo = fnl164_xs ? 0xF0 : 0xF8, zo = fnl164_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl164_mask)) != 0 && SPAD16S(0xC2) - (fnl164_lo) < 0x20)) {
+    s32 xo = (1) ? 0xF0 : 0xF8, zo = (1) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (9)) != 0 && SPAD16S(0xC2) - (fnl164_lo) < 0x20)) {
@@ -5202,2 +5078,2 @@
-    lim = fnl164_xs ? cx - xe : xe - cx;
-    a0 = fnl164_zs ? ze - cz : cz - ze;
+    lim = (1) ? cx - xe : xe - cx;
+    a0 = (1) ? ze - cz : cz - ze;
@@ -5208 +5084 @@
-    num = a2 * ((fnl164_xs ? fnl164_x1 - cx : cx - fnl164_x0) + (fnl164_zs ? cz - fnl164_z0 : fnl164_z1 - cz));
+    num = a2 * (((1) ? fnl164_x1 - cx : cx - fnl164_x0) + ((1) ? cz - fnl164_z0 : fnl164_z1 - cz));
@@ -5211,2 +5087,2 @@
-    t0 = fnl164_up ? fnl164_yb - q : fnl164_ya + q;
-    if (fnl164_skip) {
+    t0 = (1) ? fnl164_yb - q : fnl164_ya + q;
+    if ((0)) {
@@ -5216 +5091,0 @@
-        s32 fnl167_flag = (0x30);
@@ -5234 +5109 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl167_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
@@ -5254 +5129 @@
-        SPAD16(xo) = fnl164_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (1) ? xe + q2 : xe - q2;
@@ -5258 +5133 @@
-        SPAD16(zo) = fnl164_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (1) ? ze - q3 : ze + q3;
@@ -5263 +5137,0 @@
-        s32 fnl169_flag = (0x30);
@@ -5281 +5155 @@
-    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), fnl169_flag | 0x43) != 0) {
+    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), (0x30) | 0x43) != 0) {
```

### specialized-axes-shared-terminals

Combine direct compile-time axis/sign specialization with the four actual target-shaped common terminals. This separates duplicated axis alternatives from the earlier common-tail experiment and preserves all once-evaluated dynamic arguments. Target labels .L8004E118/.L8004E1B8/.L8004E294 remain one block each in the authored C.

Individual link: 1940 / 110714 / 11296:9532. Physical linked words different: 2730.

Patch base: earlier `explicit-control-shared-terminal-labels` form of this function (apply its patch first). Figures still compare with the original expected code.

```diff
--- a/src/main/game_800485E4.c
+++ b/src/main/game_800485E4.c
@@ -2291,4 +2290,0 @@
-        s32 fnl13_m1 = (1);
-        s32 fnl13_w1 = (0);
-        s32 fnl13_m2 = (8);
-        s32 fnl13_w2 = (0);
@@ -2300 +2296 @@
-        if ((SPAD8(0xFF) & fnl13_m1) != 0) {
+        if ((SPAD8(0xFF) & (1)) != 0) {
@@ -2302 +2298 @@
-        s32 fnl14_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl13_w1));
+        s32 fnl14_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), (0)));
@@ -2317 +2313 @@
-        if ((SPAD8(0xFF) & fnl13_m2) != 0) {
+        if ((SPAD8(0xFF) & (8)) != 0) {
@@ -2319 +2315 @@
-        s32 fnl15_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl13_w2));
+        s32 fnl15_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), (0)));
@@ -2357,4 +2352,0 @@
-        s32 fnl16_m1 = (2);
-        s32 fnl16_w1 = (0);
-        s32 fnl16_m2 = (8);
-        s32 fnl16_w2 = (1);
@@ -2366 +2358 @@
-        if ((SPAD8(0xFF) & fnl16_m1) != 0) {
+        if ((SPAD8(0xFF) & (2)) != 0) {
@@ -2368 +2360 @@
-        s32 fnl17_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl16_w1));
+        s32 fnl17_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), (0)));
@@ -2383 +2375 @@
-        if ((SPAD8(0xFF) & fnl16_m2) != 0) {
+        if ((SPAD8(0xFF) & (8)) != 0) {
@@ -2385 +2377 @@
-        s32 fnl18_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl16_w2));
+        s32 fnl18_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), (1)));
@@ -2423,4 +2414,0 @@
-        s32 fnl19_m1 = (1);
-        s32 fnl19_w1 = (1);
-        s32 fnl19_m2 = (4);
-        s32 fnl19_w2 = (0);
@@ -2432 +2420 @@
-        if ((SPAD8(0xFF) & fnl19_m1) != 0) {
+        if ((SPAD8(0xFF) & (1)) != 0) {
@@ -2434 +2422 @@
-        s32 fnl20_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl19_w1));
+        s32 fnl20_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), (1)));
@@ -2449 +2437 @@
-        if ((SPAD8(0xFF) & fnl19_m2) != 0) {
+        if ((SPAD8(0xFF) & (4)) != 0) {
@@ -2451 +2439 @@
-        s32 fnl21_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl19_w2));
+        s32 fnl21_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), (0)));
@@ -2489,4 +2476,0 @@
-        s32 fnl22_m1 = (2);
-        s32 fnl22_w1 = (1);
-        s32 fnl22_m2 = (4);
-        s32 fnl22_w2 = (1);
@@ -2498 +2482 @@
-        if ((SPAD8(0xFF) & fnl22_m1) != 0) {
+        if ((SPAD8(0xFF) & (2)) != 0) {
@@ -2500 +2484 @@
-        s32 fnl23_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), fnl22_w1));
+        s32 fnl23_r = (Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), (1)));
@@ -2515 +2499 @@
-        if ((SPAD8(0xFF) & fnl22_m2) != 0) {
+        if ((SPAD8(0xFF) & (4)) != 0) {
@@ -2517 +2501 @@
-        s32 fnl24_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), fnl22_w2));
+        s32 fnl24_r = (Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), (1)));
@@ -2565,3 +2548,0 @@
-        s32 fnl25_mask = (8);
-        int fnl25_z = (1);
-        int fnl25_sg = (1);
@@ -2572 +2553 @@
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl25_mask)) != 0 && SPAD16S(0xC2) - (fnl25_lo) < 0x20)) {
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (8)) != 0 && SPAD16S(0xC2) - (fnl25_lo) < 0x20)) {
@@ -2579 +2560 @@
-    s = fnl25_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s = (1) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -2582 +2563 @@
-    c = fnl25_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    c = (1) ? SPAD16S(0xC4) : SPAD16S(0xC0);
@@ -2585 +2566 @@
-    v = fnl25_sg > 0 ? fnl25_c1 - c : c - fnl25_c0;
+    v = (1) > 0 ? fnl25_c1 - c : c - fnl25_c0;
@@ -2587 +2568 @@
-    eo = fnl25_z ? (fnl25_sg > 0 ? 0xF4 : 0xFC) : (fnl25_sg > 0 ? 0xF0 : 0xF8);
+    eo = (1) ? ((1) > 0 ? 0xF4 : 0xFC) : ((1) > 0 ? 0xF0 : 0xF8);
@@ -2589 +2570 @@
-    lim = fnl25_sg > 0 ? c - e : e - c;
+    lim = (1) > 0 ? c - e : e - c;
@@ -2596 +2577 @@
-        SPAD16(eo) = fnl25_sg > 0 ? e + q3 : e - q3;
+        SPAD16(eo) = (1) > 0 ? e + q3 : e - q3;
@@ -2601 +2582 @@
-        fnl_shared_finish_flag = (fnl25_z ? 0x20 : 0x10);
+        fnl_shared_finish_flag = ((1) ? 0x20 : 0x10);
@@ -2616,3 +2596,0 @@
-        s32 fnl27_mask = (4);
-        int fnl27_z = (1);
-        int fnl27_sg = (-1);
@@ -2623 +2601 @@
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl27_mask)) != 0 && SPAD16S(0xC2) - (fnl27_lo) < 0x20)) {
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (4)) != 0 && SPAD16S(0xC2) - (fnl27_lo) < 0x20)) {
@@ -2630 +2608 @@
-    s = fnl27_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s = (1) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -2633 +2611 @@
-    c = fnl27_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    c = (1) ? SPAD16S(0xC4) : SPAD16S(0xC0);
@@ -2636 +2614 @@
-    v = fnl27_sg > 0 ? fnl27_c1 - c : c - fnl27_c0;
+    v = (-1) > 0 ? fnl27_c1 - c : c - fnl27_c0;
@@ -2638 +2616 @@
-    eo = fnl27_z ? (fnl27_sg > 0 ? 0xF4 : 0xFC) : (fnl27_sg > 0 ? 0xF0 : 0xF8);
+    eo = (1) ? ((-1) > 0 ? 0xF4 : 0xFC) : ((-1) > 0 ? 0xF0 : 0xF8);
@@ -2640 +2618 @@
-    lim = fnl27_sg > 0 ? c - e : e - c;
+    lim = (-1) > 0 ? c - e : e - c;
@@ -2647 +2625 @@
-        SPAD16(eo) = fnl27_sg > 0 ? e + q3 : e - q3;
+        SPAD16(eo) = (-1) > 0 ? e + q3 : e - q3;
@@ -2652 +2630 @@
-        fnl_shared_finish_flag = (fnl27_z ? 0x20 : 0x10);
+        fnl_shared_finish_flag = ((1) ? 0x20 : 0x10);
@@ -2667,3 +2644,0 @@
-        s32 fnl29_mask = (1);
-        int fnl29_z = (0);
-        int fnl29_sg = (-1);
@@ -2674 +2649 @@
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl29_mask)) != 0 && SPAD16S(0xC2) - (fnl29_lo) < 0x20)) {
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (1)) != 0 && SPAD16S(0xC2) - (fnl29_lo) < 0x20)) {
@@ -2681 +2656 @@
-    s = fnl29_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s = (0) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -2684 +2659 @@
-    c = fnl29_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    c = (0) ? SPAD16S(0xC4) : SPAD16S(0xC0);
@@ -2687 +2662 @@
-    v = fnl29_sg > 0 ? fnl29_c1 - c : c - fnl29_c0;
+    v = (-1) > 0 ? fnl29_c1 - c : c - fnl29_c0;
@@ -2689 +2664 @@
-    eo = fnl29_z ? (fnl29_sg > 0 ? 0xF4 : 0xFC) : (fnl29_sg > 0 ? 0xF0 : 0xF8);
+    eo = (0) ? ((-1) > 0 ? 0xF4 : 0xFC) : ((-1) > 0 ? 0xF0 : 0xF8);
@@ -2691 +2666 @@
-    lim = fnl29_sg > 0 ? c - e : e - c;
+    lim = (-1) > 0 ? c - e : e - c;
@@ -2698 +2673 @@
-        SPAD16(eo) = fnl29_sg > 0 ? e + q3 : e - q3;
+        SPAD16(eo) = (-1) > 0 ? e + q3 : e - q3;
@@ -2703 +2678 @@
-        fnl_shared_finish_flag = (fnl29_z ? 0x20 : 0x10);
+        fnl_shared_finish_flag = ((0) ? 0x20 : 0x10);
@@ -2718,3 +2692,0 @@
-        s32 fnl31_mask = (2);
-        int fnl31_z = (0);
-        int fnl31_sg = (1);
@@ -2725 +2697 @@
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl31_mask)) != 0 && SPAD16S(0xC2) - (fnl31_lo) < 0x20)) {
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (2)) != 0 && SPAD16S(0xC2) - (fnl31_lo) < 0x20)) {
@@ -2732 +2704 @@
-    s = fnl31_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s = (0) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -2735 +2707 @@
-    c = fnl31_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    c = (0) ? SPAD16S(0xC4) : SPAD16S(0xC0);
@@ -2738 +2710 @@
-    v = fnl31_sg > 0 ? fnl31_c1 - c : c - fnl31_c0;
+    v = (1) > 0 ? fnl31_c1 - c : c - fnl31_c0;
@@ -2740 +2712 @@
-    eo = fnl31_z ? (fnl31_sg > 0 ? 0xF4 : 0xFC) : (fnl31_sg > 0 ? 0xF0 : 0xF8);
+    eo = (0) ? ((1) > 0 ? 0xF4 : 0xFC) : ((1) > 0 ? 0xF0 : 0xF8);
@@ -2742 +2714 @@
-    lim = fnl31_sg > 0 ? c - e : e - c;
+    lim = (1) > 0 ? c - e : e - c;
@@ -2749 +2721 @@
-        SPAD16(eo) = fnl31_sg > 0 ? e + q3 : e - q3;
+        SPAD16(eo) = (1) > 0 ? e + q3 : e - q3;
@@ -2754 +2726 @@
-        fnl_shared_finish_flag = (fnl31_z ? 0x20 : 0x10);
+        fnl_shared_finish_flag = ((0) ? 0x20 : 0x10);
@@ -2769 +2740,0 @@
-        int fnl33_z = (1);
@@ -2773 +2744 @@
-    s = fnl33_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s = (1) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -2776 +2747 @@
-    c = fnl33_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    c = (1) ? SPAD16S(0xC4) : SPAD16S(0xC0);
@@ -2779,2 +2750,2 @@
-    if (fnl33_z ? c < fnl33_c0 + a1 / 2 : fnl33_c0 + a1 / 2 < c) {
-        t0 = a3 + (a0 * (fnl33_z ? fnl33_c1 - c : c - fnl33_c0)) / a1;
+    if ((1) ? c < fnl33_c0 + a1 / 2 : fnl33_c0 + a1 / 2 < c) {
+        t0 = a3 + (a0 * ((1) ? fnl33_c1 - c : c - fnl33_c0)) / a1;
@@ -2785 +2756 @@
-        if (fnl33_z) {
+        if ((1)) {
@@ -2797 +2768 @@
-        t0 = a3 + (a0 * (fnl33_z ? c - fnl33_c0 : fnl33_c1 - c)) / a1;
+        t0 = a3 + (a0 * ((1) ? c - fnl33_c0 : fnl33_c1 - c)) / a1;
@@ -2802 +2773 @@
-        if (fnl33_z) {
+        if ((1)) {
@@ -2817 +2788 @@
-        fnl_shared_finish_flag = (fnl33_z ? 0x20 : 0x10);
+        fnl_shared_finish_flag = ((1) ? 0x20 : 0x10);
@@ -2832 +2802,0 @@
-        int fnl34_z = (0);
@@ -2836 +2806 @@
-    s = fnl34_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+    s = (0) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -2839 +2809 @@
-    c = fnl34_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    c = (0) ? SPAD16S(0xC4) : SPAD16S(0xC0);
@@ -2842,2 +2812,2 @@
-    if (fnl34_z ? c < fnl34_c0 + a1 / 2 : fnl34_c0 + a1 / 2 < c) {
-        t0 = a3 + (a0 * (fnl34_z ? fnl34_c1 - c : c - fnl34_c0)) / a1;
+    if ((0) ? c < fnl34_c0 + a1 / 2 : fnl34_c0 + a1 / 2 < c) {
+        t0 = a3 + (a0 * ((0) ? fnl34_c1 - c : c - fnl34_c0)) / a1;
@@ -2848 +2818 @@
-        if (fnl34_z) {
+        if ((0)) {
@@ -2860 +2830 @@
-        t0 = a3 + (a0 * (fnl34_z ? c - fnl34_c0 : fnl34_c1 - c)) / a1;
+        t0 = a3 + (a0 * ((0) ? c - fnl34_c0 : fnl34_c1 - c)) / a1;
@@ -2865 +2835 @@
-        if (fnl34_z) {
+        if ((0)) {
@@ -2880 +2850 @@
-        fnl_shared_finish_flag = (fnl34_z ? 0x20 : 0x10);
+        fnl_shared_finish_flag = ((0) ? 0x20 : 0x10);
@@ -2982,4 +2952,2 @@
-        int fnl36_z = (1);
-        int fnl36_far = (1);
-
-    s32 s = fnl36_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+
+    s32 s = (1) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -2988,2 +2956,2 @@
-    s32 c = fnl36_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
-    s32 v = fnl36_far ? fnl36_c1 - c : c - fnl36_c0;
+    s32 c = (1) ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = (1) ? fnl36_c1 - c : c - fnl36_c0;
@@ -3009,4 +2977,2 @@
-        int fnl37_z = (1);
-        int fnl37_far = (0);
-
-    s32 s = fnl37_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+
+    s32 s = (1) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -3015,2 +2981,2 @@
-    s32 c = fnl37_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
-    s32 v = fnl37_far ? fnl37_c1 - c : c - fnl37_c0;
+    s32 c = (1) ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = (0) ? fnl37_c1 - c : c - fnl37_c0;
@@ -3036,4 +3002,2 @@
-        int fnl38_z = (0);
-        int fnl38_far = (0);
-
-    s32 s = fnl38_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+
+    s32 s = (0) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -3042,2 +3006,2 @@
-    s32 c = fnl38_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
-    s32 v = fnl38_far ? fnl38_c1 - c : c - fnl38_c0;
+    s32 c = (0) ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = (0) ? fnl38_c1 - c : c - fnl38_c0;
@@ -3063,4 +3027,2 @@
-        int fnl39_z = (0);
-        int fnl39_far = (1);
-
-    s32 s = fnl39_z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
+
+    s32 s = (0) ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
@@ -3069,2 +3031,2 @@
-    s32 c = fnl39_z ? SPAD16S(0xC4) : SPAD16S(0xC0);
-    s32 v = fnl39_far ? fnl39_c1 - c : c - fnl39_c0;
+    s32 c = (0) ? SPAD16S(0xC4) : SPAD16S(0xC0);
+    s32 v = (1) ? fnl39_c1 - c : c - fnl39_c0;
@@ -3085 +3046,0 @@
-        int fnl40_skip = (1);
@@ -3094,4 +3054,0 @@
-        s32 fnl40_mask = (9);
-        int fnl40_xs = (0);
-        int fnl40_zs = (0);
-        int fnl40_up = (0);
@@ -3100,3 +3057,3 @@
-    s32 xo = fnl40_xs ? 0xF0 : 0xF8, zo = fnl40_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl40_mask)) != 0 && SPAD16S(0xC2) - (fnl40_lo) < 0x20)) {
+    s32 xo = (0) ? 0xF0 : 0xF8, zo = (0) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (9)) != 0 && SPAD16S(0xC2) - (fnl40_lo) < 0x20)) {
@@ -3113,2 +3070,2 @@
-    lim = fnl40_xs ? cx - xe : xe - cx;
-    a0 = fnl40_zs ? ze - cz : cz - ze;
+    lim = (0) ? cx - xe : xe - cx;
+    a0 = (0) ? ze - cz : cz - ze;
@@ -3119 +3076 @@
-    num = a2 * ((fnl40_xs ? fnl40_x1 - cx : cx - fnl40_x0) + (fnl40_zs ? cz - fnl40_z0 : fnl40_z1 - cz));
+    num = a2 * (((0) ? fnl40_x1 - cx : cx - fnl40_x0) + ((0) ? cz - fnl40_z0 : fnl40_z1 - cz));
@@ -3122,2 +3079,2 @@
-    t0 = fnl40_up ? fnl40_yb - q : fnl40_ya + q;
-    if (fnl40_skip) {
+    t0 = (0) ? fnl40_yb - q : fnl40_ya + q;
+    if ((1)) {
@@ -3136 +3093 @@
-        SPAD16(xo) = fnl40_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (0) ? xe + q2 : xe - q2;
@@ -3140 +3097 @@
-        SPAD16(zo) = fnl40_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (0) ? ze - q3 : ze + q3;
@@ -3154 +3110,0 @@
-        int fnl42_skip = (0);
@@ -3163,4 +3118,0 @@
-        s32 fnl42_mask = (9);
-        int fnl42_xs = (0);
-        int fnl42_zs = (0);
-        int fnl42_up = (0);
@@ -3169,3 +3121,3 @@
-    s32 xo = fnl42_xs ? 0xF0 : 0xF8, zo = fnl42_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl42_mask)) != 0 && SPAD16S(0xC2) - (fnl42_lo) < 0x20)) {
+    s32 xo = (0) ? 0xF0 : 0xF8, zo = (0) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (9)) != 0 && SPAD16S(0xC2) - (fnl42_lo) < 0x20)) {
@@ -3182,2 +3134,2 @@
-    lim = fnl42_xs ? cx - xe : xe - cx;
-    a0 = fnl42_zs ? ze - cz : cz - ze;
+    lim = (0) ? cx - xe : xe - cx;
+    a0 = (0) ? ze - cz : cz - ze;
@@ -3188 +3140 @@
-    num = a2 * ((fnl42_xs ? fnl42_x1 - cx : cx - fnl42_x0) + (fnl42_zs ? cz - fnl42_z0 : fnl42_z1 - cz));
+    num = a2 * (((0) ? fnl42_x1 - cx : cx - fnl42_x0) + ((0) ? cz - fnl42_z0 : fnl42_z1 - cz));
@@ -3191,2 +3143,2 @@
-    t0 = fnl42_up ? fnl42_yb - q : fnl42_ya + q;
-    if (fnl42_skip) {
+    t0 = (0) ? fnl42_yb - q : fnl42_ya + q;
+    if ((0)) {
@@ -3205 +3157 @@
-        SPAD16(xo) = fnl42_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (0) ? xe + q2 : xe - q2;
@@ -3209 +3161 @@
-        SPAD16(zo) = fnl42_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (0) ? ze - q3 : ze + q3;
@@ -3223 +3174,0 @@
-        int fnl44_skip = (1);
@@ -3232,4 +3182,0 @@
-        s32 fnl44_mask = (0xA);
-        int fnl44_xs = (1);
-        int fnl44_zs = (0);
-        int fnl44_up = (0);
@@ -3238,3 +3185,3 @@
-    s32 xo = fnl44_xs ? 0xF0 : 0xF8, zo = fnl44_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl44_mask)) != 0 && SPAD16S(0xC2) - (fnl44_lo) < 0x20)) {
+    s32 xo = (1) ? 0xF0 : 0xF8, zo = (0) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (0xA)) != 0 && SPAD16S(0xC2) - (fnl44_lo) < 0x20)) {
@@ -3251,2 +3198,2 @@
-    lim = fnl44_xs ? cx - xe : xe - cx;
-    a0 = fnl44_zs ? ze - cz : cz - ze;
+    lim = (1) ? cx - xe : xe - cx;
+    a0 = (0) ? ze - cz : cz - ze;
@@ -3257 +3204 @@
-    num = a2 * ((fnl44_xs ? fnl44_x1 - cx : cx - fnl44_x0) + (fnl44_zs ? cz - fnl44_z0 : fnl44_z1 - cz));
+    num = a2 * (((1) ? fnl44_x1 - cx : cx - fnl44_x0) + ((0) ? cz - fnl44_z0 : fnl44_z1 - cz));
@@ -3260,2 +3207,2 @@
-    t0 = fnl44_up ? fnl44_yb - q : fnl44_ya + q;
-    if (fnl44_skip) {
+    t0 = (0) ? fnl44_yb - q : fnl44_ya + q;
+    if ((1)) {
@@ -3274 +3221 @@
-        SPAD16(xo) = fnl44_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (1) ? xe + q2 : xe - q2;
@@ -3278 +3225 @@
-        SPAD16(zo) = fnl44_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (0) ? ze - q3 : ze + q3;
@@ -3292 +3238,0 @@
-        int fnl46_skip = (0);
@@ -3301,4 +3246,0 @@
-        s32 fnl46_mask = (0xA);
-        int fnl46_xs = (1);
-        int fnl46_zs = (0);
-        int fnl46_up = (0);
@@ -3307,3 +3249,3 @@
-    s32 xo = fnl46_xs ? 0xF0 : 0xF8, zo = fnl46_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl46_mask)) != 0 && SPAD16S(0xC2) - (fnl46_lo) < 0x20)) {
+    s32 xo = (1) ? 0xF0 : 0xF8, zo = (0) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (0xA)) != 0 && SPAD16S(0xC2) - (fnl46_lo) < 0x20)) {
@@ -3320,2 +3262,2 @@
-    lim = fnl46_xs ? cx - xe : xe - cx;
-    a0 = fnl46_zs ? ze - cz : cz - ze;
+    lim = (1) ? cx - xe : xe - cx;
+    a0 = (0) ? ze - cz : cz - ze;
@@ -3326 +3268 @@
-    num = a2 * ((fnl46_xs ? fnl46_x1 - cx : cx - fnl46_x0) + (fnl46_zs ? cz - fnl46_z0 : fnl46_z1 - cz));
+    num = a2 * (((1) ? fnl46_x1 - cx : cx - fnl46_x0) + ((0) ? cz - fnl46_z0 : fnl46_z1 - cz));
@@ -3329,2 +3271,2 @@
-    t0 = fnl46_up ? fnl46_yb - q : fnl46_ya + q;
-    if (fnl46_skip) {
+    t0 = (0) ? fnl46_yb - q : fnl46_ya + q;
+    if ((0)) {
@@ -3343 +3285 @@
-        SPAD16(xo) = fnl46_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (1) ? xe + q2 : xe - q2;
@@ -3347 +3289 @@
-        SPAD16(zo) = fnl46_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (0) ? ze - q3 : ze + q3;
@@ -3361 +3302,0 @@
-        int fnl48_skip = (1);
@@ -3370,4 +3310,0 @@
-        s32 fnl48_mask = (5);
-        int fnl48_xs = (0);
-        int fnl48_zs = (1);
-        int fnl48_up = (0);
@@ -3376,3 +3313,3 @@
-    s32 xo = fnl48_xs ? 0xF0 : 0xF8, zo = fnl48_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl48_mask)) != 0 && SPAD16S(0xC2) - (fnl48_lo) < 0x20)) {
+    s32 xo = (0) ? 0xF0 : 0xF8, zo = (1) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (5)) != 0 && SPAD16S(0xC2) - (fnl48_lo) < 0x20)) {
@@ -3389,2 +3326,2 @@
-    lim = fnl48_xs ? cx - xe : xe - cx;
-    a0 = fnl48_zs ? ze - cz : cz - ze;
+    lim = (0) ? cx - xe : xe - cx;
+    a0 = (1) ? ze - cz : cz - ze;
@@ -3395 +3332 @@
-    num = a2 * ((fnl48_xs ? fnl48_x1 - cx : cx - fnl48_x0) + (fnl48_zs ? cz - fnl48_z0 : fnl48_z1 - cz));
+    num = a2 * (((0) ? fnl48_x1 - cx : cx - fnl48_x0) + ((1) ? cz - fnl48_z0 : fnl48_z1 - cz));
@@ -3398,2 +3335,2 @@
-    t0 = fnl48_up ? fnl48_yb - q : fnl48_ya + q;
-    if (fnl48_skip) {
+    t0 = (0) ? fnl48_yb - q : fnl48_ya + q;
+    if ((1)) {
@@ -3412 +3349 @@
-        SPAD16(xo) = fnl48_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (0) ? xe + q2 : xe - q2;
@@ -3416 +3353 @@
-        SPAD16(zo) = fnl48_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (1) ? ze - q3 : ze + q3;
@@ -3430 +3366,0 @@
-        int fnl50_skip = (0);
@@ -3439,4 +3374,0 @@
-        s32 fnl50_mask = (5);
-        int fnl50_xs = (0);
-        int fnl50_zs = (1);
-        int fnl50_up = (0);
@@ -3445,3 +3377,3 @@
-    s32 xo = fnl50_xs ? 0xF0 : 0xF8, zo = fnl50_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl50_mask)) != 0 && SPAD16S(0xC2) - (fnl50_lo) < 0x20)) {
+    s32 xo = (0) ? 0xF0 : 0xF8, zo = (1) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (5)) != 0 && SPAD16S(0xC2) - (fnl50_lo) < 0x20)) {
@@ -3458,2 +3390,2 @@
-    lim = fnl50_xs ? cx - xe : xe - cx;
-    a0 = fnl50_zs ? ze - cz : cz - ze;
+    lim = (0) ? cx - xe : xe - cx;
+    a0 = (1) ? ze - cz : cz - ze;
@@ -3464 +3396 @@
-    num = a2 * ((fnl50_xs ? fnl50_x1 - cx : cx - fnl50_x0) + (fnl50_zs ? cz - fnl50_z0 : fnl50_z1 - cz));
+    num = a2 * (((0) ? fnl50_x1 - cx : cx - fnl50_x0) + ((1) ? cz - fnl50_z0 : fnl50_z1 - cz));
@@ -3467,2 +3399,2 @@
-    t0 = fnl50_up ? fnl50_yb - q : fnl50_ya + q;
-    if (fnl50_skip) {
+    t0 = (0) ? fnl50_yb - q : fnl50_ya + q;
+    if ((0)) {
@@ -3481 +3413 @@
-        SPAD16(xo) = fnl50_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (0) ? xe + q2 : xe - q2;
@@ -3485 +3417 @@
-        SPAD16(zo) = fnl50_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (1) ? ze - q3 : ze + q3;
@@ -3499 +3430,0 @@
-        int fnl52_skip = (1);
@@ -3508,4 +3438,0 @@
-        s32 fnl52_mask = (6);
-        int fnl52_xs = (1);
-        int fnl52_zs = (1);
-        int fnl52_up = (0);
@@ -3514,3 +3441,3 @@
-    s32 xo = fnl52_xs ? 0xF0 : 0xF8, zo = fnl52_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl52_mask)) != 0 && SPAD16S(0xC2) - (fnl52_lo) < 0x20)) {
+    s32 xo = (1) ? 0xF0 : 0xF8, zo = (1) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (6)) != 0 && SPAD16S(0xC2) - (fnl52_lo) < 0x20)) {
@@ -3527,2 +3454,2 @@
-    lim = fnl52_xs ? cx - xe : xe - cx;
-    a0 = fnl52_zs ? ze - cz : cz - ze;
+    lim = (1) ? cx - xe : xe - cx;
+    a0 = (1) ? ze - cz : cz - ze;
@@ -3533 +3460 @@
-    num = a2 * ((fnl52_xs ? fnl52_x1 - cx : cx - fnl52_x0) + (fnl52_zs ? cz - fnl52_z0 : fnl52_z1 - cz));
+    num = a2 * (((1) ? fnl52_x1 - cx : cx - fnl52_x0) + ((1) ? cz - fnl52_z0 : fnl52_z1 - cz));
@@ -3536,2 +3463,2 @@
-    t0 = fnl52_up ? fnl52_yb - q : fnl52_ya + q;
-    if (fnl52_skip) {
+    t0 = (0) ? fnl52_yb - q : fnl52_ya + q;
+    if ((1)) {
@@ -3550 +3477 @@
-        SPAD16(xo) = fnl52_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (1) ? xe + q2 : xe - q2;
@@ -3554 +3481 @@
-        SPAD16(zo) = fnl52_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (1) ? ze - q3 : ze + q3;
@@ -3568 +3494,0 @@
-        int fnl54_skip = (0);
@@ -3577,4 +3502,0 @@
-        s32 fnl54_mask = (6);
-        int fnl54_xs = (1);
-        int fnl54_zs = (1);
-        int fnl54_up = (0);
@@ -3583,3 +3505,3 @@
-    s32 xo = fnl54_xs ? 0xF0 : 0xF8, zo = fnl54_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl54_mask)) != 0 && SPAD16S(0xC2) - (fnl54_lo) < 0x20)) {
+    s32 xo = (1) ? 0xF0 : 0xF8, zo = (1) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (6)) != 0 && SPAD16S(0xC2) - (fnl54_lo) < 0x20)) {
@@ -3596,2 +3518,2 @@
-    lim = fnl54_xs ? cx - xe : xe - cx;
-    a0 = fnl54_zs ? ze - cz : cz - ze;
+    lim = (1) ? cx - xe : xe - cx;
+    a0 = (1) ? ze - cz : cz - ze;
@@ -3602 +3524 @@
-    num = a2 * ((fnl54_xs ? fnl54_x1 - cx : cx - fnl54_x0) + (fnl54_zs ? cz - fnl54_z0 : fnl54_z1 - cz));
+    num = a2 * (((1) ? fnl54_x1 - cx : cx - fnl54_x0) + ((1) ? cz - fnl54_z0 : fnl54_z1 - cz));
@@ -3605,2 +3527,2 @@
-    t0 = fnl54_up ? fnl54_yb - q : fnl54_ya + q;
-    if (fnl54_skip) {
+    t0 = (0) ? fnl54_yb - q : fnl54_ya + q;
+    if ((0)) {
@@ -3619 +3541 @@
-        SPAD16(xo) = fnl54_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (1) ? xe + q2 : xe - q2;
@@ -3623 +3545 @@
-        SPAD16(zo) = fnl54_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (1) ? ze - q3 : ze + q3;
@@ -3637 +3558,0 @@
-        int fnl56_skip = (0);
@@ -3646,4 +3566,0 @@
-        s32 fnl56_mask = (6);
-        int fnl56_xs = (0);
-        int fnl56_zs = (0);
-        int fnl56_up = (1);
@@ -3652,3 +3569,3 @@
-    s32 xo = fnl56_xs ? 0xF0 : 0xF8, zo = fnl56_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl56_mask)) != 0 && SPAD16S(0xC2) - (fnl56_lo) < 0x20)) {
+    s32 xo = (0) ? 0xF0 : 0xF8, zo = (0) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (6)) != 0 && SPAD16S(0xC2) - (fnl56_lo) < 0x20)) {
@@ -3665,2 +3582,2 @@
-    lim = fnl56_xs ? cx - xe : xe - cx;
-    a0 = fnl56_zs ? ze - cz : cz - ze;
+    lim = (0) ? cx - xe : xe - cx;
+    a0 = (0) ? ze - cz : cz - ze;
@@ -3671 +3588 @@
-    num = a2 * ((fnl56_xs ? fnl56_x1 - cx : cx - fnl56_x0) + (fnl56_zs ? cz - fnl56_z0 : fnl56_z1 - cz));
+    num = a2 * (((0) ? fnl56_x1 - cx : cx - fnl56_x0) + ((0) ? cz - fnl56_z0 : fnl56_z1 - cz));
@@ -3674,2 +3591,2 @@
-    t0 = fnl56_up ? fnl56_yb - q : fnl56_ya + q;
-    if (fnl56_skip) {
+    t0 = (1) ? fnl56_yb - q : fnl56_ya + q;
+    if ((0)) {
@@ -3688 +3605 @@
-        SPAD16(xo) = fnl56_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (0) ? xe + q2 : xe - q2;
@@ -3692 +3609 @@
-        SPAD16(zo) = fnl56_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (0) ? ze - q3 : ze + q3;
@@ -3706 +3622,0 @@
-        int fnl58_skip = (0);
@@ -3715,4 +3630,0 @@
-        s32 fnl58_mask = (5);
-        int fnl58_xs = (1);
-        int fnl58_zs = (0);
-        int fnl58_up = (1);
@@ -3721,3 +3633,3 @@
-    s32 xo = fnl58_xs ? 0xF0 : 0xF8, zo = fnl58_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl58_mask)) != 0 && SPAD16S(0xC2) - (fnl58_lo) < 0x20)) {
+    s32 xo = (1) ? 0xF0 : 0xF8, zo = (0) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (5)) != 0 && SPAD16S(0xC2) - (fnl58_lo) < 0x20)) {
@@ -3734,2 +3646,2 @@
-    lim = fnl58_xs ? cx - xe : xe - cx;
-    a0 = fnl58_zs ? ze - cz : cz - ze;
+    lim = (1) ? cx - xe : xe - cx;
+    a0 = (0) ? ze - cz : cz - ze;
@@ -3740 +3652 @@
-    num = a2 * ((fnl58_xs ? fnl58_x1 - cx : cx - fnl58_x0) + (fnl58_zs ? cz - fnl58_z0 : fnl58_z1 - cz));
+    num = a2 * (((1) ? fnl58_x1 - cx : cx - fnl58_x0) + ((0) ? cz - fnl58_z0 : fnl58_z1 - cz));
@@ -3743,2 +3655,2 @@
-    t0 = fnl58_up ? fnl58_yb - q : fnl58_ya + q;
-    if (fnl58_skip) {
+    t0 = (1) ? fnl58_yb - q : fnl58_ya + q;
+    if ((0)) {
@@ -3757 +3669 @@
-        SPAD16(xo) = fnl58_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (1) ? xe + q2 : xe - q2;
@@ -3761 +3673 @@
-        SPAD16(zo) = fnl58_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (0) ? ze - q3 : ze + q3;
@@ -3775 +3686,0 @@
-        int fnl60_skip = (0);
@@ -3784,4 +3694,0 @@
-        s32 fnl60_mask = (0xA);
-        int fnl60_xs = (0);
-        int fnl60_zs = (1);
-        int fnl60_up = (1);
@@ -3790,3 +3697,3 @@
-    s32 xo = fnl60_xs ? 0xF0 : 0xF8, zo = fnl60_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl60_mask)) != 0 && SPAD16S(0xC2) - (fnl60_lo) < 0x20)) {
+    s32 xo = (0) ? 0xF0 : 0xF8, zo = (1) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (0xA)) != 0 && SPAD16S(0xC2) - (fnl60_lo) < 0x20)) {
@@ -3803,2 +3710,2 @@
-    lim = fnl60_xs ? cx - xe : xe - cx;
-    a0 = fnl60_zs ? ze - cz : cz - ze;
+    lim = (0) ? cx - xe : xe - cx;
+    a0 = (1) ? ze - cz : cz - ze;
@@ -3809 +3716 @@
-    num = a2 * ((fnl60_xs ? fnl60_x1 - cx : cx - fnl60_x0) + (fnl60_zs ? cz - fnl60_z0 : fnl60_z1 - cz));
+    num = a2 * (((0) ? fnl60_x1 - cx : cx - fnl60_x0) + ((1) ? cz - fnl60_z0 : fnl60_z1 - cz));
@@ -3812,2 +3719,2 @@
-    t0 = fnl60_up ? fnl60_yb - q : fnl60_ya + q;
-    if (fnl60_skip) {
+    t0 = (1) ? fnl60_yb - q : fnl60_ya + q;
+    if ((0)) {
@@ -3826 +3733 @@
-        SPAD16(xo) = fnl60_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (0) ? xe + q2 : xe - q2;
@@ -3830 +3737 @@
-        SPAD16(zo) = fnl60_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (1) ? ze - q3 : ze + q3;
@@ -3844 +3750,0 @@
-        int fnl62_skip = (0);
@@ -3853,4 +3758,0 @@
-        s32 fnl62_mask = (9);
-        int fnl62_xs = (1);
-        int fnl62_zs = (1);
-        int fnl62_up = (1);
@@ -3859,3 +3761,3 @@
-    s32 xo = fnl62_xs ? 0xF0 : 0xF8, zo = fnl62_zs ? 0xFC : 0xF4;
-
-    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (fnl62_mask)) != 0 && SPAD16S(0xC2) - (fnl62_lo) < 0x20)) {
+    s32 xo = (1) ? 0xF0 : 0xF8, zo = (1) ? 0xFC : 0xF4;
+
+    if ((SPAD8(0xF6) == 0 && (SPAD8(0xFF) & (9)) != 0 && SPAD16S(0xC2) - (fnl62_lo) < 0x20)) {
@@ -3872,2 +3774,2 @@
-    lim = fnl62_xs ? cx - xe : xe - cx;
-    a0 = fnl62_zs ? ze - cz : cz - ze;
+    lim = (1) ? cx - xe : xe - cx;
+    a0 = (1) ? ze - cz : cz - ze;
@@ -3878 +3780 @@
-    num = a2 * ((fnl62_xs ? fnl62_x1 - cx : cx - fnl62_x0) + (fnl62_zs ? cz - fnl62_z0 : fnl62_z1 - cz));
+    num = a2 * (((1) ? fnl62_x1 - cx : cx - fnl62_x0) + ((1) ? cz - fnl62_z0 : fnl62_z1 - cz));
@@ -3881,2 +3783,2 @@
-    t0 = fnl62_up ? fnl62_yb - q : fnl62_ya + q;
-    if (fnl62_skip) {
+    t0 = (1) ? fnl62_yb - q : fnl62_ya + q;
+    if ((0)) {
@@ -3895 +3797 @@
-        SPAD16(xo) = fnl62_xs ? xe + q2 : xe - q2;
+        SPAD16(xo) = (1) ? xe + q2 : xe - q2;
@@ -3899 +3801 @@
-        SPAD16(zo) = fnl62_zs ? ze - q3 : ze + q3;
+        SPAD16(zo) = (1) ? ze - q3 : ze + q3;
```

## Native synthetic controls

These controls compiled the named candidate body freshly with GCC, `-m64 -std=gnu17 -O2 -funsigned-char -fno-strict-aliasing -fwrapv -ffunction-sections -fdata-sections -DVERSION_PC -DNON_MATCHING -Iinclude -Isrc/pc`, then used the existing `pc_functest` link command with a task-local wrapper object. Dependencies/fixtures came from the cached build whose revision sidecar is `f5edbf1437e737d2b370c888dfa64a1abc585932`, not a fresh final-tip build. They are synthetic controls, not a lane-tip farm verdict.

- `func_8004B414`: PASS (13,661 checks, one function). The existing `wraps.o` was copied and its `__real_func_8004B414` reference redirected to the fresh candidate, preserving all hook interception.
- `Map_probe_trigger_part/snapshot-split-one-loop-f1`: PASS (16,237 checks, one function). Replacing the two snapshot loops with a forward read/store loop fails 1,071 of 16,237 checks, including literal odd-source and scratchpad-overlap cases. The candidate was selected through linker `--wrap=Map_probe_trigger_part`.

- `Contact_test_object`: both the 11-line u16-height form and corrected explicit-owner form PASS (3,277,576 checks each). The rejected self-initialized owner diagnostic fails 687 of 3,045,823 checks. Each run has 6,008 cases including eight literal rows and input-restore controls.
- `Map_part_collide`: full expansion, shared terminals, constant-axis specialization, and specialization with shared terminals each PASS (400,075 checks), 179 rows / 399,353 cases with 647 division-trap cases skipped under the existing fixture policy. They remain linked nonmatches.
- `Map_draw_queued_tiles/residue-narrow-then-wide-tile`: PASS (51 checks); the fixture compares whole memory and the GTE register file at the callee calls, mutating the count/next input and translation to exercise reloads. Linked result remains 1 / 10 / 380:380.
- `Moji_cmd_E4_answer_swap`: both defined RAM-address list forms PASS (3,074 checks each), 13 literal rows plus 3,000 cases and 776 far-store controls. Their linked figures remain 22 / 502 / 628:636 and 34 / 209 / 636:636.

The report retains canonical outputs for these controls and the final-tip required checks. All task scratch is removed at closure.
