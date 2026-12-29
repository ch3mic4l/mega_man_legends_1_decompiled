## Extern object-bounds and decl-vs-decl alias hazards (`m7-pcbounds1 r1` / `m7-pcbounds1fix r1`)

On the PC build (`-O2 -fno-strict-aliasing`), `-fno-strict-aliasing` disables TBAA but **not** two object-based GCC alias analyses:
1. **Pointer vs. declared object bounds:** for any complete-type `extern` (scalar, struct/union, or fixed-size array `T[N]`), GCC assumes no valid pointer can reach outside `[0, sizeof(extern))`; for an incomplete array `extern T D_xxx[]`, GCC assumes no valid pointer can reach before offset `0` (`[0, PTRDIFF_MAX]`). In `func_8002C8CC` (`docs/hard/hard-m7-mainpromo3.md`), storing to scalar `extern s32 Shadow_queue_count` allowed `gcc-12`/`gcc-13` RTL `sched2` to hoist the store across an overlapping `PS1-layout` pointer load (`actor + 0x16`), failing on the farm while passing locally on `gcc 15.2.0`.
2. **Decl-vs-decl disambiguation (two distinct `extern` names for one region):** GCC's alias oracle (`compare_base_decls` / `symtab_node::equal_address_to`) treats any two distinct global declarations as never overlapping, whatever their sizes—including two unsized incomplete arrays `extern u8 C[], D[]`. Positive offsets of an incomplete `[]` extern that land on another named extern are just as exposed as negative offsets or scalar overruns. Standalone probe (`.team/m7-pcbounds1fix-r1-objdump.txt`, `gcc-12`, `gcc-13`, and host `gcc 15.2.0`, `-O2 -fno-strict-aliasing`): both `extern u8 A[]; extern u8 B; B = 1; A[0x64] = 2; return B;` and `extern u8 C[], D[]; D[0] = 1; C[0x64] = 2; return D[0];` fold the return value to constant `$1` on all three compilers.

**Remedies by class:**
- **Pointer-vs-decl overlap** (one access through an `extern`, the other through an opaque/caller pointer such as `actor + 0x16` in `func_8002C8CC`): an unsized incomplete array view (`extern T D_xxx[]`, or `extern T D_xxx_view[] __asm__("D_xxx")`) starting at or before the lowest accessed byte clears `DECL_SIZE` / `MEM_NOTRAP_P`, or route the access through `PS1_P` / `ps1ram`.
- **Decl-vs-decl overlap** (two distinct `extern` names covering the same region, whether sized or unsized `[]`, e.g. `Camera_probe_origin`/`62`/`64` read as 8 bytes or `PL_WORK` at `D_800B51B0` alongside `Player_life_max`): an unsized `[]` view does **not** fix this. The fix for both mechanisms is **one declared object covering the region** (a single struct or array `extern`, with all overlapping accesses through that one name), or routing through `PS1_P` / `ps1ram` (sound while the PC build has no LTO), or an opaque compiler barrier.

`PS1_RAM_REF(T, lv)` is the house form for the opaque `PS1_P` route (no LTO): it preserves the original PS1 lvalue tokens without splat/symbol changes. The PC compiler derives width, sign and qualifiers from `lv`; keep `T` identical to its declared scalar type for the C99 lint parser.

### Existing-check coverage
No existing check catches either mechanism across the tree:
- `tools/pc/pc_check.py` (`make pc-check`) checks host compile (`-Wint-to-pointer-cast -Wpointer-to-int-cast -Wtype-limits -Werror`), textual `addr`/`otmask`, and `extern-ptr`; its companions (`xdeclcheck.py`, `signidx.py`, `nullslot.py`) do not check extern bounds or decl-vs-decl overlap.
- `tools/devicelint.py` does not catch it (`D8` covers `(u8 *)&p->a + k` on struct fields and overlapping record-type externs while explicitly allowing scalar/byte-array externs; `D17` only rejects `scalar-extern`/`bound-overrun` in `FAKEMATCH` marker text).
- `docs/PLAN.md` §2.7 C7 is a prose rule against untagged byte-offset arithmetic across record boundaries; a `/* PS1-layout */` comment does not stop GCC object-bounds or decl-vs-decl reordering.
- `tools/extentlint.py` (range-only, not part of `make pc-check` or `make hygiene`) covers only narrow textual subsets on newly added declarations: check 2 (`&D_x` on an added scalar `extern`), check 3b (`(T *)&D_x` wider than a same-file scalar `extern`), and check 6 (literal `D_x[K]` with `K >= N` on a same-file `D_x[N]`). It misses pre-existing externs, header-declared externs, named globals, casts with offsets, negative offsets on `extern T[]`, `call` arguments to multi-byte callees, and distinct extern names overlapping in one function.

