# Stage FUNCTIONAL retry 3 C variants

Each C diff applies independently to BASE `1125a984f02c3614b409c18f8f6264c1baa2b46a` with `git apply --unidiff-zero`. The [hard log](hard-m7-fnlstage3.md) records the causes and dispositions.

Figures are differing lines / score / candidate bytes → expected bytes. Diagnostic entries use the nonmatching compiler path. Private normal links select the listed C in the normal build. The diffs show the source edits for those links. P042 also exposed the existing count-record declaration for the normal build.

“no codegen change vs BASE” uses the generated function and relocation comparison for diagnostic entries. For a normal entry, both the private linked function and the normal BASE function matched the same target.

## P001 `Stg_entry_setup`

`src/ovl/st00/stage_entry_and_intro_cues.c`

### typed rectangle row

54 / 3720 / 492 → 524 B

```diff
--- a/src/ovl/st00/stage_entry_and_intro_cues.c
+++ b/src/ovl/st00/stage_entry_and_intro_cues.c
@@ -168,0 +169,6 @@
+typedef struct {
+    u8 x, y, w, h;
+    u32 word;
+} StageRectEntryTrial;
+extern StageRectEntryTrial D_80164004[];
+
@@ -171,0 +178 @@
+    const StageRectEntryTrial *rect;
@@ -177,2 +184,2 @@
-    val = i * 8;
-    w = STAGE_RECT_W(val);
+    rect = &D_80164004[i];
+    w = rect->w;
@@ -180 +187 @@
-    h = STAGE_RECT_H(val);
+    h = rect->h;
@@ -182 +189 @@
-    x = STAGE_RECT_X(val);
+    x = rect->x;
@@ -184 +191 @@
-    y = STAGE_RECT_Y(val);
+    y = rect->y;
@@ -188 +195 @@
-    val = STAGE_RECT_WORD(val);
+    val = rect->word;
```

## P002 `Stg_slot_hit_reaction`

`src/ovl/st00/text_801053B8.c`

### flag pair halfword

0 / 0 / 576 → 576 B (MATCH)

```diff
--- a/src/ovl/st00/text_801053B8.c
+++ b/src/ovl/st00/text_801053B8.c
@@ -585 +585 @@
-                    if (rec->f36A & 1) {
+                    if (STG_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
```

### origin at use

22 / 597 / 564 → 576 B

```diff
--- a/src/ovl/st00/text_801053B8.c
+++ b/src/ovl/st00/text_801053B8.c
@@ -565 +564,0 @@
-    SVECTOR *to_origin = &origin; /* the pointer keeps &origin in a register (s2) from the start, as the original does; passing &origin directly rebuilds it at the call */
@@ -585 +584 @@
-                    if (rec->f36A & 1) {
+                    if (STG_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
@@ -593 +592 @@
-                        bearing = Bearing_between_svec(to_origin, (SVECTOR *)((u8 *)rec + 0x364)); /* PS1-layout: the target vector, f364 is its first halfword */
+                        bearing = Bearing_between_svec(&origin, (SVECTOR *)((u8 *)rec + 0x364)); /* PS1-layout: the target vector, f364 is its first halfword */
```

### split hit fields

0 / 0 / 576 → 576 B (MATCH)

```diff
--- a/src/ovl/st00/text_801053B8.c
+++ b/src/ovl/st00/text_801053B8.c
@@ -567,2 +567 @@
-    u32 *hit_word = (u32 *)((u8 *)rec + 0x35C); /* PS1-layout: the word +0x35C, low 24 bits the damage, 0x38000000 the hit modes */
-    s32 damage = *hit_word & 0xFFFFFF;
+    s32 damage = PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0xFFFFFF;
@@ -573 +572 @@
-        if (*hit_word & 0x38000000) {
+        if (PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x38000000) {
@@ -581 +580 @@
-                if ((*hit_word & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
+                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
@@ -585 +584 @@
-                    if (rec->f36A & 1) {
+                    if (STG_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
@@ -597 +596 @@
-                    *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: state and f0B */
+                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* PS1-layout: state and f0B */
@@ -603 +602 @@
-                if ((*hit_word & 0x20000000) == 0) {
+                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0) {
```

### Private normal link, split hit fields

