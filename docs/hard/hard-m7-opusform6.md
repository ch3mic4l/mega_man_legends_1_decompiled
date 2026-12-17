# F112 func_8002EE90 and F111 func_8002EA50 from cc1 dumps (m7-opusform6)

**Landed:** both functions are MATCHING since `0ccaaed510` (m7-of6apply1, user OF6-Q1 2026-12-04, the thirty-first D1 amendment). The text below is the state before it.

BASE `8359ae451d` (the merge of master). Claude Opus 5.5, 2026-12-04. Both functions have plain C that matches in the linked build once one compiler
setting is added: `absolute_externs: [Pool_player_in_use]` for `src/main/game_8002E3D0.c`. That setting is a D1 decision of the user (OF6-Q1 in the task's
report), so both stay **FUNCTIONAL**, with the matching form as their C. Proof: MJS `261204-101614-002407` at the scratch commit `64702c65ef` (this
patch on `d0aba0cf7b`): `make check` green, both `tools/diff.py` MATCH, formlint, devicelint, extentlint and xdeclcheck without a finding to fix.

## Cause (both)

The original loads and stores the player membership word `Pool_player_in_use` with a `lui`/`%lo` each. For an access to an array extern (`Pool_player_in_use[0]`) cc1
puts the address in a pseudo of its own when it expands the access (`.rtl`), cse shares that pseudo between the load and the store, and the loop pass
moves it out of F112's player loop (`.loop`), where it takes a saved register. A scalar extern is a memory reference with the symbol in it from the
start, so nothing is shared or moved. At the file's `-G32` a scalar extern of 4 bytes goes through `$gp`, hence the setting. An inlined helper had the
same effect (astrafar7), because inlining puts the symbol back into the reference: it stays refused ([M7]).

## Measured forms

Scratch compiles of the unit compared by symbol name, so 2 lines / score 10 is only `D_800B51B0 + 0x5F4` against `D_800B57A4` (the same address).

| Function | Form | Lines | Score |
|---|---|---:|---:|
| F112 | committed C before this task | 129 * | 1,248 |
| F112 | direct stores, `[]` extern, today's setting | 12 | 455 |
| F112 | astrafar7's `clean-original-plain` (the player word read through an inline getter) | 10 | 445 |
| F112 | astrafar7's `clean-shared-bank-plain` (every bank's word read through one inline getter) | 10 | 445 |
| F112 | `*Pool_player_in_use`, `[9]` (36 bytes) or a 36-byte struct extern, today's setting | 12 | 455 |
| F112 | direct stores, `[]` extern at `-G0`; also `x = x & ~bit` at `-G32` | 31 * | 550 |
| F112 | the same with a scalar, absolute extern or `-G0` | **0** | 0 |
| F112 | one `u8 *` for all pools, scalar | 44 | 275 |
| F111 | committed C before this task | 64 * | 2,225 |
| F111 | the same, scalar | 56 * | 1,625 |
| F111 | typed records, motion fields in x, y, z order, one pointer for players and actors, scalar | 67 | 5,180 |
| F111 | the same with a player pointer of its own, scalar | 6 | 224 |
| F111 | `f08` cleared before `f0C` is set | 10 | 370 |
| F111 | the record cursor a copy of `list` (`while`, `for`, `do`, declared last, `void *`) | 6 | 224 |
| F111 | `list` itself the cursor, `entry` set in each pass, scalar | **2** | 10 |
| F111 | the same with the `[]` extern, `*Pool_player_in_use`, `[9]` or a 36-byte struct extern (today's setting) | 40 | 620 |
| F111 | the same, `D_800C1B88` a sized extern at `-G32` | 16 | 280 |

\* These compiles also hold other FUNCTIONAL bodies, whose size shifts local call targets and adds 5-point lines.

astrafar7's two 10-line forms were rebuilt from the C in the log of MJS `261203-091303-14f5bb`, with only F112 compiled as C (MJS `261204-123412-6d7307`,
which also holds their `-da` dumps). The getter is inlined, which puts the symbol back into the first load only. The release's load and store still share one address, which
the loop pass moves out of the loop. In F111 the
pose's order explains the `+0x58` base: `rot.z` is the last field set, and the loop pass reduces the player's record address to that field.

A whole-file `-G0` (the file has no `$gp` access, and its neighbours `pool_alloc.c` and `game_80031618.c` are `-G0`) gives the same two bodies, and it
links: scratch commit `897293f031` (the promotion with `{g: 0}` in place of `absolute_externs`), MJS `261204-173348-4c2a28`: `make check` exit 0, both
`tools/diff.py` MATCH. So the bytes do not tell the two settings apart. The user approved the per-symbol one (OF6-Q1), which changes nothing else in the file.

Two more facts on the declaration: eight st00 files already declare the scalar `extern u32 Pool_player_in_use;` (for example `src/ovl/st00/text.c:117`), and
`src/main/game_800485E4.c:4088` keeps the `[]` form to stay out of the gp window.

