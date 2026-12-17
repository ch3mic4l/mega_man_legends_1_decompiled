# Astra batch 9 FUNCTIONAL retries

Base `34bd45513f`. Before is the current `tools/diff.py FUNCTION --unit UNIT --nonmatching` count. Best is the lowest lines off for a form preserving access width, including a normal single-function link when it scored better. The byte counts give candidate/target. Minutes approximate active work per row across interleaved rounds, including inspection and compilation. A dash indicates no measurement.

| ID | Function and unit | Before → best | Minutes | Attempt and stopping evidence |
| --- | --- | --- | ---: | --- |
| F070 (superseded by `aeab9c4e27`) | Map_probe_ceiling, main/game_800485E4 | — | 0 | skipped: claim mml-m7-astrapass10-r1 (lane7), same file. |
| F147 (superseded by `aeab9c4e27`) | Stg_route_choose_move_state, st05/text_8011A194 | 73 → 58 | 3 | Putting case 5 before case 3 gave 920/928 B. Sharing the wait-30 tail produced the same count. Splitting the angle test, varying the signed heading, retaining a destination pointer, and sharing the bearing tail all scored worse. Normal link still differs in dispatch and angle branches. |
| F006 (superseded by `aeab9c4e27`) | Screen_curtain_draw, main/game_800155A4 | 74 → 65 | 3 | Explicit halfword samples, a next-packet address and the late top-right store gave 316/324 B in the normal link. Packet macros and corner order altered scheduling. Reading the low half of the containing word gave 47 lines in a diagnostic, but changed two loads to word width. The halfword form still differs in saved registers and packet stores. |
| F152 (superseded by `aeab9c4e27`) | Stg_hit_spin_step, st05/text_8011A194 | 75 → 53 | 2 | Signed byte phase, paired hit-word access and independent scale assignments gave 57 lines with NON_MATCHING and 53 in the normal unit (956/980 B). Tested dispatch order, grouped live locals and a matrix pointer. The frame is 8 B smaller and the original stores effect x and z back around the trig calls. M32 gives no basis to add those self-stores here. |
| F191 (superseded by `aeab9c4e27`) | Stg_watch_update, st0e/text_80109094 | — | 0 | skipped: claim mml-m7-astrapass10-r1 (lane7), same file. |
| F206 (superseded by `aeab9c4e27`) | Stg_watch_update, st14/text_801011D4 | — | 0 | skipped: claim mml-m7-astrapass10-r1 (lane7), same file. |
| F048 (superseded by `aeab9c4e27`) | Model_draw_jointed_pools, main/game_800203A8 | 79 → 4 | 3 | Separate descending byte offsets for the two pools, decrementing the count before the stage split, recovered both loops. The first flag byte is signed in both stage arms. NON_MATCHING gave 26 lines. In a normal main link 104 of 108 words match, including both loops (432/432 B). Only offsets +0xBC through +0xC8 differ, where the original materializes the timer address and sets up the next call. Unsigned elapsed subtraction, low-half conversion, a named sample and a scoped timer pointer all reproduced those same four differences. M27 requires the game timer extern. |
| F078 (superseded by `aeab9c4e27`) | Map_clip_diamond, main/game_800485E4 | — | 0 | skipped: claim mml-m7-astrapass10-r1 (lane7), same file. |

Batch 9 excluded four rows on a same-file reading of lane7's claim. That reading was superseded: its map scope named Map_wall_probe, and lane7 released the row in `81bfc220b4`. The fix-round table below gives linked measurements for all four. Both sweep ledgers were checked before trials: permsweep-1130 had 11 hits and permsweep-near1 had zero, with no hit for this batch. All four tried rows remain FUNCTIONAL. The scratch normal links enabled just the selected function and compared its ELF bytes against the byte-checked build.

## F048 four-line seed, fix round 1

Apply this diff to the FUNCTIONAL body at `12647b6583`. A normal main link with only this body enabled gives 432/432 B, with 104/108 instruction words identical. The four differences are at +0xBC, +0xC0, +0xC4 and +0xC8. Both timing samples still use the game timer extern.