### Census method and counts (`src/main` and `src/ovl`)
Preprocessed all **226** `.c` files (**10,038** functions) in `src/main` and `src/ovl` with `tools/pc/pc_check.py`'s PC flags (`-DVERSION_PC -DNON_MATCHING -DM2CTX -DPS1_NO_GENERIC`) and walked the `m2c_pycparser` AST using `pc_check.UnitTypes` (`0` parse errors, `0` non-incomplete externs with unresolved size). Rerunnable script: `.team/m7-pcbounds1fix-r1-census.py`; full reproduced table: `.team/m7-pcbounds1fix-r1-census.txt`.
Exclusions (applied across all three passes):
- `PS1_A(&G)` / `ps1_from_host(&G)` / `ps1_to_host(...)`: out-of-line helpers in `include/ps1ptr.h` hide pointer provenance from GCC's alias oracle (holds only while the PC build has no LTO).
- Verified in-bounds 1-byte helpers: `PS1_SET_BYTE_PAIR` on `Load_halfword_buf_hi` (0-offset byte store on PC) and `&Cd_mode` passed to `CdControl*` / `Cd_control_b_retry` (1-byte mode argument).

Results:
- **Pass 1 — complete-type `extern`s reaching past declared size** (pointer arithmetic, indexing, deref, wider casts, struct field offsets, `memcpy`/`memset`/`bzero`, and call arguments passing `&scalar` or a pointer to a wider callee parameter): **45 sites** in the `m7-pcbounds1fix` census (44 MATCHING, 1 FUNCTIONAL, 0 FAKEMATCH, 0 PC); `m7-pcbounds2` keeps the 2 `src/ovl/st0f/area_spawns_and_near_actors.c:114, 117` indirect calls passing `&D_800989F8` (`s32`, 4 B) to `StgArgFnR`/`StgArgFn` (`s32 *`) as `R3-low` (**47 sites** total) because the indirect target `St0f_spawn_list_early_set_FF_4D24_0` casts `s32 *` to `StgRec *` and reads `rec->f04`:
  - **R1-high (3 sites — store + load/call through different names to one region in the same function):**
    - `src/main/camera.c:771` `Camera_scene_step` (FUNCTIONAL): writes `Camera_probe_origin`, `D_80098662`, `D_80098664` (`extern s16`, 2 B each), then calls `Map_probe_move_blocked((u8 *)&Camera_probe_origin, (u8 *)&Camera_probe_origin, ...)` (reads 8 B `Bytes8`).
    - `src/main/memcard_save.c:1026` `Card_screen_step` (MATCHING): writes `D_80098912[0]`, `D_80098918[0]`, `D_8009891A[0]` and reads `Card_screen_state`, then casts `(ScreenWork *)&Card_screen_work` (2 B → 20 B) for `ScreenFn`.
    - `src/ovl/st09/leapers.c:450` `St09_update_pacing_object` (MATCHING): writes `D_8011E9B8[0]`, `D_8011E9BC`, `D_8011E9C0`, then casts `(VECTOR *)D_8011E9B8` (12 B → 16 B) for `ScaleMatrix`.
  - **R2-medium (1 site — in-function dynamic pointer arithmetic past scalar extern):**
    - `src/ovl/st0a/woods_scenes_and_hopper.c:110` `St0a_setup_area_locks` (MATCHING): `((u8 *)&D_80114EF0) + D_800C1B62[0] * 8` (4 B → `8*area + 8` B) passed to `Scene_apply_area_lock_rows`.
  - **R3-low (41 sites — `&scalar` passed to multi-byte callees with no same-function aliasing stores):** all MATCHING (`Scene_apply_area_lock_rows` 8 B: 19 sites; `Map_cell_tile_attr` 6 B: 11 sites; `Scene_spawn_record`/`Scene_spawn_preserving_slot` 20 B: 8 sites; `Scene_spawn_list` 8 B: 3 sites).
