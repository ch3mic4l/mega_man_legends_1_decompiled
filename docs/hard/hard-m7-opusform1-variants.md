# Opus form pass 1 (m7-opusform1): measured forms

Companion to `hard-m7-opusform1.md`. Each form is measured with `tools/diff.py FUNC --nonmatching --by-name` on the
unit (the scratch object built with `-DNON_MATCHING`), unless a line says "linked" (the normal build with the body enabled).

## F237 `st1d/stage_entry_and_path_actor:St1d_step_damage_dispatch`

### byte-identical form (not committed)

Linked: `tools/diff.py St1d_step_damage_dispatch` prints `diff: St1d_step_damage_dispatch (st1d/stage_entry_and_path_actor): MATCH` with the
diff below applied and the function's `#ifdef NON_MATCHING` read as `#if 1` (build at `1cc0e80acc`, tree restored afterwards).
The scheduling gap of fnlstage11's `byte-threshold-local` form (2 lines, the `andi` and the load-delay `nop` swapped at
+0x734/+0x73C) closes when `sound_id = 0xA0` is set in the else arm instead of before the test (permuter job
`261202-115849-c0ac68`, score 0 after 7,014 iterations, seeded with that form). It stays FUNCTIONAL: the copy of the
eight bytes at +0x54 (`rot_x`, `f56`, `rot_z`, `f5A`) still goes through the local `CopyAreas` view cast (a hand cast,
[P4]/[P5]); see question OF1-Q1 in the hard log.

```diff
--- a/src/ovl/st1d/stage_entry_and_path_actor.c
+++ b/src/ovl/st1d/stage_entry_and_path_actor.c
@@ -250,17 +250,18 @@
     St1dFx3E0 *fx = &rec->st1dFx;
     s32 damage;
     u16 health;
+    u8 threshold;
     s32 accumulated;
     StgPos *sound_pos;
     s32 sound_id;
     u8 *linked;
-    s16 anchor[3];
-    s8 effect_flags;
-    u8 copy[8];
+    typedef struct { u8 pad00[0x54]; Ps1Bytes8_ at54; } CopyAreas;
+    CopyAreas *source;
+    CopyAreas *destination;

     if (!(rec->f0C & 2)) {
         damage = (s32)fx->eff20.word;
-        if ((damage & 0xFFFF) != 0) {
+        if ((s16)damage != 0) {
             rec->fB2 = rec->f6E;
             health = (u32)rec->f6E - (u32)damage;
             rec->f6E = health;
@@ -271,13 +272,14 @@
             } else {
                 accumulated = (u32)fx->f434 + (u32)damage;
                 fx->f434 = accumulated;
-                sound_id = 0xA0;
-                if ((u16)accumulated >= (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9]) {
+                threshold = (u32)PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[9];
+                if ((u16)accumulated >= threshold) {
                     sound_id = 0xA2;
                     sound_pos = &rec->pos;
                     fx->f434 = 0;
                     rec->f0C |= 0x40;
                 } else {
+                    sound_id = 0xA0;
                     sound_pos = &rec->pos;
                 }
                 func_8001A050(sound_id, sound_pos);
@@ -317,10 +319,10 @@
     PS1_FN(StgFn, Subcity_damage_phase_handlers[fx->f5B])(rec);
     if (fx->f5B != 2) {
         linked = func_80036294(fx->f59);
-        memcpy(copy, (u8 *)rec + 0x54, 8); /* PS1-layout */
-        memcpy(linked + 0x54, copy, 8); /* PS1-layout */
-        memcpy(copy, (u8 *)rec + 0x14, 8); /* PS1-layout */
-        memcpy(linked + 0x14, copy, 8); /* PS1-layout */
+        source = (CopyAreas *)rec;
+        destination = (CopyAreas *)linked;
+        PS1_COPY_BYTES8(destination->at54, source->at54); /* PS1-layout */
+        ((StgRec *)linked)->pos = rec->pos;
         fx->pos[0] = rec->f180[0].vx;
         fx->pos[1] = rec->f180[0].vy + 0x28;
         fx->pos[2] = rec->f180[0].vz;
@@ -328,38 +330,31 @@
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0x320, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0xC8, 0, 0x8000, rec->f01, (u8 *)&fx->eff18, (s8)rec->f73 | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff28, (s8)rec->f73 | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, -0x820);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, effect_flags | 0x04080000, 0, 0x80);
-        memcpy(anchor, rec->pad1E0, 6);
-        fx->pos[0] = anchor[0];
-        fx->pos[1] = anchor[1] + 0x78;
-        fx->pos[2] = anchor[2];
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff30, (s8)rec->f73 | 0x04080000, 0, 0x80);
+        fx->pos[0] = PS1_GET_BYTES_S16(rec->pad1E0 + 0);
+        fx->pos[1] = PS1_GET_BYTES_S16(rec->pad1E0 + 2) + 0x78;
+        fx->pos[2] = PS1_GET_BYTES_S16(rec->pad1E0 + 4);
         fx->fix[0] = (u32)(s32)fx->pos[0] << 16;
         fx->fix[1] = (u32)(s32)fx->pos[1] << 16;
         fx->fix[2] = (u32)(s32)fx->pos[2] << 16;
         Position_add_rotated_offset(fx->pos, fx->fix, rec->f56 & 0xFFF, -0xB40, 0, 0);
-        memcpy(&effect_flags, (u8 *)rec + 0x73, 1); /* PS1-layout */
-        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, effect_flags | 0x04080000, 0, 0);
+        func_800341BC((u8 *)fx->pos, 0x46, 0, 0x8000, rec->f01, (u8 *)&fx->eff20, (s8)rec->f73 | 0x04080000, 0, 0);
         if (!(rec->f0C & 1) && (rec->fA6 & 2)) {
             func_8001A050(0x1C3, &rec->pos);
         }
```