0 / 0 / 576 → 576 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st00/text_801053B8.c
+++ b/src/ovl/st00/text_801053B8.c
@@ -567,2 +567 @@
-    u32 *hit_word = (u32 *)((u8 *)rec + 0x35C); /* PS1-layout: the word +0x35C, low 24 bits the damage, 0x38000000 the hit modes */
-    s32 damage = *hit_word & 0xFFFFFF;
+    s32 damage = PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0xFFFFFF;
@@ -573 +572 @@
-        if (*hit_word & 0x38000000) {
+        if (PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x38000000) {
@@ -581 +580 @@
-                if ((*hit_word & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
+                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
@@ -585 +584 @@
-                    if (rec->f36A & 1) {
+                    if (STG_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
@@ -597 +596 @@
-                    *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: state and f0B */
+                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* PS1-layout: state and f0B */
@@ -603 +602 @@
-                if ((*hit_word & 0x20000000) == 0) {
+                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0) {
```

## P004 `Stg_step_sequences_ab`

`src/ovl/st00/text_8010A9C8.c`

### signed elapsed local

40 / 3943 / 356 → 360 B. no codegen change vs BASE

```diff
--- a/src/ovl/st00/text_8010A9C8.c
+++ b/src/ovl/st00/text_8010A9C8.c
@@ -1189 +1189 @@
-    u16 n;
+    s16 n;
@@ -1199 +1199 @@
-    if ((s16)n == p->ticks) {
+    if (n == p->ticks) {
@@ -1213 +1213 @@
-    if ((s16)n == p->ticks) {
+    if (n == p->ticks) {
```

## P005 `Stg_step_sprite_sequences`

`src/ovl/st00/text_8010A9C8.c`

### signed elapsed local

35 / 2764 / 316 → 312 B. no codegen change vs BASE

```diff
--- a/src/ovl/st00/text_8010A9C8.c
+++ b/src/ovl/st00/text_8010A9C8.c
@@ -1753 +1753 @@
-    u16 n;
+    s16 n;
@@ -1759 +1759 @@
-    if ((s16)n == p->ticks) {
+    if (n == p->ticks) {
@@ -1773 +1773 @@
-    if ((s16)n == p->ticks) {
+    if (n == p->ticks) {
```

## P006 `Stg_step_sprite_sequences_alt`

`src/ovl/st00/text_8010A9C8.c`

### signed elapsed local

35 / 2489 / 316 → 312 B. no codegen change vs BASE

```diff
--- a/src/ovl/st00/text_8010A9C8.c
+++ b/src/ovl/st00/text_8010A9C8.c
@@ -2156 +2156 @@
-    u16 n;
+    s16 n;
@@ -2162 +2162 @@
-    if ((s16)n == p->ticks) {
+    if (n == p->ticks) {
@@ -2176 +2176 @@
-    if ((s16)n == p->ticks) {
+    if (n == p->ticks) {
```

## P007 `Stg_jump_toward_player_step`

`src/ovl/st00/text_8010A9C8.c`

### player fix via address

13 / 260 / 836 → 836 B. no codegen change vs BASE

```diff
--- a/src/ovl/st00/text_8010A9C8.c
+++ b/src/ovl/st00/text_8010A9C8.c
@@ -3137 +3137 @@
-        D_801224CC = *PS1_P(StgPos32, PS1_A(D_800B51CC)); /* PS1-layout: Player_work + 0x1C */
+        D_801224CC = *PS1_P(StgPos32, PS1_A(pl) + 0x1C); /* PS1-layout: Player_work + 0x1C */
```

## P008 `Stg_watch_update`

`src/ovl/st00/text_80111718.c`

### word address from halves

108 / 3916 / 1216 → 1216 B

```diff
--- a/src/ovl/st00/text_80111718.c
+++ b/src/ovl/st00/text_80111718.c
@@ -448 +448 @@
-    u32 entry_addr = watch_fields[0]; /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
+    u32 entry_addr = PS1_GET_HALF_PAIR_WORD(rec->pos.x, rec->pos.y); /* the entry's address as stored (KSEG0 or KSEG1): watch_fields[1] gets the same form */
@@ -511 +511 @@
-                    watch_fields[1] = entry_addr;
+                    STG_SET_HALF_PAIR_WORD(rec->pos.z, rec->pos.w, entry_addr);
```

## P009 `Stg_tile_trigger_wait`

`src/ovl/st00/text_80111718.c`

### named tile half pair

26 / 1092 / 376 → 372 B. no codegen change vs BASE

```diff
--- a/src/ovl/st00/text_80111718.c
+++ b/src/ovl/st00/text_80111718.c
@@ -898 +898 @@
-        if (((s32 *)rec)[17] == tile && Sce_flag_test(rec->f0D + 0x7E0) == 0) {
+        if ((s32)PS1_GET_HALF_PAIR_WORD(rec->f44, rec->f46) == tile && Sce_flag_test(rec->f0D + 0x7E0) == 0) {
```

## P013 `St00_palette_anim_step`

`src/ovl/st00/text_80118B1C.c`

### narrow wrap flag

31 / 1168 / 532 → 540 B

```diff
--- a/src/ovl/st00/text_80118B1C.c
+++ b/src/ovl/st00/text_80118B1C.c
@@ -892 +892 @@
-    s32 wrapped = 0;
+    u8 wrapped = 0;
```

## P014 `Stg_scene_phase_step`

`src/ovl/st02/opening_flight_scene.c`

### phase byte local

33 / 1145 / 352 → 360 B

```diff
--- a/src/ovl/st02/opening_flight_scene.c
+++ b/src/ovl/st02/opening_flight_scene.c
@@ -249 +249 @@
-    u32 phase;
+    u8 phase;
```

## P015 `Stg_scene_step_start`

`src/ovl/st02/opening_flight_scene.c`

### typed packed countdown

42 / 890 / 804 → 792 B. no codegen change vs BASE

```diff
--- a/src/ovl/st02/opening_flight_scene.c
+++ b/src/ovl/st02/opening_flight_scene.c
@@ -1230 +1230 @@
-            *(s32 *)((u8 *)scene + 0xC) = 0x14; /* PS1-layout */
+            STG_SET_BYTE_QUAD(((StgRec *)scene)->f0C, ((StgRec *)scene)->f0D, ((StgRec *)scene)->f0E, ((StgRec *)scene)->f0F, 0x14, 0, 0, 0); /* PS1-layout */
@@ -1235,2 +1235,2 @@
-        *(u32 *)((u8 *)scene + 0xC) -= 1u; /* PS1-layout: MIPS countdown wraps. */
-        if (*(s32 *)((u8 *)scene + 0xC) == 0) { /* PS1-layout */
+        PS1_SET_BYTE_QUAD_WORD(((StgRec *)scene)->f0C, ((StgRec *)scene)->f0D, ((StgRec *)scene)->f0E, ((StgRec *)scene)->f0F, PS1_GET_BYTE_QUAD_WORD(((StgRec *)scene)->f0C, ((StgRec *)scene)->f0D, ((StgRec *)scene)->f0E, ((StgRec *)scene)->f0F) - 1u); /* PS1-layout: MIPS countdown wraps. */
+        if (PS1_GET_BYTE_QUAD_WORD(((StgRec *)scene)->f0C, ((StgRec *)scene)->f0D, ((StgRec *)scene)->f0E, ((StgRec *)scene)->f0F) == 0) { /* PS1-layout */
```

## P016 `Stg_step_sequences_ab`

`src/ovl/st02/opening_flight_scene.c`

### signed elapsed local

46 / 3693 / 356 → 360 B. no codegen change vs BASE

```diff
--- a/src/ovl/st02/opening_flight_scene.c
+++ b/src/ovl/st02/opening_flight_scene.c
@@ -1689 +1689 @@
-    u16 elapsed_ticks;
+    s16 elapsed_ticks;
@@ -1699 +1699 @@
-    if ((s16)elapsed_ticks == entry->ticks) {
+    if (elapsed_ticks == entry->ticks) {
@@ -1713 +1713 @@
-    if ((s16)elapsed_ticks == entry->ticks) {
+    if (elapsed_ticks == entry->ticks) {
```

## P017 `Stg_step_sequences_cd`

`src/ovl/st02/opening_flight_scene.c`

### signed elapsed local

46 / 3693 / 356 → 360 B. no codegen change vs BASE

```diff
--- a/src/ovl/st02/opening_flight_scene.c
+++ b/src/ovl/st02/opening_flight_scene.c
@@ -2003 +2003 @@
-    u16 elapsed_ticks;
+    s16 elapsed_ticks;
@@ -2013 +2013 @@
-    if ((s16)elapsed_ticks == entry->ticks) {
+    if (elapsed_ticks == entry->ticks) {
@@ -2027 +2027 @@
-    if ((s16)elapsed_ticks == entry->ticks) {
+    if (elapsed_ticks == entry->ticks) {
```

## P018 `Stg_init_sequence_actor_cd`

`src/ovl/st02/opening_flight_scene.c`

### compatible entry and narrow state update

2 / 105 / 128 → 132 B

```diff
--- a/src/ovl/st02/opening_flight_scene.c
+++ b/src/ovl/st02/opening_flight_scene.c
@@ -2089 +2089 @@
-    PS1_FN(RegisterFn3, PS1_FN_ADDR(func_8002F9C4))((u8 *)h, NULL, 0);
+    func_8002F9C4((u8 *)h, NULL);
@@ -2097 +2097 @@
-    h->f08 += 1;
+    h->f08 = (u8)(h->f08 + 1);
```

### compatible entry direct

2 / 105 / 128 → 132 B

```diff
--- a/src/ovl/st02/opening_flight_scene.c
+++ b/src/ovl/st02/opening_flight_scene.c
@@ -2089 +2089 @@
-    PS1_FN(RegisterFn3, PS1_FN_ADDR(func_8002F9C4))((u8 *)h, NULL, 0);
+    func_8002F9C4((u8 *)h, NULL);
```

### Private normal link, BASE C with extra callback argument

0 / 0 / 132 → 132 B (MATCH). no codegen change vs BASE

The private link used the BASE C body.

## P019 `St03_step_area_2_scene_select`

`src/ovl/st03/area_spawns_and_forest_scenes.c`

### shortened actor address live range

37 / 1132 / 728 → 724 B. no codegen change vs BASE

```diff
--- a/src/ovl/st03/area_spawns_and_forest_scenes.c
+++ b/src/ovl/st03/area_spawns_and_forest_scenes.c
@@ -301 +300,0 @@
-    ObjHdr *actor;
@@ -374 +373 @@
-            actor = PS1_P(ObjHdr, Scene_slot_actors[0]);
+            ObjHdr *actor = PS1_P(ObjHdr, Scene_slot_actors[0]);
```

## P020 `St03_step_idle`

`src/ovl/st03/text_8010CD68.c`

### direct state one

2 / 300 / 32 → 28 B

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -474 +474 @@
-        rec->state++;
+        rec->state = 1;
```

### explicit return state

1 / 100 / 32 → 28 B. no codegen change vs BASE

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -473 +473,4 @@
-    if (rec->state == 0) {
+    if (rec->state != 0) {
+        return;
+    }
+    {
```

### state and clear merged return

1 / 100 / 32 → 28 B. no codegen change vs BASE

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -473,2 +473,2 @@
-    if (rec->state == 0) {
-        rec->state++;
+    if (!rec->state) {
+        rec->state = rec->state + 1;
```

## P021 `Stg_face_near_obj_step`

`src/ovl/st03/text_8010CD68.c`

### early return state

22 / 1094 / 168 → 192 B

```diff
--- a/src/ovl/st03/text_8010CD68.c
+++ b/src/ovl/st03/text_8010CD68.c
@@ -496,2 +496,4 @@
-    switch (state) {
-    case 0:
+    if (state > 1) {
+        return;
+    }
+    if (state == 0) {
@@ -501,5 +502,0 @@
-        /* fall through */
-    case 1:
-        break;
-    default:
-        return;
```

## P022 `Stg_route_turn_advance`

`src/ovl/st03/text_8010EC54.c`

### two signed gap limits

28 / 1668 / 420 → 424 B

```diff
--- a/src/ovl/st03/text_8010EC54.c
+++ b/src/ovl/st03/text_8010EC54.c
@@ -1583,2 +1583 @@
-    gap = abs(gap);
-    if (gap >= 0x800) {
+    if (gap >= 0x800 || gap <= -0x800) {
```

## P024 `St04_step_face_player_message`

`src/ovl/st04/text_801061D8.c`

### player position member v3

89 / 3829 / 748 → 744 B

```diff
--- a/src/ovl/st04/text_801061D8.c
+++ b/src/ovl/st04/text_801061D8.c
@@ -869 +868,0 @@
-    PL_WORK *player = (PL_WORK *)D_800B51B0;
@@ -879 +878 @@
-        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
+        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, obj->f56, 0x800);
@@ -881 +880 @@
-            turn = -func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
+            turn = -func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, obj->f56, 0x800);
@@ -883 +882 @@
-            turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
+            turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, obj->f56, 0x800);
@@ -891 +890 @@
-        player->f00 = player->f00 & 0xFD;
+        ((PL_WORK *)D_800B51B0)->f00 = ((PL_WORK *)D_800B51B0)->f00 & 0xFD;
@@ -898 +897 @@
-        D_800A398C = Bearing_between_svec((SVECTOR *)&player->pos, (SVECTOR *)&obj->pos) + 0x800;
+        D_800A398C = Bearing_between_svec((SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, (SVECTOR *)&obj->pos) + 0x800;
@@ -905 +904 @@
-        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, obj->f64);
+        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, obj->f56, obj->f64);
@@ -934 +933 @@
-            player->f00 |= 2;
+            ((PL_WORK *)D_800B51B0)->f00 |= 2;
```

## P027 `Stg_update_paired_actor`

`src/ovl/st05/text_80113E6C.c`

### slot from pair

112 / 2370 / 1364 → 1388 B

```diff
--- a/src/ovl/st05/text_80113E6C.c
+++ b/src/ovl/st05/text_80113E6C.c
@@ -431 +431 @@
-    int pair, slot;
+    int pair;
@@ -439 +439,2 @@
-            for (pair = 0, slot = 0; pair < 3; pair++, slot += 2) {
+            for (pair = 0; pair < 3; pair++) {
+                int slot = pair * 2;
@@ -448 +449,2 @@
-            for (pair = 0, slot = 0; pair < 3; pair++, slot += 2) {
+            for (pair = 0; pair < 3; pair++) {
+                int slot = pair * 2;
```

## P028 `Stg_init_support_choice_actor`

`src/ovl/st05/text_80113E6C.c`

### compound snapshot

33 / 1191 / 356 → 324 B

```diff
--- a/src/ovl/st05/text_80113E6C.c
+++ b/src/ovl/st05/text_80113E6C.c
@@ -1838 +1838 @@
-    StgPos32 fix;
+    const StgPos32 *fix;
@@ -1851,2 +1851,2 @@
-    fix = ((StgMove *)rec)->fix; /* all four words read before any store, as the asm does */
-    D_80137F58[0] = fix;
+    fix = &((StgMove *)rec)->fix;
+    D_80137F58[0] = (StgPos32){ fix->x, fix->y, fix->z, fix->w };
```

### field copy fix

6 / 30 / 324 → 324 B

```diff
--- a/src/ovl/st05/text_80113E6C.c
+++ b/src/ovl/st05/text_80113E6C.c
@@ -1838 +1837,0 @@
-    StgPos32 fix;
@@ -1851,2 +1850 @@
-    fix = ((StgMove *)rec)->fix; /* all four words read before any store, as the asm does */
-    D_80137F58[0] = fix;
+    D_80137F58[0] = ((StgMove *)rec)->fix;
```

### Private normal link, field copy

0 / 0 / 324 → 324 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_80113E6C.c
+++ b/src/ovl/st05/text_80113E6C.c
@@ -1838 +1837,0 @@
-    StgPos32 fix;
@@ -1851,2 +1850 @@
-    fix = ((StgMove *)rec)->fix; /* all four words read before any store, as the asm does */
-    D_80137F58[0] = fix;
+    D_80137F58[0] = ((StgMove *)rec)->fix;
```

## P030 `St05_step_tossed_bounce`

`src/ovl/st05/text_80116F7C.c`

### unsigned bounce quarter

12 / 755 / 796 → 784 B. no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_80116F7C.c
+++ b/src/ovl/st05/text_80116F7C.c
@@ -1358,2 +1358,2 @@
-            rec->f48 >>= 2;
-            rec->f44 >>= 2;
+            rec->f48 = (s16)((s16)rec->f48 >> 2);
+            rec->f44 = (s16)((s16)rec->f44 >> 2);
```

## P032 `St05_init_landing_actor`

`src/ovl/st05/text_8011A194.c`

### width typed landing header

15 / 518 / 500 → 492 B

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -953,0 +954 @@
+typedef struct { u16 flags, pad02; u32 blend, step; } LandingHeadTrial;
@@ -955,0 +957 @@
+    LandingHeadTrial *head;
@@ -960,0 +963 @@
+    head = (LandingHeadTrial *)sub;
@@ -975,3 +978,3 @@
-    *(u16 *)sub = 0x19E;
-    *(u32 *)(sub + 4) = 0; /* PS1-layout */
-    *(u32 *)(sub + 8) = 0; /* PS1-layout */
+    head->flags = 0x19E;
+    head->blend = 0; /* PS1-layout */
+    head->step = 0; /* PS1-layout */
```

### Private normal link, BASE C

0 / 0 / 492 → 492 B (MATCH). no codegen change vs BASE

The private link used the BASE C body.

## P033 `Stg_landing_sequence_step`

`src/ovl/st05/text_8011A194.c`

### advance segment with pointer

36 / 823 / 800 → 792 B

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -1075,0 +1076 @@
+    StgPos *segments;
@@ -1078,0 +1080 @@
+    segments = (StgPos *)((u8 *)obj + 0x180);
@@ -1115 +1117 @@
-                *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+                segments[segment].w = 0x2108; /* PS1-layout */
@@ -1148 +1150 @@
-            *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
+            segments[segment].w = 0x2108; /* PS1-layout */
```

## P034 `St05_step_dash_to_point_face_player`

`src/ovl/st05/text_8011A194.c`

### signed blend counter

27 / 330 / 956 → 956 B. no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -1251 +1251 @@
-    s32 blend_step; /* the blend blend_step (state 0) */
+    s16 blend_step; /* the blend blend_step (state 0) */
```

## P036 `Stg_spawn_player_orbit_shot`

`src/ovl/st05/text_8011A194.c`

### direct player position symbols

5 / 25 / 368 → 368 B. no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -2096,3 +2096,3 @@
-        target->x = ((PL_WORK *)D_800B51B0)->pos.x + ((sine * radius) >> 0xC);
-        target->y = ((PL_WORK *)D_800B51B0)->pos.y;
-        target->z = ((PL_WORK *)D_800B51B0)->pos.z + ((cosine * radius) >> 0xC);
+        target->x = D_800B51C4[0] + ((sine * radius) >> 0xC);
+        target->y = D_800B51C6[0];
+        target->z = D_800B51C8[0] + ((cosine * radius) >> 0xC);
```

### typed cycle and target

5 / 25 / 368 → 368 B. no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -2076,0 +2077,9 @@
+typedef struct {
+    u8 pad0[0xC4];
+    StgPos target;
+    u8 padCC[0x374];
+    St05SpawnCycle cycle;
+} St05OrbitShooterTrial;
+STATIC_ASSERT(STG_OFF(St05OrbitShooterTrial, target) == 0xC4, orbit_trial_target);
+STATIC_ASSERT(STG_OFF(St05OrbitShooterTrial, cycle) == 0x440, orbit_trial_cycle);
+
@@ -2079,0 +2089 @@
+    St05OrbitShooterTrial *shooter = (St05OrbitShooterTrial *)rec;
@@ -2091 +2101 @@
-        heading = *(u16 *)((u8 *)rec + 0x442); /* PS1-layout */
+        heading = shooter->cycle.parameter; /* PS1-layout */
@@ -2095 +2105 @@
-        target = (StgPos *)((u8 *)rec + 0xC4); /* PS1-layout */
+        target = &shooter->target; /* PS1-layout */
```

### Private normal link, typed cycle member and target

0 / 0 / 368 → 368 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -2076,0 +2077,9 @@
+typedef struct {
+    u8 pad0[0xC4];
+    StgPos target;
+    u8 padCC[0x374];
+    St05SpawnCycle cycle;
+} St05OrbitShooterTrial;
+STATIC_ASSERT(STG_OFF(St05OrbitShooterTrial, target) == 0xC4, orbit_trial_target);
+STATIC_ASSERT(STG_OFF(St05OrbitShooterTrial, cycle) == 0x440, orbit_trial_cycle);
+
@@ -2079,0 +2089 @@
+    St05OrbitShooterTrial *shooter = (St05OrbitShooterTrial *)rec;
@@ -2091 +2101 @@
-        heading = *(u16 *)((u8 *)rec + 0x442); /* PS1-layout */
+        heading = shooter->cycle.parameter; /* PS1-layout */
@@ -2095 +2105 @@
-        target = (StgPos *)((u8 *)rec + 0xC4); /* PS1-layout */
+        target = &shooter->target; /* PS1-layout */
```

## P037 `Stg_route_choose_move_state`

`src/ovl/st05/text_8011A194.c`

### named state byte clear

73 / 2210 / 920 → 928 B. no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -2267 +2267 @@
-            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
+            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* PS1-layout: the halfword over state and f0B */
@@ -2283 +2283 @@
-            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout */
+            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* PS1-layout */
@@ -2288 +2288 @@
-            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout */
+            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* PS1-layout */
```

## P038 `Stg_route_check_entry`

`src/ovl/st05/text_8011A194.c`

### clear direction high bits once

17 / 905 / 456 → 456 B

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -4285 +4285 @@
-    u8 turn_bit;
+    u8 turn_bit, edge_dir;
@@ -4313,0 +4314 @@
+        edge_dir = sub->dir & 3;
@@ -4316,2 +4317,2 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
+        if (edge_dir & 1) {
+            step = ((turn_bit + (edge_dir >> 1) + 1) & 1) * 2;
@@ -4320 +4321 @@
-            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->f16 += (((turn_bit + (edge_dir >> 1)) & 1) * 2) - 1;
```

### express odd base before turn

19 / 380 / 460 → 456 B

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -4316,0 +4317 @@
+            s32 edge_z = cell_z - 0x41;
@@ -4318 +4319 @@
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 = edge_z + step;
```

### parenthesize odd base before turn

21 / 300 / 456 → 456 B

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -4318 +4318 @@
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 = (cell_z - 0x41) + step;
```

### preserve odd edge hold and update

12 / 205 / 460 → 456 B

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -4316,0 +4317 @@
+            s16 edge_z = sub->f18 - 1;
@@ -4318 +4319 @@
-            sub->f18 = sub->f18 + (step - 1);
+            sub->f18 = edge_z + step;
```

### route turn bit byte

29 / 1555 / 456 → 456 B

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -4285 +4285 @@
-    u8 turn_bit;
+    u32 turn_bit;
```

### unsigned edge offset starts at bias

21 / 300 / 456 → 456 B

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -4290 +4290 @@
-    s32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */
+    s32 step;
@@ -4317,2 +4317,2 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->f18 = sub->f18 + (step - 1);
+            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2 - 0x41;
+            sub->f18 = cell_z + step;
```

## P039 `Stg_track_place_record`

`src/ovl/st05/text_8011A194.c`

### cached track dir v2

23 / 910 / 388 → 396 B. no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -4340,0 +4341 @@
+    u8 direction;
@@ -4352 +4353,2 @@
-    if (rec->fD8 == 0) {
+    direction = rec->fD8;
+    if (direction == 0) {
@@ -4355 +4357 @@
-    } else if (rec->fD8 == 1) {
+    } else if (direction == 1) {
@@ -4358 +4360 @@
-    } else if (rec->fD8 == 2) {
+    } else if (direction == 2) {
```

## P040 `Stg_hit_spin_step`

`src/ovl/st05/text_8011A194.c`

### hit status halfword pair

74 / 1276 / 960 → 980 B. no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_8011A194.c
+++ b/src/ovl/st05/text_8011A194.c
@@ -6606 +6606 @@
-        hit = *(u32 *)((u8 *)obj + 0xBC); /* PS1-layout: full hit-status word */
+        hit = PS1_GET_HALF_PAIR_WORD(obj->fBC, obj->fBE); /* PS1-layout: full hit-status word */
@@ -6632 +6632 @@
-            if (*(u32 *)((u8 *)obj + 0xBC) & 0x02000000) { /* PS1-layout */
+            if (PS1_GET_HALF_PAIR_WORD(obj->fBC, obj->fBE) & 0x02000000) { /* PS1-layout */
@@ -6673 +6673 @@
-    *(u32 *)((u8 *)obj + 0xBC) = 0; /* PS1-layout */
+    STG_SET_HALF_PAIR(obj->fBC, obj->fBE, 0, 0); /* PS1-layout */
```

## P041 `St05_test_gate_crossed`

`src/ovl/st05/text_8012B314.c`

### independent player halfword symbols

68 / 1420 / 388 → 372 B

```diff
--- a/src/ovl/st05/text_8012B314.c
+++ b/src/ovl/st05/text_8012B314.c
@@ -985,0 +986 @@
+#include "playerpos.h"
@@ -987 +987,0 @@
-    PL_WORK *pl = (PL_WORK *)D_800B51B0;
@@ -1001 +1001 @@
-            mid = (pl->pos.z + pl->pos2.z) >> 1;
+            mid = (D_800B51C8[0] + D_800B51E0[0]) >> 1;
@@ -1004 +1004 @@
-            a = xs - (u16)pl->pos2.x;
+            a = xs - (u16)D_800B51DC[0];
@@ -1007 +1007 @@
-            mid = (pl->pos.x + pl->pos2.x) >> 1;
+            mid = (D_800B51C4[0] + D_800B51DC[0]) >> 1;
@@ -1010 +1010 @@
-            a = (u16)e->z - (u16)pl->pos2.z;
+            a = (u16)e->z - (u16)D_800B51E0[0];
```

## P042 `St05_set_message_value_by_count`

`src/ovl/st05/text_8012B314.c`

### ram address count and row

34 / 1685 / 200 → 204 B

```diff
--- a/src/ovl/st05/text_8012B314.c
+++ b/src/ovl/st05/text_8012B314.c
@@ -1064 +1064 @@
-    u32 count = D_800C1BA0[index].count;
+    u32 count = *PS1_P(u32, PS1_A(D_800C1B94) + STG_OFF(Rec16, zero) + index * 0x30);
@@ -1067,2 +1067,2 @@
-        distance = ((u32)D_801379E4[index].limit[3] - (*(u32 *)((u8 *)rec + 0x48) /* PS1-layout */ & ~3)) / 15;
-        Moji_set_price(D_801379E4[index].f18[3] + distance * distance);
+        distance = ((u32)PS1_P(St05Row, PS1_A(D_801379E4) + index * sizeof(St05Row))->limit[3] - (PS1_GET_HALF_PAIR_WORD(rec->f48, rec->f4A) & ~3)) / 15;
+        Moji_set_price(PS1_P(St05Row, PS1_A(D_801379E4) + index * sizeof(St05Row))->f18[3] + distance * distance);
@@ -1070 +1070 @@
-        Moji_set_price(D_801379E4[index].f18[count]);
+        Moji_set_price(PS1_P(St05Row, PS1_A(D_801379E4) + index * sizeof(St05Row))->f18[count]);
```

### timer field halfwords

0 / 0 / 204 → 204 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_8012B314.c
+++ b/src/ovl/st05/text_8012B314.c
@@ -1067 +1067 @@
-        distance = ((u32)D_801379E4[index].limit[3] - (*(u32 *)((u8 *)rec + 0x48) /* PS1-layout */ & ~3)) / 15;
+        distance = ((u32)D_801379E4[index].limit[3] - (PS1_GET_HALF_PAIR_WORD(rec->f48, rec->f4A) & ~3)) / 15;
```

### Private normal link, split timer operations

0 / 0 / 204 → 204 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_8012B314.c
+++ b/src/ovl/st05/text_8012B314.c
@@ -1038 +1037,0 @@
-#ifdef NON_MATCHING
@@ -1046 +1044,0 @@
-#endif
@@ -1067 +1065 @@
-        distance = ((u32)D_801379E4[index].limit[3] - (*(u32 *)((u8 *)rec + 0x48) /* PS1-layout */ & ~3)) / 15;
+        distance = ((u32)D_801379E4[index].limit[3] - (PS1_GET_HALF_PAIR_WORD(rec->f48, rec->f4A) & ~3)) / 15;
```

## P043 `St05_step_message_35`

`src/ovl/st05/text_8012BD2C.c`

### owner with signed domain

0 / 0 / 432 → 432 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_8012BD2C.c
+++ b/src/ovl/st05/text_8012BD2C.c
@@ -1076 +1076 @@
-            count = D_800C1BA0[(s8)rec->f0F].count;
+            count = D_800C1B94[(s8)rec->f0F * 3].zero;
@@ -1079 +1079 @@
-                D_800C1BA0[(s8)rec->f0F].count = count + 1;
+                D_800C1B94[(s8)rec->f0F * 3].zero = count + 1;
```

### ram address count

29 / 1055 / 420 → 432 B

```diff
--- a/src/ovl/st05/text_8012BD2C.c
+++ b/src/ovl/st05/text_8012BD2C.c
@@ -1076 +1076 @@
-            count = D_800C1BA0[(s8)rec->f0F].count;
+            count = *PS1_P(u32, PS1_A(D_800C1B94) + STG_OFF(Rec16, zero) + (s8)rec->f0F * 0x30);
@@ -1079 +1079 @@
-                D_800C1BA0[(s8)rec->f0F].count = count + 1;
+                *PS1_P(u32, PS1_A(D_800C1B94) + STG_OFF(Rec16, zero) + (s8)rec->f0F * 0x30) = count + 1;
```

### Private normal link, typed owner with signed table index

0 / 0 / 432 → 432 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st05/text_8012BD2C.c
+++ b/src/ovl/st05/text_8012BD2C.c
@@ -1076 +1076 @@
-            count = D_800C1BA0[(s8)rec->f0F].count;
+            count = D_800C1B94[(s8)rec->f0F * 3].zero;
@@ -1079 +1079 @@
-                D_800C1BA0[(s8)rec->f0F].count = count + 1;
+                D_800C1B94[(s8)rec->f0F * 3].zero = count + 1;
```

## P044 `St06_spawn_actor_pair_from_sources`

`src/ovl/st06/area_spawns_and_city_hall_scenes.c`

### explicit distinct slots

27 / 1234 / 248 → 244 B

```diff
--- a/src/ovl/st06/area_spawns_and_city_hall_scenes.c
+++ b/src/ovl/st06/area_spawns_and_city_hall_scenes.c
@@ -458 +458 @@
-            PS1_P(u32, PS1_A(&D_8012BEC8))[i] = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
+            *(i == 0 ? &D_8012BEC8 : &D_8012BECC) = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
```

### integer slot address

0 / 0 / 244 → 244 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st06/area_spawns_and_city_hall_scenes.c
+++ b/src/ovl/st06/area_spawns_and_city_hall_scenes.c
@@ -458 +458 @@
-            PS1_P(u32, PS1_A(&D_8012BEC8))[i] = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
+            *PS1_P(u32, PS1_A(&D_8012BEC8) + i * sizeof(D_8012BEC8)) = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
```

### sibling split stores

0 / 0 / 244 → 244 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st06/area_spawns_and_city_hall_scenes.c
+++ b/src/ovl/st06/area_spawns_and_city_hall_scenes.c
@@ -463,2 +463,2 @@
-            *(u32 *)((u8 *)d + 0x14) = *(u32 *)(src + 0xC); /* PS1-layout: pos.x and pos.y as one word */
-            *(u32 *)((u8 *)d + 0xC) = *(u32 *)(src + 0x8); /* PS1-layout */
+            STG_SET_HALF_PAIR_WORD(d->pos.x, d->pos.y, PS1_GET_HALF_PAIR_WORD(p->x, p->y)); /* PS1-layout: pos.x and pos.y as one word */
+            PS1_SET_BYTE_QUAD_WORD(d->f0C, d->f0D, d->f0E, d->f0F, *(u32 *)(src + 0x8)); /* PS1-layout */
```

### typed pair record and integer slots

0 / 0 / 244 → 244 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st06/area_spawns_and_city_hall_scenes.c
+++ b/src/ovl/st06/area_spawns_and_city_hall_scenes.c
@@ -444,0 +445,7 @@
+typedef struct {
+    u8 pad0, f01, f02, pad3, pad04[4];
+    u32 f08;
+    StgPos pos;
+} St06SpawnPairSource;
+PS1_LAYOUT(St06SpawnPairSource, 0x14);
+
@@ -447 +454 @@
-    u8 *src;
+    St06SpawnPairSource *src;
@@ -452 +459 @@
-    src = base;
+    src = (St06SpawnPairSource *)base;
@@ -457,2 +464,2 @@
-            p = (StgPos *)(src + 0x0C); /* PS1-layout */
-            PS1_P(u32, PS1_A(&D_8012BEC8))[i] = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
+            p = &src->pos; /* PS1-layout */
+            *PS1_P(u32, PS1_A(&D_8012BEC8) + i * sizeof(D_8012BEC8)) = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
@@ -460,2 +467,2 @@
-            d->f02 = src[1]; /* PS1-layout */
-            d->f04 = src[2]; /* PS1-layout */
+            d->f02 = src->f01; /* PS1-layout */
+            d->f04 = src->f02; /* PS1-layout */
@@ -463,2 +470,2 @@
-            *(u32 *)((u8 *)d + 0x14) = *(u32 *)(src + 0xC); /* PS1-layout: pos.x and pos.y as one word */
-            *(u32 *)((u8 *)d + 0xC) = *(u32 *)(src + 0x8); /* PS1-layout */
+            STG_SET_HALF_PAIR_WORD(d->pos.x, d->pos.y, PS1_GET_HALF_PAIR_WORD(p->x, p->y)); /* PS1-layout: pos.x and pos.y as one word */
+            PS1_SET_BYTE_QUAD_WORD(d->f0C, d->f0D, d->f0E, d->f0F, src->f08); /* PS1-layout */
@@ -471 +478 @@
-        src += 0x14;
+        src++;
```

### typed source and distinct slots

27 / 1234 / 248 → 244 B

```diff
--- a/src/ovl/st06/area_spawns_and_city_hall_scenes.c
+++ b/src/ovl/st06/area_spawns_and_city_hall_scenes.c
@@ -447 +447 @@
-    u8 *src;
+    St06SpawnSource *src;
@@ -452 +452 @@
-    src = base;
+    src = (St06SpawnSource *)base;
@@ -457,2 +457,2 @@
-            p = (StgPos *)(src + 0x0C); /* PS1-layout */
-            PS1_P(u32, PS1_A(&D_8012BEC8))[i] = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
+            p = &src->pos; /* PS1-layout */
+            *(i == 0 ? &D_8012BEC8 : &D_8012BECC) = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
@@ -460,2 +460,2 @@
-            d->f02 = src[1]; /* PS1-layout */
-            d->f04 = src[2]; /* PS1-layout */
+            d->f02 = src->f01; /* PS1-layout */
+            d->f04 = src->f02; /* PS1-layout */
@@ -463,2 +463,2 @@
-            *(u32 *)((u8 *)d + 0x14) = *(u32 *)(src + 0xC); /* PS1-layout: pos.x and pos.y as one word */
-            *(u32 *)((u8 *)d + 0xC) = *(u32 *)(src + 0x8); /* PS1-layout */
+            STG_SET_HALF_PAIR_WORD(d->pos.x, d->pos.y, PS1_GET_HALF_PAIR_WORD(p->x, p->y)); /* PS1-layout: pos.x and pos.y as one word */
+            PS1_SET_BYTE_QUAD_WORD(d->f0C, d->f0D, d->f0E, d->f0F, src->f08); /* PS1-layout */
@@ -471 +471 @@
-        src += 0x14;
+        src++;
```

### typed source and integer slots

1 / 5 / 244 → 244 B

```diff
--- a/src/ovl/st06/area_spawns_and_city_hall_scenes.c
+++ b/src/ovl/st06/area_spawns_and_city_hall_scenes.c
@@ -447 +447 @@
-    u8 *src;
+    St06SpawnSource *src;
@@ -452 +452 @@
-    src = base;
+    src = (St06SpawnSource *)base;
@@ -457,2 +457,2 @@
-            p = (StgPos *)(src + 0x0C); /* PS1-layout */
-            PS1_P(u32, PS1_A(&D_8012BEC8))[i] = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
+            p = &src->pos; /* PS1-layout */
+            *PS1_P(u32, PS1_A(&D_8012BEC8) + i * sizeof(D_8012BEC8)) = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
@@ -460,2 +460,2 @@
-            d->f02 = src[1]; /* PS1-layout */
-            d->f04 = src[2]; /* PS1-layout */
+            d->f02 = src->f01; /* PS1-layout */
+            d->f04 = src->f02; /* PS1-layout */
@@ -463,2 +463,2 @@
-            *(u32 *)((u8 *)d + 0x14) = *(u32 *)(src + 0xC); /* PS1-layout: pos.x and pos.y as one word */
-            *(u32 *)((u8 *)d + 0xC) = *(u32 *)(src + 0x8); /* PS1-layout */
+            STG_SET_HALF_PAIR_WORD(d->pos.x, d->pos.y, PS1_GET_HALF_PAIR_WORD(p->x, p->y)); /* PS1-layout: pos.x and pos.y as one word */
+            PS1_SET_BYTE_QUAD_WORD(d->f0C, d->f0D, d->f0E, d->f0F, src->f08); /* PS1-layout */
@@ -471 +471 @@
-        src += 0x14;
+        src++;
```

### typed source byte cursor integer slots

0 / 0 / 244 → 244 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st06/area_spawns_and_city_hall_scenes.c
+++ b/src/ovl/st06/area_spawns_and_city_hall_scenes.c
@@ -447 +447,2 @@
-    u8 *src;
+    u8 *cursor;
+    St06SpawnSource *src;
@@ -452 +453 @@
-    src = base;
+    cursor = base;
@@ -457,2 +458,3 @@
-            p = (StgPos *)(src + 0x0C); /* PS1-layout */
-            PS1_P(u32, PS1_A(&D_8012BEC8))[i] = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
+            src = (St06SpawnSource *)cursor;
+            p = &src->pos; /* PS1-layout */
+            *PS1_P(u32, PS1_A(&D_8012BEC8) + i * sizeof(D_8012BEC8)) = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
@@ -460,2 +462,2 @@
-            d->f02 = src[1]; /* PS1-layout */
-            d->f04 = src[2]; /* PS1-layout */
+            d->f02 = src->f01; /* PS1-layout */
+            d->f04 = src->f02; /* PS1-layout */
@@ -463,2 +465,2 @@
-            *(u32 *)((u8 *)d + 0x14) = *(u32 *)(src + 0xC); /* PS1-layout: pos.x and pos.y as one word */
-            *(u32 *)((u8 *)d + 0xC) = *(u32 *)(src + 0x8); /* PS1-layout */
+            STG_SET_HALF_PAIR_WORD(d->pos.x, d->pos.y, PS1_GET_HALF_PAIR_WORD(p->x, p->y)); /* PS1-layout: pos.x and pos.y as one word */
+            PS1_SET_BYTE_QUAD_WORD(d->f0C, d->f0D, d->f0E, d->f0F, src->f08); /* PS1-layout */
@@ -471 +473 @@
-        src += 0x14;
+        cursor += 0x14;
```

### typed source ram cursor integer slots

0 / 0 / 244 → 244 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st06/area_spawns_and_city_hall_scenes.c
+++ b/src/ovl/st06/area_spawns_and_city_hall_scenes.c
@@ -447 +447,2 @@
-    u8 *src;
+    u32 cursor;
+    St06SpawnSource *src;
@@ -452 +453 @@
-    src = base;
+    cursor = PS1_A(base);
@@ -457,2 +458,3 @@
-            p = (StgPos *)(src + 0x0C); /* PS1-layout */
-            PS1_P(u32, PS1_A(&D_8012BEC8))[i] = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
+            src = PS1_P(St06SpawnSource, cursor);
+            p = &src->pos; /* PS1-layout */
+            *PS1_P(u32, PS1_A(&D_8012BEC8) + i * sizeof(D_8012BEC8)) = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
@@ -460,2 +462,2 @@
-            d->f02 = src[1]; /* PS1-layout */
-            d->f04 = src[2]; /* PS1-layout */
+            d->f02 = src->f01; /* PS1-layout */
+            d->f04 = src->f02; /* PS1-layout */
@@ -463,2 +465,2 @@
-            *(u32 *)((u8 *)d + 0x14) = *(u32 *)(src + 0xC); /* PS1-layout: pos.x and pos.y as one word */
-            *(u32 *)((u8 *)d + 0xC) = *(u32 *)(src + 0x8); /* PS1-layout */
+            STG_SET_HALF_PAIR_WORD(d->pos.x, d->pos.y, PS1_GET_HALF_PAIR_WORD(p->x, p->y)); /* PS1-layout: pos.x and pos.y as one word */
+            PS1_SET_BYTE_QUAD_WORD(d->f0C, d->f0D, d->f0E, d->f0F, src->f08); /* PS1-layout */
@@ -471 +473 @@
-        src += 0x14;
+        cursor += 0x14;
```

### Private normal link, typed 0x14-byte source and integer slot addresses

0 / 0 / 244 → 244 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st06/area_spawns_and_city_hall_scenes.c
+++ b/src/ovl/st06/area_spawns_and_city_hall_scenes.c
@@ -444,0 +445,7 @@
+typedef struct {
+    u8 pad0, f01, f02, pad3, pad04[4];
+    u32 f08;
+    StgPos pos;
+} St06SpawnPairSource;
+PS1_LAYOUT(St06SpawnPairSource, 0x14);
+
@@ -447 +454 @@
-    u8 *src;
+    St06SpawnPairSource *src;
@@ -452 +459 @@
-    src = base;
+    src = (St06SpawnPairSource *)base;
@@ -457,2 +464,2 @@
-            p = (StgPos *)(src + 0x0C); /* PS1-layout */
-            PS1_P(u32, PS1_A(&D_8012BEC8))[i] = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
+            p = &src->pos; /* PS1-layout */
+            *PS1_P(u32, PS1_A(&D_8012BEC8) + i * sizeof(D_8012BEC8)) = PS1_A(d); /* PS1-layout: D_8012BEC8 and D_8012BECC are the two slots of one table */
@@ -460,2 +467,2 @@
-            d->f02 = src[1]; /* PS1-layout */
-            d->f04 = src[2]; /* PS1-layout */
+            d->f02 = src->f01; /* PS1-layout */
+            d->f04 = src->f02; /* PS1-layout */
@@ -463,2 +470,2 @@
-            *(u32 *)((u8 *)d + 0x14) = *(u32 *)(src + 0xC); /* PS1-layout: pos.x and pos.y as one word */
-            *(u32 *)((u8 *)d + 0xC) = *(u32 *)(src + 0x8); /* PS1-layout */
+            STG_SET_HALF_PAIR_WORD(d->pos.x, d->pos.y, PS1_GET_HALF_PAIR_WORD(p->x, p->y)); /* PS1-layout: pos.x and pos.y as one word */
+            PS1_SET_BYTE_QUAD_WORD(d->f0C, d->f0D, d->f0E, d->f0F, src->f08); /* PS1-layout */
@@ -471 +478 @@
-        src += 0x14;
+        src++;
```

## P045 `St06_step_intro`

`src/ovl/st06/text_80103438.c`

### packed countdown quad

47 / 950 / 708 → 728 B. no codegen change vs BASE

```diff
--- a/src/ovl/st06/text_80103438.c
+++ b/src/ovl/st06/text_80103438.c
@@ -47 +47 @@
-            *(u32 *)((u8 *)rec + 0xC) /* PS1-layout */ = 0;
+            STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
@@ -52,2 +52,2 @@
-        *(u32 *)((u8 *)rec + 0xC) /* PS1-layout */ += 1;
-        if (*(u32 *)((u8 *)rec + 0xC) /* PS1-layout */ == 0x20) {
+        PS1_SET_BYTE_QUAD_WORD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, PS1_GET_BYTE_QUAD_WORD(rec->f0C, rec->f0D, rec->f0E, rec->f0F) + 1u);
+        if (PS1_GET_BYTE_QUAD_WORD(rec->f0C, rec->f0D, rec->f0E, rec->f0F) == 0x20) {
```

## P047 `Stg_path_mover_step`

`src/ovl/st06/text_8011146C.c`

### path pointer pair

0 / 0 / 1232 → 1232 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st06/text_8011146C.c
+++ b/src/ovl/st06/text_8011146C.c
@@ -56,2 +56,2 @@
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0]; /* PS1-layout: a pointer word over f364 and f366 */
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1]; /* PS1-layout */
+        from = PS1_P(StgPos, PS1_GET_HALF_PAIR_WORD(r->f364, r->f366))[0]; /* PS1-layout: a pointer word over f364 and f366 */
+        to = PS1_P(StgPos, PS1_GET_HALF_PAIR_WORD(r->f364, r->f366))[1]; /* PS1-layout */
@@ -59,2 +59,2 @@
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1]; /* PS1-layout */
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0]; /* PS1-layout */
+        from = PS1_P(StgPos, PS1_GET_HALF_PAIR_WORD(r->f364, r->f366))[1]; /* PS1-layout */
+        to = PS1_P(StgPos, PS1_GET_HALF_PAIR_WORD(r->f364, r->f366))[0]; /* PS1-layout */
```

### Private normal link, split path pointer

0 / 0 / 1232 → 1232 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st06/text_8011146C.c
+++ b/src/ovl/st06/text_8011146C.c
@@ -56,2 +56,2 @@
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0]; /* PS1-layout: a pointer word over f364 and f366 */
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1]; /* PS1-layout */
+        from = PS1_P(StgPos, PS1_GET_HALF_PAIR_WORD(r->f364, r->f366))[0]; /* PS1-layout: a pointer word over f364 and f366 */
+        to = PS1_P(StgPos, PS1_GET_HALF_PAIR_WORD(r->f364, r->f366))[1]; /* PS1-layout */
@@ -59,2 +59,2 @@
-        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1]; /* PS1-layout */
-        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0]; /* PS1-layout */
+        from = PS1_P(StgPos, PS1_GET_HALF_PAIR_WORD(r->f364, r->f366))[1]; /* PS1-layout */
+        to = PS1_P(StgPos, PS1_GET_HALF_PAIR_WORD(r->f364, r->f366))[0]; /* PS1-layout */
```

## P048 `Stg_linked_slot_create`

`src/ovl/st06/text_80117290.c`

### both peer pairs and address

3 / 65 / 276 → 276 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -1277,3 +1277,3 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner); /* PS1-layout */
+        *PS1_P(u32, PS1_A(D_8012BAAC) + index * 4) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, index);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
@@ -1288 +1288 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### both peer pairs and shift

3 / 65 / 276 → 276 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -1278,2 +1278,2 @@
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner); /* PS1-layout */
+        D_8012BAA0 |= PS1_SLLV(1u, index);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
@@ -1288 +1288 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### defined mips shift

0 / 0 / 276 → 276 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -1278 +1278 @@
-        D_8012BAA0 |= 1u << index;
+        D_8012BAA0 |= PS1_SLLV(1u, index);
```

### ram address and link pair

3 / 65 / 276 → 276 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -1277,3 +1277,3 @@
-        D_8012BAAC[index] = PS1_A(slot);
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner); /* PS1-layout */
+        *PS1_P(u32, PS1_A(D_8012BAAC) + index * 4) = PS1_A(slot);
+        D_8012BAA0 |= PS1_SLLV(1u, index);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner)); /* PS1-layout */
```

### split link before mask

3 / 65 / 276 → 276 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -1278,2 +1278,2 @@
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
+        D_8012BAA0 |= PS1_SLLV(1u, index);
@@ -1288 +1288 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### v2 split link after mask compute

13 / 385 / 276 → 276 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -1270,0 +1271 @@
+    u16 live;
@@ -1278,2 +1279,3 @@
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner); /* PS1-layout */
+        live = D_8012BAA0 | PS1_SLLV(1u, index);
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
+        D_8012BAA0 = live;
@@ -1288 +1290 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### v2 split link after mask shift

13 / 385 / 276 → 276 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -1270,0 +1271,2 @@
+    u32 bit;
+    u16 live;
@@ -1278,2 +1280,4 @@
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner); /* PS1-layout */
+        bit = PS1_SLLV(1u, index);
+        live = D_8012BAA0;
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
+        D_8012BAA0 = live | bit;
@@ -1288 +1292 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### v2 split link between mask load and store

13 / 385 / 276 → 276 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -1270,0 +1271 @@
+    u16 live;
@@ -1278,2 +1279,3 @@
-        D_8012BAA0 |= 1u << index;
-        ((St06ObjectLink *)((u8 *)slot + 0x328))->peer = PS1_A(owner); /* PS1-layout */
+        live = D_8012BAA0;
+        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
+        D_8012BAA0 = live | PS1_SLLV(1u, index);
@@ -1288 +1290 @@
-        ((St06ObjectLink *)((u8 *)owner + 0x328))->peer = PS1_A(slot); /* PS1-layout */
+        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
```

### Private normal link, defined shift with the previous peer view

0 / 0 / 276 → 276 B (MATCH). no codegen change vs BASE

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -1278 +1278 @@
-        D_8012BAA0 |= 1u << index;
+        D_8012BAA0 |= PS1_SLLV(1u, index);
```

## P049 `Stg_route_check_entry`

`src/ovl/st06/text_80117290.c`

### clear direction high bits once

13 / 885 / 456 → 456 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -2504 +2504 @@
-    u8 turn_bit;
+    u8 turn_bit, edge_dir;
@@ -2532,0 +2533 @@
+        edge_dir = sub->dir & 3;
@@ -2535,2 +2536,2 @@
-        if (sub->dir & 1) {
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
+        if (edge_dir & 1) {
+            step = ((turn_bit + (edge_dir >> 1) + 1) & 1) * 2;
@@ -2539 +2540 @@
-            sub->edge_x += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
+            sub->edge_x += (((turn_bit + (edge_dir >> 1)) & 1) * 2) - 1;
```

### express odd base before turn

18 / 375 / 460 → 456 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -2535,0 +2536 @@
+            s32 edge_z = cell_z - 0x41;
@@ -2537 +2538 @@
-            sub->edge_z = sub->edge_z + (step - 1);
+            sub->edge_z = edge_z + step;
```

### local from saved dir

48 / 1720 / 464 → 456 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -2530 +2530 @@
-        if (sub->dir < 2) {
+        if (direction < 2) {
@@ -2535 +2535 @@
-        if (sub->dir & 1) {
+        if (direction & 1) {
```

### parenthesize odd base before turn

17 / 280 / 456 → 456 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -2537 +2537 @@
-            sub->edge_z = sub->edge_z + (step - 1);
+            sub->edge_z = (cell_z - 0x41) + step;
```

### preserve odd edge hold and update

11 / 200 / 460 → 456 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -2535,0 +2536 @@
+            s16 edge_z = sub->edge_z - 1;
@@ -2537 +2538 @@
-            sub->edge_z = sub->edge_z + (step - 1);
+            sub->edge_z = edge_z + step;
```

### route turn bit byte

26 / 1540 / 456 → 456 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -2504 +2504 @@
-    u8 turn_bit;
+    u32 turn_bit;
```

### unsigned edge offset starts at bias

17 / 280 / 456 → 456 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -2509 +2509 @@
-    s32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */
+    s32 step;
@@ -2536,2 +2536,2 @@
-            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
-            sub->edge_z = sub->edge_z + (step - 1);
+            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2 - 0x41;
+            sub->edge_z = cell_z + step;
```

## P050 `Stg_track_place_record`

`src/ovl/st06/text_80117290.c`

### single turn direction v2

66 / 5548 / 300 → 396 B. no codegen change vs BASE

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -2561,0 +2562 @@
+    u8 direction;
@@ -2575 +2576,2 @@
-    if (track[0xC] == 0) { /* PS1-layout */
+    direction = track[0xC];
+    if (direction == 0) { /* PS1-layout */
@@ -2578 +2580 @@
-    } else if (track[0xC] == 1) { /* PS1-layout */
+    } else if (direction == 1) { /* PS1-layout */
@@ -2581 +2583 @@
-    } else if (track[0xC] == 2) { /* PS1-layout */
+    } else if (direction == 2) { /* PS1-layout */
```

### typed sibling coordinate stores

23 / 910 / 388 → 396 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -2560 +2560,2 @@
-void Stg_track_place_record(u8 *rec) {
+void Stg_track_place_record(u8 *record_bytes) {
+    StgRec *rec = (StgRec *)record_bytes;
@@ -2562,5 +2563,5 @@
-    s32 cosv, sinv;
-    u32 x, z, s, c; /* unsigned: the asm wraps (addu/subu) */
-    u8 *track = rec + 0xCC; /* PS1-layout */
-
-    if (PS1_P(u8, *(u32 *)track)[rec[0xDA] * 8 + 2] & 0x10) { /* PS1-layout */
+    u32 cosv; /* unsigned steps preserve the MIPS low-word coordinate updates */
+    u32 sinv;
+    StgSubCCCell *sub = (StgSubCCCell *)((u8 *)rec + 0xCC); /* PS1-layout: centre, direction and heading cell */
+
+    if (PS1_P(u8, rec->fCC)[rec->fDA * 8 + 2] & 0x10) {
@@ -2569,15 +2570,13 @@
-    cosv = rcos(*(s16 *)(track + 0x12)) * 0x2000; /* PS1-layout */
-    sinv = rsin(*(s16 *)(track + 0x12)); /* PS1-layout */
-    x = (u32)(((StgRec *)rec)->fE2 * 0x10000);
-    z = (u32)(*(s16 *)(rec + 0xE4) * 0x10000); /* PS1-layout */
-    s = (u32)(sinv * 0x2000);
-    c = (u32)(sign * cosv);
-    if (track[0xC] == 0) { /* PS1-layout */
-        z -= s;
-        x += c;
-    } else if (track[0xC] == 1) { /* PS1-layout */
-        x -= s;
-        z -= c;
-    } else if (track[0xC] == 2) { /* PS1-layout */
-        z += s;
-        x -= c;
+    cosv = rcos(rec->fDE) * 8192;
+    sinv = rsin(rec->fDE) * 8192;
+    rec->f1C = sub->edge_x * 65536; /* PS1-layout */
+    rec->f24 = sub->edge_z * 65536; /* PS1-layout */
+    if (rec->fD8 == 0) {
+        rec->f24 -= sinv;
+        rec->f1C += sign * cosv;
+    } else if (rec->fD8 == 1) {
+        rec->f1C -= sinv;
+        rec->f24 -= sign * cosv;
+    } else if (rec->fD8 == 2) {
+        rec->f24 += sinv;
+        rec->f1C -= sign * cosv;
@@ -2585,5 +2584,3 @@
-        x += s;
-        z += c;
-    }
-    *(u32 *)(rec + 0x1C) = x; /* PS1-layout */
-    *(u32 *)(rec + 0x24) = z; /* PS1-layout */
+        rec->f1C += sinv;
+        rec->f24 += sign * cosv;
+    }
@@ -2591 +2588 @@
-    *(s16 *)(rec + 0x56) = (track[0xC] << 10) + sign * *(u16 *)(track + 0x12); /* PS1-layout */
+    rec->f56 = (sub->dir << 10) + sign * (u16)sub->blend;
```

## P051 `St06_step_damage_and_death_fx`

`src/ovl/st06/text_80117290.c`

### compact hit mask

6 / 320 / 756 → 760 B. no codegen change vs BASE

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -3635 +3635 @@
-    if (low24 != 0 && (hit & 0x38000000)) {
+    if ((hit & 0x00FFFFFF) != 0 && (hit & 0x38000000)) {
```

### extract random z as byte

6 / 320 / 756 → 760 B. no codegen change vs BASE

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -3670 +3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (((u8)(rnd >> 6)) & 0xF);
```

### extract signed six bit intermediate

16 / 955 / 788 → 760 B

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -3670 +3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] = off[2] + (((s16)rnd >= 0 ? (s16)rnd / 64 : ((s16)rnd - 63) / 64) & 0xF);
```

### isolate signed short shift

6 / 320 / 756 → 760 B. no codegen change vs BASE

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -3670 +3670 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
+                off[2] += ((s16)(rnd >> 6)) & 0xF;
```

### use separate z and y slices

6 / 320 / 756 → 760 B. no codegen change vs BASE

```diff
--- a/src/ovl/st06/text_80117290.c
+++ b/src/ovl/st06/text_80117290.c
@@ -3670,4 +3670,8 @@
-                off[2] = off[2] + ((rnd >> 6) & 0xF);
-                fx->f38.x = rec->pos.x + off[0];
-                fx->f38.z = rec->pos.z + off[2];
-                fx->f38.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
+                {
+                    s32 z_slice = (s16)rnd >> 6;
+                    u32 y_slice = (u16)rnd >> 8;
+                    off[2] = off[2] + (z_slice & 0xF);
+                    fx->f38.x = rec->pos.x + off[0];
+                    fx->f38.z = rec->pos.z + off[2];
+                    fx->f38.y = rec->pos.y + (y_slice & 0xF);
+                }
```

## P052 `Stg_entry_setup`

`src/ovl/st07/text.c`

### typed rectangle row

51 / 3355 / 320 → 348 B

```diff
--- a/src/ovl/st07/text.c
+++ b/src/ovl/st07/text.c
@@ -62,0 +63,6 @@
+typedef struct {
+    u8 x, y, w, h;
+    u32 word;
+} StageRectEntryTrial;
+extern StageRectEntryTrial D_80164004[];
+
@@ -65,0 +72 @@
+    const StageRectEntryTrial *rect;
@@ -70,2 +77,2 @@
-    off = D_800C1B61[0] * 8;
-    w = STAGE_RECT_W(off);
+    rect = &D_80164004[D_800C1B61[0]];
+    w = rect->w;
@@ -73 +80 @@
-    h = STAGE_RECT_H(off);
+    h = rect->h;
@@ -75 +82 @@
-    x = STAGE_RECT_X(off);
+    x = rect->x;
@@ -77 +84 @@
-    y = STAGE_RECT_Y(off);
+    y = rect->y;
@@ -81 +88 @@
-    off = STAGE_RECT_WORD(off);
+    off = rect->word;
```