- **Pass 2 — incomplete-array `extern T D_xxx[]` accessed at negative offset (`< 0`):** **11 sites** (9 MATCHING, 2 FUNCTIONAL, 0 FAKEMATCH, 0 PC) across 8 functions in 6 `src/main` files (`Game_display_setup`, `Backdrop_draw_layers`, `Fog_restore_stage`, `Camera_scene_reset`, `Stage_choice_init`, `Stage_prepare_downtown_city_hall`, `Moji_cmd_E7_call_stock_choice`, `Map_visit_init`). `gcc-12`/`gcc-13` emit `-Wstringop-overflow` on `Camera_scene_reset` (`D_8009A598 - 15`, offset `-60`) and `Stage_choice_init` (`*choice_word--` from `D_800BE1B4`, offset `-3580`).
- **Pass 3 — distinct `extern` names (`G1 != G2`) with overlapping byte ranges in the same function (`>= 1` store or non-`const` call arg):** per function, each outermost lvalue / `memcpy`/`memset`/`bzero` / call pointer argument is mapped to its PS1 byte range (`build/pc/syms.ld` `PROVIDE` offsets + `config/symbols.us.*.txt` + `D_80XXXXXX` fallback, plus constant offset and access width; dynamic indices on incomplete `[]` treated as unbounded):
  - **Pass 3a — exact/bounded overlaps:** **129 pairs** (119 MATCHING, 9 FUNCTIONAL, 1 FAKEMATCH, 0 PC):
    - **R1-exact-rw (84 pairs — constant-offset direct store + direct read/store through two names):** e.g. `Camera_step_behind_player` (`Camera_work` +0x10/+0x4C vs `Camera_yaw[0]`/`Camera_follow_position_y[0]`), `Moji_cmd_BD_apply_shop_price` (`PL_WORK->fB0` vs `Player_life_max[0]`), `Game_restore_saved_work` (`D_800C1B10+0x64` vs `Stage_downtown_setup_request`/`75`), `Stg_talk_npc_wait_select*` (`pl->f184` vs `D_800B5334`), `St05_step_message_0B_camera` (`D_800C4C48[1]` vs `D_800C4C49`).
    - **R1-exact-call (16 pairs — direct store + overlapping callee argument through another name):** covers the 3 Pass 1 R1-high functions (`Camera_scene_step`, `Card_screen_step`, `St09_update_pacing_object`) plus `Cd_set_mix_volume` (`Sound_control+0x14` vs `Sound_cd_mix_left_to_left..57`), `Camera_step_behind_player` (`Camera_work+0x48` vs `Camera_follow_position`), `Debug_menu_step` (`Debug_menu_work` vs `Debug_menu_pad_edges`/`held`), and `St05_init_scaled_model_on_signal` (`D_80137FA0` vs `D_80137FA4`/`FA8`).
    - **R2-dyn-rw (19 pairs — bounded dynamic index overlapping a sibling extern):** e.g. `Stg_glow_init` (`St02_glow_entries[offset]` vs `D_8010A644..64`), `St06_cue_spawn_and_set_entries_1_to_4` (`D_800BBAB0+idx` vs `D_800BBAB2+idx`).
    - **R2-call-call (10 pairs — non-`const` call arg + overlapping load/call through another name):** e.g. `Game_spawn_state`, `Debug_menu_step`, `St05_step_paprika_camera_hold`.
  - **Pass 3b — unbounded dynamic-index proximity (`R3-unbounded`):** **316 pairs** (256 MATCHING, 43 FUNCTIONAL, 17 FAKEMATCH, 0 PC) where a dynamically indexed incomplete `extern T G[]` lies within `+0x1000` B below another extern in the same function (mostly unrelated adjacent globals such as double-buffered `DR_MODE D_80098A10[buf]` near `D_80098A70`, statically unbounded because `[]` has no declared upper bound).