```diff
--- a/src/main/game_800203A8.c
+++ b/src/main/game_800203A8.c
@@ -3984,35 +3984,45 @@
  * byte +0 and +6 share bit 1 gets Model_draw_jointed_st17 (stage 0x17) or Model_draw_jointed; the frame counts the two passes took (VSync(1) differences,
  * low 16 bits) go to Draw_elapsed_jointed_5A4 and Draw_elapsed_jointed_3C0, Draw_timer_last holds the last reading. */
 void Model_draw_jointed_pools(void) {
-    s32 i;
+    s32 count;
+    s32 first_offset;
+    s32 second_offset;
     u8 *obj;
-
+
     if (Frame_skip_scene_draw[0] != 0) {
         return;
     }
     Draw_timer_last[0] = VSync(1);
-    for (i = 3; i >= 0; i--) {
-        obj = Pool_class40_records + i * 0x5A4;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    count = 4;
+    first_offset = 4 * 0x5A4;
+    do {
+        first_offset -= 0x5A4;
+        obj = Pool_class40_records + first_offset;
+        count--;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
                 Model_draw_jointed_st17(obj);
-            } else {
-                Model_draw_jointed(obj);
-            }
-        }
-    }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
+        }
+    } while (count != 0);
     Draw_elapsed_jointed_5A4[0] = (VSync(1) - Draw_timer_last[0]) & 0xFFFF;
     Draw_timer_last[0] = VSync(1);
-    for (i = 15; i >= 0; i--) {
-        obj = D_8009F108 + i * 0x3C0;
-        if ((obj[0] & obj[6] & 2) != 0) {
-            if (Game_stage[0] == STAGE_AIR_BATTLE) {
+    count = 16;
+    second_offset = 16 * 0x3C0;
+    do {
+        second_offset -= 0x3C0;
+        obj = D_8009F108 + second_offset;
+        count--;
+        if (Game_stage[0] == STAGE_AIR_BATTLE) {
+            if (((s8)obj[0] & obj[6] & 2) != 0) {
                 Model_draw_jointed_st17(obj);
-            } else {
-                Model_draw_jointed(obj);
-            }
-        }
-    }
+            }
+        } else if (((s8)obj[0] & obj[6] & 2) != 0) {
+            Model_draw_jointed(obj);
+        }
+    } while (count != 0);
     Draw_elapsed_jointed_3C0[0] = (VSync(1) - Draw_timer_last[0]) & 0xFFFF;
 }
 #else
```

## Fix round 1 linked trials

Base `12647b6583`. Each candidate replaced just the named FUNCTIONAL body in the ordinary main or overlay link. The before count uses `tools/diff.py FUNCTION --unit UNIT --nonmatching`. The best count is aligned differing lines, and sizes are candidate/target bytes. Minutes approximate elapsed row work including queued and running farm time, rather than active trial time. Their roughly 3.2-hour sum includes overlapping rows and is not the 1.27-hour task wall time. The two watch copies share one search, and other rows ran concurrently. All eight remain FUNCTIONAL.

| ID | Function and unit | Before → best | Bytes | Minutes | Trial and remaining difference |
| --- | --- | --- | --- | ---: | --- |
| F048 | Model_draw_jointed_pools, main/game_800203A8 | 79 → 4 | 432/432 | 35 | The appendix at `9556fb9b2f` reproduces 104/108 words. Four timer-address and call-setup instructions differ at +0xBC through +0xC8. Farm `4k987q4k` ran 1,800 s on this form (41,149 iterations, score 400 → 325). The best output wraps the first loop and re-links at 7 differing lines. Both timer reads retain the extern under M27. |
| F152 | Stg_hit_spin_step, st05/text_8011A194 | 75 → 23 | 964/980 | 31 | Signed phase and full-width sound and counter locals improved the original batch's 53. Farm `4kg6splv` ran 1,500 s (67,386 iterations, score 813 → 664). Moving the player assignment before the coordinate assignment re-linked at 26 lines and 968 B. The seed still differs in frame and effect handling. |
| F147 | Stg_route_choose_move_state, st05/text_8011A194 | 73 → 15 | 928/928 | 34 | Dispatch order 1, 5, 3 before the higher cases, byte headings and a halfword turn before the final angle mask give 14 unequal instruction words. The route still differs around heading and bearing. Farm `4ptgo9uq` ran 600 s, reached iteration 18,850 and reduced the import score from 961 to 679. Its split angle mask and inlined gap re-linked at 52 lines and 924 B. |
| F006 | Screen_curtain_draw, main/game_800155A4 | 74 → 51 | 308/324 | 23 | Separate packet pointers, repeated halfword gap samples, a signed edge, a late vertex and separate RGB byte stores. Reordered each packet's RGB writes independently. Packet setup and vertex stores still differ. |
| F070 | Map_probe_ceiling, main/game_800485E4 | 106 → 80 | 820/764 | 21 | Preserved the full position snapshot before the first scratch write for overlapping input. Tested descending halfword traversal, do-while part iteration, type and depth locals, maximum-depth selection and coordinate setup. Partition and depth control flow still differ. |
| F078 | Map_clip_diamond, main/game_800485E4 | 87 → 83 | 428/448 | 26 | Captured all four input halfwords before stores, used signed adjusted bounds, tested reload timing, midpoint and strict-bound branches, and preserved the low-word product. Adjustment and intersection arithmetic still differ. |
| F191 | Stg_watch_update, st0e/text_80109094 | 82 → 73 | 1212/1216 | 23 shared | Both copies tested the same dispatch, slot cursor, history and falling-edge forms. The best preserves all four action handlers and selects the high bit of shifted unsigned `prev ^ cur` masked by shifted `prev` in the second dispatch. The dispatch and history update still differ. |
| F206 | Stg_watch_update, st14/text_801011D4 | 82 → 73 | 1212/1216 | 23 shared | Recompiled and linked the same family edits against st14's own symbols and reference. Same differing-line count, byte sizes and remaining control-flow differences as st0e. |