## The promotion, when the setting is approved

`git apply --unidiff-zero` on the file as this task leaves it; then `docs/compiler.md` gets the amendment.

```diff
diff --git a/config/compilers.yaml b/config/compilers.yaml
index c3c171e4fe..fade2fd087 100644
--- a/config/compilers.yaml
+++ b/config/compilers.yaml
@@ -120,0 +121,3 @@ units:
+      # func_8002EA50 and func_8002EE90 (the spawn list and the hold flags) load and store the scalar Pool_player_in_use, the player membership word, by lui/%lo,
+      # which a sized extern only reaches through $gp and an array extern holds in a register: only that symbol is addressed absolutely.
+      src/main/game_8002E3D0.c: {absolute_externs: [Pool_player_in_use]}
diff --git a/config/xdecl_exceptions.yaml b/config/xdecl_exceptions.yaml
index 33f27b9cb3..790123e482 100644
--- a/config/xdecl_exceptions.yaml
+++ b/config/xdecl_exceptions.yaml
@@ -4,0 +5,8 @@ exceptions:
+  - globals: [Pool_player_in_use]
+    files:
+      - src/main/game_8002E3D0.c
+      - src/main/game_8003BE40.c
+      - src/main/game_800485E4.c
+    reason: >-
+      the player membership word: game_8002E3D0.c needs the scalar (its load and its store are each their own lui/lw, lui/sw), with
+      absolute_externs; the other files keep the [] form
diff --git a/src/main/game_8002E3D0.c b/src/main/game_8002E3D0.c
index 54d3b76fa9..08517ff13d 100644
--- a/src/main/game_8002E3D0.c
+++ b/src/main/game_8002E3D0.c
@@ -230,4 +230,2 @@ void Pool_reset_actor_pools(s32 with_players) {
-extern u32 Pool_player_in_use[]; /* bit 31 - n: the player n has been placed */
-#ifdef NON_MATCHING
-/* FUNCTIONAL: equivalence checked against the asm by pc_functest (src/pc/functest/func_8002EA50.c). The C matches once Pool_player_in_use is a scalar addressed by
- * lui/%lo (docs/hard/hard-m7-opusform6.md): the array extern makes cc1 share one address register between its load and its store. */
+extern u32 Pool_player_in_use; /* bit 31 - n: the player n has been placed */
+/* Native fixture: src/pc/functest/func_8002EA50.c. */
@@ -340 +338 @@ void func_8002EA50(u8 *list, s32 place) {
-                Pool_player_in_use[0] |= (1u << 31) >> entry->h2.b[1];
+                Pool_player_in_use |= (1u << 31) >> entry->h2.b[1];
@@ -400,3 +397,0 @@ void func_8002EA50(u8 *list, s32 place) {
-#else
-INCLUDE_ASM("asm/us/main/nonmatchings/game_8002E3D0", func_8002EA50);
-#endif
@@ -409,3 +404 @@ void Pool_defer_classE0_free(u8 *rec);
-#ifdef NON_MATCHING
-/* FUNCTIONAL: equivalence checked against the asm by pc_functest (src/pc/functest/func_8002EE90.c). The C matches once Pool_player_in_use is a scalar addressed by
- * lui/%lo (docs/hard/hard-m7-opusform6.md): with the array extern cc1 keeps its address in a saved register across the player loop. */
+/* Native fixture: src/pc/functest/func_8002EE90.c. */
@@ -437 +430 @@ void func_8002EE90(s32 pool_mask, s32 flags) {
-        occupied = Pool_player_in_use[0];
+        occupied = Pool_player_in_use;
@@ -441 +434 @@ void func_8002EE90(s32 pool_mask, s32 flags) {
-                    Pool_player_in_use[0] &= ~((1u << 31) >> i);
+                    Pool_player_in_use &= ~((1u << 31) >> i);
@@ -594,3 +586,0 @@ void func_8002EE90(s32 pool_mask, s32 flags) {
-#else
-INCLUDE_ASM("asm/us/main/nonmatchings/game_8002E3D0", func_8002EE90);
-#endif
diff --git a/tests/test_compilers_config.py b/tests/test_compilers_config.py
index 420c1f7545..6213893567 100644
--- a/tests/test_compilers_config.py
+++ b/tests/test_compilers_config.py
@@ -105,0 +106 @@ OLDASPSX = "src/main/model_jointed_unflagged.c"   # D1 amendment 2026-12-03, thi
+SPAWNBIT = "src/main/game_8002E3D0.c"   # Pool_player_in_use scalar, absolute: func_8002EA50 and func_8002EE90
@@ -121 +122 @@ def test_the_g0_files_are_the_only_overrides_and_only_set_g():
-                                                  OLDASPSX: {"aspsx": "2.34"}}
+                                                  SPAWNBIT: {"absolute_externs": ["Pool_player_in_use"]}, OLDASPSX: {"aspsx": "2.34"}}
```