### `gcc-12` / `gcc-13` sample and farm coverage
Exact compile commands, per-function `objdump -dr` diffs, `Camera_scene_reset` full disassemblies, and the standalone decl-vs-decl probe are saved in `.team/m7-pcbounds1fix-r1-objdump.txt`.
- **Objdump diff at PC game flags (`gcc-12` 12.5.0 vs `gcc-13` 13.4.0):**
  - `Camera_scene_step`, `Card_screen_step`, `St09_update_pacing_object`, `St0a_setup_area_locks` (Pass 1 / Pass 3 `R1-exact-call`) and `Moji_cmd_BD_apply_shop_price`, `Game_restore_saved_work` (Pass 3 `R1-exact-rw`): **no reordering** between `gcc-12` and `gcc-13` (`Card_screen_step`, `St09_update_pacing_object`, `St0a_setup_area_locks`, `Moji_cmd_BD_apply_shop_price`, and `Game_restore_saved_work` are instruction-for-instruction identical).
  - `Camera_scene_reset` (`D_8009A598 - 15`, Pass 2): **reordered** between `gcc-12` and `gcc-13` (`gcc-13` hoists `movl $0, Camera_player_speed` before the four `movups %xmm0, D_8009A598 - 0x40..-0x10` stores; benign here because `0x80098694` does not overlap `0x8009A55C..0x8009A59B`). This reordering is **decl-vs-decl disambiguation** (two distinct extern symbols `Camera_player_speed` vs `D_8009A598`), not specific to negative offsets.
- **Functests on `gcc-12` and `gcc-13`:** all three sites with functests (`Camera_scene_step` 380,135 checks, `Camera_scene_reset` 15 checks, `Backdrop_draw_layers` 2,416 checks) **PASS** on both `gcc-12` and `gcc-13`.
- **Farm compiler coverage:** `make pc-test-farm` builds locally with host `gcc` (15.2.0) and only farms out test execution; lane-tip farmtests (`tools/pc/pc_farm_build.py --where any`) build once on whichever single farm node picks up the job (logging `gcc farm X.Y (NODE), here A.B`), so neither covers both `gcc-12` and `gcc-13` on every run.

