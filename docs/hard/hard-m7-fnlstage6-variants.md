# Stage FUNCTIONAL pass 6 – measured C changes

Each row starts from the lane source at the time of the trial. The table gives differing lines, linked score and compiled bytes. The expected size is in the heading. “Normal” enables only the target in the ordinary unit. “Full” uses the whole NON_MATCHING unit. Both comparisons use the overlay ELF.

Within each row, a change number identifies one removed/added C fragment. Apply all listed fragments to reconstruct a variant. Line numbers locate the old fragment in its starting unit. Identical fragments share a number. Comments and formatting-only changes are omitted.

## P001 Stg_entry_setup

`src/ovl/st00/text.c`, 524 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| column-first | Full | 5 / 50 / 524 | 1, 2, 3, 4, 5, 6 |
| indexed-row-address | Full | 28 / 1550 / 524 | 1, 7, 8, 9, 10, 11 |
| member-address | Full | 5 / 50 / 524 | 1, 12, 13, 14, 15, 16 |
| normal-baseline | Normal | 0 / 0 / 524 | Same C expressions |
| offset-from-first | Full | 5 / 50 / 524 | 1, 17, 18, 19, 20, 21 |
| ordinary-column-first | Normal | 5 / 50 / 524 | 1, 2, 3, 4, 5, 6 |
| ordinary-indexed-row-address | Normal | 28 / 1550 / 524 | 1, 7, 8, 9, 10, 11 |
| ordinary-member-address | Normal | 5 / 50 / 524 | 1, 12, 13, 14, 15, 16 |
| ordinary-offset-from-first | Normal | 5 / 50 / 524 | 1, 17, 18, 19, 20, 21 |
| ordinary-separate-word | Normal | 28 / 1550 / 524 | 1, 2, 3, 4, 5, 22 |
| separate-word | Full | 28 / 1550 / 524 | 1, 2, 3, 4, 5, 22 |

```diff
@@ change 1 near line 169 @@
+typedef struct { u8 x, y, w, h; u32 word; } StageRectRow;
+PS1_LAYOUT(StageRectRow, 8);
+extern StageRectRow D_80164004[];
@@ change 2 near line 178 @@
-    w = STAGE_RECT_W(val);
+    w = *PS1_P(u8, val + PS1_A(&D_80164004[0].w));
@@ change 3 near line 180 @@
-    h = STAGE_RECT_H(val);
+    h = *PS1_P(u8, val + PS1_A(&D_80164004[0].h));
@@ change 4 near line 182 @@
-    x = STAGE_RECT_X(val);
+    x = *PS1_P(u8, val + PS1_A(&D_80164004[0].x));
@@ change 5 near line 184 @@
-    y = STAGE_RECT_Y(val);
+    y = *PS1_P(u8, val + PS1_A(&D_80164004[0].y));
@@ change 6 near line 188 @@
-    val = STAGE_RECT_WORD(val);
+    val = *PS1_P(u32, val + PS1_A(&D_80164004[0].word));
@@ change 7 near line 178 @@
-    w = STAGE_RECT_W(val);
+    w = PS1_P(StageRectRow, PS1_A(D_80164004) + val)->w;
@@ change 8 near line 180 @@
-    h = STAGE_RECT_H(val);
+    h = PS1_P(StageRectRow, PS1_A(D_80164004) + val)->h;
@@ change 9 near line 182 @@
-    x = STAGE_RECT_X(val);
+    x = PS1_P(StageRectRow, PS1_A(D_80164004) + val)->x;
@@ change 10 near line 184 @@
-    y = STAGE_RECT_Y(val);
+    y = PS1_P(StageRectRow, PS1_A(D_80164004) + val)->y;
@@ change 11 near line 188 @@
-    val = STAGE_RECT_WORD(val);
+    val = PS1_P(StageRectRow, PS1_A(D_80164004) + val)->word;
@@ change 12 near line 178 @@
-    w = STAGE_RECT_W(val);
+    w = *PS1_P(u8, PS1_A(&D_80164004[0].w) + val);
@@ change 13 near line 180 @@
-    h = STAGE_RECT_H(val);
+    h = *PS1_P(u8, PS1_A(&D_80164004[0].h) + val);
@@ change 14 near line 182 @@
-    x = STAGE_RECT_X(val);
+    x = *PS1_P(u8, PS1_A(&D_80164004[0].x) + val);
@@ change 15 near line 184 @@
-    y = STAGE_RECT_Y(val);
+    y = *PS1_P(u8, PS1_A(&D_80164004[0].y) + val);
@@ change 16 near line 188 @@
-    val = STAGE_RECT_WORD(val);
+    val = *PS1_P(u32, PS1_A(&D_80164004[0].word) + val);
@@ change 17 near line 178 @@
-    w = STAGE_RECT_W(val);
+    w = *PS1_P(u8, PS1_A(D_80164004) + (val + STG_OFF(StageRectRow, w)));
@@ change 18 near line 180 @@
-    h = STAGE_RECT_H(val);
+    h = *PS1_P(u8, PS1_A(D_80164004) + (val + STG_OFF(StageRectRow, h)));
@@ change 19 near line 182 @@
-    x = STAGE_RECT_X(val);
+    x = *PS1_P(u8, PS1_A(D_80164004) + (val + STG_OFF(StageRectRow, x)));
@@ change 20 near line 184 @@
-    y = STAGE_RECT_Y(val);
+    y = *PS1_P(u8, PS1_A(D_80164004) + (val + STG_OFF(StageRectRow, y)));
@@ change 21 near line 188 @@
-    val = STAGE_RECT_WORD(val);
+    val = *PS1_P(u32, PS1_A(D_80164004) + (val + STG_OFF(StageRectRow, word)));
@@ change 22 near line 188 @@
-    val = STAGE_RECT_WORD(val);
+    val = PS1_P(StageRectRow, val + PS1_A(D_80164004))->word;
```

## P012 Stg_breakable_tip_over

`src/ovl/st00/text_80111718.c`, 432 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| defined-angle-and-products | Normal | 44 / 2129 / 432 | 1, 2, 3, 4, 5, 6 |
| normal-baseline | Normal | 0 / 0 / 432 | Same C expressions |

```diff
@@ change 1 near line 3006 @@
-    u32 *w;
@@ change 2 near line 3015 @@
-    w = (u32 *)mat;
-    w[0] = 0x1000;
-    w[1] = 0;
-    w[2] = 0x1000;
-    w[3] = 0;
-    w[4] = 0x1000;
+    PS1_SET_MATRIX_ROT_WORDS(mat, 0x1000, 0, 0x1000, 0, 0x1000);
@@ change 3 near line 3022 @@
-    RotMatrixY(-obj->f30, mat);
+    RotMatrixY((s32)(0u - (u32)obj->f30), mat);
@@ change 4 near line 3025 @@
-    RotMatrixX(ratan2(SquareRoot0(0x01000000 - cosTilt * cosTilt), cosTilt), mat);
+    RotMatrixX(ratan2(SquareRoot0((s32)(0x01000000u - (u32)cosTilt * (u32)cosTilt)), cosTilt), mat);
@@ change 5 near line 3041 @@
-                fx->f1C = obj->f38.x - ((((s32)((u32)rsin(obj->f30) << 6)) * i) >> 12);
+                fx->f1C = obj->f38.x - ((s32)(((u32)rsin(obj->f30) << 6) * (u32)i) >> 12);
@@ change 6 near line 3043 @@
-                fx->f20 = obj->f38.z - ((((s32)((u32)rcos(obj->f30) << 6)) * i) >> 12);
+                fx->f20 = obj->f38.z - ((s32)(((u32)rcos(obj->f30) << 6) * (u32)i) >> 12);
```

## P023 St04_step_player_message_scene

`src/ovl/st04/text.c`, 548 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| normal-baseline | Normal | 0 / 0 / 548 | Same C expressions |
| ordinary-release-on-entry | Normal | 41 / 1759 / 576 | 1, 2, 3, 4, 5, 6, 7, 8 |
| ordinary-return-on-idle | Normal | 1 / 200 / 548 | 1, 3, 5, 9, 8 |
| ordinary-shared-release | Normal | 1 / 200 / 548 | 1, 3, 10, 11, 7, 8 |
| ordinary-signed-countdown | Normal | 1 / 200 / 548 | 1, 12, 5, 7, 8 |
| ordinary-typed-cue-and-step | Normal | 1 / 200 / 548 | 1, 3, 5, 7, 8 |
| release-on-entry | Full | 41 / 1759 / 576 | 1, 2, 3, 4, 5, 6, 7, 8 |
| return-on-idle | Full | 1 / 200 / 548 | 1, 3, 5, 9, 8 |
| shared-release | Full | 1 / 200 / 548 | 1, 3, 10, 11, 7, 8 |
| signed-countdown | Full | 1 / 200 / 548 | 1, 12, 5, 7, 8 |
| typed-cue-and-step | Full | 1 / 200 / 548 | 1, 3, 5, 7, 8 |

```diff
@@ change 1 near line 961 @@
-    u8 *entry;
+    typedef void CueHandler(void);
+    StgCueEnt *entry;
@@ change 2 near line 964 @@
-    switch (rec->f06) {
+    u8 phase = rec->f06;
+    switch (phase) {
@@ change 3 near line 988 @@
-        *(s32 *)((u8 *)rec + 0xC) -= 1;
-        if (*(s32 *)((u8 *)rec + 0xC) < 0) {
+        ((StgStepHdl *)rec)->f0C -= 1;
+        if (((StgStepHdl *)rec)->f0C < 0) {
@@ change 4 near line 994 @@
-        if ((s32)D_80098A58 >= 0) {
-            D_800A395C = 1;
-            rec->f00 = 0;
-            Actor_work_clear((u8 *)pl);
-        }
@@ change 5 near line 1002 @@
-            *(s32 *)((u8 *)rec + 0xC) = (rand() & 0x1F) + 0x10;
+            ((StgStepHdl *)rec)->f0C = (rand() & 0x1F) + 0x10;
@@ change 6 near line 1005 @@
-        if ((s32)D_80098A58 >= 0) {
-            D_800A395C = 1;
-            rec->f00 = 0;
-            Actor_work_clear((u8 *)pl);
-        }
-        break;
+        break;
+    }
+    if ((phase == 1 || phase == 2) && (s32)D_80098A58 >= 0) {
+        D_800A395C = 1;
+        rec->f00 = 0;
+        Actor_work_clear((u8 *)pl);
@@ change 7 near line 1013 @@
-        entry = PS1_P(u8, ((StgHdlRec *)rec)->fA4);
+        entry = PS1_P(StgCueEnt, ((StgHdlRec *)rec)->fA4);
@@ change 8 near line 1015 @@
-        if (entry[0] != 0xFF) {
-            PS1_FN(StgHdlFn, *(u32 *)(entry + 4))((StgHdlRec *)rec);
+        if (entry->flag != 0xFF) {
+            PS1_FN(CueHandler, entry->handler)();
@@ change 9 near line 1012 @@
-    if (rec->f06 != 0) {
-        entry = PS1_P(u8, ((StgHdlRec *)rec)->fA4);
+    if (!rec->f06) return;
+    {
+        entry = PS1_P(StgCueEnt, ((StgHdlRec *)rec)->fA4);
@@ change 10 near line 994 @@
+        goto release;
+    case 2:
+        if (pl->fA7 < 0) {
+            ((StgStepHdl *)rec)->f0C = (rand() & 0x1F) + 0x10;
+            rec->f06 -= 1;
+        }
+    release:
@@ change 11 near line 1000 @@
-    case 2:
-        if (pl->fA7 < 0) {
-            *(s32 *)((u8 *)rec + 0xC) = (rand() & 0x1F) + 0x10;
-            rec->f06 -= 1;
-        }
-        if ((s32)D_80098A58 >= 0) {
-            D_800A395C = 1;
-            rec->f00 = 0;
-            Actor_work_clear((u8 *)pl);
-        }
-        break;
@@ change 12 near line 988 @@
-        *(s32 *)((u8 *)rec + 0xC) -= 1;
-        if (*(s32 *)((u8 *)rec + 0xC) < 0) {
+        ((StgStepHdl *)rec)->f0C = (u32)((StgStepHdl *)rec)->f0C - 1;
+        if (((StgStepHdl *)rec)->f0C < 0) {
```

## P026 Stg_run_turn_countdown

`src/ovl/st05/text_80110214.c`, 304 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| common-decrement | Full | 52 / 4275 / 312 | 1, 2, 3, 4, 5, 6, 7, 8 |
| direct-counter | Full | 64 / 5599 / 292 | 1, 2, 9, 10, 11, 12, 13, 8 |
| field-decrement | Full | 53 / 4475 / 312 | 1, 2, 14, 3, 4, 5, 6, 15, 8 |
| normal-baseline | Normal | 0 / 0 / 304 | Same C expressions |
| ordinary-common-decrement | Normal | 52 / 4275 / 312 | 1, 2, 3, 4, 5, 6, 7, 8 |
| ordinary-direct-counter | Normal | 64 / 5599 / 292 | 1, 2, 9, 10, 11, 12, 13, 8 |
| ordinary-field-decrement | Normal | 53 / 4475 / 312 | 1, 2, 14, 3, 4, 5, 6, 15, 8 |
| ordinary-split-exits | Normal | 56 / 4995 / 324 | 1, 2, 3, 16, 17 |
| ordinary-typed-active-states | Normal | 54 / 4530 / 308 | 1, 2, 3, 18, 5, 19, 20, 8 |
| split-exits | Full | 56 / 4995 / 324 | 1, 2, 3, 16, 17 |
| typed-active-states | Full | 54 / 4530 / 308 | 1, 2, 3, 18, 5, 19, 20, 8 |

```diff
@@ change 1 near line 390 @@
+typedef struct {
+    u8 prefix[4];
+    u16 frames;
+    u8 pad06[4];
+    s16 wander;
+} TurnCountdown;
+PS1_LAYOUT(TurnCountdown, 0xC);
@@ change 2 near line 391 @@
-    u8 *countdown = (u8 *)rec + 0x368;
+    TurnCountdown *turn = (TurnCountdown *)((u8 *)rec + 0x368);
@@ change 3 near line 402 @@
-        *(s16 *)(countdown + 4)  = 0x28;
+        turn->frames = 0x28;
@@ change 4 near line 406 @@
-        frames_left = *(u16 *)(countdown + 4)  - 1;
@@ change 5 near line 411 @@
-        *(s16 *)(countdown + 4)  = 0x14;
+        turn->frames = 0x14;
@@ change 6 near line 414 @@
-        angle = rec->f56 + *(s16 *)(countdown + 0xA) ;
-        *(u16 *)(countdown + 0xA)  = (*(u16 *)(countdown + 0xA)  + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, angle & 0xFFF, rec->f64)) & 0xFFF;
-        countdown++;
-        countdown--;
-        frames_left = *(u16 *)(countdown + 4)  - 1;
+        angle = rec->f56 + turn->wander;
+        turn->wander = (turn->wander + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, angle & 0xFFF, rec->f64)) & 0xFFF;
@@ change 7 near line 420 @@
-        *(u16 *)(countdown + 4)  = frames_left;
+        frames_left = turn->frames - 1;
+        turn->frames = frames_left;
@@ change 8 near line 425 @@
-    case 4:
-        break;
@@ change 9 near line 402 @@
-        *(s16 *)(countdown + 4)  = 0x28;
+        rec->f36C = 0x28;
@@ change 10 near line 406 @@
-        frames_left = *(u16 *)(countdown + 4)  - 1;
+        frames_left = rec->f36C - 1;
@@ change 11 near line 411 @@
-        *(s16 *)(countdown + 4)  = 0x14;
+        rec->f36C = 0x14;
@@ change 12 near line 414 @@
-        angle = rec->f56 + *(s16 *)(countdown + 0xA) ;
-        *(u16 *)(countdown + 0xA)  = (*(u16 *)(countdown + 0xA)  + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, angle & 0xFFF, rec->f64)) & 0xFFF;
-        countdown++;
-        countdown--;
-        frames_left = *(u16 *)(countdown + 4)  - 1;
+        angle = rec->f56 + turn->wander;
+        turn->wander = (turn->wander + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, angle & 0xFFF, rec->f64)) & 0xFFF;
+        frames_left = rec->f36C - 1;
@@ change 13 near line 420 @@
-        *(u16 *)(countdown + 4)  = frames_left;
-        if (((u32)frames_left << 16) == 0) {
+        rec->f36C = frames_left;
+        if (!frames_left) {
@@ change 14 near line 394 @@
-    u16 frames_left;
@@ change 15 near line 420 @@
-        *(u16 *)(countdown + 4)  = frames_left;
-        if (((u32)frames_left << 16) == 0) {
+        if (--turn->frames == 0) {
@@ change 16 near line 406 @@
-        frames_left = *(u16 *)(countdown + 4)  - 1;
-        goto count;
-    case 2:
-        rec->fAC = 0;
-        rec->state = rec->state + 1;
-        *(s16 *)(countdown + 4)  = 0x14;
-        break;
-    case 3:
-        angle = rec->f56 + *(s16 *)(countdown + 0xA) ;
-        *(u16 *)(countdown + 0xA)  = (*(u16 *)(countdown + 0xA)  + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, angle & 0xFFF, rec->f64)) & 0xFFF;
-        countdown++;
-        countdown--;
-        frames_left = *(u16 *)(countdown + 4)  - 1;
-    count:
-        *(u16 *)(countdown + 4)  = frames_left;
+        frames_left = turn->frames - 1;
+        turn->frames = frames_left;
@@ change 17 near line 425 @@
-    case 4:
-        break;
+    case 2:
+        rec->fAC = 0;
+        rec->state = rec->state + 1;
+        turn->frames = 0x14;
+        break;
+    case 3:
+        angle = rec->f56 + turn->wander;
+        turn->wander = (turn->wander + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, angle & 0xFFF, rec->f64)) & 0xFFF;
+        frames_left = turn->frames - 1;
+        turn->frames = frames_left;
+        if (((u32)frames_left << 16) == 0) {
+            rec->state = rec->state + 1;
+        }
+        break;
@@ change 18 near line 406 @@
-        frames_left = *(u16 *)(countdown + 4)  - 1;
+        frames_left = turn->frames - 1;
@@ change 19 near line 414 @@
-        angle = rec->f56 + *(s16 *)(countdown + 0xA) ;
-        *(u16 *)(countdown + 0xA)  = (*(u16 *)(countdown + 0xA)  + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, angle & 0xFFF, rec->f64)) & 0xFFF;
-        countdown++;
-        countdown--;
-        frames_left = *(u16 *)(countdown + 4)  - 1;
+        angle = rec->f56 + turn->wander;
+        turn->wander = (turn->wander + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, angle & 0xFFF, rec->f64)) & 0xFFF;
+        frames_left = turn->frames - 1;
@@ change 20 near line 420 @@
-        *(u16 *)(countdown + 4)  = frames_left;
+        turn->frames = frames_left;
```

## P032 St05_init_landing_actor

`src/ovl/st05/text_8011A194.c`, 492 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| actor-owner | Full | 0 / 0 / 492 | 1, 2, 3, 4, 5, 6, 7, 8 |
| base-flags | Full | 1 / 10 / 492 | 9, 2, 10, 11, 12, 13, 14, 8 |
| common-reset | Full | 0 / 0 / 492 | 1, 2, 3, 4, 5, 6, 15, 16, 17, 7, 8 |
| compare-subtypes | Full | 10 / 915 / 472 | 1, 2, 18, 3, 4, 5, 6, 19, 7, 8 |
| decision-tree | Full | 9 / 1200 / 468 | 1, 2, 18, 3, 4, 5, 6, 20, 7, 8 |
| default-exit | Full | 24 / 1470 / 460 | 1, 2, 3, 4, 5, 6, 21, 22, 23, 7, 8 |
| high-low-clear | Full | 10 / 630 / 500 | 9, 2, 10, 24, 12, 13, 14, 8 |
| integer-descriptor | Full | 0 / 0 / 492 | 9, 2, 10, 4, 12, 6, 14, 8 |
| member-table | Full | 24 / 1470 / 460 | 1, 2, 3, 4, 5, 25, 22, 7, 8 |
| named-block | Full | 0 / 0 / 492 | 9, 2, 10, 4, 12, 13, 14, 8 |
| normal-owner | Normal | 0 / 0 / 492 | 1, 2, 3, 4, 5, 6, 7, 8 |
| row-cursor | Full | 1 / 10 / 492 | 9, 2, 10, 4, 26, 13, 14, 8 |
| scalar-row | Full | 1 / 10 / 492 | 9, 2, 10, 4, 27, 13, 14, 8 |
| separate-cases | Full | 0 / 0 / 492 | 1, 2, 3, 4, 5, 6, 28, 29, 23, 7, 8 |
| separate-mode | Full | 0 / 0 / 492 | 1, 2, 18, 3, 4, 5, 6, 30, 31, 32, 7, 8 |
| shared-case | Full | 24 / 1470 / 460 | 1, 2, 3, 4, 5, 6, 22, 7, 8 |
| shared-last-two | Full | 0 / 0 / 492 | 1, 2, 3, 4, 5, 6, 16, 17, 7, 8 |
| single-write | Full | 25 / 1960 / 448 | 1, 2, 3, 4, 5, 6, 33, 34, 7, 8 |
| state-value | Full | 24 / 1470 / 460 | 1, 2, 18, 3, 4, 5, 6, 35, 22, 32, 7, 8 |

```diff
@@ change 1 near line 954 @@
+typedef struct {
+    u32 hit, payload;
+    u8 tail[8];
+} LandingHitRow;
+PS1_LAYOUT(LandingHitRow, 0x10);
+typedef struct {
+    u16 flags, f02, blend, f06, step, sum;
+    u8 pad0C[4];
+    LandingHitRow rows[9];
+    u8 chase[0x10];
+    u8 padB0[0x3A];
+    u8 fEA, fEB, fEC, fED, fEE;
+    u8 padEF;
+} LandingCycle;
+PS1_LAYOUT(LandingCycle, 0xF0);
+typedef struct {
+    u8 prefix[0x180];
+    SVECTOR segments[14];
+    u8 pad1F0[0x250];
+    LandingCycle cycle;
+} LandingActor;
+PS1_LAYOUT(LandingActor, 0x530);
@@ change 2 near line 955 @@
-    u8 *sub;
+    LandingCycle *sub;
@@ change 3 near line 960 @@
-    sub = (u8 *)obj + 0x440;
+    sub = &((LandingActor *)obj)->cycle;
@@ change 4 near line 975 @@
-    *(u16 *)sub = 0x19E;
-    *(u32 *)(sub + 4) = 0;
-    *(u32 *)(sub + 8) = 0;
+    sub->flags = 0x19E;
+    PS1_SET_HALF_PAIR(sub->blend, sub->f06, 0, 0);
+    PS1_SET_HALF_PAIR(sub->step, sub->sum, 0, 0);
@@ change 5 near line 980 @@
-        *(u32 *)(sub + ((u32)(s32)i << 4) + 0x10) = 0;
-        *(u32 *)(sub + ((u32)(s32)i << 4) + 0x14) = 0;
+        sub->rows[i].hit = 0;
+        sub->rows[i].payload = 0;
@@ change 6 near line 984 @@
-    Chase_init(sub + 0xA0, 0xA, -0x1F4);
-    hp = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[8] << 6;
+    Chase_init(sub->chase, 0xA, -0x1F4);
+    hp = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + obj->f02 * sizeof(u32)))[8] << 6;
@@ change 7 near line 1010 @@
-        *(u16 *)((u8 *)obj + ((u32)(s32)i << 3) + 0x186) = 0x4210;
+        ((LandingActor *)obj)->segments[i].pad = 0x4210;
@@ change 8 near line 1014 @@
-    sub[0xED] = 1;
-    sub[0xEE] = 1;
-    sub[0xEB] = 0;
-    sub[0xEA] = 0;
-    *(u16 *)(sub + 4) = 0xF;
+    sub->fED = 1;
+    sub->fEE = 1;
+    sub->fEB = 0;
+    sub->fEA = 0;
+    sub->blend = 0xF;
@@ change 9 near line 954 @@
+typedef struct {
+    u16 flags, f02, blend, f06, step, sum;
+    u8 pad0c[4];
+    struct { u32 hit, payload; u8 tail[8]; } row[9];
+    u8 chase[0x4a];
+    u8 fEA, fEB, fEC, fED, fEE, fEF;
+} LandingCycle;
+PS1_LAYOUT(LandingCycle, 0xf0);
+typedef struct { u8 prefix[0x180]; SVECTOR segment[14]; } LandingSegments;
+PS1_LAYOUT(LandingSegments, 0x1f0);
@@ change 10 near line 960 @@
-    sub = (u8 *)obj + 0x440;
+    sub = (LandingCycle *)&obj->f440;
@@ change 11 near line 975 @@
-    *(u16 *)sub = 0x19E;
-    *(u32 *)(sub + 4) = 0;
-    *(u32 *)(sub + 8) = 0;
+    obj->f440 = 0x19E;
+    PS1_SET_HALF_PAIR(sub->blend, sub->f06, 0, 0);
+    PS1_SET_HALF_PAIR(sub->step, sub->sum, 0, 0);
@@ change 12 near line 980 @@
-        *(u32 *)(sub + ((u32)(s32)i << 4) + 0x10) = 0;
-        *(u32 *)(sub + ((u32)(s32)i << 4) + 0x14) = 0;
+        sub->row[i].hit = 0;
+        sub->row[i].payload = 0;
@@ change 13 near line 984 @@
-    Chase_init(sub + 0xA0, 0xA, -0x1F4);
+    Chase_init(sub->chase, 0xA, -0x1F4);
@@ change 14 near line 1010 @@
-        *(u16 *)((u8 *)obj + ((u32)(s32)i << 3) + 0x186) = 0x4210;
+        ((LandingSegments *)obj)->segment[i].pad = 0x4210;
@@ change 15 near line 993 @@
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
+        goto reset_mode;
@@ change 16 near line 998 @@
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
+        goto reset_mode;
@@ change 17 near line 1003 @@
+    reset_mode:
@@ change 18 near line 958 @@
+    u8 mode;
@@ change 19 near line 990 @@
-    switch (obj->f03) {
-    case 0:
-        obj->f08 = 1;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
-    case 1:
-        obj->f08 = 3;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
-    case 2:
-        obj->f08 = 3;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
-    }
+    if (obj->f03 == 1) {
+        mode = 3;
+    } else if (obj->f03 == 0) {
+        mode = 1;
+    } else if (obj->f03 == 2) {
+        mode = 3;
+    } else {
+        goto start_animation;
+    }
+    obj->f08 = mode;
+    obj->f09 = 0;
+    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
+start_animation:
@@ change 20 near line 990 @@
-    switch (obj->f03) {
-    case 0:
-        obj->f08 = 1;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
-    case 1:
-        obj->f08 = 3;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
-    case 2:
-        obj->f08 = 3;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
-    }
+    if (obj->f03 == 1) {
+        mode = 3;
+    } else if (obj->f03 < 2) {
+        mode = 1;
+    } else if (obj->f03 == 2) {
+        mode = 3;
+    } else {
+        goto start_animation;
+    }
+    obj->f08 = mode;
+    obj->f09 = 0;
+    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
+start_animation:
@@ change 21 near line 993 @@
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
@@ change 22 near line 997 @@
-        obj->f08 = 3;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
@@ change 23 near line 1003 @@
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
-    }
+        break;
+    default:
+        goto start_animation;
+    }
+    obj->f09 = 0;
+    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
+start_animation:
@@ change 24 near line 975 @@
-    *(u16 *)sub = 0x19E;
-    *(u32 *)(sub + 4) = 0;
-    *(u32 *)(sub + 8) = 0;
+    sub->flags = 0x19E;
+    sub->blend = sub->f06 = 0;
+    sub->step = sub->sum = 0;
@@ change 25 near line 984 @@
-    Chase_init(sub + 0xA0, 0xA, -0x1F4);
-    hp = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[8] << 6;
+    Chase_init(sub->chase, 0xA, -0x1F4);
+    hp = *PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + obj->f02 * sizeof(u32)) + 8) << 6;
@@ change 26 near line 980 @@
-        *(u32 *)(sub + ((u32)(s32)i << 4) + 0x10) = 0;
-        *(u32 *)(sub + ((u32)(s32)i << 4) + 0x14) = 0;
+        (sub->row + i)->hit = 0;
+        (sub->row + i)->payload = 0;
@@ change 27 near line 980 @@
-        *(u32 *)(sub + ((u32)(s32)i << 4) + 0x10) = 0;
-        *(u32 *)(sub + ((u32)(s32)i << 4) + 0x14) = 0;
+        PS1_SET_WORD_SCALAR(sub->row[i].hit, 0);
+        PS1_SET_WORD_SCALAR(sub->row[i].payload, 0);
@@ change 28 near line 991 @@
+    case 1:
+        obj->f08 = 3;
+        break;
@@ change 29 near line 993 @@
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
-    case 1:
-        obj->f08 = 3;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
@@ change 30 near line 991 @@
+    case 1:
+        mode = 3;
+        break;
@@ change 31 near line 992 @@
-        obj->f08 = 1;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
-    case 1:
-        obj->f08 = 3;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
+        mode = 1;
@@ change 32 near line 1002 @@
-        obj->f08 = 3;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
-    }
+        mode = 3;
+        break;
+    default:
+        goto start_animation;
+    }
+    obj->f08 = mode;
+    obj->f09 = 0;
+    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
+start_animation:
@@ change 33 near line 990 @@
-    switch (obj->f03) {
-    case 0:
-        obj->f08 = 1;
+    if (obj->f03 <= 2) {
+        obj->f08 = obj->f03 == 0 ? 1 : 3;
@@ change 34 near line 995 @@
-        break;
-    case 1:
-        obj->f08 = 3;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
-    case 2:
-        obj->f08 = 3;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
-        break;
@@ change 35 near line 992 @@
-        obj->f08 = 1;
-        obj->f09 = 0;
-        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
+        mode = 1;
```

## P042 St05_set_message_value_by_count

`src/ovl/st05/text_8012B314.c`, 204 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| accumulate-row-price | Full | 19 / 496 / 196 | 1, 2, 3 |
| byte-offset-last | Full | 31 / 1350 / 188 | 1, 4, 5 |
| field-addresses | Full | 19 / 496 / 196 | 1, 2, 6 |
| first-word-of-course | Full | 19 / 496 / 196 | 1, 2, 7 |
| local-price | Full | 29 / 1150 / 196 | 1, 4, 8 |
| ordinary-accumulate-row-price | Normal | 19 / 496 / 196 | 1, 2, 3 |
| ordinary-byte-offset-last | Normal | 31 / 1350 / 188 | 1, 4, 5 |
| ordinary-field-addresses | Normal | 19 / 496 / 196 | 1, 2, 6 |
| ordinary-first-word-of-course | Normal | 19 / 496 / 196 | 1, 2, 7 |
| ordinary-local-price | Normal | 29 / 1150 / 196 | 1, 4, 8 |
| ordinary-per-row | Normal | 34 / 1685 / 200 | 1, 4, 9 |
| ordinary-price-array-offset | Normal | 19 / 496 / 196 | 1, 2, 10 |
| ordinary-price-member-address | Normal | 19 / 496 / 196 | 11, 12, 13 |
| ordinary-price-no-frame | Normal | 37 / 2931 / 176 | 14, 15, 16, 17 |
| ordinary-price-row-base | Normal | 31 / 1350 / 188 | 11, 18, 13 |
| ordinary-price-row-local | Normal | 33 / 2905 / 176 | 15, 16, 17 |
| ordinary-price-whole-row | Normal | 19 / 496 / 196 | 11, 19, 20 |
| ordinary-quarterword-index | Normal | 19 / 496 / 196 | 1, 2, 21 |
| ordinary-row-as-array | Normal | 31 / 1350 / 188 | 22, 1, 4, 23 |
| ordinary-row-as-array-frame | Normal | 35 / 1376 / 188 | 24, 1, 4, 23 |
| ordinary-row-at-displacement | Normal | 0 / 0 / 204 | 1, 25 |
| ordinary-row-index-after-count | Normal | 31 / 1350 / 188 | 1, 4, 26 |
| ordinary-split-page-offset | Normal | 0 / 0 / 204 | 27, 25 |
| ordinary-translated-member | Normal | 0 / 0 / 204 | 11, 25 |
| ordinary-translated-member-index | Normal | 31 / 1350 / 188 | 1, 4, 28 |
| ordinary-translated-row | Normal | 0 / 0 / 204 | 29, 25 |
| ordinary-word-at-displacement | Normal | 0 / 0 / 204 | 30, 25 |
| ordinary-word-index-as-row | Normal | 31 / 1350 / 188 | 1, 4, 3 |
| ordinary-word-index-indirect | Normal | 31 / 1350 / 188 | 1, 4, 31 |
| ordinary-word-offset-first | Normal | 31 / 1350 / 188 | 1, 4, 32 |
| per-row | Full | 34 / 1685 / 200 | 1, 4, 9 |
| price-array-offset | Full | 19 / 496 / 196 | 1, 2, 10 |
| price-member-address | Full | 19 / 496 / 196 | 11, 12, 13 |
| price-no-frame | Full | 37 / 2931 / 176 | 14, 15, 16, 17 |
| price-row-base | Full | 31 / 1350 / 188 | 11, 18, 13 |
| price-row-local | Full | 33 / 2905 / 176 | 15, 16, 17 |
| price-whole-row | Full | 19 / 496 / 196 | 11, 19, 20 |
| quarterword-index | Full | 19 / 496 / 196 | 1, 2, 21 |
| row-as-array | Full | 31 / 1350 / 188 | 22, 1, 4, 23 |
| row-as-array-frame | Full | 35 / 1376 / 188 | 24, 1, 4, 23 |
| row-at-displacement | Full | 0 / 0 / 204 | 1, 25 |
| row-index-after-count | Full | 31 / 1350 / 188 | 1, 4, 26 |
| split-page-offset | Full | 0 / 0 / 204 | 27, 25 |
| translated-member | Full | 0 / 0 / 204 | 11, 25 |
| translated-member-index | Full | 31 / 1350 / 188 | 1, 4, 28 |
| translated-row | Full | 0 / 0 / 204 | 29, 25 |
| word-at-displacement | Full | 0 / 0 / 204 | 30, 25 |
| word-index-as-row | Full | 31 / 1350 / 188 | 1, 4, 3 |
| word-index-indirect | Full | 31 / 1350 / 188 | 1, 4, 31 |
| word-offset-first | Full | 31 / 1350 / 188 | 1, 4, 32 |

```diff
@@ change 1 near line 1064 @@
-    u32 count = D_800C1BA0[index].count;
+    u32 count = PS1_P(Rec16, (index * 3) * sizeof(Rec16) + PS1_A(Score_records))->zero;
@@ change 2 near line 1067 @@
-        distance = ((u32)D_801379E4[index].limit[3] - (*(u32 *)((u8 *)rec + 0x48)  & ~3)) / 15;
-        Moji_set_price(D_801379E4[index].f18[3] + distance * distance);
+        distance = ((u32)*PS1_P(u32, index * sizeof(St05Row) + PS1_A(&D_801379E4[0].limit[3])) - (PS1_GET_HALF_PAIR_WORD(rec->f48, rec->f4A) & ~3)) / 15;
+        Moji_set_price(*PS1_P(u32, index * sizeof(St05Row) + PS1_A(&D_801379E4[0].f18[3])) + distance * distance);
@@ change 3 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(*PS1_P(u32, count * 4 + (index * sizeof(St05Row) + PS1_A(D_801379E4[0].f18))));
@@ change 4 near line 1067 @@
-        distance = ((u32)D_801379E4[index].limit[3] - (*(u32 *)((u8 *)rec + 0x48)  & ~3)) / 15;
-        Moji_set_price(D_801379E4[index].f18[3] + distance * distance);
+        distance = ((u32)PS1_P(St05Row, index * sizeof(St05Row) + PS1_A(D_801379E4))->limit[3] - (PS1_GET_HALF_PAIR_WORD(rec->f48, rec->f4A) & ~3)) / 15;
+        Moji_set_price(PS1_P(St05Row, index * sizeof(St05Row) + PS1_A(D_801379E4))->f18[3] + distance * distance);
@@ change 5 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(*PS1_P(u32, (count * sizeof(u32) + index * sizeof(St05Row)) + PS1_A(D_801379E4[0].f18)));
@@ change 6 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(*PS1_P(u32, index * sizeof(St05Row) + PS1_A(D_801379E4[0].f18) + count * 4));
@@ change 7 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(*PS1_P(u32, (PS1_A(D_801379E4[0].f18) + count * 4) + index * sizeof(St05Row)));
@@ change 8 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        u32 *price = PS1_P(St05Row, index * sizeof(St05Row) + PS1_A(D_801379E4))->f18;
+        Moji_set_price(*PS1_P(u32, PS1_A(price) + count * sizeof(u32)));
@@ change 9 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(PS1_P(St05Row, index * sizeof(St05Row) + PS1_A(D_801379E4))->f18[count]);
@@ change 10 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(*PS1_P(u32, PS1_A(D_801379E4[0].f18) + (index * sizeof(St05Row) + count * 4)));
@@ change 11 near line 1064 @@
-    u32 count = D_800C1BA0[index].count;
+    u32 count = *PS1_P(u32, PS1_A(&Score_records[0].zero) + (index * 3) * sizeof(Rec16));
@@ change 12 near line 1067 @@
-        distance = ((u32)D_801379E4[index].limit[3] - (*(u32 *)((u8 *)rec + 0x48)  & ~3)) / 15;
-        Moji_set_price(D_801379E4[index].f18[3] + distance * distance);
+        distance = ((u32)*PS1_P(u32, PS1_A(&D_801379E4[0].limit[0]) + index * sizeof(St05Row) + 3 * sizeof(u32)) - (PS1_GET_HALF_PAIR_WORD(rec->f48, rec->f4A) & ~3)) / 15;
+        Moji_set_price(*PS1_P(u32, PS1_A(&D_801379E4[0].f18[0]) + index * sizeof(St05Row) + 3 * sizeof(u32)) + distance * distance);
@@ change 13 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(*PS1_P(u32, PS1_A(&D_801379E4[0].f18[0]) + index * sizeof(St05Row) + count * sizeof(u32)));
@@ change 14 near line 1061 @@
-    s32 unused[2];
@@ change 15 near line 1064 @@
-    u32 count = D_800C1BA0[index].count;
+    u32 count = *PS1_P(u32, PS1_A(&Score_records[0].zero) + (index * 3) * sizeof(Rec16));
+    u32 row = PS1_A(D_801379E4) + index * sizeof(St05Row);
@@ change 16 near line 1067 @@
-        distance = ((u32)D_801379E4[index].limit[3] - (*(u32 *)((u8 *)rec + 0x48)  & ~3)) / 15;
-        Moji_set_price(D_801379E4[index].f18[3] + distance * distance);
+        distance = ((u32)*PS1_P(u32, row + STG_OFF(St05Row, limit) + 3 * sizeof(u32)) - (PS1_GET_HALF_PAIR_WORD(rec->f48, rec->f4A) & ~3)) / 15;
+        Moji_set_price(*PS1_P(u32, row + STG_OFF(St05Row, f18) + 3 * sizeof(u32)) + distance * distance);
@@ change 17 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(*PS1_P(u32, row + STG_OFF(St05Row, f18) + count * sizeof(u32)));
@@ change 18 near line 1067 @@
-        distance = ((u32)D_801379E4[index].limit[3] - (*(u32 *)((u8 *)rec + 0x48)  & ~3)) / 15;
-        Moji_set_price(D_801379E4[index].f18[3] + distance * distance);
+        distance = ((u32)PS1_P(St05Row, PS1_A(D_801379E4) + index * sizeof(St05Row))->limit[3] - (PS1_GET_HALF_PAIR_WORD(rec->f48, rec->f4A) & ~3)) / 15;
+        Moji_set_price(PS1_P(St05Row, PS1_A(D_801379E4) + index * sizeof(St05Row))->f18[3] + distance * distance);
@@ change 19 near line 1067 @@
-        distance = ((u32)D_801379E4[index].limit[3] - (*(u32 *)((u8 *)rec + 0x48)  & ~3)) / 15;
-        Moji_set_price(D_801379E4[index].f18[3] + distance * distance);
+        distance = ((u32)*PS1_P(u32, PS1_A(D_801379E4) + index * sizeof(St05Row) + STG_OFF(St05Row, limit) + 3 * sizeof(u32)) - (PS1_GET_HALF_PAIR_WORD(rec->f48, rec->f4A) & ~3)) / 15;
+        Moji_set_price(*PS1_P(u32, PS1_A(D_801379E4) + index * sizeof(St05Row) + STG_OFF(St05Row, f18) + 3 * sizeof(u32)) + distance * distance);
@@ change 20 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(*PS1_P(u32, PS1_A(D_801379E4) + index * sizeof(St05Row) + STG_OFF(St05Row, f18) + count * sizeof(u32)));
@@ change 21 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(*PS1_P(u32, (index * (sizeof(St05Row) / 4) + count) * 4 + PS1_A(D_801379E4[0].f18)));
@@ change 22 near line 1061 @@
+    typedef u32 PriceWords[4];
@@ change 23 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price((*PS1_P(PriceWords, index * sizeof(St05Row) + PS1_A(D_801379E4[0].f18)))[count]);
@@ change 24 near line 1061 @@
-    s32 unused[2];
+    typedef u32 PriceWords[4];
@@ change 25 near line 1067 @@
-        distance = ((u32)D_801379E4[index].limit[3] - (*(u32 *)((u8 *)rec + 0x48)  & ~3)) / 15;
+        distance = ((u32)D_801379E4[index].limit[3] - (PS1_GET_HALF_PAIR_WORD(rec->f48, rec->f4A) & ~3)) / 15;
@@ change 26 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(*PS1_P(u32, PS1_A(PS1_P(St05Row, index * sizeof(St05Row) + PS1_A(D_801379E4))->f18) + count * sizeof(u32)));
@@ change 27 near line 1064 @@
-    u32 count = D_800C1BA0[index].count;
+    u32 count = PS1_P(Rec16, PS1_A(Score_records) + (index * 0x30))->zero;
@@ change 28 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(*PS1_P(u32, count * sizeof(u32) + PS1_A(PS1_P(St05Row, index * sizeof(St05Row) + PS1_A(D_801379E4))->f18)));
@@ change 29 near line 1064 @@
-    u32 count = D_800C1BA0[index].count;
+    u32 count = PS1_P(Rec16, PS1_A(Score_records) + (index * 3) * sizeof(Rec16))->zero;
@@ change 30 near line 1064 @@
-    u32 count = D_800C1BA0[index].count;
+    u32 count = *PS1_P(u32, (index * 3) * sizeof(Rec16) + PS1_A(&Score_records[0].zero));
@@ change 31 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(PS1_P(u32, index * sizeof(St05Row) + PS1_A(D_801379E4[0].f18))[count]);
@@ change 32 near line 1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(*PS1_P(u32, index * sizeof(St05Row) + (PS1_A(D_801379E4[0].f18) + count * 4)));
```

## P043 St05_step_message_35

`src/ovl/st05/text_8012BD2C.c`, 432 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| count-by-location | Full | 28 / 755 / 424 | 1, 2, 3 |
| normal-count-declaration | Normal | 0 / 0 / 432 | 4 |
| ordinary-count-by-location | Normal | 28 / 755 / 424 | 1, 2, 3 |
| ordinary-read-member-write-row | Normal | 17 / 882 / 432 | 5, 6 |
| ordinary-read-row-write-member | Normal | 17 / 882 / 432 | 7, 8 |
| ordinary-row-at-displacement | Normal | 29 / 1055 / 420 | 7, 6 |
| ordinary-split-page-offset | Normal | 29 / 1055 / 420 | 9, 10 |
| ordinary-translated-member | Normal | 29 / 1055 / 420 | 11, 12 |
| ordinary-translated-row | Normal | 29 / 1055 / 420 | 13, 14 |
| ordinary-word-at-displacement | Normal | 29 / 1055 / 420 | 5, 8 |
| read-member-write-row | Full | 17 / 882 / 432 | 5, 6 |
| read-row-write-member | Full | 17 / 882 / 432 | 7, 8 |
| row-at-displacement | Full | 29 / 1055 / 420 | 7, 6 |
| split-page-offset | Full | 29 / 1055 / 420 | 9, 10 |
| translated-member | Full | 29 / 1055 / 420 | 11, 12 |
| translated-row | Full | 29 / 1055 / 420 | 13, 14 |
| word-at-displacement | Full | 29 / 1055 / 420 | 5, 8 |

```diff
@@ change 1 near line 1068 @@
+    u32 *course_count;
@@ change 2 near line 1076 @@
-            count = D_800C1BA0[(s8)rec->f0F].count;
+            course_count = &(*PS1_P(u32, ((s8)rec->f0F * 3) * sizeof(Rec16) + PS1_A(&Score_records[0].zero)));
+            count = *course_count;
@@ change 3 near line 1079 @@
-                D_800C1BA0[(s8)rec->f0F].count = count + 1;
+                *course_count = count + 1;
@@ change 4 near line 841 @@
-#ifdef NON_MATCHING
+#if 1
@@ change 5 near line 1076 @@
-            count = D_800C1BA0[(s8)rec->f0F].count;
+            count = *PS1_P(u32, ((s8)rec->f0F * 3) * sizeof(Rec16) + PS1_A(&Score_records[0].zero));
@@ change 6 near line 1079 @@
-                D_800C1BA0[(s8)rec->f0F].count = count + 1;
+                PS1_P(Rec16, ((s8)rec->f0F * 3) * sizeof(Rec16) + PS1_A(Score_records))->zero = count + 1;
@@ change 7 near line 1076 @@
-            count = D_800C1BA0[(s8)rec->f0F].count;
+            count = PS1_P(Rec16, ((s8)rec->f0F * 3) * sizeof(Rec16) + PS1_A(Score_records))->zero;
@@ change 8 near line 1079 @@
-                D_800C1BA0[(s8)rec->f0F].count = count + 1;
+                *PS1_P(u32, ((s8)rec->f0F * 3) * sizeof(Rec16) + PS1_A(&Score_records[0].zero)) = count + 1;
@@ change 9 near line 1076 @@
-            count = D_800C1BA0[(s8)rec->f0F].count;
+            count = PS1_P(Rec16, PS1_A(Score_records) + ((s8)rec->f0F * 0x30))->zero;
@@ change 10 near line 1079 @@
-                D_800C1BA0[(s8)rec->f0F].count = count + 1;
+                PS1_P(Rec16, PS1_A(Score_records) + ((s8)rec->f0F * 0x30))->zero = count + 1;
@@ change 11 near line 1076 @@
-            count = D_800C1BA0[(s8)rec->f0F].count;
+            count = *PS1_P(u32, PS1_A(&Score_records[0].zero) + ((s8)rec->f0F * 3) * sizeof(Rec16));
@@ change 12 near line 1079 @@
-                D_800C1BA0[(s8)rec->f0F].count = count + 1;
+                *PS1_P(u32, PS1_A(&Score_records[0].zero) + ((s8)rec->f0F * 3) * sizeof(Rec16)) = count + 1;
@@ change 13 near line 1076 @@
-            count = D_800C1BA0[(s8)rec->f0F].count;
+            count = PS1_P(Rec16, PS1_A(Score_records) + ((s8)rec->f0F * 3) * sizeof(Rec16))->zero;
@@ change 14 near line 1079 @@
-                D_800C1BA0[(s8)rec->f0F].count = count + 1;
+                PS1_P(Rec16, PS1_A(Score_records) + ((s8)rec->f0F * 3) * sizeof(Rec16))->zero = count + 1;
```

## P047 Stg_path_mover_step

`src/ovl/st06/text_8011146C.c`, 1232 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| compatible-bearing-inputs | Full | 73 / 2325 / 1152 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 |
| end-address | Full | 87 / 3960 / 1104 | 1, 12, 5 |
| end-pointer | Full | 84 / 4767 / 1080 | 13, 14, 15, 16, 5, 17, 18, 19, 20, 21 |
| end-position | Full | 73 / 2325 / 1152 | 1, 2, 3, 5 |
| normal-baseline | Normal | 0 / 0 / 1232 | Same C expressions |
| one-index | Full | 87 / 3960 / 1104 | 1, 22, 5 |
| ordinary-compatible-bearing-inputs | Normal | 73 / 2325 / 1152 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 |
| ordinary-end-address | Normal | 87 / 3960 / 1104 | 1, 12, 5 |
| ordinary-end-pointer | Normal | 84 / 4767 / 1080 | 13, 14, 15, 16, 5, 17, 18, 19, 20, 21 |
| ordinary-end-position | Normal | 73 / 2325 / 1152 | 1, 2, 3, 5 |
| ordinary-one-index | Normal | 87 / 3960 / 1104 | 1, 22, 5 |

```diff
@@ change 1 near line 45 @@
-    StgPos from;
@@ change 2 near line 56 @@
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0];
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1];
+        to = PS1_P(StgPos, g->f3C)[1];
@@ change 3 near line 59 @@
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1];
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0];
+        to = PS1_P(StgPos, g->f3C)[0];
@@ change 4 near line 64 @@
-        r->f56 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)&to);
+        r->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(r->pos), PS1_STGPOS_VECTOR_ARG(to));
@@ change 5 near line 91 @@
-            stop = PS1_P(StgPos, g->f3C)[g->f43 + 2];
+            stop = *PS1_P(StgPos, g->f3C + (g->f43 + 2) * sizeof(StgPos));
@@ change 6 near line 175 @@
-        r->f56 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)&to);
+        r->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(r->pos), PS1_STGPOS_VECTOR_ARG(to));
@@ change 7 near line 525 @@
-    t = func_80031BEC((SVECTOR *)&r->pos, &D_801253AC, base & 0xFFF, r->f64);
+    t = func_80031BEC(PS1_STGPOS_VECTOR_ARG(r->pos), &D_801253AC, base & 0xFFF, r->f64);
@@ change 8 near line 723 @@
-        n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
+        n = func_80031BEC(PS1_STGPOS_VECTOR_ARG(r->pos), (SVECTOR *)&pl->pos, r->f56, r->f64);
@@ change 9 near line 790 @@
-        pos = (SVECTOR *)&r->pos;
+        pos = PS1_STGPOS_VECTOR_ARG(r->pos);
@@ change 10 near line 801 @@
-        Camera_move_start_scene_hold(D_8012BA60, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
+        Camera_move_start_scene_hold(D_8012BA60, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, PS1_STGPOS_VECTOR_ARG(r->pos)) + 0x800, D_800A396C);
@@ change 11 near line 893 @@
-        rec_pos = (SVECTOR *)&r->pos;
+        rec_pos = PS1_STGPOS_VECTOR_ARG(r->pos);
@@ change 12 near line 55 @@
-    if (r->f36A == 0) {
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0];
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1];
-    } else {
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1];
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0];
-    }
+    to = *PS1_P(StgPos, g->f3C + (r->f36A == 0) * sizeof(StgPos));
@@ change 13 near line 45 @@
-    StgPos from;
-    StgPos to;
+    StgPos *to;
@@ change 14 near line 56 @@
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0];
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1];
+        to = &PS1_P(StgPos, g->f3C)[1];
@@ change 15 near line 59 @@
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1];
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0];
+        to = &PS1_P(StgPos, g->f3C)[0];
@@ change 16 near line 64 @@
-        r->f56 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)&to);
+        r->f56 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)to);
@@ change 17 near line 100 @@
-                r->pos.x = to.x;
+                r->pos.x = to->x;
@@ change 18 near line 148 @@
-            if (r->pos.x >= to.x) {
-                r->pos.x = to.x;
+            if (r->pos.x >= to->x) {
+                r->pos.x = to->x;
@@ change 19 near line 153 @@
-        } else if (to.x >= r->pos.x) {
-            r->pos.x = to.x;
+        } else if (to->x >= r->pos.x) {
+            r->pos.x = to->x;
@@ change 20 near line 162 @@
-        top = to.y;
+        top = to->y;
@@ change 21 near line 175 @@
-        r->f56 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)&to);
+        r->f56 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)to);
@@ change 22 near line 55 @@
-    if (r->f36A == 0) {
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0];
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1];
-    } else {
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1];
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0];
-    }
+    to = PS1_P(StgPos, g->f3C)[!r->f36A];
```

## P048 Stg_linked_slot_create

`src/ovl/st06/text_80117290.c`, 276 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| defined-hardware-shift | Full | 14 / 363 / 264 | 1, 2, 3, 4, 5, 6 |
| late-conversions | Full | 19 / 643 / 264 | 2, 7, 4, 5, 8 |
| logical-slot-after-allocation | Full | 14 / 363 / 264 | 1, 2, 9, 4, 5, 6 |
| narrow-on-success | Full | 19 / 643 / 264 | 2, 10, 4, 11, 8 |
| normal-baseline | Normal | 0 / 0 / 276 | Same C expressions |
| ordinary-defined-hardware-shift | Normal | 14 / 363 / 264 | 1, 2, 3, 4, 5, 6 |
| ordinary-late-conversions | Normal | 19 / 643 / 264 | 2, 7, 4, 5, 8 |
| ordinary-logical-slot-after-allocation | Normal | 14 / 363 / 264 | 1, 2, 9, 4, 5, 6 |
| ordinary-narrow-on-success | Normal | 19 / 643 / 264 | 2, 10, 4, 11, 8 |
| ordinary-relative-slot | Normal | 14 / 363 / 264 | 1, 2, 12, 4, 13, 6 |
| ordinary-table-address | Normal | 21 / 1373 / 276 | 14, 15, 4, 5, 8 |
| ordinary-typed-peer-owner | Normal | 17 / 583 / 264 | 1, 2, 16, 4, 5, 6 |
| pair-byte-id-and-signed-index | Normal | 16 / 423 / 264 | 17, 18, 4, 19, 8 |
| pair-byte-index-after-allocation | Normal | 16 / 423 / 264 | 2, 20, 4, 19, 8 |
| pair-index-in-record | Normal | 16 / 423 / 264 | 21, 22, 4, 19, 8 |
| pair-kind-after-flags | Normal | 18 / 443 / 264 | 2, 22, 23, 24, 5, 8 |
| pair-kind-after-record-index | Normal | 18 / 443 / 264 | 2, 22, 24, 25, 8 |
| pair-kind-at-write | Normal | 16 / 423 / 264 | 2, 22, 26, 5, 8 |
| pair-kind-first | Normal | 23 / 481 / 264 | 2, 27, 24, 5, 8 |
| pair-local-slot-byte | Normal | 16 / 423 / 264 | 21, 22, 4, 19, 8 |
| pair-offset-first | Normal | 16 / 423 / 264 | 2, 28, 4, 5, 8 |
| pair-per-slot-mask | Normal | 48 / 1599 / 280 | 29, 30, 4, 5, 8 |
| pair-signed-index-stores | Normal | 16 / 423 / 264 | 31, 18, 4, 5, 8 |
| pair-signed-slot-byte | Normal | 16 / 423 / 264 | 32, 22, 4, 19, 8 |
| pair-signed-table-index | Normal | 16 / 423 / 264 | 31, 18, 4, 5, 8 |
| pair-signed-word-index | Normal | 38 / 883 / 272 | 33, 18, 4, 5, 8 |
| pair-slot-delta | Normal | 13 / 438 / 272 | 34, 22, 4, 35, 8 |
| pair-table-address-at-insert | Normal | 16 / 423 / 264 | 2, 36, 4, 5, 8 |
| pair-word-arguments | Normal | 16 / 423 / 264 | 2, 22, 4, 5, 8 |
| relative-slot | Full | 14 / 363 / 264 | 1, 2, 12, 4, 13, 6 |
| table-address | Full | 21 / 1373 / 276 | 14, 15, 4, 5, 8 |
| typed-peer-owner | Full | 17 / 583 / 264 | 1, 2, 16, 4, 5, 6 |

```diff
@@ change 1 near line 1267 @@
+typedef struct { u8 prefix[0x328]; u32 peer; } SlotPeerOwner;
+PS1_LAYOUT(SlotPeerOwner, 0x32c);
@@ change 2 near line 1270 @@
-    s16 index;
-    u8 kind;
-    index = slot_index;
-    kind = slot_kind;
@@ change 3 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        *PS1_P(u32, PS1_A(D_8012BAAC) + (s16)slot_index * sizeof(u32)) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, (s16)slot_index);
+        ((SlotPeerOwner *)slot)->peer = PS1_A(owner);
@@ change 4 near line 1283 @@
-        slot->f03 = kind;
+        slot->f03 = slot_kind;
@@ change 5 near line 1285 @@
-        slot->f0D = index - 3;
+        slot->f0D = (u32)slot_index - 3;
@@ change 6 near line 1288 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot);
+        ((SlotPeerOwner *)owner)->peer = PS1_A(slot);
@@ change 7 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        *PS1_P(u32, PS1_A(D_8012BAAC) + (s16)slot_index * sizeof(u32)) = PS1_A(slot);
+        D_8012BAA0 |= 1u << ((u32)slot_index & 31);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
@@ change 8 near line 1288 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot);
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
@@ change 9 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        s32 index = (s16)slot_index;
+        *PS1_P(u32, PS1_A(D_8012BAAC) + index * sizeof(u32)) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, index);
+        ((SlotPeerOwner *)slot)->peer = PS1_A(owner);
@@ change 10 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        s16 index = slot_index;
+        *PS1_P(u32, PS1_A(D_8012BAAC) + index * sizeof(u32)) = PS1_A(slot);
+        D_8012BAA0 |= 1u << ((u32)index & 31);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
@@ change 11 near line 1285 @@
-        slot->f0D = index - 3;
+        slot->f0D = (u32)index - 3;
@@ change 12 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        s32 relative = (u32)slot_index - 3u;
+        *PS1_P(u32, PS1_A(D_8012BAAC) + (s16)slot_index * sizeof(u32)) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, (s16)slot_index);
+        ((SlotPeerOwner *)slot)->peer = PS1_A(owner);
@@ change 13 near line 1285 @@
-        slot->f0D = index - 3;
+        slot->f0D = relative;
@@ change 14 near line 1270 @@
-    s16 index;
-    u8 kind;
-    index = slot_index;
-    kind = slot_kind;
+    u32 address = PS1_A(D_8012BAAC) + (s16)slot_index * sizeof(u32);
@@ change 15 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        *PS1_P(u32, address) = PS1_A(slot);
+        D_8012BAA0 |= 1u << ((u32)slot_index & 31);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
@@ change 16 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        *PS1_P(u32, PS1_A(D_8012BAAC) + (s16)slot_index * sizeof(u32)) = PS1_A(slot);
+        D_8012BAA0 |= 1u << ((u32)slot_index & 31);
+        ((SlotPeerOwner *)slot)->peer = PS1_A(owner);
@@ change 17 near line 1270 @@
-    s16 index;
-    u8 kind;
-    index = slot_index;
-    kind = slot_kind;
+    s16 table_index = (s16)slot_index;
+    u8 record_index = slot_index;
@@ change 18 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        *PS1_P(u32, table_index * sizeof(u32) + PS1_A(D_8012BAAC)) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, table_index);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
@@ change 19 near line 1285 @@
-        slot->f0D = index - 3;
+        slot->f0D = record_index - 3;
@@ change 20 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        u8 record_index = slot_index;
+        *PS1_P(u32, (s16)slot_index * sizeof(u32) + PS1_A(D_8012BAAC)) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, (s16)slot_index);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
@@ change 21 near line 1270 @@
-    s16 index;
-    u8 kind;
-    index = slot_index;
-    kind = slot_kind;
+    u8 record_index = slot_index;
@@ change 22 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        *PS1_P(u32, (s16)slot_index * sizeof(u32) + PS1_A(D_8012BAAC)) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, (s16)slot_index);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
@@ change 23 near line 1281 @@
+        slot->f03 = slot_kind;
@@ change 24 near line 1283 @@
-        slot->f03 = kind;
@@ change 25 near line 1285 @@
-        slot->f0D = index - 3;
+        slot->f0D = (u32)slot_index - 3;
+        slot->f03 = slot_kind;
@@ change 26 near line 1283 @@
-        slot->f03 = kind;
+        slot->f03 = (u8)slot_kind;
@@ change 27 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        *PS1_P(u32, (s16)slot_index * sizeof(u32) + PS1_A(D_8012BAAC)) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, (s16)slot_index);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
+        slot->f03 = slot_kind;
@@ change 28 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        *PS1_P(u32, ((u32)(s16)slot_index << 2) + PS1_A(D_8012BAAC)) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, (s16)slot_index);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
@@ change 29 near line 1270 @@
-    s16 index;
-    u8 kind;
-    index = slot_index;
-    kind = slot_kind;
+    u16 mask = PS1_SLLV(1u, (s16)slot_index);
@@ change 30 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        *PS1_P(u32, (s16)slot_index * sizeof(u32) + PS1_A(D_8012BAAC)) = PS1_A(slot);
+        D_8012BAA0 |= mask;
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
@@ change 31 near line 1270 @@
-    s16 index;
-    u8 kind;
-    index = slot_index;
-    kind = slot_kind;
+    s16 table_index = (s16)slot_index;
@@ change 32 near line 1270 @@
-    s16 index;
-    u8 kind;
-    index = slot_index;
-    kind = slot_kind;
+    s8 record_index = slot_index;
@@ change 33 near line 1270 @@
-    s16 index;
-    u8 kind;
-    index = slot_index;
-    kind = slot_kind;
+    s32 table_index = (s16)slot_index;
@@ change 34 near line 1270 @@
-    s16 index;
-    u8 kind;
-    index = slot_index;
-    kind = slot_kind;
+    u8 record_index = (u32)slot_index - 3;
@@ change 35 near line 1285 @@
-        slot->f0D = index - 3;
+        slot->f0D = record_index;
@@ change 36 near line 1277 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner);
+        u32 entry = PS1_A(D_8012BAAC) + (s16)slot_index * sizeof(u32);
+        *PS1_P(u32, entry) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, (s16)slot_index);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
```

## P020 St03_step_idle

`src/ovl/st03/text_8010CD68.c`, 28 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| clear-before-enable | Normal | 4 / 320 / 32 | 1, 2 |
| exit-on-active | Normal | 2 / 300 / 32 | 3 |

```diff
@@ change 1 near line 474 @@
-        rec->state++;
@@ change 2 near line 476 @@
+        rec->state = 1;
@@ change 3 near line 473 @@
-    if (rec->state == 0) {
-        rec->state++;
+    if (rec->state) return;
+    {
+        rec->state = 1;
```

## P002 Stg_slot_hit_reaction

`src/ovl/st00/text_801053B8.c`, 576 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| address-held | Normal | 0 / 0 / 576 | 1, 2, 3, 4, 5, 6, 7, 8 |
| at-use | Normal | 0 / 0 / 576 | 9, 2, 3, 10, 11, 12, 13, 7, 8, 14 |
| at-use-position-at-sound | Normal | 0 / 0 / 576 | 9, 2, 3, 10, 11, 15, 13, 7, 8, 14 |
| constant-origin | Full | 39 / 1859 / 528 | 1, 16, 2, 3, 4, 5, 17, 7, 8 |
| full-record | Normal | 33 / 996 / 600 | 9, 18, 2, 3, 10, 19, 20, 21, 7, 8, 14, 22, 23 |
| group-and-vector | Normal | 0 / 0 / 576 | 9, 2, 3, 10, 11, 24, 13, 7, 8, 14 |
| impact-pad-flags | Normal | 0 / 0 / 576 | 25, 1, 2, 3, 10, 11, 26, 6, 7, 8, 14, 27 |
| impact-view | Full | 22 / 597 / 564 | 1, 28, 2, 3, 4, 5, 17, 7, 8 |
| in-place-both | Normal | 0 / 0 / 576 | 9, 2, 3, 10, 29, 15, 13, 7, 8, 14, 30, 31 |
| in-place-vectors | Normal | 8 / 620 / 576 | 9, 18, 2, 3, 10, 11, 32, 21, 7, 8, 14 |
| in-place-word-bearing | Normal | 26 / 1700 / 560 | 9, 18, 2, 33, 3, 10, 11, 32, 21, 7, 8, 14 |
| late-shared-bearing | Full | 32 / 1945 / 568 | 1, 28, 2, 3, 4, 34, 7, 8 |
| nested-origin | Full | 38 / 2160 / 540 | 1, 35, 2, 3, 4, 5, 36, 7, 8 |
| one-source-field | Normal | 0 / 0 / 576 | 9, 2, 3, 10, 11, 24, 13, 7, 8, 14 |
| origin-field-init | Full | 39 / 3010 / 540 | 1, 37, 2, 38, 3, 4, 5, 17, 7, 8 |
| origin-in-else | Full | 43 / 1300 / 564 | 1, 35, 2, 3, 4, 5, 39, 7, 8 |
| position-at-sound | Normal | 25 / 421 / 588 | 9, 18, 2, 3, 10, 11, 20, 21, 7, 8, 14 |
| same-owner-impact | Normal | 0 / 0 / 576 | 25, 40, 2, 3, 10, 11, 41, 6, 7, 8, 14, 27 |
| select-source | Full | 26 / 1720 / 560 | 1, 28, 2, 3, 4, 42, 7, 8 |
| sound-from-view | Normal | 33 / 996 / 600 | 9, 18, 2, 3, 10, 19, 20, 21, 7, 8, 14, 22, 23 |
| table-address-held | Normal | 0 / 0 / 576 | 25, 1, 2, 3, 10, 11, 5, 6, 7, 8, 14, 27 |

```diff
@@ change 1 near line 563 @@
+typedef struct { u8 prefix[0x364]; StgPos impact; } ReactionTarget;
+PS1_LAYOUT(ReactionTarget, 0x36C);
@@ change 2 near line 567 @@
-    u32 *hit_word = (u32 *)((u8 *)rec + 0x35C);
-    s32 damage = *hit_word & 0xFFFFFF;
+    s32 damage = PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0xFFFFFF;
@@ change 3 near line 573 @@
-        if (*hit_word & 0x38000000) {
+        if (PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x38000000) {
@@ change 4 near line 581 @@
-                if ((*hit_word & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
+                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
@@ change 5 near line 585 @@
-                    if (rec->f36A & 1) {
-                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364));
+                    if (PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
+                        bearing = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(((ReactionTarget *)rec)->impact));
@@ change 6 near line 593 @@
-                        bearing = Bearing_between_svec(to_origin, (SVECTOR *)((u8 *)rec + 0x364));
+                        bearing = Bearing_between_svec(to_origin, PS1_STGPOS_VECTOR_ARG(((ReactionTarget *)rec)->impact));
@@ change 7 near line 597 @@
-                    *(u16 *)((u8 *)rec + 0xA) = 0;
+                    PS1_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
@@ change 8 near line 603 @@
-                if ((*hit_word & 0x20000000) == 0) {
+                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0) {
@@ change 9 near line 563 @@
+typedef struct { u8 header[0x14]; SVECTOR position; u8 body[0x348]; SVECTOR impact; } ReactionActor;
+PS1_LAYOUT(ReactionActor, 0x36C);
@@ change 10 near line 577 @@
-                damage = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9];
+                damage = PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * sizeof(u32)))[9];
@@ change 11 near line 581 @@
-                if ((*hit_word & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
+                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * sizeof(u32)))[9]) {
@@ change 12 near line 585 @@
-                    if (rec->f36A & 1) {
-                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364));
+                    if (PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
+                        bearing = Bearing_between_svec(&((ReactionActor *)rec)->position, &((ReactionActor *)rec)->impact);
@@ change 13 near line 593 @@
-                        bearing = Bearing_between_svec(to_origin, (SVECTOR *)((u8 *)rec + 0x364));
+                        bearing = Bearing_between_svec(to_origin, &((ReactionActor *)rec)->impact);
@@ change 14 near line 605 @@
-                    if ((s16)rec->f352 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
+                    if ((s16)rec->f352 >= PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * sizeof(u32)))[9]) {
@@ change 15 near line 584 @@
-                    func_8001A050(0xA2, &rec->pos);
-                    if (rec->f36A & 1) {
-                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364));
+                    func_8001A050(0xA2, &((ReactionActor *)rec)->position);
+                    if (PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
+                        bearing = Bearing_between_svec(&((ReactionActor *)rec)->position, &((ReactionActor *)rec)->impact);
@@ change 16 near line 564 @@
-    SVECTOR origin = {0, 0, 0, 0};
-    SVECTOR *to_origin = &origin;
+    static SVECTOR origin = {0, 0, 0, 0};
@@ change 17 near line 593 @@
-                        bearing = Bearing_between_svec(to_origin, (SVECTOR *)((u8 *)rec + 0x364));
+                        bearing = Bearing_between_svec(&origin, PS1_STGPOS_VECTOR_ARG(((ReactionTarget *)rec)->impact));
@@ change 18 near line 564 @@
+    ReactionActor *actor = (ReactionActor *)rec;
@@ change 19 near line 581 @@
-                if ((*hit_word & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
-                    func_8001A050(0xA0, &rec->pos);
+                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * sizeof(u32)))[9]) {
+                    func_8001A050(0xA0, &actor->position);
@@ change 20 near line 584 @@
-                    func_8001A050(0xA2, &rec->pos);
-                    if (rec->f36A & 1) {
-                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364));
+                    func_8001A050(0xA2, &actor->position);
+                    if (PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
+                        bearing = Bearing_between_svec(&actor->position, &actor->impact);
@@ change 21 near line 593 @@
-                        bearing = Bearing_between_svec(to_origin, (SVECTOR *)((u8 *)rec + 0x364));
+                        bearing = Bearing_between_svec(to_origin, &actor->impact);
@@ change 22 near line 609 @@
-                func_8001A050(sound, &rec->pos);
+                func_8001A050(sound, &actor->position);
@@ change 23 near line 613 @@
-            func_8001A050(0xA3, &rec->pos);
+            func_8001A050(0xA3, &actor->position);
@@ change 24 near line 585 @@
-                    if (rec->f36A & 1) {
-                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364));
+                    if (PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
+                        bearing = Bearing_between_svec(PS1_P(SVECTOR, PS1_A(&rec->pos)), &((ReactionActor *)rec)->impact);
@@ change 25 near line 441 @@
-        step = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA];
+        step = PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * sizeof(u32)))[0xA];
@@ change 26 near line 585 @@
-                    if (rec->f36A & 1) {
-                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364));
+                    if (((ReactionTarget *)rec)->impact.w & 1) {
+                        bearing = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(((ReactionTarget *)rec)->impact));
@@ change 27 near line 763 @@
-    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8];
+    hit_points = PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * sizeof(u32)))[8];
@@ change 28 near line 565 @@
-    SVECTOR *to_origin = &origin;
@@ change 29 near line 581 @@
-                if ((*hit_word & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
-                    func_8001A050(0xA0, &rec->pos);
+                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * sizeof(u32)))[9]) {
+                    func_8001A050(0xA0, &((ReactionActor *)rec)->position);
@@ change 30 near line 609 @@
-                func_8001A050(sound, &rec->pos);
+                func_8001A050(sound, &((ReactionActor *)rec)->position);
@@ change 31 near line 613 @@
-            func_8001A050(0xA3, &rec->pos);
+            func_8001A050(0xA3, &((ReactionActor *)rec)->position);
@@ change 32 near line 585 @@
-                    if (rec->f36A & 1) {
-                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364));
+                    if (PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
+                        bearing = Bearing_between_svec(&actor->position, &actor->impact);
@@ change 33 near line 570 @@
-    s16 bearing;
+    s32 bearing;
@@ change 34 near line 585 @@
-                    if (rec->f36A & 1) {
-                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364));
-                        if ((((rec->f56 - bearing) + 0x400) & 0xFFF) < 0x800) {
-                            rec->f56 = bearing;
-                        } else {
-                            rec->f56 = (bearing + 0x800) & 0xFFF;
-                        }
-                    } else {
-                        bearing = Bearing_between_svec(to_origin, (SVECTOR *)((u8 *)rec + 0x364));
+                    {
+                        s32 directed = PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1;
+                        SVECTOR *src = &origin;
+                        if (directed) src = PS1_STGPOS_VECTOR_ARG(rec->pos);
+                        bearing = Bearing_between_svec(src, PS1_STGPOS_VECTOR_ARG(((ReactionTarget *)rec)->impact));
+                        if (directed && ((((rec->f56 - bearing) + 0x400) & 0xFFF) >= 0x800))
+                            bearing = (bearing + 0x800) & 0xFFF;
@@ change 35 near line 564 @@
-    SVECTOR origin = {0, 0, 0, 0};
-    SVECTOR *to_origin = &origin;
@@ change 36 near line 593 @@
-                        bearing = Bearing_between_svec(to_origin, (SVECTOR *)((u8 *)rec + 0x364));
+                        SVECTOR origin;
+                        origin.vx = origin.vy = origin.vz = origin.pad = 0;
+                        bearing = Bearing_between_svec(&origin, PS1_STGPOS_VECTOR_ARG(((ReactionTarget *)rec)->impact));
@@ change 37 near line 564 @@
-    SVECTOR origin = {0, 0, 0, 0};
-    SVECTOR *to_origin = &origin;
+    SVECTOR origin;
@@ change 38 near line 572 @@
+    origin.vx = origin.vy = origin.vz = origin.pad = 0;
@@ change 39 near line 593 @@
-                        bearing = Bearing_between_svec(to_origin, (SVECTOR *)((u8 *)rec + 0x364));
+                        SVECTOR origin = {0, 0, 0, 0};
+                        bearing = Bearing_between_svec(&origin, PS1_STGPOS_VECTOR_ARG(((ReactionTarget *)rec)->impact));
@@ change 40 near line 563 @@
+typedef struct { u8 prefix[0x14]; StgPos position; u8 reserved[0x348]; StgPos impact; } ReactionTarget;
+PS1_LAYOUT(ReactionTarget, 0x36C);
@@ change 41 near line 585 @@
-                    if (rec->f36A & 1) {
-                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364));
+                    if (PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
+                        bearing = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(((ReactionTarget *)rec)->position), PS1_STGPOS_VECTOR_ARG(((ReactionTarget *)rec)->impact));
@@ change 42 near line 585 @@
-                    if (rec->f36A & 1) {
-                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364));
-                        if ((((rec->f56 - bearing) + 0x400) & 0xFFF) < 0x800) {
-                            rec->f56 = bearing;
-                        } else {
-                            rec->f56 = (bearing + 0x800) & 0xFFF;
-                        }
-                    } else {
-                        bearing = Bearing_between_svec(to_origin, (SVECTOR *)((u8 *)rec + 0x364));
+                    {
+                        s32 directed = PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1;
+                        SVECTOR *src = directed ? PS1_STGPOS_VECTOR_ARG(rec->pos) : &origin;
+                        bearing = Bearing_between_svec(src, PS1_STGPOS_VECTOR_ARG(((ReactionTarget *)rec)->impact));
+                        if (directed && ((((rec->f56 - bearing) + 0x400) & 0xFFF) >= 0x800))
+                            bearing = (bearing + 0x800) & 0xFFF;
```

## P018 Stg_init_sequence_actor_cd

`src/ovl/st02/text.c`, 132 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| after-register-layout | Normal | 4 / 115 / 128 | 1, 2 |
| flags-between-scales | Normal | 10 / 155 / 128 | 3, 4, 5 |
| register-and-palette | Normal | 4 / 115 / 128 | 3 |
| state-before-descriptors | Normal | 20 / 700 / 124 | 3, 6, 7 |

```diff
@@ change 1 near line 2078 @@
-    StgScale *scale = (StgScale *)((u8 *)h + 0x158);
-    St02Bytes140 *bytes = (St02Bytes140 *)((u8 *)h + 0x140);
+    StgScale *scale;
+    St02Bytes140 *bytes;
@@ change 2 near line 2086 @@
-#ifdef VERSION_PC
-    PC_HOOK(stage_entry_register, h);
-#else
-    PS1_FN(RegisterFn3, PS1_FN_ADDR(func_8002F9C4))((u8 *)h, NULL, 0);
-#endif
+    func_8002F9C4((u8 *)h, NULL);
+    scale = (StgScale *)((u8 *)h + 0x158);
+    bytes = (St02Bytes140 *)((u8 *)h + 0x140);
@@ change 3 near line 2086 @@
-#ifdef VERSION_PC
-    PC_HOOK(stage_entry_register, h);
-#else
-    PS1_FN(RegisterFn3, PS1_FN_ADDR(func_8002F9C4))((u8 *)h, NULL, 0);
-#endif
+    func_8002F9C4((u8 *)h, NULL);
@@ change 4 near line 2092 @@
+    bytes->f147 = -1;
@@ change 5 near line 2093 @@
-    bytes->f147 = -1;
@@ change 6 near line 2095 @@
+    h->f08++;
@@ change 7 near line 2097 @@
-    h->f08 += 1;
```

## P036 Stg_spawn_player_orbit_shot

`src/ovl/st05/text_8011A194.c`, 368 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| indexed-vertex | Full | 24 / 1240 / 340 | 1, 2, 3, 4, 5 |
| loaded-vertex | Full | 43 / 2410 / 380 | 1, 6, 3, 4, 7 |
| normal-baseline | Normal | 0 / 0 / 368 | Same C expressions |
| ordinary-indexed-vertex | Normal | 25 / 1245 / 340 | 1, 2, 3, 4, 5 |
| ordinary-loaded-vertex | Normal | 39 / 2390 / 380 | 1, 6, 3, 4, 7 |
| ordinary-scale-vertex-on-store | Normal | 25 / 1245 / 340 | 1, 3, 4, 8 |
| ordinary-signed-components | Normal | 28 / 1370 / 340 | 1, 9, 3, 4, 10 |
| ordinary-value-vector | Normal | 39 / 2390 / 380 | 1, 6, 3, 4, 11 |
| ordinary-view-motion-axes | Normal | 25 / 1245 / 340 | 1, 3, 4, 12 |
| scale-vertex-on-store | Full | 24 / 1240 / 340 | 1, 3, 4, 8 |
| signed-components | Full | 25 / 1355 / 340 | 1, 9, 3, 4, 10 |
| value-vector | Full | 43 / 2410 / 380 | 1, 6, 3, 4, 11 |
| view-motion-axes | Full | 24 / 1240 / 340 | 1, 3, 4, 12 |

```diff
@@ change 1 near line 2096 @@
+typedef struct { u8 prefix[0xC4]; StgPos target; } OrbitTarget;
+PS1_LAYOUT(OrbitTarget, 0xCC);
@@ change 2 near line 2099 @@
+    SVECTOR *origin;
@@ change 3 near line 2110 @@
-        heading = *(u16 *)((u8 *)rec + 0x442);
+        heading = ((LandingActor *)rec)->cycle.f02;
@@ change 4 near line 2114 @@
-        target = (StgPos *)((u8 *)rec + 0xC4);
+        target = &((OrbitTarget *)rec)->target;
@@ change 5 near line 2118 @@
-        child->f1C = rec->f180[0].vx;
-        child->f20 = rec->f180[0].vy - 0x104;
-        child->f24 = rec->f180[0].vz;
-        child->f1C = (u32)child->f1C << 0x10;
-        child->f20 = (u32)child->f20 << 0x10;
-        child->f24 = (u32)child->f24 << 0x10;
+        origin = &rec->f180[0];
+        child->f1C = (u32)origin->vx << 16;
+        child->f20 = (u32)(origin->vy - 0x104) << 16;
+        child->f24 = (u32)origin->vz << 16;
@@ change 6 near line 2099 @@
+    SVECTOR local;
@@ change 7 near line 2118 @@
-        child->f1C = rec->f180[0].vx;
-        child->f20 = rec->f180[0].vy - 0x104;
-        child->f24 = rec->f180[0].vz;
-        child->f1C = (u32)child->f1C << 0x10;
-        child->f20 = (u32)child->f20 << 0x10;
-        child->f24 = (u32)child->f24 << 0x10;
+        local = rec->f180[0];
+        child->f1C = (u32)local.vx << 16;
+        child->f20 = (u32)(local.vy - 0x104) << 16;
+        child->f24 = (u32)local.vz << 16;
@@ change 8 near line 2118 @@
-        child->f1C = rec->f180[0].vx;
-        child->f20 = rec->f180[0].vy - 0x104;
-        child->f24 = rec->f180[0].vz;
-        child->f1C = (u32)child->f1C << 0x10;
-        child->f20 = (u32)child->f20 << 0x10;
-        child->f24 = (u32)child->f24 << 0x10;
+        child->f1C = (u32)rec->f180[0].vx << 16;
+        child->f20 = (u32)(rec->f180[0].vy - 0x104) << 16;
+        child->f24 = (u32)rec->f180[0].vz << 16;
@@ change 9 near line 2099 @@
+    s32 x, y, z;
@@ change 10 near line 2118 @@
-        child->f1C = rec->f180[0].vx;
-        child->f20 = rec->f180[0].vy - 0x104;
-        child->f24 = rec->f180[0].vz;
-        child->f1C = (u32)child->f1C << 0x10;
-        child->f20 = (u32)child->f20 << 0x10;
-        child->f24 = (u32)child->f24 << 0x10;
+        x = rec->f180[0].vx;
+        y = rec->f180[0].vy - 0x104;
+        z = rec->f180[0].vz;
+        child->f1C = (u32)x << 16;
+        child->f20 = (u32)y << 16;
+        child->f24 = (u32)z << 16;
@@ change 11 near line 2118 @@
-        child->f1C = rec->f180[0].vx;
-        child->f20 = rec->f180[0].vy - 0x104;
-        child->f24 = rec->f180[0].vz;
-        child->f1C = (u32)child->f1C << 0x10;
-        child->f20 = (u32)child->f20 << 0x10;
-        child->f24 = (u32)child->f24 << 0x10;
+        local = rec->f180[0];
+        child->f1C = ((u32)local.vx * 65536u);
+        child->f20 = ((u32)(local.vy - 0x104) * 65536u);
+        child->f24 = ((u32)local.vz * 65536u);
@@ change 12 near line 2118 @@
-        child->f1C = rec->f180[0].vx;
-        child->f20 = rec->f180[0].vy - 0x104;
-        child->f24 = rec->f180[0].vz;
-        child->f1C = (u32)child->f1C << 0x10;
-        child->f20 = (u32)child->f20 << 0x10;
-        child->f24 = (u32)child->f24 << 0x10;
+        ((StgMotionArr *)child)->fix.values[0] = (u32)rec->f180[0].vx << 16;
+        ((StgMotionArr *)child)->fix.values[1] = (u32)(rec->f180[0].vy - 0x104) << 16;
+        ((StgMotionArr *)child)->fix.values[2] = (u32)rec->f180[0].vz << 16;
```

## P010 Stg_scaling_object_init

`src/ovl/st00/text_80111718.c`, 224 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| component-addresses | Full | 12 / 154 / 224 | 1, 2 |
| ordinary-component-addresses | Normal | 10 / 144 / 224 | 1, 2 |
| ordinary-owner-index-at-use | Normal | 10 / 144 / 224 | 1, 3 |
| ordinary-point-addr | Normal | 20 / 1560 / 180 | 1, 4, 5 |
| ordinary-point-copy | Normal | 31 / 2542 / 220 | 1, 6, 7 |
| ordinary-scale-then-position | Normal | 24 / 1785 / 176 | 1, 4, 8, 9 |
| owner-index-at-use | Full | 12 / 154 / 224 | 1, 3 |
| point-addr | Full | 20 / 1565 / 180 | 1, 4, 5 |
| point-copy | Full | 31 / 2542 / 220 | 1, 6, 7 |
| scale-then-position | Full | 24 / 1785 / 176 | 1, 4, 8, 9 |

```diff
@@ change 1 near line 1059 @@
+typedef struct { s16 x, y, z; } ScalePoint;
+PS1_LAYOUT(ScalePoint, 6);
@@ change 2 near line 1062 @@
-    obj->f38.x = D_8011C940[obj->f03 * 3];
-    obj->f38.y = D_8011C942[obj->f03 * 3];
-    obj->f38.z = D_8011C944[obj->f03 * 3];
+    obj->f38.x = *PS1_P(s16, PS1_A(D_8011C940) + obj->f03 * 6 + 0);
+    obj->f38.y = *PS1_P(s16, PS1_A(D_8011C940) + obj->f03 * 6 + 2);
+    obj->f38.z = *PS1_P(s16, PS1_A(D_8011C940) + obj->f03 * 6 + 4);
@@ change 3 near line 1062 @@
-    obj->f38.x = D_8011C940[obj->f03 * 3];
-    obj->f38.y = D_8011C942[obj->f03 * 3];
-    obj->f38.z = D_8011C944[obj->f03 * 3];
+    obj->f38.x = PS1_P(ScalePoint, PS1_A(D_8011C940) + obj->f03 * sizeof(ScalePoint))->x;
+    obj->f38.y = PS1_P(ScalePoint, PS1_A(D_8011C940) + obj->f03 * sizeof(ScalePoint))->y;
+    obj->f38.z = PS1_P(ScalePoint, PS1_A(D_8011C940) + obj->f03 * sizeof(ScalePoint))->z;
@@ change 4 near line 1060 @@
+    ScalePoint *point;
@@ change 5 near line 1062 @@
-    obj->f38.x = D_8011C940[obj->f03 * 3];
-    obj->f38.y = D_8011C942[obj->f03 * 3];
-    obj->f38.z = D_8011C944[obj->f03 * 3];
+    point = PS1_P(ScalePoint, PS1_A(D_8011C940) + obj->f03 * sizeof(ScalePoint));
+    obj->f38.x = point->x;
+    obj->f38.y = point->y;
+    obj->f38.z = point->z;
@@ change 6 near line 1060 @@
+    ScalePoint point;
@@ change 7 near line 1062 @@
-    obj->f38.x = D_8011C940[obj->f03 * 3];
-    obj->f38.y = D_8011C942[obj->f03 * 3];
-    obj->f38.z = D_8011C944[obj->f03 * 3];
+    point = *PS1_P(ScalePoint, PS1_A(D_8011C940) + obj->f03 * sizeof(ScalePoint));
+    obj->f38.x = point.x;
+    obj->f38.y = point.y;
+    obj->f38.z = point.z;
@@ change 8 near line 1062 @@
-    obj->f38.x = D_8011C940[obj->f03 * 3];
-    obj->f38.y = D_8011C942[obj->f03 * 3];
-    obj->f38.z = D_8011C944[obj->f03 * 3];
@@ change 9 near line 1066 @@
+    point = PS1_P(ScalePoint, PS1_A(D_8011C940) + obj->f03 * sizeof(ScalePoint));
+    obj->f38.x = point->x;
+    obj->f38.y = point->y;
+    obj->f38.z = point->z;
```

## P049 Stg_route_check_entry

`src/ovl/st06/text_80117290.c`, 456 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| adjust-both-source-cells | Full | 31 / 850 / 460 | 1, 2 |
| branch-local-step | Full | 35 / 1870 / 464 | 3 |
| byte-shared-on-first-coordinate | Full | 6 / 80 / 456 | 4, 5 |
| corner-cell-return | Normal | 14 / 260 / 448 | 6, 7, 8, 9 |
| corner-conditional-turn | Normal | 12 / 540 / 444 | 6, 7, 8, 10 |
| corner-corner-bool | Normal | 3 / 15 / 456 | 6, 11, 7, 8 |
| corner-corner-byte | Normal | 3 / 15 / 456 | 6, 12, 7, 8 |
| corner-defer-result | Normal | 14 / 260 / 448 | 6, 13, 7, 8, 14 |
| corner-direction-case | Normal | 16 / 820 / 464 | 6, 15, 8 |
| corner-early-far-cell | Normal | 14 / 260 / 448 | 6, 16, 8 |
| corner-edge-axis-first | Normal | 12 / 835 / 448 | 6, 7, 17, 18, 19 |
| corner-edge-delta | Normal | 37 / 2040 / 444 | 6, 7, 20, 18, 19 |
| corner-exit-table-miss | Normal | 14 / 260 / 448 | 6, 21, 8 |
| corner-heading-at-entrance | Normal | 30 / 945 / 456 | 6, 7, 22, 23, 24 |
| corner-match-result | Normal | 14 / 650 / 456 | 6, 25, 8, 26 |
| corner-no-step | Normal | 11 / 200 / 460 | 6, 7, 27 |
| corner-parity-once | Normal | 12 / 835 / 448 | 6, 7, 28, 18, 19 |
| corner-recycle-direction | Normal | 31 / 765 / 456 | 6, 7, 29, 24 |
| corner-return-at-entry | Normal | 14 / 260 / 448 | 6, 7, 8, 30 |
| corner-return-last-flag | Normal | 16 / 660 / 456 | 6, 31, 8, 9 |
| corner-subtract-one | Normal | 5 / 215 / 456 | 6, 7, 32 |
| corner-unsigned-corner | Normal | 3 / 15 / 456 | 6, 33, 7, 8 |
| direction-parity | Full | 36 / 2430 / 452 | 6, 34, 35, 36, 37 |
| early-edge | Full | 26 / 815 / 460 | 6, 34, 35, 38, 39 |
| edge-base-then-parity | Full | 17 / 1150 / 468 | 40 |
| edge-before-branch | Normal | 22 / 585 / 460 | 41, 42, 43 |
| edge-before-direction | Normal | 22 / 585 / 460 | 41, 44, 43 |
| edge-displacement-parameter | Full | 18 / 760 / 460 | 45, 46, 47 |
| edge-on-odd | Normal | 18 / 375 / 460 | 41, 48, 43 |
| form-cell-before-sign | Full | 4 / 20 / 456 | 8 |
| grid-base-then-parity | Full | 18 / 375 / 460 | 49 |
| local-after-store | Normal | 5 / 75 / 456 | 50, 51, 52 |
| local-before-blend | Normal | 18 / 540 / 456 | 50, 53, 54, 52 |
| local-before-store | Normal | 5 / 75 / 456 | 50, 55, 54, 52 |
| low-edge-from-grid | Full | 17 / 280 / 456 | 56 |
| low-edge-from-record | Full | 18 / 760 / 460 | 57 |
| ordinary-adjust-both-source-cells | Normal | 31 / 850 / 460 | 1, 2 |
| ordinary-branch-local-step | Normal | 35 / 1870 / 464 | 3 |
| ordinary-byte-shared-on-first-coordinate | Normal | 5 / 75 / 456 | 4, 5 |
| ordinary-direction-parity | Normal | 36 / 2430 / 452 | 6, 34, 35, 36, 37 |
| ordinary-early-edge | Normal | 26 / 815 / 460 | 6, 34, 35, 38, 39 |
| ordinary-edge-base-then-parity | Normal | 17 / 1150 / 468 | 40 |
| ordinary-edge-displacement-parameter | Normal | 18 / 760 / 460 | 45, 46, 47 |
| ordinary-form-cell-before-sign | Normal | 3 / 15 / 456 | 8 |
| ordinary-grid-base-then-parity | Normal | 18 / 375 / 460 | 49 |
| ordinary-low-edge-from-grid | Normal | 16 / 275 / 456 | 56 |
| ordinary-low-edge-from-record | Normal | 18 / 760 / 460 | 57 |
| ordinary-pass-edge-to-helper | Normal | 17 / 1150 / 468 | 58, 59 |
| ordinary-raw-direction-after-edge | Normal | 32 / 960 / 456 | 46, 60, 24 |
| ordinary-selected-edge | Normal | 60 / 3590 / 436 | 6, 34, 35, 61, 62, 63 |
| ordinary-shift-pair | Normal | 26 / 1355 / 440 | 6, 34, 35, 64, 65 |
| ordinary-signed-displacement | Normal | 44 / 3010 / 460 | 6, 34, 35, 66 |
| ordinary-split-heading-and-grid | Normal | 16 / 275 / 456 | 67 |
| ordinary-step-in-half-cells | Normal | 18 / 760 / 460 | 68 |
| ordinary-store-cell-adjustment | Normal | 5 / 75 / 456 | 46, 69 |
| ordinary-sum-in-halfword | Normal | 7 / 95 / 456 | 70, 46 |
| ordinary-translated-byte-pointer | Normal | 13 / 510 / 456 | 4, 71 |
| ordinary-translated-bytes | Normal | 5 / 75 / 456 | 46 |
| ordinary-translated-per-member | Normal | 5 / 75 / 456 | 72 |
| ordinary-waypoint | Normal | 13 / 515 / 456 | 6, 34, 35 |
| ordinary-waypoint-fields-inline | Normal | 5 / 75 / 456 | 6, 7 |
| ordinary-waypoint-index-first | Normal | 13 / 510 / 456 | 6, 73, 74 |
| parity-complement | Normal | 4 / 215 / 456 | 6, 7, 75 |
| parity-inverted | Normal | 30 / 1380 / 460 | 6, 7, 76 |
| parity-xor | Normal | 10 / 535 / 452 | 6, 7, 77 |
| pass-edge-to-helper | Full | 17 / 1150 / 468 | 58, 59 |
| phase-before-centres | Normal | 3 / 15 / 456 | 6, 7, 78, 79, 80, 81 |
| phase-cell | Normal | 3 / 15 / 456 | 6, 7, 8 |
| phase-coordinate-block | Normal | 3 / 15 / 456 | 6, 82, 83, 8 |
| phase-half-grid | Normal | 35 / 1255 / 452 | 6, 84, 7, 8 |
| phase-heading-sample | Normal | 3 / 15 / 456 | 6, 7, 85, 80, 81 |
| phase-local-axis | Normal | 10 / 205 / 452 | 6, 7, 86, 87, 88, 81 |
| phase-selector-after-z | Normal | 38 / 1600 / 472 | 6, 89, 90, 8 |
| phase-shared-axis | Normal | 3 / 15 / 456 | 6, 7, 91, 80, 81 |
| phase-signed-dir | Normal | 3 / 210 / 456 | 6, 7, 92, 80, 81 |
| phase-signed-step | Normal | 5 / 75 / 456 | 6, 70, 7, 8 |
| raw-direction-after-edge | Full | 33 / 965 / 456 | 46, 60, 24 |
| return-at-edge | Normal | 14 / 260 / 448 | 6, 7, 8, 30 |
| reuse-heading | Normal | 31 / 765 / 456 | 6, 7, 29, 24 |
| scoped-half-heading | Normal | 3 / 15 / 456 | 6, 93, 7, 94, 95 |
| scoped-sample-table-entry | Normal | 11 / 450 / 456 | 6, 96, 97, 8 |
| scoped-signed-heading | Normal | 3 / 210 / 456 | 6, 98, 7, 94, 95 |
| selected-edge | Full | 60 / 3590 / 436 | 6, 34, 35, 61, 62, 63 |
| shift-pair | Full | 26 / 1355 / 440 | 6, 34, 35, 64, 65 |
| signed-displacement | Full | 44 / 3010 / 460 | 6, 34, 35, 66 |
| split-heading-and-grid | Full | 17 / 280 / 456 | 67 |
| step-in-half-cells | Full | 18 / 760 / 460 | 68 |
| store-cell-adjustment | Full | 6 / 80 / 456 | 46, 69 |
| sum-in-halfword | Full | 8 / 100 / 456 | 70, 46 |
| translated-byte-pointer | Full | 14 / 515 / 456 | 4, 71 |
| translated-bytes | Full | 6 / 80 / 456 | 46 |
| translated-per-member | Full | 6 / 80 / 456 | 72 |
| waypoint | Full | 14 / 520 / 456 | 6, 34, 35 |
| waypoint-fields-inline | Full | 6 / 80 / 456 | 6, 7 |
| waypoint-index-first | Full | 14 / 515 / 456 | 6, 73, 74 |

```diff
@@ change 1 near line 2533 @@
-        sub->edge_x = cell_x - 0x40;
-        sub->edge_z = cell_z - 0x40;
+        cell_x -= 0x40;
+        sub->edge_x = cell_x;
+        cell_z -= 0x40;
+        sub->edge_z = cell_z;
@@ change 2 near line 2537 @@
-            sub->edge_z = sub->edge_z + (step - 1);
+            sub->edge_z = (cell_z - 1) + step;
@@ change 3 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            u8 step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1);
+            sub->edge_z = (sub->edge_z - 1) + step * 2;
@@ change 4 near line 2503 @@
+    u8 *waypoint;
@@ change 5 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == (waypoint = PS1_P(u8, sub->idx * 8 + sub->tbl))[0] && cell_z == waypoint[1]) {
+        turn_bit = (waypoint[2] & 0x10) >> 4;
@@ change 6 near line 2500 @@
+typedef struct { u8 x, z, flags, reserved[5]; } RouteWaypoint;
+PS1_LAYOUT(RouteWaypoint, 8);
@@ change 7 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 8 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 9 near line 2548 @@
-        at_corner = 1;
+        return 1;
@@ change 10 near line 2543 @@
-        if (turn_bit) {
-            sub->turn = (sub->dir + 3) & 3;
-        } else {
-            sub->turn = (sub->dir + 1) & 3;
-        }
+        sub->turn = (sub->dir + (turn_bit ? 3 : 1)) & 3;
@@ change 11 near line 2508 @@
-    s32 at_corner;
+    int at_corner;
@@ change 12 near line 2508 @@
-    s32 at_corner;
+    u8 at_corner;
@@ change 13 near line 2516 @@
-    at_corner = 0;
@@ change 14 near line 2549 @@
+    } else {
+        at_corner = 0;
@@ change 15 near line 2521 @@
-    if (direction == 0) {
-        cell_z += 1;
-    } else if (direction == 1) {
-        cell_x += 1;
-    }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    switch (direction) {
+    case 0: cell_z++; break;
+    case 1: cell_x++; break;
+    }
+    if (cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 16 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x != PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x) return 0;
+    if (!(cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z)) return 0;
+    {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 17 near line 2535 @@
+        step = ((sub->dir >> 1) & 1) + turn_bit;
@@ change 18 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((step + 1) & 1) * 2);
@@ change 19 near line 2539 @@
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += (((step) & 1) * 2) - 1;
@@ change 20 near line 2535 @@
+        step = (turn_bit ^ (sub->dir >> 1)) & 1;
@@ change 21 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (!(cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z)) return 0;
+    {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 22 near line 2530 @@
+        direction = sub->dir;
@@ change 23 near line 2535 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+        if (direction & 1) {
+            step = ((direction >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 24 near line 2539 @@
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += (((turn_bit + ((direction >> 1) & 1)) & 1) * 2) - 1;
@@ change 25 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    at_corner = cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z;
+    if (at_corner) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 26 near line 2548 @@
-        at_corner = 1;
@@ change 27 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2);
@@ change 28 near line 2535 @@
+        step = turn_bit + ((sub->dir >> 1) & 1);
@@ change 29 near line 2535 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+        direction = sub->dir;
+        if (direction & 1) {
+            step = ((direction >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 30 near line 2548 @@
-        at_corner = 1;
-    }
-    return at_corner;
+        return 1;
+    }
+    return 0;
@@ change 31 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    at_corner = cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z;
+    if (at_corner != 0) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 32 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((turn_bit - 1 + step) & 1) * 2);
@@ change 33 near line 2508 @@
-    s32 at_corner;
+    u32 at_corner;
@@ change 34 near line 2503 @@
+    RouteWaypoint *point;
@@ change 35 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    point = PS1_P(RouteWaypoint, sub->tbl + sub->idx * sizeof(RouteWaypoint));
+    if (cell_x == point->x && cell_z == point->z) {
+        turn_bit = (point->flags & 0x10) >> 4;
@@ change 36 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
+            step = ((turn_bit ^ (sub->dir >> 1) ^ 1) & 1) * 2;
@@ change 37 near line 2539 @@
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += (((turn_bit ^ (sub->dir >> 1)) & 1) * 2) - 1;
@@ change 38 near line 2536 @@
+            s32 edge_base = cell_z - 0x41;
@@ change 39 near line 2537 @@
-            sub->edge_z = sub->edge_z + (step - 1);
+            sub->edge_z = edge_base + step;
@@ change 40 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = sub->edge_z - 1;
+            sub->edge_z = step + ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
@@ change 41 near line 2509 @@
+    s32 edge_low;
@@ change 42 near line 2535 @@
+        edge_low = cell_z - 0x41;
@@ change 43 near line 2537 @@
-            sub->edge_z = sub->edge_z + (step - 1);
+            sub->edge_z = edge_low + step;
@@ change 44 near line 2533 @@
+        edge_low = cell_z - 0x41;
@@ change 45 near line 2500 @@
+static inline s32 edge_step(unsigned turn_bit, unsigned direction) { return (((turn_bit + ((direction >> 1) & 1) + 1) & 1) * 2) - 1; }
@@ change 46 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(u8, sub->idx * 8 + sub->tbl)[0] && cell_z == PS1_P(u8, sub->idx * 8 + sub->tbl)[1]) {
+        turn_bit = (PS1_P(u8, sub->idx * 8 + sub->tbl)[2] & 0x10) >> 4;
@@ change 47 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = edge_step(turn_bit, sub->dir);
+            sub->edge_z = sub->edge_z + step;
@@ change 48 near line 2536 @@
+            edge_low = cell_z - 0x41;
@@ change 49 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = cell_z - 65;
+            sub->edge_z = step + ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
@@ change 50 near line 2504 @@
+    u8 edge_dir;
@@ change 51 near line 2535 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
+        edge_dir = sub->dir;
+        if (edge_dir & 1) {
+            step = ((turn_bit + ((edge_dir >> 1) & 1) + 1) & 1) * 2;
@@ change 52 near line 2539 @@
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += (((turn_bit + ((edge_dir >> 1) & 1)) & 1) * 2) - 1;
@@ change 53 near line 2530 @@
+        edge_dir = sub->dir;
@@ change 54 near line 2535 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
+        if (edge_dir & 1) {
+            step = ((turn_bit + ((edge_dir >> 1) & 1) + 1) & 1) * 2;
@@ change 55 near line 2533 @@
+        edge_dir = sub->dir;
@@ change 56 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            sub->edge_z = (cell_z - 0x41) + ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
@@ change 57 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            sub->edge_z = (sub->edge_z - 1) + ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
@@ change 58 near line 2500 @@
+static inline int route_turn_edge(int edge, int turn, unsigned direction) { return (edge - 1) + ((turn + ((direction >> 1) & 1) + 1) & 1) * 2; }
@@ change 59 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            sub->edge_z = route_turn_edge(sub->edge_z, turn_bit, sub->dir);
@@ change 60 near line 2535 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
+        direction = sub->dir;
+        if (direction & 1) {
+            step = ((turn_bit + ((direction >> 1) & 1) + 1) & 1) * 2;
@@ change 61 near line 2535 @@
+        step = ((turn_bit ^ (sub->dir >> 1)) & 1) * 2 - 1;
@@ change 62 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            sub->edge_z = sub->edge_z - step;
@@ change 63 near line 2539 @@
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += step;
@@ change 64 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
+            step = ((turn_bit * 2 + sub->dir + 2) & 2);
@@ change 65 near line 2539 @@
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += ((turn_bit * 2 + sub->dir) & 2) - 1;
@@ change 66 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((turn_bit ^ (sub->dir >> 1)) & 1) ? -1 : 1;
+            sub->edge_z = sub->edge_z + step;
@@ change 67 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = sub->dir >> 1;
+            sub->edge_z = (cell_z - 65) + ((turn_bit + (step & 1) + 1) & 1) * 2;
@@ change 68 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1);
+            sub->edge_z = (sub->edge_z - 1) + step * 2;
@@ change 69 near line 2537 @@
-            sub->edge_z = sub->edge_z + (step - 1);
+            sub->edge_z += step - 1;
@@ change 70 near line 2509 @@
-    s32 step;
+    s16 step;
@@ change 71 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    waypoint = PS1_P(u8, sub->idx * 8 + sub->tbl);
+    if (cell_x == waypoint[0] && cell_z == waypoint[1]) {
+        turn_bit = (waypoint[2] & 0x10) >> 4;
@@ change 72 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(u8, sub->tbl + sub->idx * 8)[0] && cell_z == PS1_P(u8, sub->tbl + sub->idx * 8)[1]) {
+        turn_bit = (PS1_P(u8, sub->tbl + sub->idx * 8)[2] & 0x10) >> 4;
@@ change 73 near line 2503 @@
+    RouteWaypoint *waypoint;
@@ change 74 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    waypoint = PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl);
+    if (cell_x == waypoint->x && cell_z == waypoint->z) {
+        turn_bit = (waypoint->flags & 0x10) >> 4;
@@ change 75 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + ((1 - ((turn_bit + step) & 1)) * 2);
@@ change 76 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + ((((turn_bit ^ 1) + step) & 1) * 2);
@@ change 77 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((turn_bit ^ step ^ 1) & 1) * 2);
@@ change 78 near line 2533 @@
+        {
+            u8 heading = sub->dir;
@@ change 79 near line 2535 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+        if (heading & 1) {
+            step = ((heading >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 80 near line 2539 @@
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += (((turn_bit + ((heading >> 1) & 1)) & 1) * 2) - 1;
@@ change 81 near line 2543 @@
+        }
@@ change 82 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
-        cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
-        sub->blend = cell_offset_sum;
+    if (cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
+        {
+        s32 sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
+        sub->blend = sum;
@@ change 83 near line 2531 @@
-            sub->blend = 0x200 - cell_offset_sum;
+            sub->blend = 0x200 - sum;
+        }
@@ change 84 near line 2505 @@
-    s16 cell_z;
-    s16 cell_x;
+    s32 cell_z;
+    s32 cell_x;
@@ change 85 near line 2535 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+        {
+            u8 heading = ((const volatile StgSubCCCell *)sub)->dir;
+        if (heading & 1) {
+            step = ((heading >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 86 near line 2535 @@
+        {
+            u8 axis = (sub->dir >> 1) & 1;
@@ change 87 near line 2536 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = axis;
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 88 near line 2539 @@
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += (((turn_bit + axis) & 1) * 2) - 1;
@@ change 89 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z) {
@@ change 90 near line 2535 @@
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 91 near line 2535 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+        {
+            u8 heading = sub->dir;
+        if (heading & 1) {
+            step = ((heading >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 92 near line 2535 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+        {
+            s32 heading = sub->dir;
+        if (heading & 1) {
+            step = ((heading >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 93 near line 2504 @@
+    u16 current;
@@ change 94 near line 2535 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+        current = sub->dir;
+        if (current & 1) {
+            step = ((current >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->edge_z = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 95 near line 2539 @@
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += (((turn_bit + ((current >> 1) & 1)) & 1) * 2) - 1;
@@ change 96 near line 2504 @@
+    const RouteWaypoint *point;
@@ change 97 near line 2526 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    point = PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl);
+    if (cell_x == point->x && cell_z == point->z) {
+        turn_bit = (point->flags & 0x10) >> 4;
@@ change 98 near line 2504 @@
+    s32 current;
```

## P051 St06_step_damage_and_death_fx

`src/ovl/st06/text_80117290.c`, 760 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| advance-random-bits | Full | 38 / 533 / 756 | 1, 2 |
| after-x-extraction | Normal | 10 / 355 / 756 | 3, 4, 5 |
| byte-component | Full | 6 / 320 / 756 | 6, 7 |
| coordinate-sum | Full | 21 / 1264 / 740 | 8, 9 |
| farm-best-linked | Full | 14 / 795 / 756 | 10, 11, 8 |
| halfword-window | Full | 6 / 320 / 756 | 12, 13 |
| jitter-before-branch | Full | 17 / 925 / 760 | 14, 15, 16 |
| masked-jitter | Full | 6 / 320 / 756 | 17, 18 |
| offset-plus-sample | Full | 6 / 320 / 756 | 19, 20 |
| ordinary-advance-random-bits | Normal | 36 / 523 / 756 | 21, 22 |
| ordinary-byte-component | Normal | 4 / 310 / 756 | 23, 24 |
| ordinary-coordinate-sum | Normal | 19 / 1254 / 740 | 25, 26 |
| ordinary-farm-best-linked | Normal | 12 / 785 / 756 | 27, 28, 25 |
| ordinary-halfword-window | Normal | 4 / 310 / 756 | 29, 30 |
| ordinary-jitter-before-branch | Normal | 14 / 910 / 760 | 31, 32, 33 |
| ordinary-masked-jitter | Normal | 4 / 310 / 756 | 34, 35 |
| ordinary-offset-plus-sample | Normal | 4 / 310 / 756 | 36, 37 |
| ordinary-packed-offset-source | Normal | 5 / 510 / 756 | 38, 39 |
| ordinary-paired-XZ | Normal | 23 / 1845 / 764 | 40, 41, 42 |
| ordinary-paired-offsets | Normal | 18 / 1290 / 768 | 43, 44, 25 |
| ordinary-sample-in-x-arm | Normal | 18 / 1290 / 768 | 31, 45, 46, 47, 25 |
| ordinary-separate-word-sample | Normal | 24 / 875 / 756 | 31, 48, 47, 25 |
| ordinary-shared-word-window | Normal | 12 / 795 / 764 | 31, 49, 50 |
| ordinary-shared-xsample | Normal | 12 / 795 / 764 | 31, 49, 51, 52, 50 |
| ordinary-shift-at-store | Normal | 5 / 510 / 756 | 53 |
| ordinary-shifted-random-bitfield | Normal | 4 / 310 / 756 | 54, 55 |
| ordinary-signed-branch-positions | Normal | 23 / 1845 / 764 | 56, 57, 58 |
| ordinary-signed-sample-window | Normal | 4 / 310 / 756 | 59, 60 |
| ordinary-signed-window | Normal | 4 / 310 / 756 | 61, 60 |
| ordinary-signed-z-after-x | Normal | 4 / 310 / 756 | 31, 62 |
| ordinary-unsigned-window | Normal | 4 / 310 / 756 | 63, 64 |
| ordinary-word-random-slices | Normal | 65 / 1007 / 740 | 65, 66, 67, 68 |
| packed-offset-source | Full | 7 / 520 / 756 | 69, 70 |
| paired-XZ | Full | 24 / 1850 / 764 | 41, 71, 72 |
| paired-offsets | Full | 19 / 1295 / 768 | 44, 73, 8 |
| sample-in-x-arm | Full | 19 / 1295 / 768 | 14, 74, 75, 76, 8 |
| separate-word-sample | Full | 26 / 885 / 756 | 14, 77, 76, 8 |
| shared-high-signed | Normal | 6 / 320 / 756 | 3, 78, 79, 80 |
| shared-high-unsigned | Normal | 6 / 320 / 756 | 81, 82, 83, 5 |
| shared-word-window | Full | 13 / 800 / 764 | 14, 84, 85 |
| shared-xsample | Full | 13 / 800 / 764 | 14, 84, 86, 87, 85 |
| shift-at-store | Full | 7 / 520 / 756 | 88 |
| shifted-random-bitfield | Full | 6 / 320 / 756 | 89, 90 |
| signed-branch-positions | Full | 24 / 1850 / 764 | 57, 91, 92 |
| signed-jitter-window | Normal | 14 / 395 / 756 | 93, 94, 95 |
| signed-sample-window | Full | 6 / 320 / 756 | 96, 97 |
| signed-window | Full | 6 / 320 / 756 | 98, 97 |
| signed-z-after-x | Full | 6 / 320 / 756 | 14, 99 |
| two-jitter-window | Normal | 14 / 780 / 756 | 100, 101, 102 |
| unsigned-window | Full | 6 / 320 / 756 | 103, 104 |
| word-after-call | Normal | 46 / 1102 / 748 | 3, 105, 79, 5 |
| word-random-slices | Full | 65 / 1007 / 740 | 106, 107, 108, 109 |
| z-field-first | Normal | 4 / 310 / 756 | 93, 94 |

```diff
@@ change 1 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                rnd >>= 6;
+                off[2] += rnd & 0xF;
@@ change 2 near line 3673 @@
-                fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
+                fx->f38.y = rec->pos.y + (((u16)rnd >> 2) & 0xF);
@@ change 3 near line 3629 @@
+    s32 bits;
@@ change 4 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                bits = (s32)((u32)(u16)rnd << 16);
+                off[2] = off[2] + ((bits >> 22) & 0xF);
@@ change 5 near line 3671 @@
-                fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
+                fx->f38.y = rec->pos.y + ((bits >> 24) & 0xF);
@@ change 6 near line 3625 @@
+static inline u8 jitter_window(s16 sample) { return (sample >> 6); }
@@ change 7 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + ((u8)jitter_window(rnd) & 15);
@@ change 8 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
@@ change 9 near line 3672 @@
-                fx->f38.z = rec->pos.z + off[2];
+                fx->f38.z = rec->pos.z + (s16)(off[2] + ((rnd >> 6) & 15));
@@ change 10 near line 3665 @@
-                if (!(rnd & 1)) {
-                    off[0] = off[0] + ((rnd >> 2) & 0xF);
+                low24 = rnd;
+                if (!(low24 & 1)) {
+                    off[0] = off[0] + ((low24 >> 2) & 0xF);
+                    off[2] = off[2] + ((low24 >> 6) & 0xF);
@@ change 11 near line 3669 @@
+                    off[2] = off[2] + ((low24 >> 6) & 0xF);
@@ change 12 near line 3625 @@
+static inline s16 jitter_window(s16 sample) { return (s16)(sample >> 6); }
@@ change 13 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + ((u16)jitter_window(rnd) % 16);
@@ change 14 near line 3631 @@
+    s32 sample;
@@ change 15 near line 3665 @@
+                sample = rnd >> 6;
@@ change 16 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (sample & 0xF);
@@ change 17 near line 3625 @@
+static inline s16 jitter_window(s16 sample) { return (sample >> 6) & 15; }
@@ change 18 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (jitter_window(rnd));
@@ change 19 near line 3625 @@
+static inline s16 jitter_window(s16 sample, s16 offset) { return (s16)(offset + ((sample >> 6) & 15)); }
@@ change 20 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = jitter_window(rnd, off[2]);
@@ change 21 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                rnd >>= 6;
+                off[2] += rnd & 0xF;
@@ change 22 near line 3671 @@
-                fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
+                fx->f38.y = rec->pos.y + (((u16)rnd >> 2) & 0xF);
@@ change 23 near line 3623 @@
+static inline u8 jitter_window(s16 sample) { return (sample >> 6); }
@@ change 24 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + ((u8)jitter_window(rnd) & 15);
@@ change 25 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
@@ change 26 near line 3670 @@
-                fx->f38.z = rec->pos.z + off[2];
+                fx->f38.z = rec->pos.z + (s16)(off[2] + ((rnd >> 6) & 15));
@@ change 27 near line 3663 @@
-                if (!(rnd & 1)) {
-                    off[0] = off[0] + ((rnd >> 2) & 0xF);
+                low24 = rnd;
+                if (!(low24 & 1)) {
+                    off[0] = off[0] + ((low24 >> 2) & 0xF);
+                    off[2] = off[2] + ((low24 >> 6) & 0xF);
@@ change 28 near line 3667 @@
+                    off[2] = off[2] + ((low24 >> 6) & 0xF);
@@ change 29 near line 3623 @@
+static inline s16 jitter_window(s16 sample) { return (s16)(sample >> 6); }
@@ change 30 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + ((u16)jitter_window(rnd) % 16);
@@ change 31 near line 3629 @@
+    s32 sample;
@@ change 32 near line 3663 @@
+                sample = rnd >> 6;
@@ change 33 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (sample & 0xF);
@@ change 34 near line 3623 @@
+static inline s16 jitter_window(s16 sample) { return (sample >> 6) & 15; }
@@ change 35 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (jitter_window(rnd));
@@ change 36 near line 3623 @@
+static inline s16 jitter_window(s16 sample, s16 offset) { return (s16)(offset + ((sample >> 6) & 15)); }
@@ change 37 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = jitter_window(rnd, off[2]);
@@ change 38 near line 3629 @@
+    u16 zbits;
@@ change 39 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                zbits = (u16)rnd & 0x03c0;
+                off[2] += zbits / 64;
@@ change 40 near line 3665 @@
+                    off[2] = off[2] + ((rnd >> 6) & 0xF);
+                    fx->f38.x = rec->pos.x + off[0];
+                    fx->f38.z = rec->pos.z + off[2];
@@ change 41 near line 3667 @@
+                    off[2] = off[2] + ((rnd >> 6) & 0xF);
+                    fx->f38.x = rec->pos.x + off[0];
+                    fx->f38.z = rec->pos.z + off[2];
@@ change 42 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
-                fx->f38.x = rec->pos.x + off[0];
-                fx->f38.z = rec->pos.z + off[2];
@@ change 43 near line 3665 @@
+                    off[2] = off[2] + ((rnd >> 6) & 0xF);
@@ change 44 near line 3667 @@
+                    off[2] = off[2] + ((rnd >> 6) & 0xF);
@@ change 45 near line 3664 @@
-                    off[0] = off[0] + ((rnd >> 2) & 0xF);
+                    sample = rnd;
+                    off[0] = off[0] + ((sample >> 2) & 0xF);
+                    off[2] = off[2] + ((sample >> 6) & 0xF);
@@ change 46 near line 3666 @@
+                    sample = rnd;
@@ change 47 near line 3667 @@
+                    off[2] = off[2] + ((sample >> 6) & 0xF);
@@ change 48 near line 3663 @@
-                if (!(rnd & 1)) {
-                    off[0] = off[0] + ((rnd >> 2) & 0xF);
+                sample = rnd;
+                if (!(sample & 1)) {
+                    off[0] = off[0] + ((sample >> 2) & 0xF);
+                    off[2] = off[2] + ((sample >> 6) & 0xF);
@@ change 49 near line 3663 @@
+                sample = rnd;
@@ change 50 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + ((sample >> 6) & 0xF);
@@ change 51 near line 3664 @@
-                    off[0] = off[0] + ((rnd >> 2) & 0xF);
+                    off[0] = off[0] + ((sample >> 2) & 0xF);
@@ change 52 near line 3666 @@
-                    off[0] = off[0] - ((rnd >> 2) & 0xF);
+                    off[0] = off[0] - ((sample >> 2) & 0xF);
@@ change 53 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] += ((s16)(rnd & 0x3C0)) >> 6;
@@ change 54 near line 3629 @@
+    s32 zbits;
@@ change 55 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                zbits = (s32)((u32)rnd << 16) >> 22;
+                off[2] += zbits & 15;
@@ change 56 near line 3665 @@
+                    off[2] = off[2] + ((rnd >> 6) & 0xF);
+                    fx->f38.x = rec->pos.x + off[0];
+                    fx->f38.z = rec->pos.z + off[2];
+                    fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
@@ change 57 near line 3667 @@
+                    off[2] = off[2] + ((rnd >> 6) & 0xF);
+                    fx->f38.x = rec->pos.x + off[0];
+                    fx->f38.z = rec->pos.z + off[2];
+                    fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
@@ change 58 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
-                fx->f38.x = rec->pos.x + off[0];
-                fx->f38.z = rec->pos.z + off[2];
-                fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
@@ change 59 near line 3623 @@
+static inline int jitter_window(int sample) { return (s16)sample >> 6; }
@@ change 60 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (jitter_window(rnd) & 15);
@@ change 61 near line 3623 @@
+static inline s16 jitter_window(s16 sample) { return sample >> 6; }
@@ change 62 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                sample = rnd;
+                off[2] = off[2] + ((sample >> 6) & 0xF);
@@ change 63 near line 3623 @@
+static inline s16 jitter_window(s16 sample) { return (u16)(sample >> 6); }
@@ change 64 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + ((u16)jitter_window(rnd) & 15);
@@ change 65 near line 3628 @@
-    s16 rnd;
+    s32 rnd;
@@ change 66 near line 3664 @@
-                    off[0] = off[0] + ((rnd >> 2) & 0xF);
+                    off[0] = off[0] + (((u32)rnd >> 2) & 0xF);
@@ change 67 near line 3666 @@
-                    off[0] = off[0] - ((rnd >> 2) & 0xF);
+                    off[0] = off[0] - (((u32)rnd >> 2) & 0xF);
@@ change 68 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (((s16)rnd >> 6) & 0xF);
@@ change 69 near line 3631 @@
+    u16 zbits;
@@ change 70 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                zbits = (u16)rnd & 0x03c0;
+                off[2] += zbits / 64;
@@ change 71 near line 3669 @@
+                    off[2] = off[2] + ((rnd >> 6) & 0xF);
+                    fx->f38.x = rec->pos.x + off[0];
+                    fx->f38.z = rec->pos.z + off[2];
@@ change 72 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
-                fx->f38.x = rec->pos.x + off[0];
-                fx->f38.z = rec->pos.z + off[2];
@@ change 73 near line 3669 @@
+                    off[2] = off[2] + ((rnd >> 6) & 0xF);
@@ change 74 near line 3666 @@
-                    off[0] = off[0] + ((rnd >> 2) & 0xF);
+                    sample = rnd;
+                    off[0] = off[0] + ((sample >> 2) & 0xF);
+                    off[2] = off[2] + ((sample >> 6) & 0xF);
@@ change 75 near line 3668 @@
+                    sample = rnd;
@@ change 76 near line 3669 @@
+                    off[2] = off[2] + ((sample >> 6) & 0xF);
@@ change 77 near line 3665 @@
-                if (!(rnd & 1)) {
-                    off[0] = off[0] + ((rnd >> 2) & 0xF);
+                sample = rnd;
+                if (!(sample & 1)) {
+                    off[0] = off[0] + ((sample >> 2) & 0xF);
+                    off[2] = off[2] + ((sample >> 6) & 0xF);
@@ change 78 near line 3657 @@
+                bits = (s32)((u32)(u16)rnd << 16);
@@ change 79 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + ((bits >> 22) & 0xF);
@@ change 80 near line 3671 @@
-                fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
+                fx->f38.y = rec->pos.y + (((u32)bits >> 24) & 0xF);
@@ change 81 near line 3629 @@
+    u32 bits;
@@ change 82 near line 3657 @@
+                bits = (u32)(u16)rnd << 16;
@@ change 83 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (((s32)bits >> 22) & 0xF);
@@ change 84 near line 3665 @@
+                sample = rnd;
@@ change 85 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + ((sample >> 6) & 0xF);
@@ change 86 near line 3666 @@
-                    off[0] = off[0] + ((rnd >> 2) & 0xF);
+                    off[0] = off[0] + ((sample >> 2) & 0xF);
@@ change 87 near line 3668 @@
-                    off[0] = off[0] - ((rnd >> 2) & 0xF);
+                    off[0] = off[0] - ((sample >> 2) & 0xF);
@@ change 88 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] += ((s16)(rnd & 0x3C0)) >> 6;
@@ change 89 near line 3631 @@
+    s32 zbits;
@@ change 90 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                zbits = (s32)((u32)rnd << 16) >> 22;
+                off[2] += zbits & 15;
@@ change 91 near line 3669 @@
+                    off[2] = off[2] + ((rnd >> 6) & 0xF);
+                    fx->f38.x = rec->pos.x + off[0];
+                    fx->f38.z = rec->pos.z + off[2];
+                    fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
@@ change 92 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
-                fx->f38.x = rec->pos.x + off[0];
-                fx->f38.z = rec->pos.z + off[2];
-                fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
@@ change 93 near line 3629 @@
+    s16 bits;
@@ change 94 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                bits = rnd >> 6;
+                off[2] = off[2] + ((bits) & 0xF);
@@ change 95 near line 3671 @@
-                fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
+                fx->f38.y = rec->pos.y + (((u16)bits >> 2) & 0xF);
@@ change 96 near line 3625 @@
+static inline int jitter_window(int sample) { return (s16)sample >> 6; }
@@ change 97 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (jitter_window(rnd) & 15);
@@ change 98 near line 3625 @@
+static inline s16 jitter_window(s16 sample) { return sample >> 6; }
@@ change 99 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                sample = rnd;
+                off[2] = off[2] + ((sample >> 6) & 0xF);
@@ change 100 near line 3629 @@
+    u16 bits;
@@ change 101 near line 3668 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                bits = (u16)rnd >> 6;
+                off[2] = off[2] + ((bits) & 0xF);
@@ change 102 near line 3671 @@
-                fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
+                fx->f38.y = rec->pos.y + ((bits >> 2) & 0xF);
@@ change 103 near line 3625 @@
+static inline s16 jitter_window(s16 sample) { return (u16)(sample >> 6); }
@@ change 104 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + ((u16)jitter_window(rnd) & 15);
@@ change 105 near line 3663 @@
+                bits = (s32)((u32)(u16)rnd << 16);
@@ change 106 near line 3630 @@
-    s16 rnd;
+    s32 rnd;
@@ change 107 near line 3666 @@
-                    off[0] = off[0] + ((rnd >> 2) & 0xF);
+                    off[0] = off[0] + (((u32)rnd >> 2) & 0xF);
@@ change 108 near line 3668 @@
-                    off[0] = off[0] - ((rnd >> 2) & 0xF);
+                    off[0] = off[0] - (((u32)rnd >> 2) & 0xF);
@@ change 109 near line 3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (((s16)rnd >> 6) & 0xF);
```

## P052 Stg_entry_setup

`src/ovl/st07/text.c`, 348 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| backdrop-address | Full | 9 / 480 / 348 | 1 |
| member-and-backdrop | Full | 14 / 530 / 348 | 2, 1, 3, 4, 5, 6, 7 |
| ordinary-backdrop-address | Normal | 9 / 480 / 348 | 1 |
| ordinary-member-and-backdrop | Normal | 14 / 530 / 348 | 2, 1, 3, 4, 5, 6, 7 |
| ordinary-row-and-backdrop | Normal | 35 / 2070 / 348 | 2, 1, 8, 9, 10, 11, 12 |
| row-and-backdrop | Full | 35 / 2070 / 348 | 2, 1, 8, 9, 10, 11, 12 |

```diff
@@ change 1 near line 69 @@
-    Backdrop_load_layers(PS1_P_LOW(void, D_80105658[D_800C1B61[0]]));
+    Backdrop_load_layers(PS1_P_LOW(void, *PS1_P(u32, PS1_A(D_80105658) + D_800C1B61[0] * sizeof(u32))));
@@ change 2 near line 63 @@
+typedef struct { u8 x, y, w, h; u32 word; } StageRectRow;
+PS1_LAYOUT(StageRectRow, 8);
+extern StageRectRow D_80164004[];
@@ change 3 near line 71 @@
-    w = STAGE_RECT_W(off);
+    w = *PS1_P(u8, PS1_A(&D_80164004[0].w) + off);
@@ change 4 near line 73 @@
-    h = STAGE_RECT_H(off);
+    h = *PS1_P(u8, PS1_A(&D_80164004[0].h) + off);
@@ change 5 near line 75 @@
-    x = STAGE_RECT_X(off);
+    x = *PS1_P(u8, PS1_A(&D_80164004[0].x) + off);
@@ change 6 near line 77 @@
-    y = STAGE_RECT_Y(off);
+    y = *PS1_P(u8, PS1_A(&D_80164004[0].y) + off);
@@ change 7 near line 81 @@
-    off = STAGE_RECT_WORD(off);
+    off = *PS1_P(u32, PS1_A(&D_80164004[0].word) + off);
@@ change 8 near line 71 @@
-    w = STAGE_RECT_W(off);
+    w = PS1_P(StageRectRow, PS1_A(D_80164004) + off)->w;
@@ change 9 near line 73 @@
-    h = STAGE_RECT_H(off);
+    h = PS1_P(StageRectRow, PS1_A(D_80164004) + off)->h;
@@ change 10 near line 75 @@
-    x = STAGE_RECT_X(off);
+    x = PS1_P(StageRectRow, PS1_A(D_80164004) + off)->x;
@@ change 11 near line 77 @@
-    y = STAGE_RECT_Y(off);
+    y = PS1_P(StageRectRow, PS1_A(D_80164004) + off)->y;
@@ change 12 near line 81 @@
-    off = STAGE_RECT_WORD(off);
+    off = PS1_P(StageRectRow, PS1_A(D_80164004) + off)->word;
```

## P038 Stg_route_check_entry

`src/ovl/st05/text_8011A194.c`, 456 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| adjust-both-source-cells | Full | 32 / 855 / 460 | 1, 2 |
| branch-local-step | Full | 36 / 1875 / 464 | 3 |
| byte-shared-on-first-coordinate | Full | 10 / 100 / 456 | 4, 5 |
| corner-cell-return | Normal | 14 / 260 / 448 | 6, 7, 8, 9 |
| corner-conditional-turn | Normal | 12 / 540 / 444 | 6, 7, 8, 10 |
| corner-corner-bool | Normal | 3 / 15 / 456 | 6, 11, 7, 8 |
| corner-corner-byte | Normal | 3 / 15 / 456 | 6, 12, 7, 8 |
| corner-defer-result | Normal | 14 / 260 / 448 | 6, 13, 7, 8, 14 |
| corner-direction-case | Normal | 16 / 820 / 464 | 6, 15, 8 |
| corner-early-far-cell | Normal | 14 / 260 / 448 | 6, 16, 8 |
| corner-edge-axis-first | Normal | 12 / 835 / 448 | 6, 7, 17, 18, 19 |
| corner-edge-delta | Normal | 37 / 2040 / 444 | 6, 7, 20, 18, 19 |
| corner-exit-table-miss | Normal | 14 / 260 / 448 | 6, 21, 8 |
| corner-heading-at-entrance | Normal | 30 / 945 / 456 | 6, 7, 22, 23, 24 |
| corner-match-result | Normal | 14 / 650 / 456 | 6, 25, 8, 26 |
| corner-no-step | Normal | 11 / 200 / 460 | 6, 7, 27 |
| corner-parity-once | Normal | 12 / 835 / 448 | 6, 7, 28, 18, 19 |
| corner-recycle-direction | Normal | 31 / 765 / 456 | 6, 7, 29, 24 |
| corner-return-at-entry | Normal | 14 / 260 / 448 | 6, 7, 8, 30 |
| corner-return-last-flag | Normal | 16 / 660 / 456 | 6, 31, 8, 9 |
| corner-subtract-one | Normal | 5 / 215 / 456 | 6, 7, 32 |
| corner-unsigned-corner | Normal | 3 / 15 / 456 | 6, 33, 7, 8 |
| direction-parity | Full | 37 / 2435 / 452 | 6, 34, 35, 36, 37 |
| early-edge | Full | 27 / 820 / 460 | 6, 34, 35, 38, 39 |
| edge-base-then-parity | Full | 15 / 1140 / 468 | 40 |
| edge-displacement-parameter | Full | 19 / 765 / 460 | 41, 42, 43 |
| form-cell-before-sign | Full | 8 / 40 / 456 | 8 |
| grid-base-then-parity | Full | 19 / 380 / 460 | 44 |
| low-edge-from-grid | Full | 21 / 300 / 456 | 45 |
| low-edge-from-record | Full | 19 / 765 / 460 | 46 |
| ordinary-adjust-both-source-cells | Normal | 31 / 850 / 460 | 1, 2 |
| ordinary-branch-local-step | Normal | 35 / 1870 / 464 | 3 |
| ordinary-byte-shared-on-first-coordinate | Normal | 5 / 75 / 456 | 4, 5 |
| ordinary-direction-parity | Normal | 36 / 2430 / 452 | 6, 34, 35, 36, 37 |
| ordinary-early-edge | Normal | 26 / 815 / 460 | 6, 34, 35, 38, 39 |
| ordinary-edge-base-then-parity | Normal | 17 / 1150 / 468 | 40 |
| ordinary-edge-displacement-parameter | Normal | 18 / 760 / 460 | 41, 42, 43 |
| ordinary-form-cell-before-sign | Normal | 3 / 15 / 456 | 8 |
| ordinary-grid-base-then-parity | Normal | 18 / 375 / 460 | 44 |
| ordinary-low-edge-from-grid | Normal | 16 / 275 / 456 | 45 |
| ordinary-low-edge-from-record | Normal | 18 / 760 / 460 | 46 |
| ordinary-pass-edge-to-helper | Normal | 17 / 1150 / 468 | 47, 48 |
| ordinary-raw-direction-after-edge | Normal | 32 / 960 / 456 | 42, 49, 24 |
| ordinary-selected-edge | Normal | 60 / 3590 / 436 | 6, 34, 35, 50, 51, 52 |
| ordinary-shift-pair | Normal | 26 / 1355 / 440 | 6, 34, 35, 53, 54 |
| ordinary-signed-displacement | Normal | 44 / 3010 / 460 | 6, 34, 35, 55 |
| ordinary-split-heading-and-grid | Normal | 16 / 275 / 456 | 56 |
| ordinary-step-in-half-cells | Normal | 18 / 760 / 460 | 57 |
| ordinary-store-cell-adjustment | Normal | 5 / 75 / 456 | 42, 58 |
| ordinary-sum-in-halfword | Normal | 7 / 95 / 456 | 59, 42 |
| ordinary-translated-byte-pointer | Normal | 13 / 510 / 456 | 4, 60 |
| ordinary-translated-bytes | Normal | 5 / 75 / 456 | 42 |
| ordinary-translated-per-member | Normal | 5 / 75 / 456 | 61 |
| ordinary-waypoint | Normal | 13 / 515 / 456 | 6, 34, 35 |
| ordinary-waypoint-fields-inline | Normal | 5 / 75 / 456 | 6, 7 |
| ordinary-waypoint-index-first | Normal | 13 / 510 / 456 | 6, 62, 63 |
| parity-complement | Normal | 4 / 215 / 456 | 6, 7, 64 |
| parity-inverted | Normal | 30 / 1380 / 460 | 6, 7, 65 |
| parity-xor | Normal | 10 / 535 / 452 | 6, 7, 66 |
| pass-edge-to-helper | Full | 15 / 1140 / 468 | 47, 48 |
| phase-before-centres | Normal | 3 / 15 / 456 | 6, 7, 67, 68, 69, 70 |
| phase-cell | Normal | 3 / 15 / 456 | 6, 7, 8 |
| phase-coordinate-block | Normal | 3 / 15 / 456 | 6, 71, 72, 8 |
| phase-half-grid | Normal | 35 / 1255 / 452 | 6, 73, 7, 8 |
| phase-local-axis | Normal | 10 / 205 / 452 | 6, 7, 74, 75, 76, 70 |
| phase-selector-after-z | Normal | 38 / 1600 / 472 | 6, 77, 78, 8 |
| phase-shared-axis | Normal | 3 / 15 / 456 | 6, 7, 79, 69, 70 |
| phase-signed-dir | Normal | 3 / 210 / 456 | 6, 7, 80, 69, 70 |
| phase-signed-step | Normal | 5 / 75 / 456 | 6, 59, 7, 8 |
| raw-direction-after-edge | Full | 37 / 985 / 456 | 42, 49, 24 |
| return-at-edge | Normal | 14 / 260 / 448 | 6, 7, 8, 30 |
| reuse-heading | Normal | 31 / 765 / 456 | 6, 7, 29, 24 |
| scoped-half-heading | Normal | 3 / 15 / 456 | 6, 81, 7, 82, 83 |
| scoped-sample-table-entry | Normal | 11 / 450 / 456 | 6, 84, 85, 8 |
| scoped-signed-heading | Normal | 3 / 210 / 456 | 6, 86, 7, 82, 83 |
| selected-edge | Full | 61 / 3595 / 436 | 6, 34, 35, 50, 51, 52 |
| shift-pair | Full | 27 / 1360 / 440 | 6, 34, 35, 53, 54 |
| signed-displacement | Full | 45 / 3015 / 460 | 6, 34, 35, 55 |
| split-heading-and-grid | Full | 21 / 300 / 456 | 56 |
| step-in-half-cells | Full | 19 / 765 / 460 | 57 |
| store-cell-adjustment | Full | 10 / 100 / 456 | 42, 58 |
| sum-in-halfword | Full | 12 / 120 / 456 | 59, 42 |
| translated-byte-pointer | Full | 18 / 535 / 456 | 4, 60 |
| translated-bytes | Full | 10 / 100 / 456 | 42 |
| translated-per-member | Full | 10 / 100 / 456 | 61 |
| waypoint | Full | 18 / 540 / 456 | 6, 34, 35 |
| waypoint-fields-inline | Full | 10 / 100 / 456 | 6, 7 |
| waypoint-index-first | Full | 18 / 535 / 456 | 6, 62, 63 |

```diff
@@ change 1 near line 4333 @@
-        sub->f16 = cell_x - 0x40;
-        sub->f18 = cell_z - 0x40;
+        cell_x -= 0x40;
+        sub->f16 = cell_x;
+        cell_z -= 0x40;
+        sub->f18 = cell_z;
@@ change 2 near line 4337 @@
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 = (cell_z - 1) + step;
@@ change 3 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            u8 step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1);
+            sub->f18 = (sub->f18 - 1) + step * 2;
@@ change 4 near line 4303 @@
+    u8 *waypoint;
@@ change 5 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == (waypoint = PS1_P(u8, sub->idx * 8 + sub->tbl))[0] && cell_z == waypoint[1]) {
+        turn_bit = (waypoint[2] & 0x10) >> 4;
@@ change 6 near line 4300 @@
+typedef struct { u8 x, z, flags, reserved[5]; } RouteWaypoint;
+PS1_LAYOUT(RouteWaypoint, 8);
@@ change 7 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 8 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 9 near line 4348 @@
-        at_corner = 1;
+        return 1;
@@ change 10 near line 4343 @@
-        if (turn_bit) {
-            sub->turn = (sub->dir + 3) & 3;
-        } else {
-            sub->turn = (sub->dir + 1) & 3;
-        }
+        sub->turn = (sub->dir + (turn_bit ? 3 : 1)) & 3;
@@ change 11 near line 4308 @@
-    s32 at_corner;
+    int at_corner;
@@ change 12 near line 4308 @@
-    s32 at_corner;
+    u8 at_corner;
@@ change 13 near line 4316 @@
-    at_corner = 0;
@@ change 14 near line 4349 @@
+    } else {
+        at_corner = 0;
@@ change 15 near line 4321 @@
-    if (direction == 0) {
-        cell_z += 1;
-    } else if (direction == 1) {
-        cell_x += 1;
-    }
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    switch (direction) {
+    case 0: cell_z++; break;
+    case 1: cell_x++; break;
+    }
+    if (cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 16 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x != PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x) return 0;
+    if (!(cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z)) return 0;
+    {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 17 near line 4335 @@
+        step = ((sub->dir >> 1) & 1) + turn_bit;
@@ change 18 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + (((step + 1) & 1) * 2);
@@ change 19 near line 4339 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((step) & 1) * 2) - 1;
@@ change 20 near line 4335 @@
+        step = (turn_bit ^ (sub->dir >> 1)) & 1;
@@ change 21 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (!(cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z)) return 0;
+    {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 22 near line 4330 @@
+        direction = sub->dir;
@@ change 23 near line 4335 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+        if (direction & 1) {
+            step = ((direction >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 24 near line 4339 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((turn_bit + ((direction >> 1) & 1)) & 1) * 2) - 1;
@@ change 25 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    at_corner = cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z;
+    if (at_corner) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 26 near line 4348 @@
-        at_corner = 1;
@@ change 27 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + (((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2);
@@ change 28 near line 4335 @@
+        step = turn_bit + ((sub->dir >> 1) & 1);
@@ change 29 near line 4335 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+        direction = sub->dir;
+        if (direction & 1) {
+            step = ((direction >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 30 near line 4348 @@
-        at_corner = 1;
-    }
-    return at_corner;
+        return 1;
+    }
+    return 0;
@@ change 31 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    at_corner = cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z;
+    if (at_corner != 0) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 32 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + (((turn_bit - 1 + step) & 1) * 2);
@@ change 33 near line 4308 @@
-    s32 at_corner;
+    u32 at_corner;
@@ change 34 near line 4303 @@
+    RouteWaypoint *point;
@@ change 35 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    point = PS1_P(RouteWaypoint, sub->tbl + sub->idx * sizeof(RouteWaypoint));
+    if (cell_x == point->x && cell_z == point->z) {
+        turn_bit = (point->flags & 0x10) >> 4;
@@ change 36 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
+            step = ((turn_bit ^ (sub->dir >> 1) ^ 1) & 1) * 2;
@@ change 37 near line 4339 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((turn_bit ^ (sub->dir >> 1)) & 1) * 2) - 1;
@@ change 38 near line 4336 @@
+            s32 edge_base = cell_z - 0x41;
@@ change 39 near line 4337 @@
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 = edge_base + step;
@@ change 40 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = sub->f18 - 1;
+            sub->f18 = step + ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
@@ change 41 near line 4300 @@
+static inline s32 edge_step(unsigned turn_bit, unsigned direction) { return (((turn_bit + ((direction >> 1) & 1) + 1) & 1) * 2) - 1; }
@@ change 42 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(u8, sub->idx * 8 + sub->tbl)[0] && cell_z == PS1_P(u8, sub->idx * 8 + sub->tbl)[1]) {
+        turn_bit = (PS1_P(u8, sub->idx * 8 + sub->tbl)[2] & 0x10) >> 4;
@@ change 43 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = edge_step(turn_bit, sub->dir);
+            sub->f18 = sub->f18 + step;
@@ change 44 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = cell_z - 65;
+            sub->f18 = step + ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
@@ change 45 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 = (cell_z - 0x41) + ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
@@ change 46 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 = (sub->f18 - 1) + ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
@@ change 47 near line 4300 @@
+static inline int route_turn_edge(int edge, int turn, unsigned direction) { return (edge - 1) + ((turn + ((direction >> 1) & 1) + 1) & 1) * 2; }
@@ change 48 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 = route_turn_edge(sub->f18, turn_bit, sub->dir);
@@ change 49 near line 4335 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
+        direction = sub->dir;
+        if (direction & 1) {
+            step = ((turn_bit + ((direction >> 1) & 1) + 1) & 1) * 2;
@@ change 50 near line 4335 @@
+        step = ((turn_bit ^ (sub->dir >> 1)) & 1) * 2 - 1;
@@ change 51 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 = sub->f18 - step;
@@ change 52 near line 4339 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += step;
@@ change 53 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
+            step = ((turn_bit * 2 + sub->dir + 2) & 2);
@@ change 54 near line 4339 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += ((turn_bit * 2 + sub->dir) & 2) - 1;
@@ change 55 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((turn_bit ^ (sub->dir >> 1)) & 1) ? -1 : 1;
+            sub->f18 = sub->f18 + step;
@@ change 56 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = sub->dir >> 1;
+            sub->f18 = (cell_z - 65) + ((turn_bit + (step & 1) + 1) & 1) * 2;
@@ change 57 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1);
+            sub->f18 = (sub->f18 - 1) + step * 2;
@@ change 58 near line 4337 @@
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 += step - 1;
@@ change 59 near line 4309 @@
-    s32 step;
+    s16 step;
@@ change 60 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    waypoint = PS1_P(u8, sub->idx * 8 + sub->tbl);
+    if (cell_x == waypoint[0] && cell_z == waypoint[1]) {
+        turn_bit = (waypoint[2] & 0x10) >> 4;
@@ change 61 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(u8, sub->tbl + sub->idx * 8)[0] && cell_z == PS1_P(u8, sub->tbl + sub->idx * 8)[1]) {
+        turn_bit = (PS1_P(u8, sub->tbl + sub->idx * 8)[2] & 0x10) >> 4;
@@ change 62 near line 4303 @@
+    RouteWaypoint *waypoint;
@@ change 63 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    waypoint = PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl);
+    if (cell_x == waypoint->x && cell_z == waypoint->z) {
+        turn_bit = (waypoint->flags & 0x10) >> 4;
@@ change 64 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + ((1 - ((turn_bit + step) & 1)) * 2);
@@ change 65 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + ((((turn_bit ^ 1) + step) & 1) * 2);
@@ change 66 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((sub->dir >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + (((turn_bit ^ step ^ 1) & 1) * 2);
@@ change 67 near line 4333 @@
+        {
+            u8 heading = sub->dir;
@@ change 68 near line 4335 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+        if (heading & 1) {
+            step = ((heading >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 69 near line 4339 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((turn_bit + ((heading >> 1) & 1)) & 1) * 2) - 1;
@@ change 70 near line 4343 @@
+        }
@@ change 71 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
-        cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
-        sub->f12 = cell_offset_sum;
+    if (cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z) {
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
+        {
+        s32 sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
+        sub->f12 = sum;
@@ change 72 near line 4331 @@
-            sub->f12 = 0x200 - cell_offset_sum;
+            sub->f12 = 0x200 - sum;
+        }
@@ change 73 near line 4305 @@
-    s16 cell_z;
-    s16 cell_x;
+    s32 cell_z;
+    s32 cell_x;
@@ change 74 near line 4335 @@
+        {
+            u8 axis = (sub->dir >> 1) & 1;
@@ change 75 near line 4336 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = axis;
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 76 near line 4339 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((turn_bit + axis) & 1) * 2) - 1;
@@ change 77 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    if (cell_x == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->x && cell_z == PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->z) {
@@ change 78 near line 4335 @@
+        turn_bit = (PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl)->flags & 0x10) >> 4;
@@ change 79 near line 4335 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+        {
+            u8 heading = sub->dir;
+        if (heading & 1) {
+            step = ((heading >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 80 near line 4335 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+        {
+            s32 heading = sub->dir;
+        if (heading & 1) {
+            step = ((heading >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 81 near line 4304 @@
+    u16 current;
@@ change 82 near line 4335 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+        current = sub->dir;
+        if (current & 1) {
+            step = ((current >> 1) & 1);
+            cell_z = cell_z - 65;
+            sub->f18 = cell_z + (((turn_bit + step + 1) & 1) * 2);
@@ change 83 near line 4339 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((turn_bit + ((current >> 1) & 1)) & 1) * 2) - 1;
@@ change 84 near line 4304 @@
+    const RouteWaypoint *point;
@@ change 85 near line 4326 @@
-    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
-        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
+    point = PS1_P(RouteWaypoint, sub->idx * sizeof(RouteWaypoint) + sub->tbl);
+    if (cell_x == point->x && cell_z == point->z) {
+        turn_bit = (point->flags & 0x10) >> 4;
@@ change 86 near line 4304 @@
+    s32 current;
```

## P014 Stg_scene_phase_step

`src/ovl/st02/text.c`, 360 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| cached-screen-pair | Full | 62 / 2885 / 348 | 1, 2, 3, 4, 5, 6 |
| display-setup-and-add | Full | 46 / 1825 / 352 | 7, 8, 9, 3, 10, 11, 6 |
| effect-before-phase | Full | 61 / 3015 / 356 | 12, 2, 3, 13, 14, 6 |
| full-address | Full | 31 / 1550 / 360 | 9, 3, 15, 11, 6 |
| ordinary-cached-screen-pair | Normal | 62 / 2885 / 348 | 1, 2, 3, 4, 5, 6 |
| ordinary-display-setup-and-add | Normal | 46 / 1825 / 352 | 7, 8, 9, 3, 10, 11, 6 |
| ordinary-effect-before-phase | Normal | 61 / 3015 / 356 | 12, 2, 3, 13, 14, 6 |
| ordinary-full-address | Normal | 31 / 1550 / 360 | 9, 3, 15, 11, 6 |
| ordinary-paired-increments | Normal | 60 / 3005 / 356 | 1, 2, 3, 16, 17, 6 |
| ordinary-phase-after-left | Normal | 60 / 3005 / 356 | 18, 2, 3, 19, 20, 6 |
| ordinary-phase-ahead-of-adds | Normal | 50 / 2090 / 344 | 7, 8, 9, 3, 21, 22, 6 |
| ordinary-phase-between-adds | Normal | 44 / 1805 / 352 | 7, 8, 9, 3, 23, 20, 6 |
| ordinary-phase-first | Normal | 62 / 2885 / 348 | 18, 2, 3, 21, 24, 6 |
| ordinary-phase-store-early | Normal | 28 / 1330 / 360 | 9, 3, 25, 26, 27, 6 |
| ordinary-read-then-update | Normal | 62 / 2885 / 348 | 1, 2, 3, 28, 29, 6 |
| ordinary-scene-clock-and-owner | Normal | 47 / 2215 / 352 | 7, 8, 2, 3, 10, 11, 6 |
| ordinary-snapshot-at-first-load | Normal | 44 / 1805 / 352 | 30, 8, 9, 3, 31, 32, 6 |
| ordinary-snapshot-phase | Normal | 27 / 1515 / 360 | 33, 9, 3, 34, 32, 6 |
| ordinary-stage-registers | Normal | 62 / 2885 / 348 | 1, 2, 3, 21, 35, 6 |
| ordinary-typed-effect | Normal | 61 / 3015 / 356 | 18, 2, 3, 36, 11, 6 |
| paired-increments | Full | 60 / 3005 / 356 | 1, 2, 3, 16, 17, 6 |
| phase-after-left | Full | 60 / 3005 / 356 | 18, 2, 3, 19, 20, 6 |
| phase-ahead-of-adds | Full | 50 / 2090 / 344 | 7, 8, 9, 3, 21, 22, 6 |
| phase-between-adds | Full | 44 / 1805 / 352 | 7, 8, 9, 3, 23, 20, 6 |
| phase-first | Full | 62 / 2885 / 348 | 18, 2, 3, 21, 24, 6 |
| phase-store-early | Full | 28 / 1330 / 360 | 9, 3, 25, 26, 27, 6 |
| read-then-update | Full | 62 / 2885 / 348 | 1, 2, 3, 28, 29, 6 |
| scene-clock-and-owner | Full | 47 / 2215 / 352 | 7, 8, 2, 3, 10, 11, 6 |
| snapshot-at-first-load | Full | 44 / 1805 / 352 | 30, 8, 9, 3, 31, 32, 6 |
| snapshot-phase | Full | 27 / 1515 / 360 | 33, 9, 3, 34, 32, 6 |
| stage-registers | Full | 62 / 2885 / 348 | 1, 2, 3, 21, 35, 6 |
| typed-effect | Full | 61 / 3015 / 356 | 18, 2, 3, 36, 11, 6 |

```diff
@@ change 1 near line 250 @@
-    s32 *display_y;
+    u32 left, right;
@@ change 2 near line 258 @@
-        rec = PS1_P(StgRec, *(u32 *)((u8 *)scene + 0x30));
+        rec = PS1_P(StgRec, ((StgRec *)scene)->f30);
@@ change 3 near line 267 @@
-        PS1_P(StgRec, D_8010A5D4)->f0D = 1;
+        PS1_P(StgFx, D_8010A5D4)->f0D = 1;
@@ change 4 near line 271 @@
-        display_y = &D_800BBA98;
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
+        left = D_800BBA98;
+        right = D_800BBAD0;
@@ change 5 near line 275 @@
-        *(u16 *)((u8 *)PS1_P(StgRec, D_8010A5D4) + 0x1E) = phase >> 16;
+        D_800BBA98 = left - 0x15555;
+        D_800BBAD0 = right - 0x15555;
+        PS1_P(StgFx, D_8010A5D4)->f1E = phase >> 16;
@@ change 6 near line 279 @@
-        D_8010A5F0 = ((StgRec *)scene)->f10 * 96 / 180;
+        D_8010A5F0 = (s32)((u32)((StgRec *)scene)->f10 * 96) / 180;
@@ change 7 near line 250 @@
-    s32 *display_y;
+    s32 *display_y = &D_800BBA98;
@@ change 8 near line 256 @@
-        D_800BBA98 = 0xF00000;
+        *display_y = 0xF00000;
@@ change 9 near line 258 @@
-        rec = PS1_P(StgRec, *(u32 *)((u8 *)scene + 0x30));
+        rec = PS1_P(StgRec, *PS1_P(u32, PS1_A(scene) + 0x30));
@@ change 10 near line 271 @@
-        display_y = &D_800BBA98;
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
+        *display_y -= 0x15555u;
+        D_800BBAD0 -= 0x15555u;
@@ change 11 near line 275 @@
-        *(u16 *)((u8 *)PS1_P(StgRec, D_8010A5D4) + 0x1E) = phase >> 16;
+        PS1_P(StgFx, D_8010A5D4)->f1E = phase >> 16;
@@ change 12 near line 250 @@
-    s32 *display_y;
+    StgFx *effect;
@@ change 13 near line 271 @@
-        display_y = &D_800BBA98;
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
+        D_800BBA98 -= 0x15555u;
+        effect = PS1_P(StgFx, D_8010A5D4);
+        D_800BBAD0 -= 0x15555u;
@@ change 14 near line 275 @@
-        *(u16 *)((u8 *)PS1_P(StgRec, D_8010A5D4) + 0x1E) = phase >> 16;
+        effect->f1E = phase >> 16;
@@ change 15 near line 272 @@
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
+        *display_y -= 0x15555u;
+        D_800BBAD0 -= 0x15555u;
@@ change 16 near line 271 @@
-        display_y = &D_800BBA98;
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
+        left = D_800BBA98;
+        right = D_800BBAD0;
+        D_800BBA98 = left - 0x15555;
@@ change 17 near line 275 @@
-        *(u16 *)((u8 *)PS1_P(StgRec, D_8010A5D4) + 0x1E) = phase >> 16;
+        D_800BBAD0 = right - 0x15555;
+        PS1_P(StgFx, D_8010A5D4)->f1E = phase >> 16;
@@ change 18 near line 250 @@
-    s32 *display_y;
@@ change 19 near line 271 @@
-        display_y = &D_800BBA98;
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
+        D_800BBA98 -= 0x15555u;
@@ change 20 near line 275 @@
-        *(u16 *)((u8 *)PS1_P(StgRec, D_8010A5D4) + 0x1E) = phase >> 16;
+        D_800BBAD0 -= 0x15555u;
+        PS1_P(StgFx, D_8010A5D4)->f1E = phase >> 16;
@@ change 21 near line 271 @@
-        display_y = &D_800BBA98;
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
@@ change 22 near line 275 @@
-        *(u16 *)((u8 *)PS1_P(StgRec, D_8010A5D4) + 0x1E) = phase >> 16;
+        *display_y -= 0x15555u;
+        D_800BBAD0 -= 0x15555u;
+        PS1_P(StgFx, D_8010A5D4)->f1E = phase >> 16;
@@ change 23 near line 271 @@
-        display_y = &D_800BBA98;
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
+        *display_y -= 0x15555u;
@@ change 24 near line 275 @@
-        *(u16 *)((u8 *)PS1_P(StgRec, D_8010A5D4) + 0x1E) = phase >> 16;
+        D_800BBA98 -= 0x15555u;
+        D_800BBAD0 -= 0x15555u;
+        PS1_P(StgFx, D_8010A5D4)->f1E = phase >> 16;
@@ change 25 near line 272 @@
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
+        *display_y -= 0x15555u;
@@ change 26 near line 275 @@
-        *(u16 *)((u8 *)PS1_P(StgRec, D_8010A5D4) + 0x1E) = phase >> 16;
@@ change 27 near line 277 @@
+        D_800BBAD0 -= 0x15555u;
+        PS1_P(StgFx, D_8010A5D4)->f1E = phase >> 16;
@@ change 28 near line 271 @@
-        display_y = &D_800BBA98;
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
+        left = D_800BBA98;
@@ change 29 near line 275 @@
-        *(u16 *)((u8 *)PS1_P(StgRec, D_8010A5D4) + 0x1E) = phase >> 16;
+        D_800BBA98 = left - 0x15555;
+        right = D_800BBAD0;
+        D_800BBAD0 = right - 0x15555;
+        PS1_P(StgFx, D_8010A5D4)->f1E = phase >> 16;
@@ change 30 near line 249 @@
-    u32 phase;
-    s32 *display_y;
+    u32 phase, next_y;
+    s32 *display_y = &D_800BBA98;
@@ change 31 near line 271 @@
-        display_y = &D_800BBA98;
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
+        next_y = (u32)*display_y - 0x15555u;
@@ change 32 near line 275 @@
-        *(u16 *)((u8 *)PS1_P(StgRec, D_8010A5D4) + 0x1E) = phase >> 16;
+        *display_y = next_y;
+        D_800BBAD0 -= 0x15555u;
+        PS1_P(StgFx, D_8010A5D4)->f1E = phase >> 16;
@@ change 33 near line 249 @@
-    u32 phase;
+    u32 phase, next_y;
@@ change 34 near line 272 @@
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
+        next_y = (u32)*display_y - 0x15555u;
@@ change 35 near line 275 @@
-        *(u16 *)((u8 *)PS1_P(StgRec, D_8010A5D4) + 0x1E) = phase >> 16;
+        left = D_800BBA98;
+        D_800BBA98 = left - 0x15555;
+        right = D_800BBAD0;
+        D_800BBAD0 = right - 0x15555;
+        PS1_P(StgFx, D_8010A5D4)->f1E = phase >> 16;
@@ change 36 near line 271 @@
-        display_y = &D_800BBA98;
-        *display_y += (s32)0xFFFEAAAB;
-        D_800BBAD0 += (s32)0xFFFEAAAB;
+        D_800BBA98 -= 0x15555u;
+        D_800BBAD0 -= 0x15555u;
```

## P030 St05_step_tossed_bounce

`src/ovl/st05/text_80116F7C.c`, 784 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| axis-registers | Full | 12 / 755 / 796 | 1, 2 |
| component-view | Full | 41 / 1887 / 812 | 3, 4 |
| division-with-floor | Full | 24 / 2130 / 852 | 5 |
| explicit-signed-sum | Full | 12 / 755 / 796 | 6 |
| fixed-velocity-to-quarter | Full | 0 / 0 / 784 | 7, 8 |
| formlint-widths-and-casts | Full | 0 / 0 / 784 | 9, 10, 11, 12, 13 |
| halfwords-first | Full | 12 / 755 / 796 | 1, 14, 15 |
| inline-quarter | Full | 12 / 765 / 796 | 16, 8 |
| interleaved | Full | 12 / 755 / 796 | 1, 17, 18 |
| later-velocity-argument | Normal | 9 / 605 / 784 | 19, 20, 21 |
| load-prior-to-rise | Full | 12 / 755 / 796 | 1, 17, 22 |
| motion-velocity | Full | 42 / 1722 / 812 | 3, 23 |
| multiply-high | Full | 4 / 20 / 784 | 24 |
| normal-first-shipment-fix | Normal | 0 / 0 / 784 | 25, 9, 10, 11, 12, 13, 26 |
| one-at-a-time | Full | 12 / 755 / 796 | 1, 27 |
| ps1-vertical-after-init | Normal | 23 / 1255 / 776 | 28, 29, 21 |
| q12-existing-order | Normal | 0 / 0 / 784 | 21 |
| quarter-mask-exact | Full | 12 / 765 / 796 | 30 |
| quarter-masked-input | Full | 17 / 1520 / 828 | 31 |
| quarter-negative-complement | Full | 28 / 2340 / 860 | 32 |
| quarter-signed-long | Full | 12 / 765 / 796 | 33 |
| quarter-whole-velocity | Full | 12 / 765 / 796 | 34 |
| reset-counter-first | Normal | 9 / 605 / 784 | 35, 36, 21 |
| sample-table-s16 | Normal | 0 / 0 / 784 | 37, 38, 39, 40, 21, 41 |
| sample-table-s32 | Normal | 0 / 0 / 784 | 37, 42, 39, 40, 21, 43 |
| sample-table-u16 | Normal | 0 / 0 / 784 | 37, 44, 39, 40, 21, 45 |
| shared-fixed-init | Normal | 19 / 640 / 780 | 19, 46, 21 |
| signed-floor-quarter | Full | 39 / 2453 / 864 | 47 |
| signed-quotient | Full | 23 / 1253 / 820 | 48 |
| table-after-count | Normal | 3 / 65 / 784 | 49, 50, 21 |
| translated-vertical | Normal | 9 / 605 / 784 | 19, 29, 21 |
| two-halvings | Full | 12 / 765 / 796 | 51 |
| typed-velocity | Normal | 41 / 1937 / 800 | 52, 19, 53, 21, 54 |
| velocity-pointer | Full | 43 / 2287 / 812 | 3, 4, 54 |
| vertical-after-gravity | Normal | 10 / 170 / 784 | 55, 56, 21 |
| vertical-after-init | Normal | 9 / 605 / 784 | 19, 57, 21 |
| xz-fixed-coefficient | Full | 0 / 0 / 784 | 58 |
| xz-signed-components | Full | 12 / 765 / 796 | 59 |

```diff
@@ change 1 near line 1301 @@
+    s32 dx, dz;
@@ change 2 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            dz = rec->f48;
+            dx = rec->f44;
+            rec->f48 = dz >> 2;
+            rec->f44 = dx >> 2;
@@ change 3 near line 1301 @@
+    SVECTOR *velocity = PS1_P(SVECTOR, PS1_A(rec) + 0x44);
@@ change 4 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            velocity->vz = velocity->vz >> 2;
+            velocity->vx = velocity->vx >> 2;
@@ change 5 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f48 = (rec->f48 < 0 ? (s32)rec->f48 - 3 : (s32)rec->f48) / 4;
+            rec->f44 = (rec->f44 < 0 ? (s32)rec->f44 - 3 : (s32)rec->f44) / 4;
@@ change 6 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f48 = ((s32)rec->f48 >> 1) >> 1;
+            rec->f44 = ((s32)rec->f44 >> 1) >> 1;
@@ change 7 near line 1298 @@
+static inline int quarter_velocity(int value) { return (value * 0x4000) >> 16; }
@@ change 8 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f44 = quarter_velocity(rec->f44);
+            rec->f48 = quarter_velocity(rec->f48);
@@ change 9 near line 1298 @@
-    s16 vertical;
+    s32 vertical;
@@ change 10 near line 1300 @@
-    s8 count;
+    s32 count;
@@ change 11 near line 1307 @@
-        rec->f48 = (s16)(-(rcos(pl->rot.y) * 1024) >> 12);
-        rec->f44 = (s16)(-(rsin(pl->rot.y) * 1024) >> 12);
+        rec->f48 = (-(rcos(pl->rot.y) * 1024) >> 12);
+        rec->f44 = (-(rsin(pl->rot.y) * 1024) >> 12);
@@ change 12 near line 1327 @@
-        rec->f54 = (s16)((u16)rec->f54 + 0x200);
-        rec->f56 = (s16)((u16)rec->f56 + 0x100);
+        rec->f54 = ((u16)rec->f54 + 0x200);
+        rec->f56 = ((u16)rec->f56 + 0x100);
@@ change 13 near line 1333 @@
-        rec->f46 = (s16)((u16)rec->f46 + (u16)rec->f4E);
+        rec->f46 = ((u16)rec->f46 + (u16)rec->f4E);
@@ change 14 near line 1357 @@
+            dz = rec->f48;
+            dx = rec->f44;
@@ change 15 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f48 = dz >> 2;
+            rec->f44 = dx >> 2;
@@ change 16 near line 1298 @@
+static inline int quarter_velocity(int value) { return value >> 2; }
@@ change 17 near line 1357 @@
+            dz = rec->f48;
@@ change 18 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f48 = dz >> 2;
+            dx = rec->f44;
+            rec->f44 = dx >> 2;
@@ change 19 near line 1310 @@
-        rec->f46 = D_801318B8[0];
@@ change 20 near line 1313 @@
-        rec->f0F++;
+        rec->f46 = *(s16 *)D_801318B8;
+        ++rec->f0F;
@@ change 21 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f44 = (rec->f44 * 1024) >> 12;
+            rec->f48 = (rec->f48 * 1024) >> 12;
@@ change 22 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            dx = rec->f44;
+            rec->f48 = dz >> 2;
+            rec->f44 = dx >> 2;
@@ change 23 near line 1357 @@
-            rec->f46 = *PS1_P(s16, PS1_A(D_801318B8) + (u32)((s32)(s8)rec->f0E * 2));
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            velocity->vy = *PS1_P(s16, PS1_A(D_801318B8) + (u32)((s32)(s8)rec->f0E * 2));
+            velocity->vz = velocity->vz >> 2;
+            velocity->vx = velocity->vx >> 2;
@@ change 24 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f48 = ((s32)rec->f48 * 0x4000) >> 16;
+            rec->f44 = ((s32)rec->f44 * 0x4000) >> 16;
@@ change 25 near line 1296 @@
+#if 1
@@ change 26 near line 1378 @@
+#else
+INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_80116F7C", St05_step_tossed_bounce);
+#endif
@@ change 27 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            dz = rec->f48;
+            rec->f48 = dz >> 2;
+            dx = rec->f44;
+            rec->f44 = dx >> 2;
@@ change 28 near line 1308 @@
-        rec->f48 = (s16)(-(rcos(pl->rot.y) * 1024) >> 12);
-        rec->f44 = (s16)(-(rsin(pl->rot.y) * 1024) >> 12);
-        rec->f46 = D_801318B8[0];
+        rec->f48 = (-rcos(pl->rot.y) * 1024) >> 12;
+        rec->f44 = (-rsin(pl->rot.y) * 1024) >> 12;
@@ change 29 near line 1313 @@
+        rec->f46 = *PS1_P(s16, PS1_A(D_801318B8));
@@ change 30 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f44 = ((u32)((s32)rec->f44 >> 2) & 0xffff);
+            rec->f48 = ((u32)((s32)rec->f48 >> 2) & 0xffff);
@@ change 31 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f44 = (rec->f44 & ~3) / 4;
+            rec->f48 = (rec->f48 & ~3) / 4;
@@ change 32 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f44 = rec->f44 >= 0 ? rec->f44 / 4 : ~((~(s32)rec->f44) / 4);
+            rec->f48 = rec->f48 >= 0 ? rec->f48 / 4 : ~((~(s32)rec->f48) / 4);
@@ change 33 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f44 = (long)rec->f44 >> 2;
+            rec->f48 = (long)rec->f48 >> 2;
@@ change 34 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f44 = (int)((long long)rec->f44 >> 2);
+            rec->f48 = (int)((long long)rec->f48 >> 2);
@@ change 35 near line 1310 @@
+        rec->f0E = 0;
+        rec->f4E = 0x80;
@@ change 36 near line 1311 @@
-        rec->f4E = 0x80;
-        rec->f0E = 0;
@@ change 37 near line 1295 @@
-#ifdef NON_MATCHING
+#if 1
@@ change 38 near line 1300 @@
+    s16 vertical;
@@ change 39 near line 1310 @@
-        rec->f46 = D_801318B8[0];
+        vertical = D_801318B8[0];
@@ change 40 near line 1313 @@
+        rec->f46 = vertical;
@@ change 41 near line 1466 @@
+    s16 vertical;
@@ change 42 near line 1300 @@
+    s32 vertical;
@@ change 43 near line 1466 @@
+    s32 vertical;
@@ change 44 near line 1300 @@
+    u16 vertical;
@@ change 45 near line 1466 @@
+    u16 vertical;
@@ change 46 near line 1313 @@
-        rec->f0F++;
+        rec->f46 = (s16)D_801318B8[0];
+        rec->f0F = 1;
@@ change 47 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f44 = (rec->f44 < 0 && (rec->f44 & 3) ? rec->f44 / 4 - 1 : rec->f44 / 4);
+            rec->f48 = (rec->f48 < 0 && (rec->f48 & 3) ? rec->f48 / 4 - 1 : rec->f48 / 4);
@@ change 48 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f48 = ((s32)rec->f48 - ((u16)rec->f48 & 3)) / 4;
+            rec->f44 = ((s32)rec->f44 - ((u16)rec->f44 & 3)) / 4;
@@ change 49 near line 1310 @@
+        rec->f0E = 0;
@@ change 50 near line 1312 @@
-        rec->f0E = 0;
@@ change 51 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f44 = ((s32)rec->f44 >> 1) >> 1;
+            rec->f48 = ((s32)rec->f48 >> 1) >> 1;
@@ change 52 near line 1300 @@
+    SVECTOR *velocity = PS1_P(SVECTOR, PS1_A(rec) + 0x44);
@@ change 53 near line 1313 @@
+        velocity->vy = D_801318B8[0];
@@ change 54 near line 1370 @@
-        Contact_reflect_speed(PS1_P(SVECTOR, PS1_A(rec) + 0x44), hit);
+        Contact_reflect_speed(velocity, hit);
@@ change 55 near line 1310 @@
+        rec->f4E = 0x80;
@@ change 56 near line 1311 @@
-        rec->f4E = 0x80;
@@ change 57 near line 1313 @@
+        rec->f46 = D_801318B8[0];
@@ change 58 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f44 = ((s32)rec->f44 * 0x4000) >> 16;
+            rec->f48 = ((s32)rec->f48 * 0x4000) >> 16;
@@ change 59 near line 1358 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f44 = (s32)rec->f44 >> 2;
+            rec->f48 = (s32)rec->f48 >> 2;
```

## P007 Stg_jump_toward_player_step

`src/ovl/st00/text_8010A9C8.c`, 836 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| contact-path | Full | 44 / 246 / 836 | 1, 2, 3, 4, 5 |
| copied-arguments | Full | 59 / 1304 / 812 | 1, 6, 7, 8 |
| ordinary-contact-path | Normal | 35 / 196 / 836 | 1, 2, 3, 4, 5 |
| ordinary-copied-arguments | Normal | 61 / 1309 / 812 | 1, 6, 7, 8 |
| ordinary-position-arguments | Normal | 35 / 196 / 836 | 1, 2, 3, 4 |
| ordinary-rotation-in-member | Normal | 42 / 581 / 836 | 1, 9, 10, 4 |
| ordinary-saved-player | Normal | 52 / 2631 / 836 | 1, 11, 3, 4 |
| ordinary-separate-velocity | Normal | 38 / 466 / 836 | 1, 2, 3, 4, 12 |
| ordinary-signed-rotation | Normal | 35 / 196 / 836 | 1, 13, 2, 3, 4 |
| ordinary-tail-count | Normal | 39 / 501 / 840 | 1, 2, 3, 4, 14 |
| position-arguments | Full | 44 / 246 / 836 | 1, 2, 3, 4 |
| rotation-in-member | Full | 50 / 626 / 836 | 1, 9, 10, 4 |
| saved-player | Full | 59 / 2671 / 836 | 1, 11, 3, 4 |
| separate-velocity | Full | 47 / 516 / 836 | 1, 2, 3, 4, 12 |
| signed-rotation | Full | 44 / 246 / 836 | 1, 13, 2, 3, 4 |
| tail-count | Full | 46 / 541 / 840 | 1, 2, 3, 4, 14 |

```diff
@@ change 1 near line 3128 @@
+    SVECTOR *actor_pos;
@@ change 2 near line 3137 @@
-        D_801224CC = *PS1_P(StgPos32, PS1_A(D_800B51CC));
-        plpos = (SVECTOR *)&pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14);
+        D_801224CC = pl->fix;
+        plpos = PS1_P(SVECTOR, PS1_A(&pl->pos));
+        actor_pos = PS1_P(SVECTOR, PS1_A(&rec->pos));
@@ change 3 near line 3143 @@
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        pl->rot.y = Bearing_between_svec(plpos, actor_pos);
@@ change 4 near line 3149 @@
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
+        rec->f56 = Bearing_between_svec(actor_pos, plpos);
@@ change 5 near line 3168 @@
-        if ((func_8004B414((u8 *)rec) & 0x3F00) == 0 && (tail->f14 & 0x02000000) == 0) {
-            break;
-        }
+        if (func_8004B414((u8 *)rec) & 0x3F00) goto landed;
+        if (!(tail->f14 & 0x02000000)) break;
+    landed:
@@ change 6 near line 3137 @@
-        D_801224CC = *PS1_P(StgPos32, PS1_A(D_800B51CC));
-        plpos = (SVECTOR *)&pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14);
+        D_801224CC = pl->fix;
@@ change 7 near line 3143 @@
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        pl->rot.y = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(pl->pos), PS1_STGPOS_VECTOR_ARG(rec->pos));
@@ change 8 near line 3149 @@
-        rec->f56 = Bearing_between_svec((SVECTOR *)mypos, plpos);
+        rec->f56 = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(pl->pos));
@@ change 9 near line 3137 @@
-        D_801224CC = *PS1_P(StgPos32, PS1_A(D_800B51CC));
-        plpos = (SVECTOR *)&pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14);
-        rot = pl->rot.y;
+        D_801224CC = pl->fix;
+        plpos = PS1_P(SVECTOR, PS1_A(&pl->pos));
+        actor_pos = PS1_P(SVECTOR, PS1_A(&rec->pos));
@@ change 10 near line 3143 @@
-        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, (SVECTOR *)mypos);
+        rot = pl->rot.y;
+        pl->rot.y = Bearing_between_svec(plpos, actor_pos);
@@ change 11 near line 3137 @@
-        D_801224CC = *PS1_P(StgPos32, PS1_A(D_800B51CC));
-        plpos = (SVECTOR *)&pl->pos;
-        mypos = (StgFx *)((u8 *)rec + 0x14);
+        D_801224CC.x = pl->fix.x; D_801224CC.y = pl->fix.y; D_801224CC.z = pl->fix.z;
+        plpos = PS1_P(SVECTOR, PS1_A(&pl->pos));
+        actor_pos = PS1_P(SVECTOR, PS1_A(&rec->pos));
@@ change 12 near line 3161 @@
-        rec->f46 = (0x10 - t) * 2;
+        rec->f46 = 32 - t * 2;
@@ change 13 near line 3129 @@
-    u16 rot;
+    s16 rot;
@@ change 14 near line 3159 @@
-        t = tail->f04 - 1;
-        tail->f04 = t;
+        t = --tail->f04;
```

## P021 Stg_face_near_obj_step

`src/ovl/st03/text_8010CD68.c`, 192 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| angle-at-tail-layout | Full | 1 / 100 / 188 | 1, 2, 3, 4, 5 |
| ordinary-angle-at-tail-layout | Normal | 2 / 105 / 188 | 1, 2, 3, 4, 5 |
| ordinary-separate-target-view-layout | Normal | 8 / 330 / 188 | 1, 6, 7 |
| ordinary-tail-before-state-layout | Normal | 2 / 105 / 188 | 1, 2, 5 |
| ordinary-translated-tail-layout | Normal | 2 / 105 / 188 | 1, 8, 5 |
| separate-target-view-layout | Full | 7 / 325 / 188 | 1, 6, 7 |
| tail-before-state-layout | Full | 1 / 100 / 188 | 1, 2, 5 |
| translated-tail-layout | Full | 1 / 100 / 188 | 1, 8, 5 |

```diff
@@ change 1 near line 490 @@
+typedef struct { StgSub sub; u8 pad08[4]; StgPos target; } ApproachTail;
+PS1_LAYOUT(ApproachTail, 0x14);
@@ change 2 near line 492 @@
+    ApproachTail *tail = (ApproachTail *)((u8 *)rec + 0x348);
@@ change 3 near line 496 @@
-    switch (state) {
+    switch (state & 255) {
@@ change 4 near line 498 @@
-        rec->state++;
+        rec->state = state + 1;
@@ change 5 near line 508 @@
-    rec->f354 = target->pos;
-    turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&rec->f354, rec->f56, rec->f64);
+    tail->target = target->pos;
+    turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(tail->target), rec->f56, rec->f64);
@@ change 6 near line 492 @@
+    ApproachTail *tail = (ApproachTail *)((u8 *)rec + 0x348);
+    StgPos *dest = &tail->target;
@@ change 7 near line 508 @@
-    rec->f354 = target->pos;
-    turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&rec->f354, rec->f56, rec->f64);
+    *dest = target->pos;
+    turn = func_80031BEC(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(*dest), rec->f56, rec->f64);
@@ change 8 near line 492 @@
+    ApproachTail *tail = PS1_P(ApproachTail, PS1_A(rec) + 0x348);
```

## P033 Stg_landing_sequence_step

`src/ovl/st05/text_8011A194.c`, 792 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| case-tail-return | Full | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18 |
| case4-posture-before-y | Normal | 19 / 580 / 792 | 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 20, 12, 13, 14, 15, 16, 21, 18 |
| case6-pitch-scope | Normal | 19 / 580 / 792 | 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 22, 23, 24, 12, 13, 14, 25, 26, 21, 18 |
| center-at-use | Normal | 4 / 70 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 28, 23, 29, 12, 13, 14, 30, 21, 18 |
| common-landing-height | Full | 19 / 580 / 792 | 1, 31, 3, 4, 5, 6, 7, 9, 32, 22, 23, 33, 34, 12, 14, 35, 36, 37, 18 |
| complete-fixed-position | Full | 23 / 705 / 800 | 1, 3, 4, 5, 6, 38, 9, 10, 39, 40, 12, 14, 41, 18 |
| component-storage | Full | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 42, 9, 10, 43, 12, 44, 14, 15, 16, 45, 18 |
| effect-reload-s16-post-state | Full | 27 / 1223 / 792 | 1, 46, 3, 4, 5, 6, 38, 9, 10, 47, 12, 14, 35, 36, 37, 18 |
| effect-reload-s16-post-z | Full | 27 / 1223 / 792 | 1, 46, 3, 4, 5, 6, 38, 9, 10, 48, 12, 14, 35, 36, 37, 18 |
| effect-reload-s16-pre-x | Full | 27 / 1223 / 792 | 1, 46, 3, 4, 5, 6, 38, 9, 10, 49, 12, 14, 35, 36, 37, 18 |
| effect-reload-s16-pre-z | Full | 27 / 1223 / 792 | 1, 46, 3, 4, 5, 6, 38, 9, 10, 50, 12, 14, 35, 36, 37, 18 |
| effect-reload-s32-post-state | Full | 20 / 780 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 47, 12, 14, 35, 36, 37, 18 |
| effect-reload-s32-post-z | Full | 20 / 780 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 48, 12, 14, 35, 36, 37, 18 |
| effect-reload-s32-pre-x | Full | 20 / 780 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 49, 12, 14, 35, 36, 37, 18 |
| effect-reload-s32-pre-z | Full | 20 / 780 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 50, 12, 14, 35, 36, 37, 18 |
| fall-through-height | Full | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 25, 26, 21, 18 |
| fixed-x-before-state | Full | 20 / 440 / 788 | 1, 3, 4, 5, 6, 7, 9, 32, 51, 23, 52, 34, 12, 14, 18 |
| fixed-z-before-flags | Full | 20 / 440 / 788 | 1, 3, 4, 5, 6, 7, 9, 32, 22, 53, 54, 34, 12, 14, 18 |
| halfword-result | Full | 26 / 1023 / 792 | 1, 55, 3, 4, 5, 6, 7, 8, 9, 10, 56, 12, 13, 14, 15, 16, 21, 18 |
| height-at-each-exit | Full | 24 / 700 / 800 | 1, 3, 4, 5, 6, 38, 9, 10, 57, 12, 14, 41, 18 |
| height-at-pose | Normal | 4 / 70 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 58, 23, 24, 12, 13, 14, 30, 21, 18 |
| height-clamped | Full | 18 / 725 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 48, 12, 14, 35, 59, 37, 18 |
| height-early | Full | 17 / 715 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 60, 12, 14, 59, 37, 18 |
| height-from-view | Normal | 46 / 2083 / 824 | 1, 61, 3, 4, 5, 6, 7, 8, 9, 10, 22, 23, 62, 12, 13, 14, 63, 64, 21, 18 |
| height-with-z | Full | 17 / 715 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 50, 12, 14, 59, 37, 18 |
| helper-ground-height | Normal | 29 / 965 / 800 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 22, 23, 24, 12, 13, 14, 65, 21, 18 |
| helper-position-height | Normal | 4 / 70 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 22, 23, 24, 12, 13, 14, 30, 21, 18 |
| last-pos-y | Full | 17 / 715 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 66, 67, 48, 12, 14, 59, 37, 18 |
| load-before-state | Full | 17 / 715 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 68, 67, 12, 14, 59, 37, 18 |
| loaded-axis-pair | Full | 17 / 715 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 66, 69, 12, 14, 59, 37, 18 |
| no-parked-counter | Full | 32 / 725 / 788 | 1, 3, 4, 5, 6, 7, 9, 32, 22, 23, 70, 34, 12, 71, 72, 14, 18 |
| normal-height | Full | 17 / 715 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 48, 12, 14, 59, 37, 18 |
| ordered-phase | Normal | 4 / 70 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 73, 24, 12, 13, 14, 30, 21, 18 |
| ordered-x | Normal | 4 / 210 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 74, 23, 24, 12, 13, 14, 30, 21, 18 |
| ordered-x-and-phase | Normal | 4 / 210 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 75, 24, 12, 13, 14, 30, 21, 18 |
| ordinary-case-tail-return | Normal | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18 |
| ordinary-common-landing-height | Normal | 19 / 580 / 792 | 1, 31, 3, 4, 5, 6, 7, 9, 32, 22, 23, 33, 34, 12, 14, 35, 36, 37, 18 |
| ordinary-complete-fixed-position | Normal | 23 / 705 / 800 | 1, 3, 4, 5, 6, 38, 9, 10, 39, 40, 12, 14, 41, 18 |
| ordinary-component-storage | Normal | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 42, 9, 10, 43, 12, 44, 14, 15, 16, 45, 18 |
| ordinary-effect-reload-s16-post-state | Normal | 27 / 1223 / 792 | 1, 46, 3, 4, 5, 6, 38, 9, 10, 47, 12, 14, 35, 36, 37, 18 |
| ordinary-effect-reload-s16-post-z | Normal | 27 / 1223 / 792 | 1, 46, 3, 4, 5, 6, 38, 9, 10, 48, 12, 14, 35, 36, 37, 18 |
| ordinary-effect-reload-s16-pre-x | Normal | 27 / 1223 / 792 | 1, 46, 3, 4, 5, 6, 38, 9, 10, 49, 12, 14, 35, 36, 37, 18 |
| ordinary-effect-reload-s16-pre-z | Normal | 27 / 1223 / 792 | 1, 46, 3, 4, 5, 6, 38, 9, 10, 50, 12, 14, 35, 36, 37, 18 |
| ordinary-effect-reload-s32-post-state | Normal | 20 / 780 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 47, 12, 14, 35, 36, 37, 18 |
| ordinary-effect-reload-s32-post-z | Normal | 20 / 780 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 48, 12, 14, 35, 36, 37, 18 |
| ordinary-effect-reload-s32-pre-x | Normal | 20 / 780 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 49, 12, 14, 35, 36, 37, 18 |
| ordinary-effect-reload-s32-pre-z | Normal | 20 / 780 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 50, 12, 14, 35, 36, 37, 18 |
| ordinary-fall-through-height | Normal | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 25, 26, 21, 18 |
| ordinary-fixed-x-before-state | Normal | 20 / 440 / 788 | 1, 3, 4, 5, 6, 7, 9, 32, 51, 23, 52, 34, 12, 14, 18 |
| ordinary-fixed-z-before-flags | Normal | 20 / 440 / 788 | 1, 3, 4, 5, 6, 7, 9, 32, 22, 53, 54, 34, 12, 14, 18 |
| ordinary-halfword-result | Normal | 26 / 1023 / 792 | 1, 55, 3, 4, 5, 6, 7, 8, 9, 10, 56, 12, 13, 14, 15, 16, 21, 18 |
| ordinary-height-at-each-exit | Normal | 24 / 700 / 800 | 1, 3, 4, 5, 6, 38, 9, 10, 57, 12, 14, 41, 18 |
| ordinary-height-clamped | Normal | 18 / 725 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 48, 12, 14, 35, 59, 37, 18 |
| ordinary-height-early | Normal | 17 / 715 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 60, 12, 14, 59, 37, 18 |
| ordinary-height-with-z | Normal | 17 / 715 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 50, 12, 14, 59, 37, 18 |
| ordinary-last-pos-y | Normal | 17 / 715 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 66, 67, 48, 12, 14, 59, 37, 18 |
| ordinary-load-before-state | Normal | 17 / 715 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 68, 67, 12, 14, 59, 37, 18 |
| ordinary-loaded-axis-pair | Normal | 17 / 715 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 66, 69, 12, 14, 59, 37, 18 |
| ordinary-no-parked-counter | Normal | 32 / 725 / 788 | 1, 3, 4, 5, 6, 7, 9, 32, 22, 23, 70, 34, 12, 71, 72, 14, 18 |
| ordinary-normal-height | Normal | 17 / 715 / 792 | 1, 31, 3, 4, 5, 6, 38, 9, 10, 48, 12, 14, 59, 37, 18 |
| ordinary-positive-landing | Normal | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 56, 12, 13, 14, 25, 26, 21, 18 |
| ordinary-shared-pitch | Normal | 17 / 910 / 792 | 1, 3, 4, 5, 6, 38, 9, 10, 76, 12, 14, 77, 78, 18 |
| ordinary-signed-countdown | Normal | 20 / 440 / 788 | 1, 3, 4, 5, 6, 7, 9, 10, 12, 14, 18 |
| ordinary-signed-height-tail | Normal | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 21, 18 |
| ordinary-snap-at-transition | Normal | 19 / 580 / 792 | 1, 31, 3, 4, 5, 6, 7, 9, 32, 22, 23, 79, 34, 12, 14, 35, 36, 37, 18 |
| ordinary-snap-y-before-z | Normal | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 56, 12, 13, 14, 15, 16, 21, 18 |
| ordinary-takeoff-position | Normal | 20 / 440 / 788 | 1, 3, 4, 5, 6, 7, 9, 32, 22, 23, 70, 34, 12, 14, 18 |
| ordinary-typed-landing | Normal | 21 / 640 / 788 | 1, 3, 4, 5, 6, 38, 9, 10, 12, 14, 18 |
| ordinary-typed-xz-values | Normal | 21 / 640 / 788 | 1, 80, 3, 4, 5, 6, 38, 9, 10, 58, 81, 70, 12, 14, 18 |
| ordinary-unsigned-offset-product | Normal | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 82, 9, 10, 83, 12, 84, 14, 15, 16, 85, 18 |
| ordinary-wide-offset-product | Normal | 19 / 580 / 792 | 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 22, 23, 24, 12, 13, 14, 15, 16, 21, 18 |
| phase-after-both-samples | Normal | 4 / 70 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 86, 24, 12, 13, 14, 30, 21, 18 |
| phase-after-x-store | Normal | 4 / 70 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 87, 88, 12, 13, 14, 30, 21, 18 |
| phase-through-common-view | Normal | 7 / 225 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 89, 90, 24, 34, 12, 13, 14, 30, 21, 18 |
| phase-write-only | Normal | 4 / 70 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 73, 24, 12, 13, 14, 30, 21, 18 |
| position-before-posture | Normal | 4 / 70 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 86, 24, 12, 13, 14, 30, 21, 18 |
| positive-landing | Full | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 56, 12, 13, 14, 25, 26, 21, 18 |
| return-height-at-tail | Normal | 34 / 1050 / 796 | 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 22, 23, 24, 12, 13, 14, 15, 91, 18, 92 |
| same-view-xz-phase | Normal | 7 / 420 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 89, 93, 24, 34, 12, 13, 14, 30, 21, 18 |
| sample-before-phase | Normal | 4 / 210 / 792 | 27, 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 75, 24, 12, 13, 14, 30, 21, 18 |
| sample-height | Normal | 35 / 1055 / 800 | 1, 61, 3, 4, 5, 6, 7, 8, 9, 10, 22, 23, 62, 12, 13, 14, 15, 16, 21, 18 |
| sample-horizontal | Normal | 36 / 950 / 796 | 1, 61, 3, 4, 5, 6, 7, 8, 9, 10, 94, 95, 24, 12, 13, 14, 15, 16, 21, 18 |
| sample-position | Normal | 49 / 2483 / 824 | 1, 61, 3, 4, 5, 6, 7, 8, 9, 10, 94, 95, 62, 12, 13, 14, 63, 64, 21, 18 |
| sample-xyz | Normal | 36 / 1340 / 800 | 1, 61, 3, 4, 5, 6, 7, 8, 9, 10, 94, 96, 97, 12, 13, 14, 15, 16, 21, 18 |
| sample-xz-after-state | Normal | 36 / 950 / 796 | 1, 61, 3, 4, 5, 6, 7, 8, 9, 10, 98, 24, 12, 13, 14, 15, 16, 21, 18 |
| separate-position-pointer | Normal | 39 / 1582 / 800 | 1, 99, 3, 4, 5, 6, 7, 8, 9, 10, 94, 95, 62, 12, 13, 14, 63, 64, 21, 18 |
| shared-pitch | Full | 17 / 910 / 792 | 1, 3, 4, 5, 6, 38, 9, 10, 76, 12, 14, 77, 78, 18 |
| signed-countdown | Full | 20 / 440 / 788 | 1, 3, 4, 5, 6, 7, 9, 10, 12, 14, 18 |
| signed-height-tail | Full | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 21, 18 |
| snap-at-transition | Full | 19 / 580 / 792 | 1, 31, 3, 4, 5, 6, 7, 9, 32, 22, 23, 79, 34, 12, 14, 35, 36, 37, 18 |
| snap-y-before-z | Full | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 56, 12, 13, 14, 15, 16, 21, 18 |
| store-x-then-sample-y | Normal | 19 / 580 / 792 | 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 100, 12, 13, 14, 15, 16, 21, 18 |
| store-z-after-sample | Normal | 19 / 580 / 792 | 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 22, 23, 101, 12, 13, 14, 15, 16, 21, 18 |
| takeoff-position | Full | 20 / 440 / 788 | 1, 3, 4, 5, 6, 7, 9, 32, 22, 23, 70, 34, 12, 14, 18 |
| typed-landing | Full | 21 / 640 / 788 | 1, 3, 4, 5, 6, 38, 9, 10, 12, 14, 18 |
| typed-xz-values | Full | 21 / 640 / 788 | 1, 80, 3, 4, 5, 6, 38, 9, 10, 58, 81, 70, 12, 14, 18 |
| unsigned-offset-product | Full | 19 / 580 / 792 | 1, 2, 3, 4, 5, 6, 7, 82, 9, 10, 83, 12, 84, 14, 15, 16, 85, 18 |
| wide-offset-product | Full | 19 / 580 / 792 | 1, 19, 3, 4, 5, 6, 7, 8, 9, 10, 22, 23, 24, 12, 13, 14, 15, 16, 21, 18 |

```diff
@@ change 1 near line 1099 @@
-    u16 *cycle_words;
+    LandingCycle *cycle;
@@ change 2 near line 1102 @@
+    s32 y;
@@ change 3 near line 1104 @@
-    cycle_words = (u16 *)((u8 *)obj + 0x440);
+    cycle = &((LandingActor *)obj)->cycle;
@@ change 4 near line 1111 @@
-            cycle_words[2] = 0x78;
-            cycle_words[0] &= 0xFFEF;
+            cycle->blend = 0x78;
+            cycle->flags &= 0xFFEF;
@@ change 5 near line 1117 @@
-        if (cycle_words[2] & 1) {
+        if (cycle->blend & 1) {
@@ change 6 near line 1120 @@
-        counter = cycle_words[2] - 1;
-        cycle_words[2] = counter;
+        counter = cycle->blend - 1;
+        cycle->blend = counter;
@@ change 7 near line 1123 @@
-            cycle_words[0] |= 0x10;
-        }
-        if (((s16 *)cycle_words)[2] == 0) {
+            cycle->flags |= 0x10;
+        }
+        if ((s16)cycle->blend == 0) {
@@ change 8 near line 1136 @@
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = ((s32)obj->pos.y * 65536);
@@ change 9 near line 1140 @@
-                *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108;
+                ((LandingActor *)obj)->segments[segment].pad = 0x2108;
@@ change 10 near line 1146 @@
-        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
+        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
@@ change 11 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = ((s32)obj->pos.x * 65536);
+        obj->f24 = ((s32)obj->pos.z * 65536);
+        y = obj->pos.y;
@@ change 12 near line 1158 @@
-        cycle_words[0] |= 0x180;
+        cycle->flags |= 0x180;
@@ change 13 near line 1168 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = ((s32)obj->pos.x * 65536);
+        obj->f20 = ((s32)obj->pos.y * 65536);
+        obj->f24 = ((s32)obj->pos.z * 65536);
@@ change 14 near line 1173 @@
-            *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108;
+            ((LandingActor *)obj)->segments[segment].pad = 0x2108;
@@ change 15 near line 1181 @@
-        if (obj->pos.y >= 0) {
+        if ((y = obj->pos.y) < 0) goto set_height;
+        {
@@ change 16 near line 1190 @@
+        y = obj->pos.y;
@@ change 17 near line 1191 @@
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        break;
+        obj->f20 = y * 65536;
+        return;
@@ change 18 near line 1194 @@
-        cycle_words[0] &= 0xFE7F;
+        cycle->flags &= 0xFE7F;
@@ change 19 near line 1102 @@
+    s32 y, x, z;
@@ change 20 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        x = obj->pos.x;
+        z = obj->pos.z;
+        obj->f1C = x * 65536;
+        y = obj->pos.y;
+        obj->f24 = z * 65536;
@@ change 21 near line 1191 @@
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = y * 65536;
@@ change 22 near line 1151 @@
+        x = obj->pos.x;
@@ change 23 near line 1152 @@
+        z = obj->pos.z;
@@ change 24 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = x * 65536;
+        y = obj->pos.y;
+        obj->f24 = z * 65536;
@@ change 25 near line 1181 @@
-        if (obj->pos.y >= 0) {
+        y = obj->pos.y;
+        if (y >= 0) {
@@ change 26 near line 1189 @@
+            y = obj->pos.y;
@@ change 27 near line 1098 @@
+static inline s32 landing_ground_height(StgRec *obj) {
+    s32 y = obj->pos.y;
+    if (y < 0) return y;
+        {
+            obj->pos.y = -1;
+            obj->f48 = 0;
+            obj->f46 = 0;
+            obj->f44 = 0;
+            obj->fAC = 0x13;
+            obj->f09 = 0;
+            St05_spawn_kind3_fx_at_four_points(obj);
+        }
+    return obj->pos.y;
+}
@@ change 28 near line 1151 @@
+        obj->f1C = obj->pos.x * 65536;
@@ change 29 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        y = obj->pos.y;
+        obj->f24 = z * 65536;
@@ change 30 near line 1181 @@
-        if (obj->pos.y >= 0) {
-            obj->pos.y = -1;
-            obj->f48 = 0;
-            obj->f46 = 0;
-            obj->f44 = 0;
-            obj->fAC = 0x13;
-            obj->f09 = 0;
-            St05_spawn_kind3_fx_at_four_points(obj);
-        }
+        obj->f20 = landing_ground_height(obj) * 65536;
+        return;
@@ change 31 near line 1102 @@
+    s32 height;
@@ change 32 near line 1145 @@
-    case 4:
-        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
+    case 4: {
+        s32 x, z;
+        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
@@ change 33 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = (u32)x << 16;
+        height = obj->pos.y;
+        obj->f24 = (u32)z << 16;
@@ change 34 near line 1157 @@
+    }
@@ change 35 near line 1181 @@
-        if (obj->pos.y >= 0) {
+        height = obj->pos.y;
+        if (height >= 0) {
@@ change 36 near line 1189 @@
+            height = obj->pos.y;
@@ change 37 near line 1191 @@
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = (u32)height << 16;
@@ change 38 near line 1123 @@
-            cycle_words[0] |= 0x10;
-        }
-        if (((s16 *)cycle_words)[2] == 0) {
+            cycle->flags |= 0x10;
+        }
+        if (cycle->blend == 0) {
@@ change 39 near line 1155 @@
+        obj->f20 = (u32)(s32)obj->pos.y << 16;
@@ change 40 near line 1156 @@
-        goto set_height;
+        break;
@@ change 41 near line 1190 @@
-    set_height:
@@ change 42 near line 1136 @@
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        ((StgMotionArr *)obj)->fix.values[1] = ((s32)obj->pos.y * 65536);
@@ change 43 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        ((StgMotionArr *)obj)->fix.values[0] = ((s32)obj->pos.x * 65536);
+        ((StgMotionArr *)obj)->fix.values[2] = ((s32)obj->pos.z * 65536);
+        y = obj->pos.y;
@@ change 44 near line 1168 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        ((StgMotionArr *)obj)->fix.values[0] = ((s32)obj->pos.x * 65536);
+        ((StgMotionArr *)obj)->fix.values[1] = ((s32)obj->pos.y * 65536);
+        ((StgMotionArr *)obj)->fix.values[2] = ((s32)obj->pos.z * 65536);
@@ change 45 near line 1191 @@
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        ((StgMotionArr *)obj)->fix.values[1] = y * 65536;
@@ change 46 near line 1102 @@
+    s16 height;
@@ change 47 near line 1152 @@
+        height = obj->pos.y;
@@ change 48 near line 1156 @@
+        height = obj->pos.y;
@@ change 49 near line 1154 @@
+        height = obj->pos.y;
@@ change 50 near line 1155 @@
+        height = obj->pos.y;
@@ change 51 near line 1151 @@
+        x = (u32)(s32)obj->pos.x << 16;
@@ change 52 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = x;
+        obj->f24 = (u32)z << 16;
@@ change 53 near line 1152 @@
+        z = (u32)(s32)obj->pos.z << 16;
@@ change 54 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = (u32)x << 16;
+        obj->f24 = z;
@@ change 55 near line 1102 @@
+    s16 y;
@@ change 56 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = ((s32)obj->pos.x * 65536);
+        y = obj->pos.y;
+        obj->f24 = ((s32)obj->pos.z * 65536);
@@ change 57 near line 1156 @@
-        goto set_height;
+        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        break;
@@ change 58 near line 1150 @@
+        x = obj->pos.x;
@@ change 59 near line 1190 @@
+        height = obj->pos.y;
@@ change 60 near line 1150 @@
+        height = obj->pos.y;
@@ change 61 near line 1102 @@
+    const volatile StgPos *position = &obj->pos;
+    s32 y, x, z;
@@ change 62 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = x * 65536;
+        y = position->y;
+        obj->f24 = z * 65536;
@@ change 63 near line 1181 @@
-        if (obj->pos.y >= 0) {
+        if ((y = position->y) < 0) goto set_height;
+        {
@@ change 64 near line 1190 @@
+        y = position->y;
@@ change 65 near line 1181 @@
-        if (obj->pos.y >= 0) {
-            obj->pos.y = -1;
-            obj->f48 = 0;
-            obj->f46 = 0;
-            obj->f44 = 0;
-            obj->fAC = 0x13;
-            obj->f09 = 0;
-            St05_spawn_kind3_fx_at_four_points(obj);
-        }
+        y = landing_ground_height(obj);
@@ change 66 near line 1151 @@
+        obj->f1C = (u32)(s32)obj->pos.x << 16;
@@ change 67 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
@@ change 68 near line 1151 @@
+        height = obj->pos.y;
+        obj->f1C = (u32)(s32)obj->pos.x << 16;
@@ change 69 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
+        height = obj->pos.y;
@@ change 70 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = (u32)x << 16;
+        obj->f24 = (u32)z << 16;
@@ change 71 near line 1162 @@
-        counter = 1;
@@ change 72 near line 1164 @@
-        obj->state = counter;
+        obj->state = 1;
@@ change 73 near line 1151 @@
-        obj->f09 = 3;
+        x = obj->pos.x;
+        ((volatile StgRec *)obj)->f09 = 3;
+        z = obj->pos.z;
@@ change 74 near line 1151 @@
+        x = ((const volatile StgRec *)obj)->pos.x;
@@ change 75 near line 1151 @@
-        obj->f09 = 3;
+        x = ((const volatile StgRec *)obj)->pos.x;
+        ((volatile StgRec *)obj)->f09 = 3;
+        z = obj->pos.z;
@@ change 76 near line 1156 @@
+        pitch = obj->pos.y;
@@ change 77 near line 1190 @@
+        pitch = obj->pos.y;
@@ change 78 near line 1191 @@
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = (u32)pitch << 16;
@@ change 79 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = (u32)x << 16;
+        obj->f24 = (u32)z << 16;
+        height = obj->pos.y;
@@ change 80 near line 1102 @@
+    s32 x, z;
@@ change 81 near line 1151 @@
+        z = obj->pos.z;
@@ change 82 near line 1136 @@
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = ((s32)obj->pos.y * 65536u);
@@ change 83 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = ((s32)obj->pos.x * 65536u);
+        obj->f24 = ((s32)obj->pos.z * 65536u);
+        y = obj->pos.y;
@@ change 84 near line 1168 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = ((s32)obj->pos.x * 65536u);
+        obj->f20 = ((s32)obj->pos.y * 65536u);
+        obj->f24 = ((s32)obj->pos.z * 65536u);
@@ change 85 near line 1191 @@
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
+        obj->f20 = (u32)y * 65536u;
@@ change 86 near line 1151 @@
+        x = obj->pos.x;
+        z = obj->pos.z;
@@ change 87 near line 1151 @@
-        obj->f09 = 3;
+        x = obj->pos.x;
+        z = obj->pos.z;
@@ change 88 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = x * 65536;
+        obj->f09 = 3;
+        y = obj->pos.y;
+        obj->f24 = z * 65536;
@@ change 89 near line 1145 @@
-    case 4:
-        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
+    case 4: {
+        volatile StgRec *pose = obj;
+        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
@@ change 90 near line 1151 @@
-        obj->f09 = 3;
+        x = pose->pos.x;
+        pose->f09 = 3;
+        z = obj->pos.z;
@@ change 91 near line 1190 @@
-    set_height:
-        obj->f20 = (u32)(s32)obj->pos.y << 16;
-        break;
+        y = obj->pos.y;
+        goto set_height;
@@ change 92 near line 1198 @@
+    return;
+set_height:
+    obj->f20 = y * 65536;
@@ change 93 near line 1151 @@
-        obj->f09 = 3;
+        x = pose->pos.x;
+        pose->f09 = 3;
+        z = pose->pos.z;
@@ change 94 near line 1151 @@
+        x = position->x;
@@ change 95 near line 1152 @@
+        z = position->z;
@@ change 96 near line 1152 @@
+        y = position->y;
+        z = position->z;
@@ change 97 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = x * 65536;
+        obj->f24 = z * 65536;
@@ change 98 near line 1152 @@
+        x = position->x;
+        z = position->z;
@@ change 99 near line 1102 @@
+    const StgPos *position = &obj->pos;
+    s32 y, x, z;
@@ change 100 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = obj->pos.x * 65536;
+        y = obj->pos.y;
+        obj->f24 = obj->pos.z * 65536;
@@ change 101 near line 1154 @@
-        obj->f1C = (u32)(s32)obj->pos.x << 16;
-        obj->f24 = (u32)(s32)obj->pos.z << 16;
+        obj->f1C = x * 65536;
+        obj->f24 = z * 65536;
+        y = obj->pos.y;
```

## P039 Stg_track_place_record

`src/ovl/st05/text_8011A194.c`, 396 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| all-direction-samples | Full | 13 / 650 / 412 | 1, 2, 3, 4, 5 |
| angle-scaled-after-store | Full | 3 / 15 / 396 | 1, 2, 3, 6, 7, 8, 9, 5 |
| axis-selection | Full | 73 / 4831 / 380 | 10, 2, 11, 12 |
| cell-owned-directions | Full | 3 / 15 / 396 | 1, 2, 3, 13, 5 |
| center-and-first-direction | Full | 9 / 340 / 404 | 1, 2, 14, 8, 9, 5 |
| center-pair | Full | 38 / 1050 / 388 | 15, 2, 16 |
| center-signed-multiply | Full | 9 / 340 / 404 | 1, 17, 2, 18, 19, 20, 21 |
| coordinate-products | Full | 34 / 975 / 388 | 15, 2, 22 |
| coordinate-reload | Full | 3 / 15 / 396 | 1, 2, 3, 23, 24, 8, 9, 5 |
| direction-after-x | Full | 20 / 665 / 392 | 25, 2, 3, 26, 27, 28, 29 |
| direction-before-z | Full | 34 / 975 / 388 | 30, 2, 3, 26, 27, 28, 29 |
| end-sine-scale | Full | 46 / 1344 / 400 | 10, 2, 31, 32, 33, 34, 35 |
| fixed-center-then-turn | Full | 34 / 975 / 388 | 36, 2, 37, 38, 39 |
| independent-centers | Full | 23 / 910 / 388 | 36, 2, 40 |
| late-sine-scale | Full | 34 / 975 / 388 | 2, 3, 23 |
| motion-and-center | Full | 35 / 1279 / 400 | 41, 2, 42, 32, 33, 34, 35 |
| motion-owner | Full | 35 / 1279 / 400 | 10, 2, 43, 32, 33, 34, 35 |
| normal-heading-no-cast | Normal | 0 / 0 / 396 | 44, 2, 45, 23, 46, 47, 48, 49, 50 |
| normal-plain-centre | Normal | 34 / 975 / 388 | 51, 2, 45, 23, 46, 47, 48, 49 |
| normal-u32-sign | Normal | 19 / 1150 / 360 | 52, 2, 45, 23, 46, 47, 48, 49 |
| normal-wide-sign | Normal | 19 / 1150 / 360 | 53, 2, 45, 23, 46, 47, 48, 49 |
| normal-z-reload | Normal | 0 / 0 / 396 | 44, 2, 45, 23, 46, 47, 48, 49 |
| ordered-centres | Full | 3 / 15 / 396 | 1, 2, 54, 24, 8, 9, 5 |
| ordered-direction | Full | 5 / 120 / 400 | 1, 2, 3, 55, 8, 9, 5 |
| ordered-xyz-reads | Full | 17 / 870 / 416 | 1, 2, 56, 5 |
| reload-at-each-arm | Full | 8 / 615 / 412 | 1, 2, 3, 57, 58, 59, 60 |
| scale-after-center-x | Full | 34 / 975 / 388 | 2, 3, 61 |
| shift-per-branch | Full | 13 / 1235 / 404 | 2, 3, 62, 63, 64, 65 |
| signed-center-steps | Full | 34 / 975 / 388 | 15, 66, 2, 22, 67, 68, 69, 70 |
| signed-step-reloads | Full | 3 / 15 / 396 | 1, 17, 2, 3, 23, 71, 19, 20, 21 |
| sine-at-entry | Full | 13 / 1235 / 404 | 2, 3, 72, 73, 74, 75 |
| sine-sampled-last | Full | 13 / 795 / 400 | 2, 76, 77 |
| sine-shared-tail | Full | 31 / 1580 / 420 | 2, 3, 78, 79, 80, 81 |
| switch-heading | Full | 38 / 2095 / 412 | 2, 82, 83, 84, 85, 86 |
| turn-after-centers | Full | 38 / 2095 / 412 | 36, 2, 87, 84, 85, 86 |
| volatile-updates | Full | 23 / 1925 / 420 | 1, 2, 3, 23, 88, 89, 90, 91 |
| z-before-x | Full | 38 / 1050 / 388 | 2, 92, 93 |
| z-reload | Full | 3 / 15 / 396 | 1, 2, 3, 23, 94, 95, 96, 97 |

```diff
@@ change 1 near line 4359 @@
+    volatile StgRec *coords = rec;
@@ change 2 near line 4364 @@
-    if (PS1_P(u8, rec->fCC)[rec->fDA * 8 + 2] & 0x10) {
+    if (*PS1_P(u8, sub->tbl + sub->idx * 8 + 2) & 0x10) {
@@ change 3 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12);
@@ change 4 near line 4371 @@
-    if (rec->fD8 == 0) {
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
-    } else if (rec->fD8 == 1) {
-        rec->f1C -= sinv;
-        rec->f24 -= sign * cosv;
-    } else if (rec->fD8 == 2) {
-        rec->f24 += sinv;
-        rec->f1C -= sign * cosv;
+    sinv *= 8192;
+    if (coords->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
+    } else if (coords->fD8 == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (coords->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 5 near line 4381 @@
-        rec->f1C += sinv;
-        rec->f24 += sign * cosv;
+        rec->f1C = coords->f1C + (sinv);
+        rec->f24 = coords->f24 + (sign * cosv);
@@ change 6 near line 4371 @@
+    sinv <<= 13;
@@ change 7 near line 4372 @@
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
+        rec->f24 = (u32)coords->f24 - sinv;
+        rec->f1C = coords->f1C + (sign * cosv);
@@ change 8 near line 4375 @@
-        rec->f1C -= sinv;
-        rec->f24 -= sign * cosv;
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
@@ change 9 near line 4378 @@
-        rec->f24 += sinv;
-        rec->f1C -= sign * cosv;
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 10 near line 4359 @@
+    StgMotionArr *motion = (StgMotionArr *)rec;
@@ change 11 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
-    if (rec->fD8 == 0) {
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
-    } else if (rec->fD8 == 1) {
-        rec->f1C -= sinv;
-        rec->f24 -= sign * cosv;
-    } else if (rec->fD8 == 2) {
-        rec->f24 += sinv;
-        rec->f1C -= sign * cosv;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12) * 8192;
+    motion->fix.values[0] = sub->f16 * 65536;
+    motion->fix.values[2] = sub->f18 * 65536;
+    if (sub->dir == 0 || sub->dir == 2) {
+        u32 forward = sub->dir == 0 ? -sinv : sinv;
+        u32 side = sub->dir == 0 ? sign * cosv : -sign * cosv;
+        motion->fix.values[2] += forward;
+        motion->fix.values[0] += side;
@@ change 12 near line 4381 @@
-        rec->f1C += sinv;
-        rec->f24 += sign * cosv;
-    }
-    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
+        u32 forward = sub->dir == 1 ? -sinv : sinv;
+        u32 side = sub->dir == 1 ? -sign * cosv : sign * cosv;
+        motion->fix.values[0] += forward;
+        motion->fix.values[2] += side;
+    }
+    func_80030150(motion->fix.values, motion->pos.values);
@@ change 13 near line 4371 @@
-    if (rec->fD8 == 0) {
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
-    } else if (rec->fD8 == 1) {
-        rec->f1C -= sinv;
-        rec->f24 -= sign * cosv;
-    } else if (rec->fD8 == 2) {
-        rec->f24 += sinv;
-        rec->f1C -= sign * cosv;
+    sinv *= 8192;
+    if (sub->dir == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
+    } else if (sub->dir == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (sub->dir == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 14 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
-    if (rec->fD8 == 0) {
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12);
+    coords->f1C = sub->f16 * 65536;
+    coords->f24 = sub->f18 * 65536;
+    sinv *= 8192;
+    if (coords->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
@@ change 15 near line 4359 @@
+    s32 x, z;
@@ change 16 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12);
+    x = sub->f16 * 65536;
+    z = sub->f18 * 65536;
+    rec->f24 = z;
+    rec->f1C = x;
+    sinv *= 8192;
@@ change 17 near line 4360 @@
-    u32 cosv;
+    s32 cosv;
@@ change 18 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
-    if (rec->fD8 == 0) {
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12);
+    coords->f1C = sub->f16 * 65536;
+    coords->f24 = sub->f18 * 65536;
+    sinv *= 8192;
+    if (coords->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * (u32)cosv);
@@ change 19 near line 4375 @@
-        rec->f1C -= sinv;
-        rec->f24 -= sign * cosv;
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * (u32)cosv);
@@ change 20 near line 4378 @@
-        rec->f24 += sinv;
-        rec->f1C -= sign * cosv;
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * (u32)cosv);
@@ change 21 near line 4381 @@
-        rec->f1C += sinv;
-        rec->f24 += sign * cosv;
+        rec->f1C = coords->f1C + (sinv);
+        rec->f24 = coords->f24 + (sign * (u32)cosv);
@@ change 22 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12);
+    x = sub->f16 * 65536;
+    z = sub->f18 * 65536;
+    rec->f1C = x;
+    rec->f24 = z;
+    sinv *= 8192;
@@ change 23 near line 4371 @@
+    sinv *= 8192;
@@ change 24 near line 4372 @@
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
@@ change 25 near line 4359 @@
+    u8 dir;
@@ change 26 near line 4370 @@
+    dir = sub->dir;
@@ change 27 near line 4371 @@
-    if (rec->fD8 == 0) {
+    sinv *= 8192;
+    if (dir == 0) {
@@ change 28 near line 4374 @@
-    } else if (rec->fD8 == 1) {
+    } else if (dir == 1) {
@@ change 29 near line 4377 @@
-    } else if (rec->fD8 == 2) {
+    } else if (dir == 2) {
@@ change 30 near line 4359 @@
+    s32 dir;
@@ change 31 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12);
+    motion->fix.values[0] = sub->f16 * 65536;
+    motion->fix.values[2] = sub->f18 * 65536;
+    sinv *= 8192;
@@ change 32 near line 4372 @@
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
+        motion->fix.values[2] -= sinv;
+        motion->fix.values[0] += sign * cosv;
@@ change 33 near line 4375 @@
-        rec->f1C -= sinv;
-        rec->f24 -= sign * cosv;
+        motion->fix.values[0] -= sinv;
+        motion->fix.values[2] -= sign * cosv;
@@ change 34 near line 4378 @@
-        rec->f24 += sinv;
-        rec->f1C -= sign * cosv;
+        motion->fix.values[2] += sinv;
+        motion->fix.values[0] -= sign * cosv;
@@ change 35 near line 4381 @@
-        rec->f1C += sinv;
-        rec->f24 += sign * cosv;
-    }
-    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
+        motion->fix.values[0] += sinv;
+        motion->fix.values[2] += sign * cosv;
+    }
+    func_80030150(motion->fix.values, motion->pos.values);
@@ change 36 near line 4359 @@
+    s32 center_x, center_z;
@@ change 37 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
-    if (rec->fD8 == 0) {
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12);
+    center_x = sub->f16;
+    center_z = sub->f18;
+    rec->f1C = center_x * 65536;
+    rec->f24 = center_z * 65536;
+    sinv *= 8192;
+    if (sub->dir == 0) {
@@ change 38 near line 4374 @@
-    } else if (rec->fD8 == 1) {
+    } else if (sub->dir == 1) {
@@ change 39 near line 4377 @@
-    } else if (rec->fD8 == 2) {
+    } else if (sub->dir == 2) {
@@ change 40 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12) * 8192;
+    center_x = sub->f16;
+    center_z = sub->f18;
+    rec->f1C = center_x * 65536;
+    rec->f24 = center_z * 65536;
@@ change 41 near line 4359 @@
+    StgMotionArr *motion = (StgMotionArr *)rec;
+    s32 center_x, center_z;
@@ change 42 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12) * 8192;
+    center_x = sub->f16;
+    center_z = sub->f18;
+    motion->fix.values[0] = center_x * 65536;
+    motion->fix.values[2] = center_z * 65536;
@@ change 43 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12) * 8192;
+    motion->fix.values[0] = sub->f16 * 65536;
+    motion->fix.values[2] = sub->f18 * 65536;
@@ change 44 near line 4359 @@
+    const volatile StgRec *coords = rec;
@@ change 45 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
+    cosv = (u32)rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12);
@@ change 46 near line 4372 @@
-        rec->f24 -= sinv;
+        rec->f24 = coords->f24 - sinv;
@@ change 47 near line 4376 @@
-        rec->f24 -= sign * cosv;
+        rec->f24 = coords->f24 - sign * cosv;
@@ change 48 near line 4378 @@
-        rec->f24 += sinv;
+        rec->f24 = coords->f24 + sinv;
@@ change 49 near line 4382 @@
-        rec->f24 += sign * cosv;
+        rec->f24 = coords->f24 + sign * cosv;
@@ change 50 near line 4385 @@
-    rec->f56 = (sub->dir << 10) + sign * (u16)sub->f12;
+    rec->f56 = (sub->dir << 10) + sign * sub->f12;
@@ change 51 near line 4359 @@
+    const StgRec *coords = rec;
@@ change 52 near line 4359 @@
-    s8 sign = 1;
+    const volatile StgRec *coords = rec;
+    u32 sign = 1;
@@ change 53 near line 4359 @@
-    s8 sign = 1;
+    const volatile StgRec *coords = rec;
+    s32 sign = 1;
@@ change 54 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12);
+    coords->f1C = sub->f16 * 65536;
+    coords->f24 = sub->f18 * 65536;
+    sinv *= 8192;
@@ change 55 near line 4371 @@
-    if (rec->fD8 == 0) {
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
+    sinv *= 8192;
+    if (coords->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
@@ change 56 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
-    if (rec->fD8 == 0) {
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
-    } else if (rec->fD8 == 1) {
-        rec->f1C -= sinv;
-        rec->f24 -= sign * cosv;
-    } else if (rec->fD8 == 2) {
-        rec->f24 += sinv;
-        rec->f1C -= sign * cosv;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12);
+    coords->f1C = sub->f16 * 65536;
+    coords->f24 = sub->f18 * 65536;
+    sinv *= 8192;
+    if (coords->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
+    } else if (coords->fD8 == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (coords->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 57 near line 4372 @@
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
+        rec->f24 = coords->f24 - (sinv * 8192u);
+        rec->f1C = coords->f1C + (sign * cosv);
@@ change 58 near line 4375 @@
-        rec->f1C -= sinv;
-        rec->f24 -= sign * cosv;
+        rec->f1C = coords->f1C - (sinv * 8192u);
+        rec->f24 = coords->f24 - (sign * cosv);
@@ change 59 near line 4378 @@
-        rec->f24 += sinv;
-        rec->f1C -= sign * cosv;
+        rec->f24 = coords->f24 + (sinv * 8192u);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 60 near line 4381 @@
-        rec->f1C += sinv;
-        rec->f24 += sign * cosv;
+        rec->f1C = coords->f1C + (sinv * 8192u);
+        rec->f24 = coords->f24 + (sign * cosv);
@@ change 61 near line 4370 @@
+    sinv *= 8192;
@@ change 62 near line 4372 @@
-        rec->f24 -= sinv;
+        rec->f24 -= sinv * 8192;
@@ change 63 near line 4375 @@
-        rec->f1C -= sinv;
+        rec->f1C -= sinv * 8192;
@@ change 64 near line 4378 @@
-        rec->f24 += sinv;
+        rec->f24 += sinv * 8192;
@@ change 65 near line 4381 @@
-        rec->f1C += sinv;
+        rec->f1C += sinv * 8192;
@@ change 66 near line 4361 @@
-    u32 sinv;
+    s32 sinv;
@@ change 67 near line 4372 @@
-        rec->f24 -= sinv;
+        rec->f24 -= (u32)sinv;
@@ change 68 near line 4375 @@
-        rec->f1C -= sinv;
+        rec->f1C -= (u32)sinv;
@@ change 69 near line 4378 @@
-        rec->f24 += sinv;
+        rec->f24 += (u32)sinv;
@@ change 70 near line 4381 @@
-        rec->f1C += sinv;
+        rec->f1C += (u32)sinv;
@@ change 71 near line 4372 @@
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * (u32)cosv);
@@ change 72 near line 4372 @@
-        rec->f24 -= sinv;
+        rec->f24 -= (sinv << 13);
@@ change 73 near line 4375 @@
-        rec->f1C -= sinv;
+        rec->f1C -= (sinv << 13);
@@ change 74 near line 4378 @@
-        rec->f24 += sinv;
+        rec->f24 += (sinv << 13);
@@ change 75 near line 4381 @@
-        rec->f1C += sinv;
+        rec->f1C += (sinv << 13);
@@ change 76 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
+    cosv = rcos(sub->f12) * 8192;
@@ change 77 near line 4371 @@
+    sinv = rsin(sub->f12) * 8192;
@@ change 78 near line 4372 @@
-        rec->f24 -= sinv;
+        rec->f24 -= (u32)((s16)sinv * 8192);
@@ change 79 near line 4375 @@
-        rec->f1C -= sinv;
+        rec->f1C -= (u32)((s16)sinv * 8192);
@@ change 80 near line 4378 @@
-        rec->f24 += sinv;
+        rec->f24 += (u32)((s16)sinv * 8192);
@@ change 81 near line 4381 @@
-        rec->f1C += sinv;
+        rec->f1C += (u32)((s16)sinv * 8192);
@@ change 82 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12) * 8192;
@@ change 83 near line 4371 @@
-    if (rec->fD8 == 0) {
+    switch (sub->dir) {
+    case 0:
@@ change 84 near line 4374 @@
-    } else if (rec->fD8 == 1) {
+        break;
+    case 1:
@@ change 85 near line 4377 @@
-    } else if (rec->fD8 == 2) {
+        break;
+    case 2:
@@ change 86 near line 4380 @@
-    } else {
+        break;
+    default:
@@ change 87 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
-    rec->f1C = sub->f16 * 65536;
-    rec->f24 = sub->f18 * 65536;
-    if (rec->fD8 == 0) {
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12) * 8192;
+    center_x = sub->f16;
+    center_z = sub->f18;
+    rec->f1C = center_x * 65536;
+    rec->f24 = center_z * 65536;
+    switch (sub->dir) {
+    case 0:
@@ change 88 near line 4372 @@
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
+        coords->f24 = coords->f24 - (sinv);
+        coords->f1C = coords->f1C + (sign * cosv);
@@ change 89 near line 4375 @@
-        rec->f1C -= sinv;
-        rec->f24 -= sign * cosv;
+        coords->f1C = coords->f1C - (sinv);
+        coords->f24 = coords->f24 - (sign * cosv);
@@ change 90 near line 4378 @@
-        rec->f24 += sinv;
-        rec->f1C -= sign * cosv;
+        coords->f24 = coords->f24 + (sinv);
+        coords->f1C = coords->f1C - (sign * cosv);
@@ change 91 near line 4381 @@
-        rec->f1C += sinv;
-        rec->f24 += sign * cosv;
+        coords->f1C = coords->f1C + (sinv);
+        coords->f24 = coords->f24 + (sign * cosv);
@@ change 92 near line 4367 @@
-    cosv = rcos(rec->fDE) * 8192;
-    sinv = rsin(rec->fDE) * 8192;
+    cosv = rcos(sub->f12) * 8192;
+    sinv = rsin(sub->f12);
+    rec->f24 = sub->f18 * 65536;
@@ change 93 near line 4370 @@
-    rec->f24 = sub->f18 * 65536;
+    sinv *= 8192;
@@ change 94 near line 4372 @@
-        rec->f24 -= sinv;
-        rec->f1C += sign * cosv;
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = rec->f1C + (sign * cosv);
@@ change 95 near line 4375 @@
-        rec->f1C -= sinv;
-        rec->f24 -= sign * cosv;
+        rec->f1C = rec->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
@@ change 96 near line 4378 @@
-        rec->f24 += sinv;
-        rec->f1C -= sign * cosv;
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = rec->f1C - (sign * cosv);
@@ change 97 near line 4381 @@
-        rec->f1C += sinv;
-        rec->f24 += sign * cosv;
+        rec->f1C = rec->f1C + (sinv);
+        rec->f24 = coords->f24 + (sign * cosv);
```

## P022 Stg_route_turn_advance

`src/ovl/st03/text_8010EC54.c`, 424 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| modulo-angle | Full | 27 / 1468 / 420 | 1, 2, 3, 4 |
| new-facing | Full | 27 / 1425 / 428 | 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 4 |
| post-step-turn | Full | 42 / 1959 / 392 | 15, 7, 16, 10, 17, 18, 4 |
| route-address | Full | 24 / 1208 / 428 | 4 |
| shared-snap | Full | 29 / 1480 / 420 | 1, 5, 19, 8, 20, 11, 12, 13, 14, 4 |
| sibling-in-place | Normal | 0 / 0 / 424 | 21, 22, 23, 24, 25 |
| sibling-owner | Normal | 0 / 0 / 424 | 26, 27, 28, 29, 30 |
| sibling-position-address | Normal | 0 / 0 / 424 | 26, 27, 28, 29, 31 |
| sibling-subrecord | Normal | 0 / 0 / 424 | 26, 22, 23, 24, 30 |
| signed-heading | Full | 42 / 1772 / 404 | 32, 4 |
| unsigned-gap | Full | 25 / 1408 / 428 | 33, 4 |

```diff
@@ change 1 near line 1583 @@
-    gap = abs(gap);
+    if (gap < 0) gap = -gap;
@@ change 2 near line 1589 @@
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || rec->f56 < heading) goto move;
+            if (abs(gap) >= 0x800 || rec->f56 < heading) goto move;
@@ change 3 near line 1595 @@
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || heading < rec->f56) goto move;
+            if (abs(gap) >= 0x800 || heading < rec->f56) goto move;
@@ change 4 near line 1618 @@
-    route->heading = Bearing_between_svec((SVECTOR *)((u8 *)rec + 0x14) , (SVECTOR *)(D_80117388 + route->point * 8)) & 0xFFF;
+    route->heading = Bearing_between_svec(PS1_P(SVECTOR, PS1_A(&rec->pos)), PS1_P(SVECTOR, PS1_A(D_80117388) + route->point * sizeof(SVECTOR))) & 0xFFF;
@@ change 5 near line 1586 @@
-            rec->f56 = (facing + 0x14) & 0xFFF;
+            rec->f56 = facing = (facing + 0x14) & 0xFFF;
@@ change 6 near line 1588 @@
-            gap = rec->f56 - heading;
+            gap = facing - heading;
@@ change 7 near line 1590 @@
-            if (gap >= 0x800 || rec->f56 < heading) goto move;
+            if (gap >= 0x800 || facing < heading) goto move;
@@ change 8 near line 1592 @@
-            rec->f56 = (facing - 0x14) & 0xFFF;
+            rec->f56 = facing = (facing - 0x14) & 0xFFF;
@@ change 9 near line 1594 @@
-            gap = rec->f56 - heading;
+            gap = facing - heading;
@@ change 10 near line 1596 @@
-            if (gap >= 0x800 || heading < rec->f56) goto move;
+            if (gap >= 0x800 || heading < facing) goto move;
@@ change 11 near line 1599 @@
-        rec->f56 = (facing - 0x14) & 0xFFF;
+        rec->f56 = facing = (facing - 0x14) & 0xFFF;
@@ change 12 near line 1601 @@
-        if (heading < rec->f56) goto move;
+        if (heading < facing) goto move;
@@ change 13 near line 1603 @@
-        rec->f56 = (facing + 0x14) & 0xFFF;
+        rec->f56 = facing = (facing + 0x14) & 0xFFF;
@@ change 14 near line 1605 @@
-        if (rec->f56 < heading) goto move;
+        if (facing < heading) goto move;
@@ change 15 near line 1586 @@
-            rec->f56 = (facing + 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
+            rec->f56 = facing = (facing + 0x14) & 0xFFF;
+            gap = facing - heading;
@@ change 16 near line 1592 @@
-            rec->f56 = (facing - 0x14) & 0xFFF;
-            heading = route->heading;
-            gap = rec->f56 - heading;
+            rec->f56 = facing = (facing - 0x14) & 0xFFF;
+            gap = facing - heading;
@@ change 17 near line 1599 @@
-        rec->f56 = (facing - 0x14) & 0xFFF;
-        heading = route->heading;
-        if (heading < rec->f56) goto move;
+        rec->f56 = facing = (facing - 0x14) & 0xFFF;
+        if (heading < facing) goto move;
@@ change 18 near line 1603 @@
-        rec->f56 = (facing + 0x14) & 0xFFF;
-        heading = route->heading;
-        if (rec->f56 < heading) goto move;
+        rec->f56 = facing = (facing + 0x14) & 0xFFF;
+        if (facing < heading) goto move;
@@ change 19 near line 1588 @@
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || rec->f56 < heading) goto move;
+            gap = facing - heading;
+            if (abs(gap) >= 0x800 || facing < heading) goto move;
@@ change 20 near line 1594 @@
-            gap = rec->f56 - heading;
-            if (gap < 0) gap = -gap;
-            if (gap >= 0x800 || heading < rec->f56) goto move;
+            gap = facing - heading;
+            if (abs(gap) >= 0x800 || heading < facing) goto move;
@@ change 21 near line 1577 @@
+typedef struct {
+    u8 header[0x14];
+    SVECTOR position;
+    u8 body[0xB0];
+    St03Route route;
+} RouteActor;
+PS1_LAYOUT(RouteActor, 0xEE);
@@ change 22 near line 1578 @@
-    St03Route *route = (St03Route *)((u8 *)rec + 0xCC);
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
+    St03Route *route = &((RouteActor *)rec)->route;
+    s32 diff;
+    diff = rec->f56 - route->heading;
+    if (abs(diff) >= 0x800) {
+        if (route->heading < rec->f56) {
+            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 >= route->heading) {
+                rec->f56 = route->heading;
+                rec->f09 = 3;
+                Stg_route_point_event(rec);
+            }
@@ change 23 near line 1592 @@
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
@@ change 24 near line 1603 @@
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
@@ change 25 near line 1618 @@
-    route->heading = Bearing_between_svec((SVECTOR *)((u8 *)rec + 0x14) , (SVECTOR *)(D_80117388 + route->point * 8)) & 0xFFF;
+    route->heading = Bearing_between_svec(&((RouteActor *)rec)->position,
+                                          PS1_P(SVECTOR, PS1_A(D_80117388) + route->point * sizeof(SVECTOR))) & 0xFFF;
@@ change 26 near line 1577 @@
+typedef struct { u8 prefix[0xCC]; St03Route route; } RouteActor;
+PS1_LAYOUT(RouteActor, 0xEE);
@@ change 27 near line 1578 @@
-    St03Route *route = (St03Route *)((u8 *)rec + 0xCC);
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
+    St03Route *route = &((RouteActor *)rec)->route;
+    s32 diff;
+    diff = rec->f56 - ((RouteActor *)rec)->route.heading;
+    if (abs(diff) >= 0x800) {
+        if (((RouteActor *)rec)->route.heading < rec->f56) {
+            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+            if (abs(rec->f56 - ((RouteActor *)rec)->route.heading) < 0x800 && rec->f56 >= ((RouteActor *)rec)->route.heading) {
+                rec->f56 = ((RouteActor *)rec)->route.heading;
+                rec->f09 = 3;
+                Stg_route_point_event(rec);
+            }
@@ change 28 near line 1592 @@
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
+            if (abs(rec->f56 - ((RouteActor *)rec)->route.heading) < 0x800 && rec->f56 <= ((RouteActor *)rec)->route.heading) {
+                rec->f56 = ((RouteActor *)rec)->route.heading;
+                rec->f09 = 3;
+                Stg_route_point_event(rec);
+            }
+        }
+    } else if (((RouteActor *)rec)->route.heading < rec->f56) {
+        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
+        if (rec->f56 <= ((RouteActor *)rec)->route.heading) {
+            rec->f56 = ((RouteActor *)rec)->route.heading;
+            rec->f09 = 3;
+            Stg_route_point_event(rec);
+        }
@@ change 29 near line 1603 @@
-        rec->f56 = (facing + 0x14) & 0xFFF;
-        heading = route->heading;
-        if (rec->f56 < heading) goto move;
-    }
-    rec->f56 = heading;
-    rec->f09 = 3;
-    Stg_route_point_event(rec);
-move:
+        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
+        if (rec->f56 >= ((RouteActor *)rec)->route.heading) {
+            rec->f56 = ((RouteActor *)rec)->route.heading;
+            rec->f09 = 3;
+            Stg_route_point_event(rec);
+        }
+    }
@@ change 30 near line 1618 @@
-    route->heading = Bearing_between_svec((SVECTOR *)((u8 *)rec + 0x14) , (SVECTOR *)(D_80117388 + route->point * 8)) & 0xFFF;
+    route->heading = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(rec->pos),
+                                          PS1_P(SVECTOR, PS1_A(D_80117388) + route->point * sizeof(SVECTOR))) & 0xFFF;
@@ change 31 near line 1618 @@
-    route->heading = Bearing_between_svec((SVECTOR *)((u8 *)rec + 0x14) , (SVECTOR *)(D_80117388 + route->point * 8)) & 0xFFF;
+    route->heading = Bearing_between_svec(PS1_P(SVECTOR, PS1_A(&rec->pos)),
+                                          PS1_P(SVECTOR, PS1_A(D_80117388) + route->point * sizeof(SVECTOR))) & 0xFFF;
@@ change 32 near line 1581 @@
-    s16 heading = route->heading;
+    s32 heading = route->heading;
@@ change 33 near line 1584 @@
-    if (gap >= 0x800) {
+    if ((u32)gap >= 0x800u) {
```

## P013 St00_palette_anim_step

`src/ovl/st00/text_80118B1C.c`, 540 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| ordinary-palette-base-index | Normal | 28 / 565 / 548 | 1, 2 |
| ordinary-palette-count-pairs | Normal | 37 / 1205 / 524 | 3 |
| ordinary-palette-row-pairs | Normal | 37 / 1460 / 520 | 1, 4 |
| ordinary-palette-split-base | Normal | 32 / 1465 / 536 | 5, 6 |
| ordinary-palette-split-byte | Normal | 34 / 1355 / 536 | 7, 8 |
| ordinary-palette-streams | Normal | 38 / 1520 / 528 | 9, 10 |
| palette-base-index | Full | 28 / 565 / 548 | 1, 2 |
| palette-count-pairs | Full | 37 / 1205 / 524 | 3 |
| palette-row-pairs | Full | 37 / 1460 / 520 | 1, 4 |
| palette-split-base | Full | 32 / 1465 / 536 | 5, 6 |
| palette-split-byte | Full | 34 / 1355 / 536 | 7, 8 |
| palette-streams | Full | 38 / 1520 / 528 | 9, 10 |

```diff
@@ change 1 near line 912 @@
+        const u32 *row = PS1_P(u32, PS1_A(D_80122640) + k * 64);
@@ change 2 near line 913 @@
-            dst[j] = *(u32 *)(D_80122640 + k * 0x40 + j * 4) + add;
-            dst[j + 1] = *(u32 *)(D_80122640 + 4 + j * 4 + k * 0x40) + add;
+            dst[j] = row[j] + add;
+            dst[j + 1] = *PS1_P(u32, PS1_A(D_80122640) + (j + 1) * 4 + k * 64) + add;
@@ change 3 near line 912 @@
-        for (j = 0; j < 8; j += 2) {
-            dst[j] = *(u32 *)(D_80122640 + k * 0x40 + j * 4) + add;
-            dst[j + 1] = *(u32 *)(D_80122640 + 4 + j * 4 + k * 0x40) + add;
+        const u32 *row = PS1_P(u32, PS1_A(D_80122640) + k * 64);
+        for (j = 0; j < 4; j++) {
+            *dst++ = row[j * 2] + add;
+            *dst++ = row[j * 2 + 1] + add;
@@ change 4 near line 913 @@
-            dst[j] = *(u32 *)(D_80122640 + k * 0x40 + j * 4) + add;
-            dst[j + 1] = *(u32 *)(D_80122640 + 4 + j * 4 + k * 0x40) + add;
+            dst[j] = row[j] + add;
+            dst[j + 1] = row[j + 1] + add;
@@ change 5 near line 912 @@
+        const u32 *even = PS1_P(u32, PS1_A(D_80122640) + k * 64);
+        const u32 *odd = PS1_P(u32, PS1_A(D_80122640) + 4);
@@ change 6 near line 913 @@
-            dst[j] = *(u32 *)(D_80122640 + k * 0x40 + j * 4) + add;
-            dst[j + 1] = *(u32 *)(D_80122640 + 4 + j * 4 + k * 0x40) + add;
+            *dst++ = *even + add;
+            *dst++ = odd[k * 16] + add;
+            even += 2;
+            odd += 2;
@@ change 7 near line 912 @@
+        const u32 *even = PS1_P(u32, PS1_A(D_80122640) + k * 64);
+        u32 odd = PS1_A(D_80122640) + 4;
@@ change 8 near line 913 @@
-            dst[j] = *(u32 *)(D_80122640 + k * 0x40 + j * 4) + add;
-            dst[j + 1] = *(u32 *)(D_80122640 + 4 + j * 4 + k * 0x40) + add;
+            *dst++ = *even + add;
+            *dst++ = *PS1_P(u32, odd + k * 64) + add;
+            even += 2;
+            odd += 8;
@@ change 9 near line 912 @@
+        const u32 *even = PS1_P(u32, PS1_A(D_80122640) + k * 64);
+        const u32 *odd = even + 1;
@@ change 10 near line 913 @@
-            dst[j] = *(u32 *)(D_80122640 + k * 0x40 + j * 4) + add;
-            dst[j + 1] = *(u32 *)(D_80122640 + 4 + j * 4 + k * 0x40) + add;
+            *dst++ = *even + add;
+            *dst++ = *odd + add;
+            even += 2;
+            odd += 2;
```

## P009 Stg_tile_trigger_wait

`src/ovl/st00/text_80111718.c`, 372 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| ordinary-packet-components | Normal | 41 / 1794 / 352 | 1, 2, 3, 4, 5, 6, 7 |
| ordinary-packet-coordinate-words | Normal | 32 / 1294 / 376 | 8, 2, 3, 4, 5, 9, 10 |
| ordinary-packet-interleave | Normal | 22 / 1182 / 376 | 8, 2, 3, 4, 5, 11, 10 |
| ordinary-packet-origin-vector | Normal | 56 / 3102 / 388 | 12, 2, 3, 4, 5, 13, 10 |
| ordinary-packet-position-first | Normal | 22 / 1182 / 376 | 8, 2, 3, 4, 5, 14, 15 |
| ordinary-packet-projected-pair | Normal | 32 / 1294 / 376 | 8, 2, 3, 4, 5, 16, 15 |
| packet-components | Full | 41 / 1794 / 352 | 1, 2, 3, 4, 5, 6, 7 |
| packet-coordinate-words | Full | 32 / 1294 / 376 | 8, 2, 3, 4, 5, 9, 10 |
| packet-interleave | Full | 22 / 1182 / 376 | 8, 2, 3, 4, 5, 11, 10 |
| packet-origin-vector | Full | 56 / 3102 / 388 | 12, 2, 3, 4, 5, 13, 10 |
| packet-position-first | Full | 22 / 1182 / 376 | 8, 2, 3, 4, 5, 14, 15 |
| packet-projected-pair | Full | 32 / 1294 / 376 | 8, 2, 3, 4, 5, 16, 15 |

```diff
@@ change 1 near line 892 @@
-    s16 v[0x1C];
@@ change 2 near line 898 @@
-        if (((s32 *)rec)[17] == tile && Sce_flag_test(rec->f0D + 0x7E0) == 0) {
+        if ((s32)PS1_GET_HALF_PAIR_WORD(rec->f44, rec->f46) == tile && Sce_flag_test(rec->f0D + 0x7E0) == 0) {
@@ change 3 near line 910 @@
-        Effect_sprite_queue[n] = a;
+        *PS1_P(u32, PS1_A(Effect_sprite_queue) + (u32)n * sizeof(u32)) = a;
@@ change 4 near line 912 @@
-        Effect_sprite_queue_count = n + 1;
+        Effect_sprite_queue_count = (u32)n + 1;
@@ change 5 near line 915 @@
-        x = D_8011C918[t];
+        x = *PS1_P(u8, PS1_A(D_8011C918) + t);
@@ change 6 near line 918 @@
-        v[0] = 0x4F80;
-        v[1] = -0x216;
-        v[2] = 0x2BF0;
-        v[3] = 0;
-        p->w8 = *(u32 *)&v[0];
+        p->w8 = (u32)(u16)-0x216 << 16 | 0x4F80;
@@ change 7 near line 929 @@
-        p->w10 = *(u32 *)&v[2];
+        p->w10 = 0x2BF0;
@@ change 8 near line 892 @@
-    s16 v[0x1C];
+    StgPos v;
@@ change 9 near line 918 @@
-        v[0] = 0x4F80;
-        v[1] = -0x216;
-        v[2] = 0x2BF0;
-        v[3] = 0;
-        p->w8 = *(u32 *)&v[0];
+        v.x = 0x4F80;
+        v.y = -0x216;
+        v.z = 0x2BF0;
+        v.w = 0;
+        p->w8 = PS1_GET_HALF_PAIR_WORD(v.x, v.y);
@@ change 10 near line 929 @@
-        p->w10 = *(u32 *)&v[2];
+        p->w10 = PS1_GET_HALF_PAIR_WORD(v.z, v.w);
@@ change 11 near line 918 @@
-        v[0] = 0x4F80;
-        v[1] = -0x216;
-        v[2] = 0x2BF0;
-        v[3] = 0;
-        p->w8 = *(u32 *)&v[0];
+        v.x = 0x4F80;
+        v.y = -0x216;
+        p->w8 = PS1_GET_HALF_PAIR_WORD(v.x, v.y);
+        v.z = 0x2BF0;
+        v.w = 0;
@@ change 12 near line 892 @@
-    s16 v[0x1C];
+    StgPos v = {0x4F80,-0x216,0x2BF0,0};
@@ change 13 near line 918 @@
-        v[0] = 0x4F80;
-        v[1] = -0x216;
-        v[2] = 0x2BF0;
-        v[3] = 0;
-        p->w8 = *(u32 *)&v[0];
+        p->w8 = PS1_GET_HALF_PAIR_WORD(v.x, v.y);
@@ change 14 near line 918 @@
-        v[0] = 0x4F80;
-        v[1] = -0x216;
-        v[2] = 0x2BF0;
-        v[3] = 0;
-        p->w8 = *(u32 *)&v[0];
+        v.x = 0x4F80;
+        v.y = -0x216;
+        p->w8 = PS1_GET_HALF_PAIR_WORD(v.x, v.y);
+        v.z = 0x2BF0;
+        v.w = 0;
+        p->w10 = PS1_GET_HALF_PAIR_WORD(v.z, v.w);
@@ change 15 near line 929 @@
-        p->w10 = *(u32 *)&v[2];
@@ change 16 near line 918 @@
-        v[0] = 0x4F80;
-        v[1] = -0x216;
-        v[2] = 0x2BF0;
-        v[3] = 0;
-        p->w8 = *(u32 *)&v[0];
+        v.x = 0x4F80;
+        v.y = -0x216;
+        v.z = 0x2BF0;
+        v.w = 0;
+        p->w8 = PS1_GET_HALF_PAIR_WORD(v.x, v.y);
+        p->w10 = PS1_GET_HALF_PAIR_WORD(v.z, v.w);
```

## P034 St05_step_dash_to_point_face_player

`src/ovl/st05/text_8011A194.c`, 956 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| axis-compare | Full | 34 / 1150 / 956 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 |
| ordinary-axis-compare | Normal | 14 / 1050 / 956 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 |
| ordinary-point-owner | Normal | 5 / 415 / 956 | 1, 2, 3, 4, 5, 15, 7, 8, 16, 17, 10, 11, 12, 13, 14 |
| ordinary-position-snapshot | Normal | 14 / 1050 / 956 | 1, 2, 3, 18, 6, 7, 8, 19, 17, 10, 11, 12, 13, 14 |
| ordinary-signed-blend | Normal | 13 / 850 / 956 | 20, 1, 2, 3, 4, 5, 6, 7, 8, 19, 17, 10, 11, 12, 13, 14 |
| ordinary-translated-waypoints | Normal | 14 / 1050 / 956 | 1, 2, 3, 4, 5, 6, 7, 8, 19, 17, 10, 11, 12, 13, 14 |
| ordinary-word-turn | Normal | 20 / 945 / 956 | 1, 2, 3, 21, 4, 5, 6, 7, 8, 19, 17, 10, 11, 12, 13, 14 |
| player-each-heading | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 6, 7, 22, 23, 24, 25, 11, 12, 13, 14 |
| player-each-store | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 6, 7, 22, 23, 26, 27, 11, 12, 13, 14 |
| player-narrow-turn | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 6, 7, 22, 23, 28, 29, 11, 12, 13, 14 |
| player-negative-heading | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 6, 7, 22, 23, 24, 10, 11, 12, 13, 14 |
| player-ordered-both | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 6, 7, 22, 23, 30, 31, 11, 12, 13, 14 |
| player-ordinary | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 6, 7, 22, 23, 17, 10, 11, 12, 13, 14 |
| point-owner | Full | 28 / 530 / 956 | 1, 2, 3, 4, 5, 15, 7, 8, 16, 17, 10, 11, 12, 13, 14 |
| position-snapshot | Full | 34 / 1150 / 956 | 1, 2, 3, 18, 6, 7, 8, 19, 17, 10, 11, 12, 13, 14 |
| signed-blend | Full | 33 / 950 / 956 | 20, 1, 2, 3, 4, 5, 6, 7, 8, 19, 17, 10, 11, 12, 13, 14 |
| symbol-each-heading | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 6, 7, 22, 32, 24, 25, 11, 12, 13, 14 |
| symbol-each-store | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 6, 7, 22, 32, 26, 27, 11, 12, 13, 14 |
| symbol-narrow-turn | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 6, 7, 22, 32, 28, 29, 11, 12, 13, 14 |
| symbol-negative-heading | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 6, 7, 22, 32, 24, 10, 11, 12, 13, 14 |
| symbol-ordered-both | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 6, 7, 22, 32, 30, 31, 11, 12, 13, 14 |
| symbol-ordinary | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 6, 7, 22, 32, 17, 10, 11, 12, 13, 14 |
| target-angle-after-direction | Normal | 13 / 850 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 30, 10, 11, 12, 13, 14 |
| target-angle-at-load | Normal | 12 / 655 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 35, 10, 11, 12, 13, 14 |
| target-angle-through-cycle | Normal | 13 / 850 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 36, 10, 11, 12, 13, 14 |
| target-assign-count | Normal | 14 / 1050 / 956 | 1, 2, 3, 4, 5, 33, 7, 37, 34, 17, 10, 11, 12, 13, 14 |
| target-count-local | Normal | 36 / 1310 / 960 | 1, 2, 3, 4, 5, 33, 7, 38, 34, 17, 10, 11, 12, 13, 14 |
| target-direction-as-word | Normal | 15 / 725 / 956 | 20, 1, 2, 3, 39, 4, 5, 33, 7, 8, 34, 17, 10, 11, 12, 13, 14 |
| target-direction-first | Normal | 25 / 750 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 40, 10, 11, 12, 13, 14 |
| target-direction-result | Normal | 13 / 850 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 41, 10, 11, 12, 13, 14 |
| target-heading-signed | Normal | 13 / 850 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 42, 10, 11, 12, 13, 14 |
| target-high-count | Normal | 13 / 850 / 956 | 1, 2, 3, 4, 5, 33, 7, 43, 34, 17, 10, 11, 12, 13, 14 |
| target-low-half-delta | Normal | 17 / 1060 / 956 | 1, 2, 3, 4, 5, 33, 7, 44, 34, 17, 10, 11, 12, 13, 14 |
| target-member-offset | Normal | 14 / 1050 / 956 | 1, 2, 3, 4, 5, 33, 7, 8, 34, 17, 10, 11, 12, 13, 14 |
| target-negative-expression | Normal | 28 / 1080 / 960 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 45, 10, 11, 12, 13, 14 |
| target-negative-only | Normal | 13 / 850 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 46, 10, 11, 12, 13, 14 |
| target-relative-delta | Normal | 13 / 850 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 47, 10, 11, 12, 13, 14 |
| target-signed-both | Normal | 13 / 850 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 41, 10, 11, 12, 13, 14 |
| target-signed-owner | Normal | 13 / 850 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 17, 10, 11, 12, 13, 14 |
| target-turn-as-word | Normal | 19 / 745 / 956 | 20, 1, 2, 3, 21, 4, 5, 33, 7, 8, 34, 17, 10, 11, 12, 13, 14 |
| target-turn-from-sign | Normal | 13 / 850 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 48, 10, 11, 12, 13, 14 |
| target-use-mask | Normal | 15 / 1105 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 49, 10, 11, 12, 13, 14 |
| target-wrap-bearing | Normal | 15 / 725 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 50, 10, 11, 12, 13, 14 |
| target-wrap-before-sub | Normal | 13 / 850 / 956 | 20, 1, 2, 3, 4, 5, 33, 7, 8, 34, 51, 10, 11, 12, 13, 14 |
| translated-waypoints | Full | 34 / 1150 / 956 | 1, 2, 3, 4, 5, 6, 7, 8, 19, 17, 10, 11, 12, 13, 14 |
| word-turn | Full | 40 / 1045 / 956 | 1, 2, 3, 21, 4, 5, 6, 7, 8, 19, 17, 10, 11, 12, 13, 14 |

```diff
@@ change 1 near line 961 @@
-    u8 padB0[0x3A];
+    u8 padB0[8];
+    StgPos start, goal;
+    s16 probe[3];
+    u8 padCE[2];
+    s32 probe_out;
+    u8 padD4[0x14];
+    u8 fE8, padE9;
@@ change 2 near line 963 @@
-    u8 padEF;
+    s8 direction;
@@ change 3 near line 1270 @@
-    u8 *cycle_block = (u8 *)obj + 0x440;
+    LandingCycle *cycle = &((LandingActor *)obj)->cycle;
@@ change 4 near line 1296 @@
-            blend_step = *(s16 *)(cycle_block + 4);
-            blended_heading = blend_step * *(s16 *)((u8 *)obj + 0x506) + (0xE - blend_step) * *(s16 *)((u8 *)obj + 0x4FE);
+            blend_step = (s16)cycle->blend;
+            blended_heading = (s32)((u32)(blend_step * cycle->goal.w) + (u32)((0xE - blend_step) * cycle->start.w));
@@ change 5 near line 1299 @@
-            *(u16 *)(cycle_block + 4) += 1;
+            cycle->blend += 1;
@@ change 6 near line 1303 @@
-                obj->f56 = *(u16 *)((u8 *)obj + 0x506);
-                *(u16 *)(cycle_block + 4) = D_80131A14[cycle_block[0xEE]].w + D_80131A14[cycle_block[0xED]].w;
+                obj->f56 = cycle->goal.w;
+                cycle->blend = (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fEE * sizeof(StgPos))).w + (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fED * sizeof(StgPos))).w;
@@ change 7 near line 1308 @@
-            if (*(u16 *)(cycle_block + 4) & 1) {
+            if (cycle->blend & 1) {
@@ change 8 near line 1313 @@
-            *(u16 *)(cycle_block + 4) -= 1;
-            if (*(s16 *)(cycle_block + 4) == 0) {
+            cycle->blend -= 1;
+            if (cycle->blend == 0) {
@@ change 9 near line 1316 @@
-                *(StgPos *)((u8 *)obj + 0x14) = D_80131A14[cycle_block[0xEE]];
-                D_800B5274 = *(StgPos *)((u8 *)player + 0x14);
-                *(StgPos *)((u8 *)obj + 0xC4) = *(StgPos *)((u8 *)obj + 0x14);
-                *(s16 *)((u8 *)obj + 0x508) = 2;
-                *(s16 *)((u8 *)obj + 0x50A) = 9;
-                *(s16 *)((u8 *)obj + 0x50C) = 4;
-                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, (s16 *)((u8 *)obj + 0x508) , (s32 *)((u8 *)obj + 0x510) );
-                bearing = (Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos) + 0x1000) & 0xFFF;
-                if (contact & 1) {
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                obj->pos = (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fEE * sizeof(StgPos)));
+                D_800B5274 = player->pos;
+                *PS1_P(StgPos, PS1_A(obj) + 0xC4) = obj->pos;
+                cycle->probe[0] = 2;
+                cycle->probe[1] = 9;
+                cycle->probe[2] = 4;
+                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, cycle->probe , &cycle->probe_out );
+                bearing = (Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(obj->pos), PS1_STGPOS_VECTOR_ARG(player->pos)) + 0x1000) & 0xFFF;
+                if ((u32)contact & 1u) {
+                    cycle->direction = -1;
+                    turn_units = (u16)obj->f56 - (bearing - 0x1000);
@@ change 10 near line 1328 @@
-                    *(s8 *)(cycle_block + 0xEF) = 1;
-                    turn_units = *(u16 *)&obj->f56 - 0x1000; turn_units = bearing - turn_units;
+                    cycle->direction = 1;
+                    turn_units = (u16)obj->f56 - 0x1000; turn_units = bearing - turn_units;
@@ change 11 near line 1331 @@
-                *(s16 *)(cycle_block + 4) = (turn_units & 0xFFF) / 64;
+                cycle->blend = (turn_units & 0xFFF) / 64;
@@ change 12 near line 1336 @@
-            if (*(u16 *)(cycle_block + 4) & 1) {
+            if (cycle->blend & 1) {
@@ change 13 near line 1339 @@
-            turn_direction = *(s8 *)(cycle_block + 0xEF);
-            obj->f56 = (*(u16 *)&obj->f56 + ((s32)((u32)turn_direction << 6))) & 0xFFF;
-            *(u16 *)(cycle_block + 4) -= 1;
-            if ((s16)*(u16 *)(cycle_block + 4) <= 0) {
+            turn_direction = cycle->direction;
+            obj->f56 = ((u16)obj->f56 + ((s32)((u32)turn_direction << 6))) & 0xFFF;
+            cycle->blend -= 1;
+            if ((s16)cycle->blend <= 0) {
@@ change 14 near line 1349 @@
-                *(u16 *)cycle_block |= 1;
+                cycle->flags |= 1;
@@ change 15 near line 1303 @@
-                obj->f56 = *(u16 *)((u8 *)obj + 0x506);
-                *(u16 *)(cycle_block + 4) = D_80131A14[cycle_block[0xEE]].w + D_80131A14[cycle_block[0xED]].w;
+                obj->f56 = cycle->goal.w;
+                cycle->blend = D_80131A14[cycle->fEE].w + D_80131A14[cycle->fED].w;
@@ change 16 near line 1316 @@
-                *(StgPos *)((u8 *)obj + 0x14) = D_80131A14[cycle_block[0xEE]];
-                D_800B5274 = *(StgPos *)((u8 *)player + 0x14);
-                *(StgPos *)((u8 *)obj + 0xC4) = *(StgPos *)((u8 *)obj + 0x14);
-                *(s16 *)((u8 *)obj + 0x508) = 2;
-                *(s16 *)((u8 *)obj + 0x50A) = 9;
-                *(s16 *)((u8 *)obj + 0x50C) = 4;
-                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, (s16 *)((u8 *)obj + 0x508) , (s32 *)((u8 *)obj + 0x510) );
-                bearing = (Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos) + 0x1000) & 0xFFF;
+                obj->pos = D_80131A14[cycle->fEE];
+                D_800B5274 = player->pos;
+                *PS1_P(StgPos, PS1_A(obj) + 0xC4) = obj->pos;
+                cycle->probe[0] = 2;
+                cycle->probe[1] = 9;
+                cycle->probe[2] = 4;
+                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, cycle->probe , &cycle->probe_out );
+                bearing = (Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(obj->pos), PS1_STGPOS_VECTOR_ARG(player->pos)) + 0x1000) & 0xFFF;
@@ change 17 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    cycle->direction = -1;
+                    turn_units = (u16)obj->f56 - (bearing - 0x1000);
@@ change 18 near line 1296 @@
-            blend_step = *(s16 *)(cycle_block + 4);
-            blended_heading = blend_step * *(s16 *)((u8 *)obj + 0x506) + (0xE - blend_step) * *(s16 *)((u8 *)obj + 0x4FE);
-            obj->f56 = blended_heading / 14;
-            *(u16 *)(cycle_block + 4) += 1;
+            blend_step = (s16)cycle->blend;
+            blended_heading = (s32)((u32)(blend_step * cycle->goal.w) + (u32)((0xE - blend_step) * cycle->start.w));
+            obj->f56 = (s16)(blended_heading / 14);
+            cycle->blend += 1;
@@ change 19 near line 1316 @@
-                *(StgPos *)((u8 *)obj + 0x14) = D_80131A14[cycle_block[0xEE]];
-                D_800B5274 = *(StgPos *)((u8 *)player + 0x14);
-                *(StgPos *)((u8 *)obj + 0xC4) = *(StgPos *)((u8 *)obj + 0x14);
-                *(s16 *)((u8 *)obj + 0x508) = 2;
-                *(s16 *)((u8 *)obj + 0x50A) = 9;
-                *(s16 *)((u8 *)obj + 0x50C) = 4;
-                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, (s16 *)((u8 *)obj + 0x508) , (s32 *)((u8 *)obj + 0x510) );
-                bearing = (Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos) + 0x1000) & 0xFFF;
+                obj->pos = (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fEE * sizeof(StgPos)));
+                D_800B5274 = player->pos;
+                *PS1_P(StgPos, PS1_A(obj) + 0xC4) = obj->pos;
+                cycle->probe[0] = 2;
+                cycle->probe[1] = 9;
+                cycle->probe[2] = 4;
+                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, cycle->probe , &cycle->probe_out );
+                bearing = (Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(obj->pos), PS1_STGPOS_VECTOR_ARG(player->pos)) + 0x1000) & 0xFFF;
@@ change 20 near line 957 @@
-    u16 flags, f02, blend, f06, step, sum;
+    u16 flags, f02; s16 blend; u16 f06, step, sum;
@@ change 21 near line 1274 @@
-    s16 turn_units;
+    s32 turn_units;
@@ change 22 near line 1313 @@
-            *(u16 *)(cycle_block + 4) -= 1;
-            if (*(s16 *)(cycle_block + 4) == 0) {
+            cycle->blend -= 1;
+            if ((s16)cycle->blend == 0) {
@@ change 23 near line 1316 @@
-                *(StgPos *)((u8 *)obj + 0x14) = D_80131A14[cycle_block[0xEE]];
-                D_800B5274 = *(StgPos *)((u8 *)player + 0x14);
-                *(StgPos *)((u8 *)obj + 0xC4) = *(StgPos *)((u8 *)obj + 0x14);
-                *(s16 *)((u8 *)obj + 0x508) = 2;
-                *(s16 *)((u8 *)obj + 0x50A) = 9;
-                *(s16 *)((u8 *)obj + 0x50C) = 4;
-                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, (s16 *)((u8 *)obj + 0x508) , (s32 *)((u8 *)obj + 0x510) );
-                bearing = (Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos) + 0x1000) & 0xFFF;
+                obj->pos = (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fEE * sizeof(StgPos)));
+                player->fC4 = player->pos;
+                *PS1_P(StgPos, PS1_A(obj) + 0xC4) = obj->pos;
+                cycle->probe[0] = 2;
+                cycle->probe[1] = 9;
+                cycle->probe[2] = 4;
+                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, cycle->probe , &cycle->probe_out );
+                bearing = (Bearing_between_svec(PS1_P(SVECTOR, PS1_A(&obj->pos)), PS1_P(SVECTOR, PS1_A(&player->pos))) + 0x1000) & 0xFFF;
@@ change 24 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    cycle->direction = -1;
+                    turn_units = (u16)((const volatile StgRec *)obj)->f56 - (bearing - 0x1000);
@@ change 25 near line 1328 @@
-                    *(s8 *)(cycle_block + 0xEF) = 1;
-                    turn_units = *(u16 *)&obj->f56 - 0x1000; turn_units = bearing - turn_units;
+                    cycle->direction = 1;
+                    turn_units = (u16)((const volatile StgRec *)obj)->f56 - 0x1000; turn_units = bearing - turn_units;
@@ change 26 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    ((volatile LandingCycle *)cycle)->direction = -1;
+                    turn_units = (u16)obj->f56 - (bearing - 0x1000);
@@ change 27 near line 1328 @@
-                    *(s8 *)(cycle_block + 0xEF) = 1;
-                    turn_units = *(u16 *)&obj->f56 - 0x1000; turn_units = bearing - turn_units;
+                    ((volatile LandingCycle *)cycle)->direction = 1;
+                    turn_units = (u16)obj->f56 - 0x1000; turn_units = bearing - turn_units;
@@ change 28 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    cycle->direction = -1;
+                    turn_units = (s16)obj->f56 - (bearing - 0x1000);
@@ change 29 near line 1328 @@
-                    *(s8 *)(cycle_block + 0xEF) = 1;
-                    turn_units = *(u16 *)&obj->f56 - 0x1000; turn_units = bearing - turn_units;
+                    cycle->direction = 1;
+                    turn_units = (s16)obj->f56 - 0x1000; turn_units = bearing - turn_units;
@@ change 30 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    ((volatile LandingCycle *)cycle)->direction = -1;
+                    turn_units = (u16)((const volatile StgRec *)obj)->f56 - (bearing - 0x1000);
@@ change 31 near line 1328 @@
-                    *(s8 *)(cycle_block + 0xEF) = 1;
-                    turn_units = *(u16 *)&obj->f56 - 0x1000; turn_units = bearing - turn_units;
+                    ((volatile LandingCycle *)cycle)->direction = 1;
+                    turn_units = (u16)((const volatile StgRec *)obj)->f56 - 0x1000; turn_units = bearing - turn_units;
@@ change 32 near line 1316 @@
-                *(StgPos *)((u8 *)obj + 0x14) = D_80131A14[cycle_block[0xEE]];
-                D_800B5274 = *(StgPos *)((u8 *)player + 0x14);
-                *(StgPos *)((u8 *)obj + 0xC4) = *(StgPos *)((u8 *)obj + 0x14);
-                *(s16 *)((u8 *)obj + 0x508) = 2;
-                *(s16 *)((u8 *)obj + 0x50A) = 9;
-                *(s16 *)((u8 *)obj + 0x50C) = 4;
-                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, (s16 *)((u8 *)obj + 0x508) , (s32 *)((u8 *)obj + 0x510) );
-                bearing = (Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos) + 0x1000) & 0xFFF;
+                obj->pos = (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fEE * sizeof(StgPos)));
+                D_800B5274 = player->pos;
+                *PS1_P(StgPos, PS1_A(obj) + 0xC4) = obj->pos;
+                cycle->probe[0] = 2;
+                cycle->probe[1] = 9;
+                cycle->probe[2] = 4;
+                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, cycle->probe , &cycle->probe_out );
+                bearing = (Bearing_between_svec(PS1_P(SVECTOR, PS1_A(&obj->pos)), PS1_P(SVECTOR, PS1_A(&player->pos))) + 0x1000) & 0xFFF;
@@ change 33 near line 1303 @@
-                obj->f56 = *(u16 *)((u8 *)obj + 0x506);
-                *(u16 *)(cycle_block + 4) = D_80131A14[cycle_block[0xEE]].w + D_80131A14[cycle_block[0xED]].w;
+                obj->f56 = cycle->goal.w;
+                cycle->blend = *PS1_P(s16, cycle->fEE * sizeof(StgPos) + PS1_A(&D_80131A14[0].w)) + *PS1_P(s16, cycle->fED * sizeof(StgPos) + PS1_A(&D_80131A14[0].w));
@@ change 34 near line 1316 @@
-                *(StgPos *)((u8 *)obj + 0x14) = D_80131A14[cycle_block[0xEE]];
-                D_800B5274 = *(StgPos *)((u8 *)player + 0x14);
-                *(StgPos *)((u8 *)obj + 0xC4) = *(StgPos *)((u8 *)obj + 0x14);
-                *(s16 *)((u8 *)obj + 0x508) = 2;
-                *(s16 *)((u8 *)obj + 0x50A) = 9;
-                *(s16 *)((u8 *)obj + 0x50C) = 4;
-                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, (s16 *)((u8 *)obj + 0x508) , (s32 *)((u8 *)obj + 0x510) );
-                bearing = (Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos) + 0x1000) & 0xFFF;
+                obj->pos = *PS1_P(StgPos, cycle->fEE * sizeof(StgPos) + PS1_A(D_80131A14));
+                D_800B5274 = player->pos;
+                *PS1_P(StgPos, PS1_A(obj) + 0xC4) = obj->pos;
+                cycle->probe[0] = 2;
+                cycle->probe[1] = 9;
+                cycle->probe[2] = 4;
+                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, cycle->probe , &cycle->probe_out );
+                bearing = (Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(obj->pos), PS1_STGPOS_VECTOR_ARG(player->pos)) + 0x1000) & 0xFFF;
@@ change 35 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    ((volatile LandingCycle *)cycle)->direction = -1;
+                    turn_units = (u16)((volatile StgRec *)obj)->f56 - (bearing - 0x1000);
@@ change 36 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    ((volatile LandingCycle *)cycle)->direction = -1;
+                    turn_units = (u16)*PS1_P(u16, PS1_A(&obj->f56)) - (bearing - 0x1000);
@@ change 37 near line 1313 @@
-            *(u16 *)(cycle_block + 4) -= 1;
-            if (*(s16 *)(cycle_block + 4) == 0) {
+            if ((s16)(--cycle->blend) == 0) {
@@ change 38 near line 1313 @@
-            *(u16 *)(cycle_block + 4) -= 1;
-            if (*(s16 *)(cycle_block + 4) == 0) {
+            blend_step = (s16)(cycle->blend - 1);
+            cycle->blend = blend_step;
+            if (blend_step == 0) {
@@ change 39 near line 1273 @@
-    u16 bearing;
+    s32 bearing;
@@ change 40 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    turn_direction = -1;
+                    cycle->direction = turn_direction;
+                    turn_units = (u16)obj->f56 - (bearing - 0x1000);
@@ change 41 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    cycle->direction = (turn_direction = -1);
+                    turn_units = (u16)obj->f56 - (bearing - 0x1000);
@@ change 42 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    cycle->direction = -1;
+                    turn_units = obj->f56 - (bearing - 0x1000);
@@ change 43 near line 1313 @@
-            *(u16 *)(cycle_block + 4) -= 1;
-            if (*(s16 *)(cycle_block + 4) == 0) {
+            cycle->blend -= 1;
+            if (((u32)cycle->blend << 16) == 0) {
@@ change 44 near line 1313 @@
-            *(u16 *)(cycle_block + 4) -= 1;
-            if (*(s16 *)(cycle_block + 4) == 0) {
+            blend_step = cycle->blend - 1;
+            cycle->blend = blend_step;
+            if ((u32)blend_step << 16) break;
+            if (1) {
@@ change 45 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    cycle->direction = -1;
+                    turn_units = 0x1000 - (bearing - (u16)obj->f56);
@@ change 46 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    cycle->direction = -1;
+                    turn_units = ((const volatile StgRec *)obj)->f56 - (bearing - 0x1000);
@@ change 47 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    cycle->direction = -1;
+                    turn_units = bearing - 0x1000;
+                    turn_units = (u16)obj->f56 - turn_units;
@@ change 48 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    cycle->direction = -1;
+                    turn_units = (bearing - 0x1000) - (u16)obj->f56;
+                    turn_units = -turn_units;
@@ change 49 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    cycle->direction = -1;
+                    turn_units = ((u16)obj->f56 - bearing) & 0xFFF;
@@ change 50 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    cycle->direction = -1;
+                    turn_units = (u16)obj->f56 - (s16)(bearing - 0x1000);
@@ change 51 near line 1325 @@
-                    *(s8 *)(cycle_block + 0xEF) = -1;
-                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
+                    cycle->direction = -1;
+                    bearing -= 0x1000;
+                    turn_units = (u16)obj->f56 - (s16)bearing;
```

## P028 Stg_init_support_choice_actor

`src/ovl/st05/text_80113E6C.c`, 324 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| builtin-move | Full | 63 / 2362 / 320 | 1, 2 |
| compound-by-value | Full | 33 / 1739 / 368 | 3, 1, 4 |
| copy-through-dest-argument | Full | 19 / 1005 / 340 | 5, 1, 6 |
| cursor-store-snapshot | Full | 32 / 1358 / 344 | 7, 8 |
| four-word-argument | Full | 20 / 1050 / 340 | 9, 1, 10 |
| load-fixed-snapshot | Full | 23 / 1148 / 336 | 11, 12 |
| member-initializer | Full | 35 / 1736 / 364 | 1, 13 |
| ordinary-builtin-move | Normal | 63 / 2362 / 320 | 1, 2 |
| ordinary-compound-by-value | Normal | 31 / 1729 / 368 | 3, 1, 4 |
| ordinary-copy-through-dest-argument | Normal | 18 / 1000 / 340 | 5, 1, 6 |
| ordinary-cursor-store-snapshot | Normal | 32 / 1358 / 344 | 7, 8 |
| ordinary-four-word-argument | Normal | 19 / 1045 / 340 | 9, 1, 10 |
| ordinary-load-fixed-snapshot | Normal | 23 / 1148 / 336 | 11, 12 |
| ordinary-member-initializer | Normal | 33 / 1726 / 364 | 1, 13 |
| ordinary-pair-by-value | Normal | 47 / 3225 / 416 | 14, 1, 15 |
| ordinary-paired-snapshots | Normal | 30 / 1571 / 364 | 16, 17 |
| ordinary-read-before-copy | Normal | 22 / 1103 / 336 | 11, 18 |
| ordinary-register-snapshot | Normal | 17 / 825 / 336 | 19, 20 |
| ordinary-returned-value | Normal | 27 / 1361 / 356 | 21, 1, 22 |
| ordinary-scalar-value-argument | Normal | 18 / 1000 / 340 | 23, 1, 10 |
| ordinary-snapshot-array-view | Normal | 34 / 1643 / 344 | 24, 25 |
| ordinary-snapshot-components | Normal | 17 / 825 / 336 | 26, 20 |
| ordinary-snapshot-through-motion | Normal | 22 / 1103 / 336 | 11, 27 |
| pair-by-value | Full | 49 / 3235 / 416 | 14, 1, 15 |
| paired-snapshots | Full | 32 / 1581 / 364 | 16, 17 |
| read-before-copy | Full | 22 / 1103 / 336 | 11, 18 |
| register-snapshot | Full | 18 / 830 / 336 | 19, 20 |
| returned-value | Full | 28 / 1366 / 356 | 21, 1, 22 |
| scalar-value-argument | Full | 19 / 1005 / 340 | 23, 1, 10 |
| snapshot-array-view | Full | 34 / 1643 / 344 | 24, 25 |
| snapshot-components | Full | 18 / 830 / 336 | 26, 20 |
| snapshot-through-motion | Full | 22 / 1103 / 336 | 11, 27 |

```diff
@@ change 1 near line 1838 @@
-    StgPos32 fix;
@@ change 2 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    __builtin_memmove(D_80137F58, &((StgMove *)rec)->fix, sizeof(StgPos32));
@@ change 3 near line 1836 @@
+static inline void copy_fixed_position(StgPos32 *dest, StgPos32 value) { *dest = value; }
@@ change 4 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    copy_fixed_position(D_80137F58, ((StgMove *)rec)->fix);
@@ change 5 near line 1836 @@
+static inline void copy_fixed_position(s32 x, s32 y, s32 z, s32 w, StgPos32 *dest) { dest->x = x; dest->y = y; dest->z = z; dest->w = w; }
@@ change 6 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    copy_fixed_position(((StgMove *)rec)->fix.x, ((StgMove *)rec)->fix.y, ((StgMove *)rec)->fix.z, ((StgMove *)rec)->fix.w, D_80137F58);
@@ change 7 near line 1838 @@
-    StgPos32 fix;
+    s32 x, y, z, w;
+    s32 *dest = ((StgPos32Arr *)D_80137F58)->values;
@@ change 8 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    x = ((StgMove *)rec)->fix.x;
+    y = ((StgMove *)rec)->fix.y;
+    z = ((StgMove *)rec)->fix.z;
+    w = ((StgMove *)rec)->fix.w;
+    *dest++ = x;
+    *dest++ = y;
+    *dest++ = z;
+    *dest++ = w;
@@ change 9 near line 1836 @@
+static inline void copy_fixed_position(StgPos32 *dest, s32 x, s32 y, s32 z, s32 w) { *dest = (StgPos32){x, y, z, w}; }
@@ change 10 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    copy_fixed_position(D_80137F58, ((StgMove *)rec)->fix.x, ((StgMove *)rec)->fix.y, ((StgMove *)rec)->fix.z, ((StgMove *)rec)->fix.w);
@@ change 11 near line 1838 @@
-    StgPos32 fix;
+    s32 x, y, z, w;
+    StgPos32 *dest = D_80137F58;
@@ change 12 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    x = ((StgMove *)rec)->fix.x;
+    y = ((StgMove *)rec)->fix.y;
+    z = ((StgMove *)rec)->fix.z;
+    w = ((StgMove *)rec)->fix.w;
+    *dest = (StgPos32){x, y, z, w};
@@ change 13 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    D_80137F58[0] = (StgPos32){((StgMove *)rec)->fix.x, ((StgMove *)rec)->fix.y, ((StgMove *)rec)->fix.z, ((StgMove *)rec)->fix.w};
@@ change 14 near line 1836 @@
+typedef struct { s32 a, b; } FixedPair;
+static inline void copy_fixed_position(StgPos32 *dest, FixedPair xy, FixedPair zw) { dest->x = xy.a; dest->y = xy.b; dest->z = zw.a; dest->w = zw.b; }
@@ change 15 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    copy_fixed_position(D_80137F58, (FixedPair){((StgMove *)rec)->fix.x, ((StgMove *)rec)->fix.y}, (FixedPair){((StgMove *)rec)->fix.z, ((StgMove *)rec)->fix.w});
@@ change 16 near line 1838 @@
-    StgPos32 fix;
+    long long xy, zw;
@@ change 17 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    __builtin_memcpy(&xy, &((StgMove *)rec)->fix.x, 8);
+    __builtin_memcpy(&zw, &((StgMove *)rec)->fix.z, 8);
+    __builtin_memcpy((u8 *)D_80137F58, &xy, 8);
+    __builtin_memcpy((u8 *)D_80137F58 + 8, &zw, 8);
@@ change 18 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    x = ((StgMove *)rec)->fix.x;
+    y = ((StgMove *)rec)->fix.y;
+    z = ((StgMove *)rec)->fix.z;
+    w = ((StgMove *)rec)->fix.w;
+    dest->x = x;
+    dest->y = y;
+    dest->z = z;
+    dest->w = w;
@@ change 19 near line 1838 @@
-    StgPos32 fix;
+    register s32 x, y, z, w;
@@ change 20 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    x = ((StgMove *)rec)->fix.x;
+    y = ((StgMove *)rec)->fix.y;
+    z = ((StgMove *)rec)->fix.z;
+    w = ((StgMove *)rec)->fix.w;
+    D_80137F58[0].x = x;
+    D_80137F58[0].y = y;
+    D_80137F58[0].z = z;
+    D_80137F58[0].w = w;
@@ change 21 near line 1836 @@
+static inline StgPos32 support_fixed_position(const StgMove *actor) { return actor->fix; }
@@ change 22 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    D_80137F58[0] = support_fixed_position((StgMove *)rec);
@@ change 23 near line 1836 @@
+static inline void copy_fixed_position(StgPos32 *dest, s32 x, s32 y, s32 z, s32 w) { dest->x = x; dest->y = y; dest->z = z; dest->w = w; }
@@ change 24 near line 1838 @@
-    StgPos32 fix;
+    s32 x, y, z, w;
+    StgMotionArr *motion = (StgMotionArr *)rec;
@@ change 25 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    x = motion->fix.values[0];
+    y = motion->fix.values[1];
+    z = motion->fix.values[2];
+    w = motion->fix.values[3];
+    D_80137F58[0].x = x;
+    D_80137F58[0].y = y;
+    D_80137F58[0].z = z;
+    D_80137F58[0].w = w;
@@ change 26 near line 1838 @@
-    StgPos32 fix;
+    s32 x, y, z, w;
@@ change 27 near line 1851 @@
-    fix = ((StgMove *)rec)->fix;
-    D_80137F58[0] = fix;
+    x = ((StgMove *)rec)->fix.x;
+    y = ((StgMove *)rec)->fix.y;
+    z = ((StgMove *)rec)->fix.z;
+    w = ((StgMove *)rec)->fix.w;
+    (*dest).x = x;
+    (*dest).y = y;
+    (*dest).z = z;
+    (*dest).w = w;
```

## P006 Stg_step_sprite_sequences_alt

`src/ovl/st00/text_8010A9C8.c`, 312 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| advance-channel | Full | 39 / 2665 / 308 | 1, 2 |
| advance-then-read | Full | 39 / 2665 / 308 | 1, 2 |
| channel-inline-offset | Full | 49 / 2950 / 316 | 3, 2 |
| next-entry-address | Full | 39 / 2665 / 308 | 4, 2 |
| ordinary-advance-channel | Normal | 39 / 2665 / 308 | 1, 2 |
| ordinary-advance-then-read | Normal | 39 / 2665 / 308 | 1, 2 |
| ordinary-channel-inline-offset | Normal | 49 / 2950 / 316 | 3, 2 |
| ordinary-next-entry-address | Normal | 39 / 2665 / 308 | 4, 2 |
| ordinary-sprite-result | Normal | 57 / 4270 / 332 | 5, 6 |
| sprite-result | Full | 57 / 4270 / 332 | 5, 6 |

```diff
@@ change 1 near line 2152 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeq *entry;
+    s16 ticks;
+    u16 current;
+    u32 next;
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeq, address);
+    if ((s16)current == entry->ticks) {
+        next = address + sizeof(*entry);
+        *cursor = next;
+        ticks = entry[1].ticks;
+        if (ticks <= 0) *cursor = next + ticks * sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, *cursor)->id, 0x2A, 0x33, 6));
+    }
+}
@@ change 2 near line 2153 @@
-    StgSeq *p;
-    u32 c, next;
-    s16 t;
-    u16 n;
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
+    step_sprite_channel(obj, &D_80122490, &D_80122494, 0x110010);
+    step_sprite_channel(obj, &D_80122498, &D_8012249C, 0x130012);
@@ change 3 near line 2152 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeq *entry;
+    s16 ticks;
+    u16 current;
+    u32 next;
+    current = *elapsed + 1;
+    *elapsed = current;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeq, address);
+    if ((s16)current == entry->ticks) {
+        next = address + sizeof(*entry);
+        *cursor = next;
+        ticks = PS1_P_LOW(StgSeq, next)->ticks;
+        if (ticks <= 0) *cursor += ticks * sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, *cursor)->id, 0x2A, 0x33, 6));
+    }
+}
@@ change 4 near line 2152 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeq *entry;
+    s16 ticks;
+    u16 current;
+    u32 next;
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeq, address);
+    if ((s16)current == entry->ticks) {
+        next = address + sizeof(*entry);
+        *cursor = next;
+        ticks = PS1_P_LOW(StgSeq, next)->ticks;
+        if (ticks <= 0) *cursor = next + ticks * sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, *cursor)->id, 0x2A, 0x33, 6));
+    }
+}
@@ change 5 near line 2152 @@
+static inline int step_sprite_channel(volatile u32 *cursor, u16 *elapsed) {
+    u32 address;
+    StgSeq *entry;
+    s16 ticks;
+    u16 current;
+    u32 next;
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeq, address);
+    if ((s16)current == entry->ticks) {
+        next = address + sizeof(*entry);
+        *cursor = next;
+        ticks = entry[1].ticks;
+        if (ticks <= 0) *cursor = next + ticks * sizeof(*entry);
+        *elapsed = 0;
+        return PS1_P_LOW(StgSeq, *cursor)->id;
+    }
+    return -1;
+}
@@ change 6 near line 2153 @@
-    StgSeq *p;
-    u32 c, next;
-    s16 t;
-    u16 n;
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
+    int sprite;
+    sprite = step_sprite_channel(&D_80122490, &D_80122494);
+    if (sprite >= 0) Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(sprite, 0x2A, 0x33, 6));
+    sprite = step_sprite_channel(&D_80122498, &D_8012249C);
+    if (sprite >= 0) Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(sprite, 0x2A, 0x33, 6));
```

## P005 Stg_step_sprite_sequences

`src/ovl/st00/text_8010A9C8.c`, 312 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| advance-channel | Full | 39 / 2665 / 308 | 1, 2 |
| advance-then-read | Full | 39 / 2665 / 308 | 1, 2 |
| channel-inline-offset | Full | 49 / 2945 / 316 | 3, 2 |
| next-entry-address | Full | 39 / 2665 / 308 | 4, 2 |
| ordinary-advance-channel | Normal | 39 / 2665 / 308 | 1, 2 |
| ordinary-advance-then-read | Normal | 39 / 2665 / 308 | 1, 2 |
| ordinary-channel-inline-offset | Normal | 49 / 2950 / 316 | 3, 2 |
| ordinary-next-entry-address | Normal | 39 / 2665 / 308 | 4, 2 |
| ordinary-sprite-result | Normal | 57 / 4270 / 332 | 5, 6 |
| sprite-result | Full | 57 / 4265 / 332 | 5, 6 |

```diff
@@ change 1 near line 1749 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeq *entry;
+    s16 ticks;
+    u16 current;
+    u32 next;
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeq, address);
+    if ((s16)current == entry->ticks) {
+        next = address + sizeof(*entry);
+        *cursor = next;
+        ticks = entry[1].ticks;
+        if (ticks <= 0) *cursor = next + ticks * sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, *cursor)->id, 0x2A, 0x33, 6));
+    }
+}
@@ change 2 near line 1750 @@
-    StgSeq *p;
-    u32 c, next;
-    s16 t;
-    u16 n;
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
+    step_sprite_channel(obj, &D_80122478, &D_8012247C, 0x110010);
+    step_sprite_channel(obj, &D_80122480, &D_80122484, 0x130012);
@@ change 3 near line 1749 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeq *entry;
+    s16 ticks;
+    u16 current;
+    u32 next;
+    current = *elapsed + 1;
+    *elapsed = current;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeq, address);
+    if ((s16)current == entry->ticks) {
+        next = address + sizeof(*entry);
+        *cursor = next;
+        ticks = PS1_P_LOW(StgSeq, next)->ticks;
+        if (ticks <= 0) *cursor += ticks * sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, *cursor)->id, 0x2A, 0x33, 6));
+    }
+}
@@ change 4 near line 1749 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeq *entry;
+    s16 ticks;
+    u16 current;
+    u32 next;
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeq, address);
+    if ((s16)current == entry->ticks) {
+        next = address + sizeof(*entry);
+        *cursor = next;
+        ticks = PS1_P_LOW(StgSeq, next)->ticks;
+        if (ticks <= 0) *cursor = next + ticks * sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, *cursor)->id, 0x2A, 0x33, 6));
+    }
+}
@@ change 5 near line 1749 @@
+static inline int step_sprite_channel(volatile u32 *cursor, u16 *elapsed) {
+    u32 address;
+    StgSeq *entry;
+    s16 ticks;
+    u16 current;
+    u32 next;
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeq, address);
+    if ((s16)current == entry->ticks) {
+        next = address + sizeof(*entry);
+        *cursor = next;
+        ticks = entry[1].ticks;
+        if (ticks <= 0) *cursor = next + ticks * sizeof(*entry);
+        *elapsed = 0;
+        return PS1_P_LOW(StgSeq, *cursor)->id;
+    }
+    return -1;
+}
@@ change 6 near line 1750 @@
-    StgSeq *p;
-    u32 c, next;
-    s16 t;
-    u16 n;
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
+    int sprite;
+    sprite = step_sprite_channel(&D_80122478, &D_8012247C);
+    if (sprite >= 0) Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(sprite, 0x2A, 0x33, 6));
+    sprite = step_sprite_channel(&D_80122480, &D_80122484);
+    if (sprite >= 0) Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(sprite, 0x2A, 0x33, 6));
```

## P019 St03_step_area_2_scene_select

`src/ovl/st03/text.c`, 724 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| combine-finish | Full | 60 / 1967 / 700 | 1, 2, 3, 4, 5 |
| hold-actor-address | Full | 41 / 1212 / 728 | 1, 2, 6 |
| ordinary-combine-finish | Normal | 60 / 1967 / 700 | 1, 2, 3, 4, 5 |
| ordinary-hold-actor-address | Normal | 41 / 1212 / 728 | 1, 2, 6 |
| ordinary-scope-scene-change | Normal | 37 / 1132 / 728 | 1, 7, 2, 8, 9 |
| ordinary-shared-fade | Normal | 63 / 2047 / 700 | 1, 2, 3, 4, 5, 10 |
| ordinary-single-actor-address | Normal | 41 / 1212 / 728 | 1, 2, 10 |
| ordinary-spawned-owner | Normal | 37 / 1132 / 728 | 1, 2 |
| ordinary-switch-idle | Normal | 83 / 3792 / 696 | 1, 2, 11 |
| scope-scene-change | Full | 37 / 1132 / 728 | 1, 7, 2, 8, 9 |
| shared-fade | Full | 63 / 2047 / 700 | 1, 2, 3, 4, 5, 10 |
| single-actor-address | Full | 41 / 1212 / 728 | 1, 2, 10 |
| spawned-owner | Full | 37 / 1132 / 728 | 1, 2 |
| switch-idle | Full | 83 / 3792 / 696 | 1, 2, 11 |

```diff
@@ change 1 near line 300 @@
-    u8 *spawned;
+    StgRec *spawned;
@@ change 2 near line 323 @@
-                spawned = Scene_spawn_record(D_80116754);
-                spawned[6] &= 0xDF;
+                spawned = (StgRec *)Scene_spawn_record(D_80116754);
+                spawned->f06 &= 0xDF;
@@ change 3 near line 331 @@
-            if (Sce_flag_test(0xD) != 0) {
+            if (Sce_flag_test(0xD)) {
@@ change 4 near line 333 @@
-                func_8001DA8C(0x60A);
-                ctl->state = 0xFF;
-                break;
+            } else {
+                Sce_flag_test(4);
+                Stg_spawn_list_by_index(6);
@@ change 5 near line 337 @@
-            if (Sce_flag_test(4) != 0) {
-                Stg_spawn_list_by_index(6);
-                func_8001DA8C(0x60A);
-                ctl->state = 0xFF;
-                break;
-            }
-            Stg_spawn_list_by_index(6);
@@ change 6 near line 374 @@
-            actor = PS1_P(ObjHdr, Scene_slot_actors[0]);
-            if (actor->flag != 0) {
-                func_80031824((u8 *)actor);
+            val = Scene_slot_actors[0];
+            actor = PS1_P(ObjHdr, val);
+            if (PS1_P(ObjHdr, val)->flag != 0) {
+                func_80031824(PS1_P(u8, val));
@@ change 7 near line 302 @@
-    u32 val;
@@ change 8 near line 366 @@
-    case 4:
-        val = Scene_slot_actors[0];
+    case 4: {
+        u32 val = Scene_slot_actors[0];
@@ change 9 near line 372 @@
+    }
@@ change 10 near line 374 @@
-            actor = PS1_P(ObjHdr, Scene_slot_actors[0]);
+            val = Scene_slot_actors[0];
+            actor = PS1_P(ObjHdr, val);
@@ change 11 near line 383 @@
-    case 0xFF:
-        break;
+    default:
+        return;
```

## P004 Stg_step_sequences_ab

`src/ovl/st00/text_8010A9C8.c`, 360 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| advance-channel | Full | 55 / 2719 / 344 | 1, 2 |
| advance-then-read | Full | 63 / 3054 / 352 | 3, 2 |
| next-entry-address | Full | 55 / 2719 / 344 | 4, 2 |
| ordinary-advance-channel | Normal | 55 / 2719 / 344 | 1, 2 |
| ordinary-advance-then-read | Normal | 63 / 3054 / 352 | 3, 2 |
| ordinary-next-entry-address | Normal | 55 / 2719 / 344 | 4, 2 |
| ordinary-sprite-result | Normal | 76 / 3999 / 376 | 5, 6 |
| sprite-result | Full | 76 / 3999 / 376 | 5, 6 |

```diff
@@ change 1 near line 1185 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeq *entry;
+    s16 ticks;
+    u16 current;
+    ticks = PS1_P_LOW(StgSeq, *cursor)->ticks;
+    if (ticks <= 0) {
+        *elapsed = 0;
+        *cursor += ticks * sizeof(*entry);
+    }
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeq, address);
+    if ((s16)current == entry->ticks) {
+        *cursor = address + sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
+    }
+}
@@ change 2 near line 1186 @@
-    StgSeq *p;
-    u32 c;
-    s16 d;
-    u16 n;
-    d = PS1_P_LOW(StgSeq, D_80122460)->ticks;
-    if (d <= 0) {
-        D_80122464 = 0;
-        D_80122460 += d * 4;
-    }
-    n = D_80122464 + 1;
-    D_80122464 = n;
-    c = D_80122460;
-    p = PS1_P_LOW(StgSeq, c);
-    if ((s16)n == p->ticks) {
-        D_80122460 = c + 4;
-        D_80122464 = 0;
-        Model_rows_copy_with_delta(a->f88, 0x110010, Math_pack_divmod_scaled(p[1].id, 0x2A, 0x33, 6));
-    }
-    d = PS1_P_LOW(StgSeq, D_80122468)->ticks;
-    if (d <= 0) {
-        D_8012246C = 0;
-        D_80122468 += d * 4;
-    }
-    n = D_8012246C + 1;
-    D_8012246C = n;
-    c = D_80122468;
-    p = PS1_P_LOW(StgSeq, c);
-    if ((s16)n == p->ticks) {
-        D_80122468 = c + 4;
-        D_8012246C = 0;
-        Model_rows_copy_with_delta(a->f88, 0x130012, Math_pack_divmod_scaled(p[1].id, 0x2A, 0x33, 6));
-    }
+    step_sprite_channel(a, &D_80122460, &D_80122464, 0x110010);
+    step_sprite_channel(a, &D_80122468, &D_8012246C, 0x130012);
@@ change 3 near line 1185 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeq *entry;
+    s16 ticks;
+    u16 current;
+    ticks = PS1_P_LOW(StgSeq, *cursor)->ticks;
+    if (ticks <= 0) {
+        *elapsed = 0;
+        *cursor += ticks * sizeof(*entry);
+    }
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeq, address);
+    if ((s16)current == entry->ticks) {
+        *cursor = address + sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, *cursor)->id, 0x2A, 0x33, 6));
+    }
+}
@@ change 4 near line 1185 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeq *entry;
+    s16 ticks;
+    u16 current;
+    ticks = PS1_P_LOW(StgSeq, *cursor)->ticks;
+    if (ticks <= 0) {
+        *elapsed = 0;
+        *cursor += ticks * sizeof(*entry);
+    }
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeq, address);
+    if ((s16)current == entry->ticks) {
+        *cursor = address + sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(PS1_P_LOW(StgSeq, address + sizeof(*entry))->id, 0x2A, 0x33, 6));
+    }
+}
@@ change 5 near line 1185 @@
+static inline int step_sprite_channel(volatile u32 *cursor, u16 *elapsed) {
+    u32 address;
+    StgSeq *entry;
+    s16 ticks;
+    u16 current;
+    ticks = PS1_P_LOW(StgSeq, *cursor)->ticks;
+    if (ticks <= 0) {
+        *elapsed = 0;
+        *cursor += ticks * sizeof(*entry);
+    }
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeq, address);
+    if ((s16)current == entry->ticks) {
+        *cursor = address + sizeof(*entry);
+        *elapsed = 0;
+        return entry[1].id;
+    }
+    return -1;
+}
@@ change 6 near line 1186 @@
-    StgSeq *p;
-    u32 c;
-    s16 d;
-    u16 n;
-    d = PS1_P_LOW(StgSeq, D_80122460)->ticks;
-    if (d <= 0) {
-        D_80122464 = 0;
-        D_80122460 += d * 4;
-    }
-    n = D_80122464 + 1;
-    D_80122464 = n;
-    c = D_80122460;
-    p = PS1_P_LOW(StgSeq, c);
-    if ((s16)n == p->ticks) {
-        D_80122460 = c + 4;
-        D_80122464 = 0;
-        Model_rows_copy_with_delta(a->f88, 0x110010, Math_pack_divmod_scaled(p[1].id, 0x2A, 0x33, 6));
-    }
-    d = PS1_P_LOW(StgSeq, D_80122468)->ticks;
-    if (d <= 0) {
-        D_8012246C = 0;
-        D_80122468 += d * 4;
-    }
-    n = D_8012246C + 1;
-    D_8012246C = n;
-    c = D_80122468;
-    p = PS1_P_LOW(StgSeq, c);
-    if ((s16)n == p->ticks) {
-        D_80122468 = c + 4;
-        D_8012246C = 0;
-        Model_rows_copy_with_delta(a->f88, 0x130012, Math_pack_divmod_scaled(p[1].id, 0x2A, 0x33, 6));
-    }
+    int sprite;
+    sprite = step_sprite_channel(&D_80122460, &D_80122464);
+    if (sprite >= 0) Model_rows_copy_with_delta(a->f88, 0x110010, Math_pack_divmod_scaled(sprite, 0x2A, 0x33, 6));
+    sprite = step_sprite_channel(&D_80122468, &D_8012246C);
+    if (sprite >= 0) Model_rows_copy_with_delta(a->f88, 0x130012, Math_pack_divmod_scaled(sprite, 0x2A, 0x33, 6));
```

## P003 Stg_interactive_object_state

`src/ovl/st00/text_80106B10.c`, 1080 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| advance-with-flags | Full | 61 / 3095 / 1016 | 1, 2, 3, 4, 5, 6, 7 |
| explicit-state-skips | Full | 53 / 2540 / 1016 | 4, 5, 6, 7 |
| ordinary-advance-with-flags | Normal | 61 / 3095 / 1016 | 1, 2, 3, 4, 5, 6, 7 |
| ordinary-explicit-state-skips | Normal | 53 / 2540 / 1016 | 4, 5, 6, 7 |

```diff
@@ change 1 near line 294 @@
-    u8 next;
@@ change 2 near line 327 @@
-            next = obj->f08 + 1;
+            obj->f08++;
@@ change 3 near line 330 @@
-            obj->f08 = next;
@@ change 4 near line 340 @@
+            obj->f08++;
@@ change 5 near line 341 @@
-            obj->f08 = obj->f08 + 1;
-        }
-        obj->f08 = obj->f08 + 1;
+            obj->f08 += 2;
+        }
@@ change 6 near line 383 @@
+            obj->f08++;
@@ change 7 near line 384 @@
-            obj->f08 = obj->f08 + 1;
-        }
-        obj->f08 = obj->f08 + 1;
+            obj->f08 += 2;
+        }
```

## P015 Stg_scene_step_start

`src/ovl/st02/text.c`, 792 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| cd-mode-late | Full | 13 / 1030 / 808 | 1, 2, 3, 4, 5 |
| explicit-overlay-arm | Full | 30 / 920 / 808 | 1, 2, 3, 6 |
| ordinary-cd-mode-late | Normal | 13 / 1030 / 808 | 1, 2, 3, 4, 5 |
| ordinary-explicit-overlay-arm | Normal | 30 / 920 / 808 | 1, 2, 3, 6 |
| ordinary-phase-local | Normal | 25 / 905 / 800 | 1, 2, 3, 7 |
| ordinary-post-overlay-bool | Normal | 13 / 1030 / 808 | 1, 2, 3, 7, 8, 5 |
| ordinary-scene-and-cd-mode | Normal | 50 / 1238 / 800 | 9, 10, 11, 12, 3, 13, 14, 15, 7, 16, 17, 18, 19 |
| ordinary-scene-state-access | Normal | 50 / 1238 / 800 | 9, 10, 11, 12, 3, 13, 14, 15, 7, 18, 19 |
| ordinary-store-before-overlay | Normal | 25 / 905 / 800 | 1, 2, 3, 7, 16, 17 |
| phase-local | Full | 25 / 905 / 800 | 1, 2, 3, 7 |
| post-overlay-bool | Full | 13 / 1030 / 808 | 1, 2, 3, 7, 8, 5 |
| scene-and-cd-mode | Full | 50 / 1238 / 800 | 9, 10, 11, 12, 3, 13, 14, 15, 7, 16, 17, 18, 19 |
| scene-state-access | Full | 50 / 1238 / 800 | 9, 10, 11, 12, 3, 13, 14, 15, 7, 18, 19 |
| store-before-overlay | Full | 25 / 905 / 800 | 1, 2, 3, 7, 16, 17 |

```diff
@@ change 1 near line 1215 @@
-    s32 cd_extra = 0;
+    s32 cd_extra;
@@ change 2 near line 1230 @@
-            *(s32 *)((u8 *)scene + 0xC) = 0x14;
+            ((StgStepHdl *)scene)->f0C = 0x14;
@@ change 3 near line 1235 @@
-        *(u32 *)((u8 *)scene + 0xC) -= 1u;
-        if (*(s32 *)((u8 *)scene + 0xC) == 0) {
+        ((StgStepHdl *)scene)->f0C = (u32)((StgStepHdl *)scene)->f0C - 1u;
+        if (((StgStepHdl *)scene)->f0C == 0) {
@@ change 4 near line 1256 @@
-            cd_extra = PSX_TAG_ADDR_MASK;
+            cd_extra = 1;
+        } else {
+            cd_extra = 0;
@@ change 5 near line 1285 @@
-            Cd_enqueue_2(0, 1, cd_extra);
+            Cd_enqueue_2(0, 1, cd_extra ? PSX_TAG_ADDR_MASK : 0);
@@ change 6 near line 1257 @@
+        } else {
+            cd_extra = 0;
@@ change 7 near line 1252 @@
+        cd_extra = 0;
@@ change 8 near line 1256 @@
-            cd_extra = PSX_TAG_ADDR_MASK;
+            cd_extra = 1;
@@ change 9 near line 1215 @@
-    s32 cd_extra = 0;
-    switch (((StgRec *)scene)->f04) {
+    StgRec *control = (StgRec *)scene;
+    s32 cd_extra;
+    switch (control->f04) {
@@ change 10 near line 1221 @@
-            ((StgRec *)scene)->f04 += 1;
+            control->f04 += 1;
@@ change 11 near line 1226 @@
-        ((StgRec *)scene)->f04 += 1;
+        control->f04 += 1;
@@ change 12 near line 1230 @@
-            *(s32 *)((u8 *)scene + 0xC) = 0x14;
-            ((StgRec *)scene)->f04 += 1;
+            ((StgStepHdl *)scene)->f0C = 0x14;
+            control->f04 += 1;
@@ change 13 near line 1238 @@
-            ((StgRec *)scene)->f04 += 1;
+            control->f04 += 1;
@@ change 14 near line 1243 @@
-        ((StgRec *)scene)->f04 += 1;
+        control->f04 += 1;
@@ change 15 near line 1248 @@
-            ((StgRec *)scene)->f04 += 1;
+            control->f04 += 1;
@@ change 16 near line 1255 @@
+            cd_extra = PSX_TAG_ADDR_MASK;
@@ change 17 near line 1256 @@
-            cd_extra = PSX_TAG_ADDR_MASK;
@@ change 18 near line 1270 @@
-        if (((StgRec *)scene)->f04 == 6 && Fade_timer == 0) {
+        if (control->f04 == 6 && Fade_timer == 0) {
@@ change 19 near line 1283 @@
-            ((StgRec *)scene)->f00 = 0;
+            control->f00 = 0;
```

## P016 Stg_step_sequences_ab

`src/ovl/st02/text.c`, 360 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| advance-channel | Full | 54 / 2714 / 344 | 1, 2 |
| advance-then-read | Full | 62 / 3194 / 352 | 3, 2 |
| next-entry-address | Full | 54 / 2714 / 344 | 4, 2 |
| ordinary-advance-channel | Normal | 55 / 2719 / 344 | 1, 2 |
| ordinary-advance-then-read | Normal | 63 / 3054 / 352 | 3, 2 |
| ordinary-next-entry-address | Normal | 55 / 2719 / 344 | 4, 2 |
| ordinary-sprite-result | Normal | 76 / 3999 / 376 | 5, 6 |
| sprite-result | Full | 77 / 4154 / 376 | 5, 6 |

```diff
@@ change 1 near line 1685 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeqEnt *entry;
+    s16 ticks;
+    u16 current;
+    ticks = PS1_P_LOW(StgSeqEnt, *cursor)->ticks;
+    if (ticks <= 0) {
+        *elapsed = 0;
+        *cursor += ticks * sizeof(*entry);
+    }
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeqEnt, address);
+    if ((s16)current == entry->ticks) {
+        *cursor = address + sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
+    }
+}
@@ change 2 near line 1686 @@
-    StgSeqEnt *entry;
-    u32 cursor;
-    s16 duration;
-    u16 elapsed_ticks;
-    duration = PS1_P_LOW(StgSeqEnt, D_8010A5F8)->ticks;
-    if (duration <= 0) {
-        D_8010A5FC = 0;
-        D_8010A5F8 += duration * 4;
-    }
-    elapsed_ticks = D_8010A5FC + 1;
-    D_8010A5FC = elapsed_ticks;
-    cursor = D_8010A5F8;
-    entry = PS1_P_LOW(StgSeqEnt, cursor);
-    if ((s16)elapsed_ticks == entry->ticks) {
-        D_8010A5F8 = cursor + 4;
-        D_8010A5FC = 0;
-        Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
-    }
-    duration = PS1_P_LOW(StgSeqEnt, D_8010A600)->ticks;
-    if (duration <= 0) {
-        D_8010A604 = 0;
-        D_8010A600 += duration * 4;
-    }
-    elapsed_ticks = D_8010A604 + 1;
-    D_8010A604 = elapsed_ticks;
-    cursor = D_8010A600;
-    entry = PS1_P_LOW(StgSeqEnt, cursor);
-    if ((s16)elapsed_ticks == entry->ticks) {
-        D_8010A600 = cursor + 4;
-        D_8010A604 = 0;
-        Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
-    }
+    step_sprite_channel(rec, &D_8010A5F8, &D_8010A5FC, 0x110010);
+    step_sprite_channel(rec, &D_8010A600, &D_8010A604, 0x130012);
@@ change 3 near line 1685 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeqEnt *entry;
+    s16 ticks;
+    u16 current;
+    ticks = PS1_P_LOW(StgSeqEnt, *cursor)->ticks;
+    if (ticks <= 0) {
+        *elapsed = 0;
+        *cursor += ticks * sizeof(*entry);
+    }
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeqEnt, address);
+    if ((s16)current == entry->ticks) {
+        *cursor = address + sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(PS1_P_LOW(StgSeqEnt, *cursor)->id, 0x2A, 0x33, 6));
+    }
+}
@@ change 4 near line 1685 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeqEnt *entry;
+    s16 ticks;
+    u16 current;
+    ticks = PS1_P_LOW(StgSeqEnt, *cursor)->ticks;
+    if (ticks <= 0) {
+        *elapsed = 0;
+        *cursor += ticks * sizeof(*entry);
+    }
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeqEnt, address);
+    if ((s16)current == entry->ticks) {
+        *cursor = address + sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(PS1_P_LOW(StgSeqEnt, address + sizeof(*entry))->id, 0x2A, 0x33, 6));
+    }
+}
@@ change 5 near line 1685 @@
+static inline int step_sprite_channel(volatile u32 *cursor, u16 *elapsed) {
+    u32 address;
+    StgSeqEnt *entry;
+    s16 ticks;
+    u16 current;
+    ticks = PS1_P_LOW(StgSeqEnt, *cursor)->ticks;
+    if (ticks <= 0) {
+        *elapsed = 0;
+        *cursor += ticks * sizeof(*entry);
+    }
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeqEnt, address);
+    if ((s16)current == entry->ticks) {
+        *cursor = address + sizeof(*entry);
+        *elapsed = 0;
+        return entry[1].id;
+    }
+    return -1;
+}
@@ change 6 near line 1686 @@
-    StgSeqEnt *entry;
-    u32 cursor;
-    s16 duration;
-    u16 elapsed_ticks;
-    duration = PS1_P_LOW(StgSeqEnt, D_8010A5F8)->ticks;
-    if (duration <= 0) {
-        D_8010A5FC = 0;
-        D_8010A5F8 += duration * 4;
-    }
-    elapsed_ticks = D_8010A5FC + 1;
-    D_8010A5FC = elapsed_ticks;
-    cursor = D_8010A5F8;
-    entry = PS1_P_LOW(StgSeqEnt, cursor);
-    if ((s16)elapsed_ticks == entry->ticks) {
-        D_8010A5F8 = cursor + 4;
-        D_8010A5FC = 0;
-        Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
-    }
-    duration = PS1_P_LOW(StgSeqEnt, D_8010A600)->ticks;
-    if (duration <= 0) {
-        D_8010A604 = 0;
-        D_8010A600 += duration * 4;
-    }
-    elapsed_ticks = D_8010A604 + 1;
-    D_8010A604 = elapsed_ticks;
-    cursor = D_8010A600;
-    entry = PS1_P_LOW(StgSeqEnt, cursor);
-    if ((s16)elapsed_ticks == entry->ticks) {
-        D_8010A600 = cursor + 4;
-        D_8010A604 = 0;
-        Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
-    }
+    int sprite;
+    sprite = step_sprite_channel(&D_8010A5F8, &D_8010A5FC);
+    if (sprite >= 0) Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(sprite, 0x2A, 0x33, 6));
+    sprite = step_sprite_channel(&D_8010A600, &D_8010A604);
+    if (sprite >= 0) Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(sprite, 0x2A, 0x33, 6));
```

## P017 Stg_step_sequences_cd

`src/ovl/st02/text.c`, 360 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| advance-channel | Full | 60 / 2739 / 344 | 1, 2 |
| advance-then-read | Full | 67 / 3079 / 352 | 3, 2 |
| next-entry-address | Full | 60 / 2739 / 344 | 4, 2 |
| sprite-result | Full | 78 / 4719 / 376 | 5, 6 |

```diff
@@ change 1 near line 1999 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeqEnt *entry;
+    s16 ticks;
+    u16 current;
+    ticks = PS1_P_LOW(StgSeqEnt, *cursor)->ticks;
+    if (ticks <= 0) {
+        *elapsed = 0;
+        *cursor += ticks * sizeof(*entry);
+    }
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeqEnt, address);
+    if ((s16)current == entry->ticks) {
+        *cursor = address + sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
+    }
+}
@@ change 2 near line 2000 @@
-    StgSeqEnt *entry;
-    u32 cursor;
-    s16 duration;
-    u16 elapsed_ticks;
-    duration = PS1_P_LOW(StgSeqEnt, D_8010A610)->ticks;
-    if (duration <= 0) {
-        D_8010A614 = 0;
-        D_8010A610 += duration * 4;
-    }
-    elapsed_ticks = D_8010A614 + 1;
-    D_8010A614 = elapsed_ticks;
-    cursor = D_8010A610;
-    entry = PS1_P_LOW(StgSeqEnt, cursor);
-    if ((s16)elapsed_ticks == entry->ticks) {
-        D_8010A610 = cursor + 4;
-        D_8010A614 = 0;
-        Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(entry[1].id, 0x33, 0x37, 5));
-    }
-    duration = PS1_P_LOW(StgSeqEnt, D_8010A618)->ticks;
-    if (duration <= 0) {
-        D_8010A61C = 0;
-        D_8010A618 += duration * 4;
-    }
-    elapsed_ticks = D_8010A61C + 1;
-    D_8010A61C = elapsed_ticks;
-    cursor = D_8010A618;
-    entry = PS1_P_LOW(StgSeqEnt, cursor);
-    if ((s16)elapsed_ticks == entry->ticks) {
-        D_8010A618 = cursor + 4;
-        D_8010A61C = 0;
-        Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(entry[1].id, 0x33, 0x37, 5));
-    }
+    step_sprite_channel(rec, &D_8010A610, &D_8010A614, 0x110010);
+    step_sprite_channel(rec, &D_8010A618, &D_8010A61C, 0x130012);
@@ change 3 near line 1999 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeqEnt *entry;
+    s16 ticks;
+    u16 current;
+    ticks = PS1_P_LOW(StgSeqEnt, *cursor)->ticks;
+    if (ticks <= 0) {
+        *elapsed = 0;
+        *cursor += ticks * sizeof(*entry);
+    }
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeqEnt, address);
+    if ((s16)current == entry->ticks) {
+        *cursor = address + sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(PS1_P_LOW(StgSeqEnt, *cursor)->id, 0x2A, 0x33, 6));
+    }
+}
@@ change 4 near line 1999 @@
+static inline void step_sprite_channel(StgRec *obj, volatile u32 *cursor, u16 *elapsed, u32 row) {
+    u32 address;
+    StgSeqEnt *entry;
+    s16 ticks;
+    u16 current;
+    ticks = PS1_P_LOW(StgSeqEnt, *cursor)->ticks;
+    if (ticks <= 0) {
+        *elapsed = 0;
+        *cursor += ticks * sizeof(*entry);
+    }
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeqEnt, address);
+    if ((s16)current == entry->ticks) {
+        *cursor = address + sizeof(*entry);
+        *elapsed = 0;
+        Model_rows_copy_with_delta(obj->f88, row, Math_pack_divmod_scaled(PS1_P_LOW(StgSeqEnt, address + sizeof(*entry))->id, 0x2A, 0x33, 6));
+    }
+}
@@ change 5 near line 1999 @@
+static inline int step_sprite_channel(volatile u32 *cursor, u16 *elapsed) {
+    u32 address;
+    StgSeqEnt *entry;
+    s16 ticks;
+    u16 current;
+    ticks = PS1_P_LOW(StgSeqEnt, *cursor)->ticks;
+    if (ticks <= 0) {
+        *elapsed = 0;
+        *cursor += ticks * sizeof(*entry);
+    }
+    current = ++*elapsed;
+    address = *cursor;
+    entry = PS1_P_LOW(StgSeqEnt, address);
+    if ((s16)current == entry->ticks) {
+        *cursor = address + sizeof(*entry);
+        *elapsed = 0;
+        return entry[1].id;
+    }
+    return -1;
+}
@@ change 6 near line 2000 @@
-    StgSeqEnt *entry;
-    u32 cursor;
-    s16 duration;
-    u16 elapsed_ticks;
-    duration = PS1_P_LOW(StgSeqEnt, D_8010A610)->ticks;
-    if (duration <= 0) {
-        D_8010A614 = 0;
-        D_8010A610 += duration * 4;
-    }
-    elapsed_ticks = D_8010A614 + 1;
-    D_8010A614 = elapsed_ticks;
-    cursor = D_8010A610;
-    entry = PS1_P_LOW(StgSeqEnt, cursor);
-    if ((s16)elapsed_ticks == entry->ticks) {
-        D_8010A610 = cursor + 4;
-        D_8010A614 = 0;
-        Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(entry[1].id, 0x33, 0x37, 5));
-    }
-    duration = PS1_P_LOW(StgSeqEnt, D_8010A618)->ticks;
-    if (duration <= 0) {
-        D_8010A61C = 0;
-        D_8010A618 += duration * 4;
-    }
-    elapsed_ticks = D_8010A61C + 1;
-    D_8010A61C = elapsed_ticks;
-    cursor = D_8010A618;
-    entry = PS1_P_LOW(StgSeqEnt, cursor);
-    if ((s16)elapsed_ticks == entry->ticks) {
-        D_8010A618 = cursor + 4;
-        D_8010A61C = 0;
-        Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(entry[1].id, 0x33, 0x37, 5));
-    }
+    int sprite;
+    sprite = step_sprite_channel(&D_8010A610, &D_8010A614);
+    if (sprite >= 0) Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(sprite, 0x2A, 0x33, 6));
+    sprite = step_sprite_channel(&D_8010A618, &D_8010A61C);
+    if (sprite >= 0) Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(sprite, 0x2A, 0x33, 6));
```

## P045 St06_step_intro

`src/ovl/st06/text_80103438.c`, 728 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| computed-ticks | Full | 47 / 950 / 708 | 1, 2, 3 |
| count-in-phase | Full | 47 / 950 / 708 | 2, 4, 5 |
| end-at-phase | Full | 47 / 950 / 708 | 1, 6, 7, 2, 8, 3, 9, 10, 11, 12 |
| ordinary-computed-ticks | Normal | 47 / 950 / 708 | 1, 2, 3 |
| ordinary-count-in-phase | Normal | 47 / 950 / 708 | 2, 4, 5 |
| ordinary-end-at-phase | Normal | 47 / 950 / 708 | 1, 6, 7, 2, 8, 3, 9, 10, 11, 12 |
| ordinary-scene-complete | Normal | 47 / 950 / 708 | 1, 6, 7, 2, 8, 3, 9, 13, 14, 15, 11, 12 |
| ordinary-scene-pointer | Normal | 48 / 1538 / 716 | 16, 2, 3, 17 |
| ordinary-skip-before-sequence | Normal | 47 / 950 / 708 | 1, 2, 3, 13, 14, 15 |
| scene-complete | Full | 47 / 950 / 708 | 1, 6, 7, 2, 8, 3, 9, 13, 14, 15, 11, 12 |
| scene-pointer | Full | 48 / 1538 / 716 | 16, 2, 3, 17 |
| skip-before-sequence | Full | 47 / 950 / 708 | 1, 2, 3, 13, 14, 15 |

```diff
@@ change 1 near line 27 @@
+    u32 ticks;
@@ change 2 near line 47 @@
-            *(u32 *)((u8 *)rec + 0xC)  = 0;
+            PS1_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
@@ change 3 near line 52 @@
-        *(u32 *)((u8 *)rec + 0xC)  += 1;
-        if (*(u32 *)((u8 *)rec + 0xC)  == 0x20) {
+        ticks = PS1_GET_BYTE_QUAD_WORD(rec->f0C, rec->f0D, rec->f0E, rec->f0F) + 1u;
+        PS1_SET_BYTE_QUAD_WORD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, ticks);
+        if (ticks == 0x20) {
@@ change 4 near line 51 @@
-    case 3:
-        *(u32 *)((u8 *)rec + 0xC)  += 1;
-        if (*(u32 *)((u8 *)rec + 0xC)  == 0x20) {
+    case 3: {
+        u32 ticks = PS1_GET_BYTE_QUAD_WORD(rec->f0C, rec->f0D, rec->f0E, rec->f0F) + 1u;
+        PS1_SET_BYTE_QUAD_WORD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, ticks);
+        if (ticks == 0x20) {
@@ change 5 near line 59 @@
+    }
@@ change 6 near line 31 @@
-        break;
+        return;
@@ change 7 near line 42 @@
-        break;
+        return;
@@ change 8 near line 50 @@
-        break;
+        return;
@@ change 9 near line 58 @@
-        break;
+        return;
@@ change 10 near line 70 @@
-        break;
+        return;
@@ change 11 near line 78 @@
-        break;
+        return;
@@ change 12 near line 95 @@
-        break;
+        return;
@@ change 13 near line 60 @@
-        if (rec->f08 == 0xFF) {
-            rec->f04++;
-        } else if (Scene_check_skip_request() && rec->state == 1 && !Fade_timer && !D_80098788) {
+        if (rec->f08 == 0xFF) { ++rec->f04; return; }
+        if (Scene_check_skip_request() && rec->state == 1 && !Fade_timer && !D_80098788) {
@@ change 14 near line 64 @@
-            rec->f04++;
-        } else {
-            Stg_run_row_handler((StgHdlRec *)rec);
-            Camera_step_scene_script();
-            Scene_step_script_record();
+            ++rec->f04;
+            return;
@@ change 15 near line 70 @@
-        break;
+        Stg_run_row_handler((StgHdlRec *)rec);
+        Camera_step_scene_script();
+        Scene_step_script_record();
+        return;
@@ change 16 near line 27 @@
+    StgHdlRec *scene = (StgHdlRec *)rec;
+    u32 ticks;
@@ change 17 near line 66 @@
-            Stg_run_row_handler((StgHdlRec *)rec);
+            Stg_run_row_handler(scene);
```

## P041 St05_test_gate_crossed

`src/ovl/st05/text_8012B314.c`, 372 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| band-width | Full | 53 / 1605 / 368 | 1, 2, 3, 4 |
| component-bounds | Full | 63 / 2900 / 368 | 1, 2, 5, 6 |
| gate-in-ps1-ram | Full | 60 / 2235 / 384 | 7, 8, 9 |
| gate-product | Full | 59 / 1530 / 372 | 1, 10 |
| independent-deltas | Full | 60 / 1855 / 384 | 1, 11, 12 |
| ordinary-band-width | Normal | 53 / 1605 / 368 | 1, 2, 3, 4 |
| ordinary-component-bounds | Normal | 63 / 2900 / 368 | 1, 2, 5, 6 |
| ordinary-gate-in-ps1-ram | Normal | 60 / 2235 / 384 | 7, 8, 9 |
| ordinary-gate-product | Normal | 59 / 1530 / 372 | 1, 10 |
| ordinary-independent-deltas | Normal | 60 / 1855 / 384 | 1, 11, 12 |
| ordinary-owner-list | Normal | 49 / 1485 / 372 | 1 |
| ordinary-player-axis-address | Normal | 63 / 1620 / 380 | 1, 13, 14, 15, 16, 17 |
| ordinary-sign-change | Normal | 55 / 2145 / 380 | 1, 18 |
| owner-list | Full | 49 / 1485 / 372 | 1 |
| player-axis-address | Full | 63 / 1620 / 380 | 1, 13, 14, 15, 16, 17 |
| sign-change | Full | 55 / 2145 / 380 | 1, 18 |

```diff
@@ change 1 near line 988 @@
-    Ent6 *e = PS1_P(Ent6, D_801379E4[(s8)r->f0F].list);
+    Ent6 *e = PS1_P(Ent6, PS1_P(St05Row, PS1_A(D_801379E4) + (s8)r->f0F * sizeof(St05Row))->list);
@@ change 2 near line 999 @@
-        n = e->sub + 1;
+        n = (e->sub + 1) * 64;
@@ change 3 near line 1002 @@
-            if (e->z + n * 64 < mid || mid < e->z - n * 64)
+            if (e->z + n < mid || mid < e->z - n)
@@ change 4 near line 1008 @@
-            if (xs + n * 64 < mid || mid < xs - n * 64)
+            if (xs + n < mid || mid < xs - n)
@@ change 5 near line 1002 @@
-            if (e->z + n * 64 < mid || mid < e->z - n * 64)
+            if ((u32)(mid - e->z + n) > (u32)(n * 2))
@@ change 6 near line 1008 @@
-            if (xs + n * 64 < mid || mid < xs - n * 64)
+            if ((u32)(mid - xs + n) > (u32)(n * 2))
@@ change 7 near line 988 @@
-    Ent6 *e = PS1_P(Ent6, D_801379E4[(s8)r->f0F].list);
+    u32 list = (PS1_P(St05Row, PS1_A(D_801379E4) + (s8)r->f0F * sizeof(St05Row))->list);
+    Ent6 *e;
@@ change 8 near line 995 @@
-    for (i = 0; ; i++, e++) {
+    for (i = 0; ; i++) {
+        e = PS1_P(Ent6, list + (u32)i * sizeof(Ent6));
@@ change 9 near line 1019 @@
-    return e[1].x != 0 ? 3 : 2;
+    return PS1_P(Ent6, list + ((u32)i + 1) * sizeof(Ent6))->x != 0 ? 3 : 2;
@@ change 10 near line 992 @@
-    s32 n, a, mid;
+    s32 n, mid; s16 a;
@@ change 11 near line 1004 @@
-            a = xs - (u16)pl->pos2.x;
+            a = (s16)(xs - pl->pos2.x);
@@ change 12 near line 1010 @@
-            a = (u16)e->z - (u16)pl->pos2.z;
+            a = (s16)(e->z - pl->pos2.z);
@@ change 13 near line 990 @@
+    StgPos *previous = &pl->pos2;
+    StgPos *current = &pl->pos;
@@ change 14 near line 1001 @@
-            mid = (pl->pos.z + pl->pos2.z) >> 1;
+            mid = (current->z + previous->z) >> 1;
@@ change 15 near line 1004 @@
-            a = xs - (u16)pl->pos2.x;
+            a = xs - (u16)previous->x;
@@ change 16 near line 1007 @@
-            mid = (pl->pos.x + pl->pos2.x) >> 1;
+            mid = (current->x + previous->x) >> 1;
@@ change 17 near line 1010 @@
-            a = (u16)e->z - (u16)pl->pos2.z;
+            a = (u16)e->z - (u16)previous->z;
@@ change 18 near line 1013 @@
-        if ((s16)a * b < 0 || (s16)a == 0)
+        if (((s16)a < 0 && b > 0) || ((s16)a > 0 && b < 0) || (s16)a == 0)
```

## P050 Stg_track_place_record

`src/ovl/st06/text_80117290.c`, 396 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| all-direction-samples | Full | 13 / 650 / 412 | 1, 2, 3, 4, 5 |
| angle-scaled-after-store | Full | 0 / 0 / 396 | 1, 2, 6, 4, 5 |
| axis-selection-fields | Full | 73 / 4831 / 380 | 7, 2, 8, 9 |
| cell-owned-directions | Full | 0 / 0 / 396 | 1, 2, 10, 4, 5 |
| center-and-first-direction | Full | 9 / 340 / 404 | 1, 2, 11, 4, 5 |
| center-signed-multiply | Full | 9 / 340 / 404 | 1, 12, 13, 14, 5 |
| coordinate-reload | Full | 0 / 0 / 396 | 1, 2, 15, 4, 5 |
| end-sine-scale-fields | Full | 43 / 1329 / 400 | 7, 2, 16, 17 |
| fixed-center-then-turn-fields | Full | 34 / 975 / 388 | 18, 2, 19, 20, 5 |
| independent-centers-fields | Full | 23 / 910 / 388 | 18, 2, 21, 20, 5 |
| late-sine-scale-fields | Full | 34 / 975 / 388 | 22, 2, 23, 20, 5 |
| motion-and-center-fields | Full | 32 / 1264 / 400 | 24, 2, 25, 17 |
| motion-owner-fields | Full | 32 / 1264 / 400 | 7, 2, 26, 17 |
| normal-heading-no-cast | Normal | 0 / 0 / 396 | 27, 28, 29, 30, 31 |
| normal-plain-centre | Normal | 34 / 975 / 388 | 32, 28, 29, 30, 5 |
| normal-u32-sign | Normal | 19 / 1150 / 360 | 33, 29, 30, 5 |
| normal-wide-sign | Normal | 19 / 1150 / 360 | 34, 29, 30, 5 |
| normal-z-reload | Normal | 0 / 0 / 396 | 27, 28, 29, 30, 5 |
| ordered-centres | Full | 0 / 0 / 396 | 1, 2, 35, 4, 5 |
| ordered-direction | Full | 5 / 120 / 400 | 1, 2, 36, 4, 5 |
| ordered-xyz-reads | Full | 17 / 870 / 416 | 1, 2, 37, 4, 5 |
| reload-at-each-arm | Full | 8 / 615 / 412 | 1, 2, 38, 39, 5 |
| scale-after-center-x-fields | Full | 34 / 975 / 388 | 22, 2, 40, 20, 5 |
| shift-per-branch-fields | Full | 13 / 1235 / 404 | 22, 2, 41, 42, 5 |
| signed-step-reloads | Full | 0 / 0 / 396 | 1, 12, 43, 14, 5 |
| switch-heading-fields | Full | 38 / 2095 / 412 | 22, 2, 44, 5 |
| turn-after-centers-fields | Full | 38 / 2095 / 412 | 18, 2, 45, 5 |
| volatile-updates | Full | 23 / 1925 / 420 | 1, 2, 46, 47, 5 |
| z-reload | Full | 0 / 0 / 396 | 1, 2, 48, 49, 5 |

```diff
@@ change 1 near line 2560 @@
-void Stg_track_place_record(u8 *rec) {
+void Stg_track_place_record(u8 *record_bytes) {
+    StgRec *rec = (StgRec *)record_bytes;
+    volatile StgRec *coords = rec;
@@ change 2 near line 2562 @@
-    s32 cosv, sinv;
-    u32 x, z, s, c;
-    u8 *track = rec + 0xCC;
-    if (PS1_P(u8, *(u32 *)track)[rec[0xDA] * 8 + 2] & 0x10) {
+    u32 cosv;
+    u32 sinv;
+    StgSubCCCell *sub = (StgSubCCCell *)((u8 *)rec + 0xCC);
+    if (*PS1_P(u8, sub->tbl + sub->idx * 8 + 2) & 0x10) {
@@ change 3 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (coords->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
+    } else if (coords->fD8 == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (coords->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 4 near line 2585 @@
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x;
-    *(u32 *)(rec + 0x24) = z;
+        rec->f1C = coords->f1C + (sinv);
+        rec->f24 = coords->f24 + (sign * cosv);
+    }
@@ change 5 near line 2591 @@
-    *(s16 *)(rec + 0x56) = (track[0xC] << 10) + sign * *(u16 *)(track + 0x12);
+    rec->f56 = (sub->dir << 10) + sign * (u16)sub->blend;
@@ change 6 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    sinv <<= 13;
+    if (rec->fD8 == 0) {
+        rec->f24 = (u32)coords->f24 - sinv;
+        rec->f1C = coords->f1C + (sign * cosv);
+    } else if (rec->fD8 == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (rec->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 7 near line 2560 @@
-void Stg_track_place_record(u8 *rec) {
+void Stg_track_place_record(u8 *record_bytes) {
+    StgRec *rec = (StgRec *)record_bytes;
+    StgMotionArr *motion = (StgMotionArr *)rec;
@@ change 8 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend) * 8192;
+    motion->fix.values[0] = sub->edge_x * 65536;
+    motion->fix.values[2] = sub->edge_z * 65536;
+    if (sub->dir == 0 || sub->dir == 2) {
+        u32 forward = sub->dir == 0 ? -sinv : sinv;
+        u32 side = sub->dir == 0 ? sign * cosv : -sign * cosv;
+        motion->fix.values[2] += forward;
+        motion->fix.values[0] += side;
@@ change 9 near line 2585 @@
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x;
-    *(u32 *)(rec + 0x24) = z;
-    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
-    *(s16 *)(rec + 0x56) = (track[0xC] << 10) + sign * *(u16 *)(track + 0x12);
+        u32 forward = sub->dir == 1 ? -sinv : sinv;
+        u32 side = sub->dir == 1 ? -sign * cosv : sign * cosv;
+        motion->fix.values[0] += forward;
+        motion->fix.values[2] += side;
+    }
+    func_80030150(motion->fix.values, motion->pos.values);
+    rec->f56 = (sub->dir << 10) + sign * (u16)sub->blend;
@@ change 10 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (sub->dir == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
+    } else if (sub->dir == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (sub->dir == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 11 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    coords->f1C = sub->edge_x * 65536;
+    coords->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (coords->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
+    } else if (rec->fD8 == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (rec->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 12 near line 2562 @@
-    s32 cosv, sinv;
-    u32 x, z, s, c;
-    u8 *track = rec + 0xCC;
-    if (PS1_P(u8, *(u32 *)track)[rec[0xDA] * 8 + 2] & 0x10) {
+    s32 cosv;
+    u32 sinv;
+    StgSubCCCell *sub = (StgSubCCCell *)((u8 *)rec + 0xCC);
+    if (*PS1_P(u8, sub->tbl + sub->idx * 8 + 2) & 0x10) {
@@ change 13 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    coords->f1C = sub->edge_x * 65536;
+    coords->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (coords->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * (u32)cosv);
+    } else if (rec->fD8 == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * (u32)cosv);
+    } else if (rec->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * (u32)cosv);
@@ change 14 near line 2585 @@
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x;
-    *(u32 *)(rec + 0x24) = z;
+        rec->f1C = coords->f1C + (sinv);
+        rec->f24 = coords->f24 + (sign * (u32)cosv);
+    }
@@ change 15 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (rec->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
+    } else if (rec->fD8 == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (rec->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 16 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    motion->fix.values[0] = sub->edge_x * 65536;
+    motion->fix.values[2] = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (rec->fD8 == 0) {
+        motion->fix.values[2] -= sinv;
+        motion->fix.values[0] += sign * cosv;
+    } else if (rec->fD8 == 1) {
+        motion->fix.values[0] -= sinv;
+        motion->fix.values[2] -= sign * cosv;
+    } else if (rec->fD8 == 2) {
+        motion->fix.values[2] += sinv;
+        motion->fix.values[0] -= sign * cosv;
@@ change 17 near line 2585 @@
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x;
-    *(u32 *)(rec + 0x24) = z;
-    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
-    *(s16 *)(rec + 0x56) = (track[0xC] << 10) + sign * *(u16 *)(track + 0x12);
+        motion->fix.values[0] += sinv;
+        motion->fix.values[2] += sign * cosv;
+    }
+    func_80030150(motion->fix.values, motion->pos.values);
+    rec->f56 = (sub->dir << 10) + sign * (u16)sub->blend;
@@ change 18 near line 2560 @@
-void Stg_track_place_record(u8 *rec) {
+void Stg_track_place_record(u8 *record_bytes) {
+    StgRec *rec = (StgRec *)record_bytes;
+    s32 center_x, center_z;
@@ change 19 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    center_x = sub->edge_x;
+    center_z = sub->edge_z;
+    rec->f1C = center_x * 65536;
+    rec->f24 = center_z * 65536;
+    sinv *= 8192;
+    if (sub->dir == 0) {
+        rec->f24 -= sinv;
+        rec->f1C += sign * cosv;
+    } else if (sub->dir == 1) {
+        rec->f1C -= sinv;
+        rec->f24 -= sign * cosv;
+    } else if (sub->dir == 2) {
+        rec->f24 += sinv;
+        rec->f1C -= sign * cosv;
@@ change 20 near line 2585 @@
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x;
-    *(u32 *)(rec + 0x24) = z;
+        rec->f1C += sinv;
+        rec->f24 += sign * cosv;
+    }
@@ change 21 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend) * 8192;
+    center_x = sub->edge_x;
+    center_z = sub->edge_z;
+    rec->f1C = center_x * 65536;
+    rec->f24 = center_z * 65536;
+    if (rec->fD8 == 0) {
+        rec->f24 -= sinv;
+        rec->f1C += sign * cosv;
+    } else if (rec->fD8 == 1) {
+        rec->f1C -= sinv;
+        rec->f24 -= sign * cosv;
+    } else if (rec->fD8 == 2) {
+        rec->f24 += sinv;
+        rec->f1C -= sign * cosv;
@@ change 22 near line 2560 @@
-void Stg_track_place_record(u8 *rec) {
+void Stg_track_place_record(u8 *record_bytes) {
+    StgRec *rec = (StgRec *)record_bytes;
@@ change 23 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (rec->fD8 == 0) {
+        rec->f24 -= sinv;
+        rec->f1C += sign * cosv;
+    } else if (rec->fD8 == 1) {
+        rec->f1C -= sinv;
+        rec->f24 -= sign * cosv;
+    } else if (rec->fD8 == 2) {
+        rec->f24 += sinv;
+        rec->f1C -= sign * cosv;
@@ change 24 near line 2560 @@
-void Stg_track_place_record(u8 *rec) {
+void Stg_track_place_record(u8 *record_bytes) {
+    StgRec *rec = (StgRec *)record_bytes;
+    StgMotionArr *motion = (StgMotionArr *)rec;
+    s32 center_x, center_z;
@@ change 25 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend) * 8192;
+    center_x = sub->edge_x;
+    center_z = sub->edge_z;
+    motion->fix.values[0] = center_x * 65536;
+    motion->fix.values[2] = center_z * 65536;
+    if (rec->fD8 == 0) {
+        motion->fix.values[2] -= sinv;
+        motion->fix.values[0] += sign * cosv;
+    } else if (rec->fD8 == 1) {
+        motion->fix.values[0] -= sinv;
+        motion->fix.values[2] -= sign * cosv;
+    } else if (rec->fD8 == 2) {
+        motion->fix.values[2] += sinv;
+        motion->fix.values[0] -= sign * cosv;
@@ change 26 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend) * 8192;
+    motion->fix.values[0] = sub->edge_x * 65536;
+    motion->fix.values[2] = sub->edge_z * 65536;
+    if (rec->fD8 == 0) {
+        motion->fix.values[2] -= sinv;
+        motion->fix.values[0] += sign * cosv;
+    } else if (rec->fD8 == 1) {
+        motion->fix.values[0] -= sinv;
+        motion->fix.values[2] -= sign * cosv;
+    } else if (rec->fD8 == 2) {
+        motion->fix.values[2] += sinv;
+        motion->fix.values[0] -= sign * cosv;
@@ change 27 near line 2560 @@
-void Stg_track_place_record(u8 *rec) {
+void Stg_track_place_record(u8 *record_bytes) {
+    StgRec *rec = (StgRec *)record_bytes;
+    const volatile StgRec *coords = rec;
@@ change 28 near line 2562 @@
-    s32 cosv, sinv;
-    u32 x, z, s, c;
-    u8 *track = rec + 0xCC;
-    if (PS1_P(u8, *(u32 *)track)[rec[0xDA] * 8 + 2] & 0x10) {
+    u32 cosv;
+    u32 sinv;
+    StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC);
+    if (*PS1_P(u8, sub->tbl + sub->idx * 8 + 2) & 0x10) {
@@ change 29 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = (u32)rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (rec->fD8 == 0) {
+        rec->f24 = coords->f24 - sinv;
+        rec->f1C += sign * cosv;
+    } else if (rec->fD8 == 1) {
+        rec->f1C -= sinv;
+        rec->f24 = coords->f24 - sign * cosv;
+    } else if (rec->fD8 == 2) {
+        rec->f24 = coords->f24 + sinv;
+        rec->f1C -= sign * cosv;
@@ change 30 near line 2585 @@
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x;
-    *(u32 *)(rec + 0x24) = z;
+        rec->f1C += sinv;
+        rec->f24 = coords->f24 + sign * cosv;
+    }
@@ change 31 near line 2591 @@
-    *(s16 *)(rec + 0x56) = (track[0xC] << 10) + sign * *(u16 *)(track + 0x12);
+    rec->f56 = (sub->dir << 10) + sign * sub->blend;
@@ change 32 near line 2560 @@
-void Stg_track_place_record(u8 *rec) {
+void Stg_track_place_record(u8 *record_bytes) {
+    StgRec *rec = (StgRec *)record_bytes;
+    const StgRec *coords = rec;
@@ change 33 near line 2560 @@
-void Stg_track_place_record(u8 *rec) {
-    s8 sign = 1;
-    s32 cosv, sinv;
-    u32 x, z, s, c;
-    u8 *track = rec + 0xCC;
-    if (PS1_P(u8, *(u32 *)track)[rec[0xDA] * 8 + 2] & 0x10) {
+void Stg_track_place_record(u8 *record_bytes) {
+    StgRec *rec = (StgRec *)record_bytes;
+    const volatile StgRec *coords = rec;
+    u32 sign = 1;
+    u32 cosv;
+    u32 sinv;
+    StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC);
+    if (*PS1_P(u8, sub->tbl + sub->idx * 8 + 2) & 0x10) {
@@ change 34 near line 2560 @@
-void Stg_track_place_record(u8 *rec) {
-    s8 sign = 1;
-    s32 cosv, sinv;
-    u32 x, z, s, c;
-    u8 *track = rec + 0xCC;
-    if (PS1_P(u8, *(u32 *)track)[rec[0xDA] * 8 + 2] & 0x10) {
+void Stg_track_place_record(u8 *record_bytes) {
+    StgRec *rec = (StgRec *)record_bytes;
+    const volatile StgRec *coords = rec;
+    s32 sign = 1;
+    u32 cosv;
+    u32 sinv;
+    StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC);
+    if (*PS1_P(u8, sub->tbl + sub->idx * 8 + 2) & 0x10) {
@@ change 35 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    coords->f1C = sub->edge_x * 65536;
+    coords->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (rec->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
+    } else if (rec->fD8 == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (rec->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 36 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (coords->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
+    } else if (rec->fD8 == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (rec->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 37 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    coords->f1C = sub->edge_x * 65536;
+    coords->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (coords->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * cosv);
+    } else if (coords->fD8 == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (coords->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 38 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    if (rec->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv * 8192u);
+        rec->f1C = coords->f1C + (sign * cosv);
+    } else if (rec->fD8 == 1) {
+        rec->f1C = coords->f1C - (sinv * 8192u);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (rec->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv * 8192u);
+        rec->f1C = coords->f1C - (sign * cosv);
@@ change 39 near line 2585 @@
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x;
-    *(u32 *)(rec + 0x24) = z;
+        rec->f1C = coords->f1C + (sinv * 8192u);
+        rec->f24 = coords->f24 + (sign * cosv);
+    }
@@ change 40 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    sinv *= 8192;
+    rec->f24 = sub->edge_z * 65536;
+    if (rec->fD8 == 0) {
+        rec->f24 -= sinv;
+        rec->f1C += sign * cosv;
+    } else if (rec->fD8 == 1) {
+        rec->f1C -= sinv;
+        rec->f24 -= sign * cosv;
+    } else if (rec->fD8 == 2) {
+        rec->f24 += sinv;
+        rec->f1C -= sign * cosv;
@@ change 41 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    if (rec->fD8 == 0) {
+        rec->f24 -= sinv * 8192;
+        rec->f1C += sign * cosv;
+    } else if (rec->fD8 == 1) {
+        rec->f1C -= sinv * 8192;
+        rec->f24 -= sign * cosv;
+    } else if (rec->fD8 == 2) {
+        rec->f24 += sinv * 8192;
+        rec->f1C -= sign * cosv;
@@ change 42 near line 2585 @@
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x;
-    *(u32 *)(rec + 0x24) = z;
+        rec->f1C += sinv * 8192;
+        rec->f24 += sign * cosv;
+    }
@@ change 43 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (rec->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = coords->f1C + (sign * (u32)cosv);
+    } else if (rec->fD8 == 1) {
+        rec->f1C = coords->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * (u32)cosv);
+    } else if (rec->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = coords->f1C - (sign * (u32)cosv);
@@ change 44 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
-    } else {
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x;
-    *(u32 *)(rec + 0x24) = z;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend) * 8192;
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    switch (sub->dir) {
+    case 0:
+        rec->f24 -= sinv;
+        rec->f1C += sign * cosv;
+        break;
+    case 1:
+        rec->f1C -= sinv;
+        rec->f24 -= sign * cosv;
+        break;
+    case 2:
+        rec->f24 += sinv;
+        rec->f1C -= sign * cosv;
+        break;
+    default:
+        rec->f1C += sinv;
+        rec->f24 += sign * cosv;
+    }
@@ change 45 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
-    } else {
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x;
-    *(u32 *)(rec + 0x24) = z;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend) * 8192;
+    center_x = sub->edge_x;
+    center_z = sub->edge_z;
+    rec->f1C = center_x * 65536;
+    rec->f24 = center_z * 65536;
+    switch (sub->dir) {
+    case 0:
+        rec->f24 -= sinv;
+        rec->f1C += sign * cosv;
+        break;
+    case 1:
+        rec->f1C -= sinv;
+        rec->f24 -= sign * cosv;
+        break;
+    case 2:
+        rec->f24 += sinv;
+        rec->f1C -= sign * cosv;
+        break;
+    default:
+        rec->f1C += sinv;
+        rec->f24 += sign * cosv;
+    }
@@ change 46 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (rec->fD8 == 0) {
+        coords->f24 = coords->f24 - (sinv);
+        coords->f1C = coords->f1C + (sign * cosv);
+    } else if (rec->fD8 == 1) {
+        coords->f1C = coords->f1C - (sinv);
+        coords->f24 = coords->f24 - (sign * cosv);
+    } else if (rec->fD8 == 2) {
+        coords->f24 = coords->f24 + (sinv);
+        coords->f1C = coords->f1C - (sign * cosv);
@@ change 47 near line 2585 @@
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x;
-    *(u32 *)(rec + 0x24) = z;
+        coords->f1C = coords->f1C + (sinv);
+        coords->f24 = coords->f24 + (sign * cosv);
+    }
@@ change 48 near line 2569 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000;
-    sinv = rsin(*(s16 *)(track + 0x12));
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000);
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) {
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) {
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) {
-        z += s;
-        x -= c;
+    cosv = rcos(sub->blend) * 8192;
+    sinv = rsin(sub->blend);
+    rec->f1C = sub->edge_x * 65536;
+    rec->f24 = sub->edge_z * 65536;
+    sinv *= 8192;
+    if (rec->fD8 == 0) {
+        rec->f24 = coords->f24 - (sinv);
+        rec->f1C = rec->f1C + (sign * cosv);
+    } else if (rec->fD8 == 1) {
+        rec->f1C = rec->f1C - (sinv);
+        rec->f24 = coords->f24 - (sign * cosv);
+    } else if (rec->fD8 == 2) {
+        rec->f24 = coords->f24 + (sinv);
+        rec->f1C = rec->f1C - (sign * cosv);
@@ change 49 near line 2585 @@
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x;
-    *(u32 *)(rec + 0x24) = z;
+        rec->f1C = rec->f1C + (sinv);
+        rec->f24 = coords->f24 + (sign * cosv);
+    }
```

## P024 St04_step_face_player_message

`src/ovl/st04/text_801061D8.c`, 744 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| ordinary-same-two-origins | Normal | 124 / 4889 / 720 | 1, 2, 3, 4 |
| ordinary-two-samples-and-sign | Normal | 119 / 4057 / 720 | 5, 6 |
| same-two-origins | Full | 124 / 4889 / 720 | 1, 2, 3, 4 |
| two-samples-and-sign | Full | 119 / 4057 / 720 | 5, 6 |

```diff
@@ change 1 near line 871 @@
+    SVECTOR *from = (SVECTOR *)&obj->pos;
+    SVECTOR *to = (SVECTOR *)&player->pos;
@@ change 2 near line 879 @@
-        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
-        if (turn < 0) {
-            turn = -func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
-        } else {
-            turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
+        {
+            int negative = func_80031BEC(from, to, obj->f56, 0x800) < 0;
+            turn = func_80031BEC(from, to, obj->f56, 0x800);
+            if (negative) turn = 0u - (u32)turn;
@@ change 3 near line 898 @@
-        D_800A398C = Bearing_between_svec((SVECTOR *)&player->pos, (SVECTOR *)&obj->pos) + 0x800;
+        D_800A398C = Bearing_between_svec(to, from) + 0x800;
@@ change 4 near line 905 @@
-        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, obj->f64);
+        turn = func_80031BEC(from, to, obj->f56, obj->f64);
@@ change 5 near line 879 @@
-        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
-        if (turn < 0) {
-            turn = -func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
-        } else {
+        {
+            int negative = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800) < 0;
@@ change 6 near line 884 @@
+            if (negative) turn = 0u - (u32)turn;
```

## P037 Stg_route_choose_move_state

`src/ovl/st05/text_8011A194.c`, 928 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| axis-compare | Full | 103 / 4255 / 864 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24 |
| ordinary-axis-compare | Normal | 100 / 4240 / 864 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24 |
| ordinary-point-owner | Normal | 73 / 2210 / 920 | 1, 2, 3, 4, 5, 25, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 26, 19, 20, 21, 22, 23, 27 |
| ordinary-position-snapshot | Normal | 135 / 9620 / 912 | 1, 2, 3, 4, 5, 28, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 29, 19, 20, 21, 22, 23, 30 |
| ordinary-signed-blend | Normal | 97 / 3555 / 884 | 31, 1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24 |
| ordinary-translated-waypoints | Normal | 97 / 3555 / 884 | 1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24 |
| ordinary-word-turn | Normal | 99 / 3575 / 884 | 1, 2, 3, 32, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24 |
| point-owner | Full | 73 / 2210 / 920 | 1, 2, 3, 4, 5, 25, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 26, 19, 20, 21, 22, 23, 27 |
| position-snapshot | Full | 135 / 9625 / 912 | 1, 2, 3, 4, 5, 28, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 29, 19, 20, 21, 22, 23, 30 |
| signed-blend | Full | 101 / 3575 / 884 | 31, 1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24 |
| translated-waypoints | Full | 101 / 3575 / 884 | 1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24 |
| word-turn | Full | 103 / 3595 / 884 | 1, 2, 3, 32, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24 |

```diff
@@ change 1 near line 961 @@
-    u8 padB0[0x3A];
+    u8 padB0[8];
+    StgPos start, goal;
+    s16 probe[3];
+    u8 padCE[2];
+    s32 probe_out;
+    u8 padD4[0x14];
+    u8 fE8, padE9;
@@ change 2 near line 963 @@
-    u8 padEF;
+    s8 direction;
@@ change 3 near line 2223 @@
-    u8 *state_data = (u8 *)rec + 0x440;
+    LandingCycle *cycle = &((LandingActor *)rec)->cycle;
@@ change 4 near line 2227 @@
-    *(u16 *)(state_data + 4) = 0;
+    cycle->blend = 0;
@@ change 5 near line 2230 @@
-        wanted = state_data[0xEE];
-        current = state_data[0xED];
+        wanted = cycle->fEE;
+        current = cycle->fED;
@@ change 6 near line 2243 @@
-        if (around < (gap < 0 ? -gap : gap)) {
+        if (around < abs(gap)) {
@@ change 7 near line 2246 @@
-        *(StgPos *)(state_data + 0xB8) = rec->pos;
-        *(StgPos *)(state_data + 0xC0) = D_80131A14[state_data[0xED]];
-        *(s16 *)(state_data + 0xC6) = angle;
-        *(u16 *)(state_data + 0xBE) = rec->f56;
-        if (rec->pos.x == D_80131A14[state_data[0xED]].x && rec->pos.z == D_80131A14[state_data[0xED]].z) {
+        cycle->start = rec->pos;
+        cycle->goal = (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fED * sizeof(StgPos)));
+        cycle->goal.w = angle;
+        cycle->start.w = rec->f56;
+        if (rec->pos.x == (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fED * sizeof(StgPos))).x && rec->pos.z == (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fED * sizeof(StgPos))).z) {
@@ change 8 near line 2254 @@
-            state_data[0xE8] = 0;
-            *(u16 *)state_data |= 0x40;
+            cycle->fE8 = 0;
+            cycle->flags |= 0x40;
@@ change 9 near line 2259 @@
-        *(u16 *)(state_data + 4) = 10;
+        cycle->blend = 10;
@@ change 10 near line 2263 @@
-        if (*(u16 *)state_data & 0x40) {
+        if (cycle->flags & 0x40) {
@@ change 11 near line 2265 @@
-            *(u16 *)state_data &= 0xFFBF;
+            cycle->flags &= 0xFFBF;
@@ change 12 near line 2268 @@
-            *(u16 *)(state_data + 4) = 0x1E;
+            cycle->blend = 0x1E;
@@ change 13 near line 2273 @@
-        *(u16 *)(state_data + 4) = 0xF;
+        cycle->blend = 0xF;
@@ change 14 near line 2277 @@
-        *(u16 *)(state_data + 4) = 0x1E;
+        cycle->blend = 0x1E;
@@ change 15 near line 2281 @@
-        *(u16 *)(state_data + 4) = 0x5A;
+        cycle->blend = 0x5A;
@@ change 16 near line 2284 @@
-        if ((*(u16 *)state_data & 0x200) && rec->pos.x == D_80131A14[1].x && rec->pos.z == D_80131A14[1].z) {
+        if ((cycle->flags & 0x200) && rec->pos.x == D_80131A14[1].x && rec->pos.z == D_80131A14[1].z) {
@@ change 17 near line 2286 @@
-            *(u16 *)((u8 *)rec + 0xA) = 0;
-            *(u16 *)(state_data + 4) = 10;
+            PS1_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
+            cycle->blend = 10;
@@ change 18 near line 2290 @@
-        *(StgPos *)(state_data + 0xB8) = rec->pos;
-        *(StgPos *)(state_data + 0xC0) = D_80131A14[state_data[0xEE]];
-        *(s16 *)(state_data + 0xC6) = Bearing_between_svec((SVECTOR *)(state_data + 0xC0), (SVECTOR *)&pl->pos);
-        *(u16 *)(state_data + 0xBE) = rec->f56;
-        state_data[0xE8] = 0;
+        cycle->start = rec->pos;
+        cycle->goal = (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fEE * sizeof(StgPos)));
+        cycle->goal.w = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(cycle->goal), PS1_STGPOS_VECTOR_ARG(pl->pos));
+        cycle->start.w = rec->f56;
+        cycle->fE8 = 0;
@@ change 19 near line 2298 @@
-        *(u16 *)state_data &= 0xFFBF;
+        cycle->flags &= 0xFFBF;
@@ change 20 near line 2300 @@
-            *(u16 *)state_data &= 0xFF3F;
+            cycle->flags &= 0xFF3F;
@@ change 21 near line 2302 @@
-            *(u16 *)((u8 *)rec + 0xA) = 0;
+            PS1_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
@@ change 22 near line 2305 @@
-        if (state_data[0xED] == state_data[0xEE]) {
+        if (cycle->fED == cycle->fEE) {
@@ change 23 near line 2307 @@
-            *(u16 *)((u8 *)rec + 0xA) = 0;
-            *(u16 *)(state_data + 4) = 1;
+            PS1_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
+            cycle->blend = 1;
@@ change 24 near line 2311 @@
-        *(StgPos *)(state_data + 0xB8) = rec->pos;
-        *(StgPos *)(state_data + 0xC0) = D_80131A14[state_data[0xED]];
-        *(s16 *)(state_data + 0xC6) = Bearing_between_svec((SVECTOR *)(state_data + 0xC0), (SVECTOR *)&pl->pos);
-        *(u16 *)(state_data + 0xBE) = rec->f56;
-        state_data[0xE8] = 0;
+        cycle->start = rec->pos;
+        cycle->goal = (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fED * sizeof(StgPos)));
+        cycle->goal.w = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(cycle->goal), PS1_STGPOS_VECTOR_ARG(pl->pos));
+        cycle->start.w = rec->f56;
+        cycle->fE8 = 0;
@@ change 25 near line 2246 @@
-        *(StgPos *)(state_data + 0xB8) = rec->pos;
-        *(StgPos *)(state_data + 0xC0) = D_80131A14[state_data[0xED]];
-        *(s16 *)(state_data + 0xC6) = angle;
-        *(u16 *)(state_data + 0xBE) = rec->f56;
-        if (rec->pos.x == D_80131A14[state_data[0xED]].x && rec->pos.z == D_80131A14[state_data[0xED]].z) {
+        cycle->start = rec->pos;
+        cycle->goal = D_80131A14[cycle->fED];
+        cycle->goal.w = angle;
+        cycle->start.w = rec->f56;
+        if (rec->pos.x == D_80131A14[cycle->fED].x && rec->pos.z == D_80131A14[cycle->fED].z) {
@@ change 26 near line 2290 @@
-        *(StgPos *)(state_data + 0xB8) = rec->pos;
-        *(StgPos *)(state_data + 0xC0) = D_80131A14[state_data[0xEE]];
-        *(s16 *)(state_data + 0xC6) = Bearing_between_svec((SVECTOR *)(state_data + 0xC0), (SVECTOR *)&pl->pos);
-        *(u16 *)(state_data + 0xBE) = rec->f56;
-        state_data[0xE8] = 0;
+        cycle->start = rec->pos;
+        cycle->goal = D_80131A14[cycle->fEE];
+        cycle->goal.w = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(cycle->goal), PS1_STGPOS_VECTOR_ARG(pl->pos));
+        cycle->start.w = rec->f56;
+        cycle->fE8 = 0;
@@ change 27 near line 2311 @@
-        *(StgPos *)(state_data + 0xB8) = rec->pos;
-        *(StgPos *)(state_data + 0xC0) = D_80131A14[state_data[0xED]];
-        *(s16 *)(state_data + 0xC6) = Bearing_between_svec((SVECTOR *)(state_data + 0xC0), (SVECTOR *)&pl->pos);
-        *(u16 *)(state_data + 0xBE) = rec->f56;
-        state_data[0xE8] = 0;
+        cycle->start = rec->pos;
+        cycle->goal = D_80131A14[cycle->fED];
+        cycle->goal.w = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(cycle->goal), PS1_STGPOS_VECTOR_ARG(pl->pos));
+        cycle->start.w = rec->f56;
+        cycle->fE8 = 0;
@@ change 28 near line 2246 @@
-        *(StgPos *)(state_data + 0xB8) = rec->pos;
-        *(StgPos *)(state_data + 0xC0) = D_80131A14[state_data[0xED]];
-        *(s16 *)(state_data + 0xC6) = angle;
-        *(u16 *)(state_data + 0xBE) = rec->f56;
-        if (rec->pos.x == D_80131A14[state_data[0xED]].x && rec->pos.z == D_80131A14[state_data[0xED]].z) {
+        cycle->start.x = rec->pos.x; cycle->start.y = rec->pos.y; cycle->start.z = rec->pos.z; cycle->start.w = rec->pos.w;
+        cycle->goal = (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fED * sizeof(StgPos)));
+        cycle->goal.w = angle;
+        cycle->start.w = rec->f56;
+        if (rec->pos.x == (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fED * sizeof(StgPos))).x && rec->pos.z == (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fED * sizeof(StgPos))).z) {
@@ change 29 near line 2290 @@
-        *(StgPos *)(state_data + 0xB8) = rec->pos;
-        *(StgPos *)(state_data + 0xC0) = D_80131A14[state_data[0xEE]];
-        *(s16 *)(state_data + 0xC6) = Bearing_between_svec((SVECTOR *)(state_data + 0xC0), (SVECTOR *)&pl->pos);
-        *(u16 *)(state_data + 0xBE) = rec->f56;
-        state_data[0xE8] = 0;
+        cycle->start.x = rec->pos.x; cycle->start.y = rec->pos.y; cycle->start.z = rec->pos.z; cycle->start.w = rec->pos.w;
+        cycle->goal = (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fEE * sizeof(StgPos)));
+        cycle->goal.w = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(cycle->goal), PS1_STGPOS_VECTOR_ARG(pl->pos));
+        cycle->start.w = rec->f56;
+        cycle->fE8 = 0;
@@ change 30 near line 2311 @@
-        *(StgPos *)(state_data + 0xB8) = rec->pos;
-        *(StgPos *)(state_data + 0xC0) = D_80131A14[state_data[0xED]];
-        *(s16 *)(state_data + 0xC6) = Bearing_between_svec((SVECTOR *)(state_data + 0xC0), (SVECTOR *)&pl->pos);
-        *(u16 *)(state_data + 0xBE) = rec->f56;
-        state_data[0xE8] = 0;
+        cycle->start.x = rec->pos.x; cycle->start.y = rec->pos.y; cycle->start.z = rec->pos.z; cycle->start.w = rec->pos.w;
+        cycle->goal = (*PS1_P(StgPos, PS1_A(D_80131A14) + cycle->fED * sizeof(StgPos)));
+        cycle->goal.w = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(cycle->goal), PS1_STGPOS_VECTOR_ARG(pl->pos));
+        cycle->start.w = rec->f56;
+        cycle->fE8 = 0;
@@ change 31 near line 957 @@
-    u16 flags, f02, blend, f06, step, sum;
+    u16 flags, f02; s16 blend; u16 f06, step, sum;
@@ change 32 near line 2225 @@
-    s32 angle, heading, gap, around, wanted, current;
-    *(u16 *)(state_data + 4) = 0;
+    s32 angle, heading, gap, around; u8 wanted, current;
+    cycle->blend = 0;
```

## P040 Stg_hit_spin_step

`src/ovl/st05/text_8011A194.c`, 980 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| contact-and-effect-scope | Full | 84 / 1400 / 960 | 1, 2, 3, 4, 5, 6 |
| ordinary-contact-and-effect-scope | Normal | 77 / 1355 / 960 | 7, 8, 9, 10, 11, 12 |
| ordinary-signed-effect-height | Normal | 78 / 1930 / 952 | 7, 8, 13, 10, 11, 12 |
| signed-effect-height | Full | 85 / 1975 / 952 | 1, 2, 14, 4, 5, 6 |

```diff
@@ change 1 near line 6606 @@
-    StgPos effectPos;
@@ change 2 near line 6625 @@
-        hit = *(u32 *)((u8 *)obj + 0xBC);
+        hit = PS1_GET_HALF_PAIR_WORD(obj->fBC, obj->fBE);
@@ change 3 near line 6651 @@
-            if (*(u32 *)((u8 *)obj + 0xBC) & 0x02000000) {
+            if (PS1_GET_HALF_PAIR_WORD(obj->fBC, obj->fBE) & 0x02000000) {
@@ change 4 near line 6684 @@
-    heading = obj->f56;
-    effectPos = obj->pos;
+    {
+    s16 effectYaw = obj->f56;
+    StgPos effectPos = obj->pos;
@@ change 5 near line 6688 @@
-    rsin((s16)heading);
-    rcos((s16)heading);
+    rsin(effectYaw);
+    rcos(effectYaw);
@@ change 6 near line 6691 @@
-                 (u8 *)obj + 0xBC, 0x08880000, 0, 0x80);
-    *(u32 *)((u8 *)obj + 0xBC) = 0;
+                 (u8 *)&obj->fBC, 0x08880000, 0, 0x80);
+    }
+    PS1_SET_HALF_PAIR(obj->fBC, obj->fBE, 0, 0);
@@ change 7 near line 6607 @@
-    StgPos effectPos;
@@ change 8 near line 6626 @@
-        hit = *(u32 *)((u8 *)obj + 0xBC);
+        hit = PS1_GET_HALF_PAIR_WORD(obj->fBC, obj->fBE);
@@ change 9 near line 6652 @@
-            if (*(u32 *)((u8 *)obj + 0xBC) & 0x02000000) {
+            if (PS1_GET_HALF_PAIR_WORD(obj->fBC, obj->fBE) & 0x02000000) {
@@ change 10 near line 6685 @@
-    heading = obj->f56;
-    effectPos = obj->pos;
+    {
+    s16 effectYaw = obj->f56;
+    StgPos effectPos = obj->pos;
@@ change 11 near line 6689 @@
-    rsin((s16)heading);
-    rcos((s16)heading);
+    rsin(effectYaw);
+    rcos(effectYaw);
@@ change 12 near line 6692 @@
-                 (u8 *)obj + 0xBC, 0x08880000, 0, 0x80);
-    *(u32 *)((u8 *)obj + 0xBC) = 0;
+                 (u8 *)&obj->fBC, 0x08880000, 0, 0x80);
+    }
+    PS1_SET_HALF_PAIR(obj->fBC, obj->fBE, 0, 0);
@@ change 13 near line 6652 @@
-            if (*(u32 *)((u8 *)obj + 0xBC) & 0x02000000) {
-                delta = player->pos.y - obj->pos.y;
-                if (delta < 0) delta = -delta;
-                if (delta < 0x10) {
+            if (PS1_GET_HALF_PAIR_WORD(obj->fBC, obj->fBE) & 0x02000000) {
+                delta = obj->pos.y - player->pos.y;
+                if ((u32)(delta + 15) < 31) {
@@ change 14 near line 6651 @@
-            if (*(u32 *)((u8 *)obj + 0xBC) & 0x02000000) {
-                delta = player->pos.y - obj->pos.y;
-                if (delta < 0) delta = -delta;
-                if (delta < 0x10) {
+            if (PS1_GET_HALF_PAIR_WORD(obj->fBC, obj->fBE) & 0x02000000) {
+                delta = obj->pos.y - player->pos.y;
+                if ((u32)(delta + 15) < 31) {
```

## P008 Stg_watch_update

`src/ovl/st00/text_80111718.c`, 1216 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| entry-and-selection | Full | 105 / 3746 / 1216 | 1, 2, 3, 4, 5, 6 |
| ordinary-entry-and-selection | Normal | 105 / 3746 / 1216 | 1, 2, 3, 4, 5, 6 |
| ordinary-pair-id-and-target | Normal | 108 / 3091 / 1220 | 1, 7, 2, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 5, 21, 22, 23, 24, 25, 26 |
| pair-id-and-target | Full | 108 / 3091 / 1220 | 1, 7, 2, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 5, 21, 22, 23, 24, 25, 26 |

```diff
@@ change 1 near line 447 @@
-    u32 *watch_fields = (u32 *)((u8 *)rec + 0x14);
-    u32 entry_addr = watch_fields[0];
+    struct WatchCursor { u32 entry, active; s8 key; };
+    struct WatchCursor *cursor = (struct WatchCursor *)&rec->pos;
+    u32 entry_addr = cursor->entry;
@@ change 2 near line 454 @@
-            if (ent->key != (s8)((u8 *)watch_fields)[8]) {
+            if (ent->key != cursor->key) {
@@ change 3 near line 459 @@
-                    if ((s8)((u8 *)watch_fields)[8] != -1 && (slot = D_801224EC, D_801224ED[0] != 0xFF)) {
+                    if (cursor->key != -1 && (slot = D_801224EC, D_801224ED[0] != 0xFF)) {
@@ change 4 near line 497 @@
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                    func_8001DA8C(*PS1_P(u32, ent->targets + (s8)slot[0] * 24 + 0x14));
@@ change 5 near line 511 @@
-                    watch_fields[1] = entry_addr;
+                    cursor->active = entry_addr;
@@ change 6 near line 541 @@
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                        func_8001DA8C(*PS1_P(u32, ent->targets + (s8)slot[0] * 24 + 0x14));
@@ change 7 near line 450 @@
-    u8 *code, *slot;
+    struct WatchSlot { s8 target; u8 id; };
+    struct WatchSlot *slot;
@@ change 8 near line 459 @@
-                    if ((s8)((u8 *)watch_fields)[8] != -1 && (slot = D_801224EC, D_801224ED[0] != 0xFF)) {
-                        code = slot + 1;
+                    if (cursor->key != -1 && (slot = (struct WatchSlot *)D_801224EC, D_801224ED[0] != 0xFF)) {
@@ change 9 near line 464 @@
-                            switch (Pool_class_of_id(code[0])) {
+                            switch (Pool_class_of_id(slot->id)) {
@@ change 10 near line 466 @@
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(Pool_class20_in_use, D_801224E0, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot->id);
+                                if (STG_EDGE(Pool_class20_in_use, D_801224E0, slot->id) != 0) {
@@ change 11 near line 472 @@
-                                code += 2;
@@ change 12 near line 475 @@
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(Pool_class40_in_use, D_801224DC, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot->id);
+                                if (STG_EDGE(Pool_class40_in_use, D_801224DC, slot->id) != 0) {
@@ change 13 near line 481 @@
-                                code += 2;
@@ change 14 near line 484 @@
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(Pool_class60_in_use, D_801224E4, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot->id);
+                                if (STG_EDGE(Pool_class60_in_use, D_801224E4, slot->id) != 0) {
@@ change 15 near line 490 @@
-                                code += 2;
@@ change 16 near line 493 @@
-                                object = (ObjHdr *)func_80036294(code[0]);
-                                if (STG_EDGE(Pool_classE0_in_use, D_801224E8, code[0]) != 0) {
+                                object = (ObjHdr *)func_80036294(slot->id);
+                                if (STG_EDGE(Pool_classE0_in_use, D_801224E8, slot->id) != 0) {
@@ change 17 near line 496 @@
-                                    code += 2;
-                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                                    func_8001DA8C(*PS1_P(u32, ent->targets + slot->target * 24 + 0x14));
@@ change 18 near line 502 @@
-                                code += 2;
@@ change 19 near line 505 @@
-                                code += 2;
@@ change 20 near line 508 @@
-                            slot += 2;
-                        } while (code[0] != 0xFF);
+                            slot++;
+                        } while (slot->id != 0xFF);
@@ change 21 near line 514 @@
-            } else if (slot = D_801224EC, D_801224ED[0] != 0xFF) {
-                code = slot + 1;
+            } else if (slot = (struct WatchSlot *)D_801224EC, D_801224ED[0] != 0xFF) {
@@ change 22 near line 519 @@
-                    switch (Pool_class_of_id(code[0])) {
+                    switch (Pool_class_of_id(slot->id)) {
@@ change 23 near line 537 @@
-                        code += 2;
@@ change 24 near line 540 @@
-                    if (STG_EDGE(cur, prev, code[0]) != 0) {
-                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)slot[0] * 24 + 0x14));
+                    if (STG_EDGE(cur, prev, slot->id) != 0) {
+                        func_8001DA8C(*PS1_P(u32, ent->targets + slot->target * 24 + 0x14));
@@ change 25 near line 543 @@
-                    code += 2;
@@ change 26 near line 545 @@
-                    slot += 2;
-                } while (code[0] != 0xFF);
+                    slot++;
+                } while (slot->id != 0xFF);
```

## P027 Stg_update_paired_actor

`src/ovl/st05/text_80113E6C.c`, 1388 expected bytes.

| Variant | Unit | Lines / score / bytes | C changes |
|---|---|---:|---|
| ordinary-pair-id-cursor | Normal | 143 / 5740 / 1308 | 1, 2, 3, 4, 5, 6 |
| pair-id-cursor | Full | 143 / 5740 / 1308 | 1, 2, 3, 4, 5, 6 |

```diff
@@ change 1 near line 431 @@
-    int pair, slot;
+    int pair;
+    const u8 *ids;
@@ change 2 near line 439 @@
-            for (pair = 0, slot = 0; pair < 3; pair++, slot += 2) {
-                first = PS1_P(StgRec, D_801380A0[D_801317C0[slot]]);
-                D_80137F48 = PS1_A(first);
-                second = PS1_P(StgRec, D_801380A0[D_801317C0[slot + 1]]);
-                D_80137F4C = PS1_A(second);
+            for (pair = 0, ids = D_801317C0; pair < 3; pair++, ids += 2) {
+                D_80137F48 = *PS1_P(u32, PS1_A(D_801380A0) + 4u * ids[0]);
+                first = PS1_P(StgRec, D_80137F48);
+                D_80137F4C = *PS1_P(u32, PS1_A(D_801380A0) + 4u * ids[1]);
+                second = PS1_P(StgRec, D_80137F4C);
@@ change 3 near line 448 @@
-            for (pair = 0, slot = 0; pair < 3; pair++, slot += 2) {
+            for (pair = 0, ids = D_801317C0; pair < 3; pair++, ids += 2) {
@@ change 4 near line 450 @@
-                D_80137F48 = D_801380A0[D_801317C0[slot]];
-                D_80137F4C = D_801380A0[D_801317C0[slot + 1]];
-                D_80137F50 = D_801380B8[D_801317C0[slot]];
-                D_80137F54 = D_801380B8[D_801317C0[slot + 1]];
+                D_80137F48 = *PS1_P(u32, PS1_A(D_801380A0) + 4u * ids[0]);
+                D_80137F4C = *PS1_P(u32, PS1_A(D_801380A0) + 4u * ids[1]);
+                D_80137F50 = *PS1_P(u32, PS1_A(D_801380B8) + 4u * ids[0]);
+                D_80137F54 = *PS1_P(u32, PS1_A(D_801380B8) + 4u * ids[1]);
@@ change 5 near line 459 @@
-                first->f0D = D_801317C0[slot + 1];
+                first->f0D = ids[1];
@@ change 6 near line 468 @@
-                PS1_P(StgRec, D_80137F4C)->f0D = D_801317C0[slot];
+                PS1_P(StgRec, D_80137F4C)->f0D = ids[0];
```