### Lint rule (`extern-bounds`, applied in `m7-pcbounds2 r1`)
The AST rule `extern-bounds` is active in `tools/pc/pc_check.py` (`make pc-check`), reusing each unit's `m2c_pycparser` AST and `UnitTypes` and acknowledged in `config/pc_lint_acknowledged.yaml` (key `G` for Pass 1/2, `G1+G2` for Pass 3a, with risk class `R1`/`R2`/`R3`/`P2` in the note). It flags, in `src/main` and `src/ovl` (excluding `PS1_A`/`ps1_from_host`/`ps1_to_host` while no LTO, `PS1_SET_BYTE_PAIR` 0-offset byte stores on PC, and 1-byte `CdControl*`/`Cd_control_b_retry` mode args):
1. **Complete-type `extern` OOB (Pass 1):** any expression deriving a pointer from complete-type `extern` `G` (declared size `S`) that casts `(T *)&G` / `(T *)G` with `sizeof(T) > S`, forms an offset `< 0` or `> S` (or dereferences at `>= S`), indexes/steps a scalar `extern` dynamically, or passes `&G` (scalar) to a callee whose parameter pointee is larger than `S`, untyped `u8 *`/`void *`, or an indirect function-pointer call (`PS1_FN`, where the callee body is unknown). Baseline: **47 sites** (45 from `m7-pcbounds1fix` + 2 `R3-low` indirect calls in `src/ovl/st0f/area_spawns_and_near_actors.c:114, 117` passing `&D_800989F8` to `StgArgFnR`/`StgArgFn`, whose handler `St0f_spawn_list_early_set_FF_4D24_0` casts `s32 *` to `StgRec *` and reads `rec->f04`).
2. **Incomplete-array negative offset (Pass 2):** any negative constant offset (`< 0`) or decrement-from-0 (`--`/`-=`) on an incomplete-array `extern T G[]`. Baseline: **11 sites**.
3. **Decl-vs-decl overlapping ranges (Pass 3a):** any pair of distinct `extern` names (`G1 != G2`) accessed in the same function whose resolved PS1-address byte ranges (constant offset + access width, bounded fixed-array range, or call-arg reach) intersect and where at least one access is a store or non-`const` call argument. Baseline: **129 pairs** (Pass 3b `R3-unbounded` dynamic-index proximity pairs stay census-only to avoid noise from unrelated adjacent globals).
- **Total acknowledged baseline:** **187 sites/pairs** (47 + 11 + 129, across 60 files; 0 new sites allowed without acknowledgement; runtime caller-pointer overlaps such as `func_8002C8CC` remain outside static detection and rely on the unsized `[]` view or `PS1_P` pattern and `gcc-12`/`gcc-13` testing).
- **Fix candidates for a later task (not fixed here):** the **R1** and **R2** sites in `config/pc_lint_acknowledged.yaml` — Pass 1 R1-high (3: `Camera_scene_step`, `Card_screen_step`, `St09_update_pacing_object`) and R2-medium (1: `St0a_setup_area_locks`), Pass 2 P2/R2-neg (11 across 8 `src/main` functions), and Pass 3a R1-exact-rw (84), R1-exact-call (16), R2-dyn-rw (19), R2-call-call (10).

### Drops last longer

The option `game.long_drops` (Game page, "Drops last longer"; `src/pc/features/long_drops.c`; the user, 2026-12-24). On for a player
who has not chosen (`--play`, the launcher, no arguments), off in a developer run, which stays the unchanged game.

**What a drop is.** A refractor shard or a life cube is a kind 0x87 record of the 64-record effect pool (`Pool_class80_records`, 0x48
bytes each), made only by `Stage_pickup_spray` (`src/main/stage_fx.c`; its callers `Stage_pickup_drop_first` and `_row` are called from
104 places in 49 files: main, 14 overlays and the PC runtime). Its states are the eight handlers of `Stage_pickup_handlers`: start, move
(fall and bounce), wait (lying), blink, free, and three for being taken by the player. A drop that has come to rest waits 0x96 = 150
passes, blinks 0x1E + (rand() & 7) = 30 to 37 passes, one flip a pass, and is freed: 5.0 s and 1.0 to 1.2 s at 30 passes a second.

**What makes a drop vanish**, and what the option does there:

| Place | What it does | With the option on |
|---|---|---|
| `Stage_pickup_free` (state 4), after the wait and the blink | frees the record | the wait runs twice (300 passes) and the blink starts at twice its number (60 to 74) |
| `Stage_pickup_take_end` (state 7) | the player took it | unchanged |
| `Stage_pickup_spray`, a type roll of 5 or more | the piece is never made | unchanged |
| `Pool_reset_actor_pools` (`actor_math.c`; an area change, a new game, game over), st07's attract demo and st05's intro | empty the whole pool | unchanged |
| `Pool_take_small_effect` with all 64 records in use | the new piece is left out | a drop past its original time gives way (below) |

The vacuum arm (`shl_07/attract_effect.c`) pulls drops in but ends none. Not drops, and unchanged: the life stations
(`Player_change_life`), shop and quest awards (`Game_zenny_add`), chests, holes and quest items, which are actors of other pools.

**How.** The countdown is one byte (the record's +0xB), so 300 does not fit. Four `PC_HOOK()` lines in `stage_fx.c` (the PS1 build
drops them):
- `drop_rest`, where `Stage_pickup_move` sets the countdown to 0x96: the slot's phase is set back to "first wait";
- `drop_drawn`, in `Stage_pickup_wait` right after the game has ended the wait and drawn the blink's number N with its one rand(), in
  the pass it always did: N is kept in the slot's side table and the drop is put back into its wait with 0x96 passes to go (150 + 150);
- `drop_wait`, at the entry of `Stage_pickup_wait`: in the last pass of the added wait (the byte is 1) the drop is made a blinking
  one with N again, before the game's step, which then finds nothing to end: no second rand(). This holds whatever the option says
  by then: the added wait ends as it began;
- `drop_blink`, at the entry of `Stage_pickup_blink`: the first time after an added wait, N (30 to 37) is doubled.

The phase and N are one byte each per pool slot, kept outside game memory. The fall, bounce, spin, blink rhythm, pick-up reach, amounts,
sounds and the number of drops are the game's. rand() is called once per drop, in the same pass and at the same place in the row of
random numbers as with the option off, so every later random number of the game (another spray's angle, pieces and speeds, an enemy's
choice) is the one it would be without the option. (Until m7-longdrops20afix1 the draw came 150 passes late and every later random
number moved.)

**The twin rule.** With the same input, the state lines (place, life, mode, windows, the rand() count) are the same with the option on
as with it off on every pass until the player picks up a drop that the original had lost, or a drop gives way (a full pool, below):
from there the player has gained something and the runs part. Game memory is the same before the first pass that ends a drop's
original wait of 150; from that pass it differs in the records of the drops that lie on, and in nothing else until the rule ends. One
thing follows from the records and is named here: when two drops end their original wait in the same pass, which of them gets which of
the two numbers goes by their slots, and a new drop's slot can differ once a drop the original had lost still holds one; the count and
the place in the row do not change. The option switched while a drop lies counts for each step the drop has not yet reached: switched
on during the first wait, the drop gets the long time; switched off during the added wait, that wait ends as begun and the blink is
the original's (switched on again before its end, the long one); switched on after the original wait's end, nothing more happens to
that drop.

**A full pool.** The pool is shared with shot effects, sparks and explosions. `Pool_take_small_effect` returns 0 when all 64 records
are in use and the caller leaves its piece out: nothing is replaced. The original fills the pool by itself (the recorded attack route,
option off: 135 takes got nothing). So that nothing new goes missing because old drops lie longer, a fourth hook `drop_give_way` sits
where the take would return 0: the drop whose original time is over and who has the least time left (a blinking one before a lying one,
the longest lying first) is freed on the spot and its slot handed out, its head set as a take sets it. The original time counts as
over 150 + 30 passes after the drop came to rest, the shortest blink there is: with a longer one a slot the original had free again
would be kept. So a slot is in use with the option on only if it is in use, or could be for up to 7 passes more, without it; a drop
younger than that stays, as it would without the option. A drop in its added time gives way whatever the option says at that moment:
switching the option off while drops lie does not shorten the time they have left, so they must not keep a slot from anything either.

**Time standing still.** START open and the save screen do not run the drop handlers: a drop's countdown stands, with the option on
as with it off, and goes on where it was when the menu closes. A text that stops play holds the drops in the same way, a choice (Yes /
No) and a text over a list held open included; a caption shown while play goes on leaves them counting. An area change empties the pool: no drop of the old area is there afterwards, and the drops of
the new area get the full time. A scripted scene decides for itself, as in the original: in the recorded routes the drops lying
when a scene begins count on through some scenes (at most 80 passes there) and stand through others (90 passes at the main gate), and
every such scene ends with the pool emptied; with the option switched on at the scene's first pass their second wait begins inside the
scene and counts one pass at a time (`long_drops_game.py survey DIR scene`).

**Measured** (the release check's 373 recorded routes with a trace each, revision d97a968b9b). Option off: 5099 drops in 141 routes,
4639 of them ran out their time, each after 150 passes and its own 30 to 37; at most 27 drops lay at once (the Clozer boss); the pool
was full at some pass in 46 routes (8121 takes got nothing): the original runs out of records by itself, mostly without any drop
lying. Option on from the start, at that revision (the draw still came 150 passes late there): the routes left their recorded path at
the first drop, 133 of 373 milestones were still reached; 717 drops ran out their time, each after 300 passes and twice its countdown;
no drop had to give way. Since m7-longdrops20afix1 a route with the option on leaves its path only where the recording picks up, or
walks through, a drop the original had lost. The test that
fills the pool on purpose (a spray every 16 passes beside the standing player while the route's own effects go on): with the option
off 788 takes got nothing, with it on 781, 111 drops gave way after 183 passes or more, and in no pass did a take get nothing while a
drop past its original time was kept.

**Kinds and sizes.** The spray's type table (`Stage_pickup_spray_type_rows`) holds two kinds (refractor shard, life cube) in the sizes
0 to 3 in its rows 0 to 15 and also size 4 in rows 16 to 31. The hooks read neither: every kind and size gets the same passes.

**Why drops seemed quicker (measured, nothing changed for it).** The guess was that the console spent 3 or more vblanks on a pass in
busy fights, so that 150 passes lasted longer there. `tools/pc/pass_rate.py` on the three PCSX-Redux probe logs we have (the routes
"door", "gauge" and "won"; passes against the emulator's vblank count, in windows of 180 passes, a drop's whole life) gives a median of
2.000 vblanks a pass in all three; of 339 timed windows one is above 2.25: 2.778 in the boss arena of stage 26 (a drop's 180 passes
take 8.3 s there, not 6.0), the next 2.111. PCSX-Redux is an emulator, not the console: it does not model how long the CPU and GPU
really took, so these logs can show only the slowdown the game's own frame limiter decides, and they do not confirm the guess for
ordinary fights. The PC build holds 2 vblanks a pass everywhere (`--drop-trace` lines carry the vblank count; `drop_trace.py` prints
vblanks a pass for each drop that ran out its time).

**Developer tools.** `pc_game --drop-trace FILE` and `tools/pc/drop_trace.py` (each drop's passes lying, blinking and standing still,
and how it ended: timeout, taken, gave, cut, open; the pool's highest use; how often it was full and a drop gave way);
`PC_DROP_TRACE_DIR` (a trace per run, for a survey of every recorded route); `pc_game --drop-spray PASS:SPEC[:DX]` (the game's own
spray at a pass, for tests); `pc_game --drop-switch PASS:on|off` (the option changed at a pass, as a player changes it while playing:
a recorded route runs as recorded up to that pass) and `PC_DROP_SWITCH_SCENE=1` (switched on at the first pass in which a scene runs
while a drop lies). Tests: `tests/test_long_drops.py` (the game's handlers with the option off and on, planted faults),
`tests/long_drops_game.py` (the real game: every kind and size, off = the unchanged program, twin runs with random input, a full pool,
START, the save screen, an area change, a text box, a choice and a text over a list held open, the option switched while drops lie and
switched off before a full pool, a slot used again, a player's start, each with planted faults; `survey` over the traces of a release
check; `windows` lists where a route shows a question or two windows, `cases NAME...` runs named cases only).

### Fast loading

`pc_game --fast-loading` is shorthand for `--option game.fast_loading=on` (on by default for a player, off in a developer run).
**Fast loading** — Spend less time waiting for areas to load.

The game thread samples the setting when it first sees stage entry or area
spawn (states 1 and 2). A change through the option table takes effect
on the next transition. The title stage keeps its normal timing. During a
load the CPU and seek switches use the `--cd-timing off` settings. The next
state restores the previous switches. This preserves the separate developer
switch for comparisons.

The drive still delivers every sector. The window pumps events but skips
conversion, presentation and pacing during queued reads with no picture
fade, mixer fade, playing area sequence or observed XA stream in that load.
Frame dumps, WAV capture and the virtual clock continue. During an unpaced interval
the live output replaces only consumed frames, fading the old tail over 256 frames
and fading in the resumed audio without building up a queue. The speedup comes from avoiding
the real-time presentation wait, so headless pass counts alone cannot
measure it. Scripts keyed to absolute passes can move when CPU timing changes.
