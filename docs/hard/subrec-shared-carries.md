# Sub-record carries that need a shared-header member (m7-subrechdr1, lane3, r1, 2026-12-08)

The subrec family (m7-subrec1..52) typed the `/* PS1-layout */` sub-record sites of the overlay files one file at a time, and no
brief let a task edit a shared header (`include/ovl/stgrec.h`, the `include/ovl/*_decls.h` / `*_route.h` headers,
`include/playerpos.h`). This is the list of the sites those reports carried because only a new member of a shared type could type
them, checked at BASE `8bd14c177f` (mml1-1.0 `e9c652d754` merged into lane3). No asm and no game bytes: offsets, widths, opcodes and
function names only.

## Method (the one the next shared-header passes copy)

1. **Collect.** The Carried / kept / NEEDED sections of the `m7-subrec*-r1` reports (30 reports match
   `shared header|_decls.h|stgrec.h|shared member|_route.h|playerpos.h`) and `docs/hard/hard-m7-subrec2.md`.
2. **Census across the tree** (MJS job `261208-102200-d7ff2c`, portable, a text-only script over `src/` and `include/` at BASE): every
   raw `*(T *)((u8 *)v + OFF) /* PS1-layout */` access whose `v` is a local declared as a pointer to a type defined in one of the shared
   headers, grouped by (type, offset, access type), with the functions that read or write it. A single-file pass could not see
   that, e.g., the `StgTail348` word at +0x14 is read by 18 functions in 11 files. The census misses accesses through a `u8 *` base
   (e.g. `u8 *group = (u8 *)r + 0x328`) and through the record itself (`(u8 *)r + 0x35C`): those rows come from the reports.
3. **Classify** each group against the type's members at BASE: an offset inside an existing member of another width or signedness is
   `NO PAIR` (overlap; unions are out of scope) or `WORD VIEW` (a word over two declared halfwords); an offset past the type's end
   (its `PS1_LAYOUT` / `STATIC_ASSERT` size must hold) is `NO PAIR`; fewer than two reader functions with the same offset, width and
   signedness ([M33]: a write, a callee argument or more reads in the same function do not add a reader) is `NO PAIR`; a reader in a
   file a running task holds is `HELD: <task>`; else `CANDIDATE`.
4. **Opcodes** of every reader of a CANDIDATE from the built objects at BASE (MJS jobs `261208-102559-932319` and `261208-104037-a78a83`: `make`, then
   `objdump --disassemble=FUNC` of each reader's object, the loads/stores at the offset). The new member takes the signedness of the
   load (`lh`/`lb` signed, `lhu`/`lbu` unsigned); a reader whose load differs stays raw.
5. **Land** the CANDIDATE groups with the most readers first: member over the padding (type size kept), then the sites in MATCHING
   bodies, one commit per member and its sites, `make check` in MJS at each commit.

## Worklist

Status counts and the landed groups are in the m7-subrechdr1 section of `docs/hard/hard-m7-subrec2.md`. Columns: the report and line
that carried the group; the shared type and offset (record offset in brackets); width and opcode at BASE; the reader functions; status.

| # | Carried by | Type +offset | Width, opcode at BASE | Readers (function, file) | Status |
|---|---|---|---|---|---|
| 1 | subrec1 L240, subrec4 L72, subrec14 L89 (the +0x14 word "in StgTail348 padding"); census | `StgTail348` +0x14 (0x35C) | u32: `lw` at +0x14 of the tail pointer in all 18 readers; `sw zero` in `Stg_roamer_frame` | `Stg_hopper_wait_hit` (st06 `text_80107B94.c`, st0a `text.c`, st05 `text_801060D4.c`, st0c `text.c`, st10 `text.c`, st11 `text.c`), `Stg_hopper_bounce_drop` (st06 `text_80107B94.c`, st0a `text.c`, st05 `text_8010AECC.c`), `Stg_actor_shadow_take_hit` (st06, st0a, st05 `text_8010AECC.c`), `Stg_actor_shadow_take_hit_b` (st05 `text_8010C8A0.c`), `Stg_hopper_wait_hit_b` (st05 `text_8010AECC.c`), `St05_step_two_bounce_leap` (st05 `text_8010C8A0.c`), `Stg_roamer_leap_attack` (st03 `text_801048E0.c`, st05 `text_801060D4.c`), `Stg_kind_actor_leap` (st00 `text_801053B8.c`); writer `Stg_roamer_frame` (st03) | CANDIDATE, landed: `StgTail348.hit_flags` (`5b1a30efe3`), 13 sites; the 5 `Stg_hopper_wait_hit` copies (formlint baseline) and the `Stg_roamer_frame` store (extentlint baseline) kept raw: editing a baselined body re-activates its finding |
| 2 | census (subrec carries "halfword at 0x358" in every `Stg_wander_walk`) | `StgSubTail` +0x10 (0x358) | s16: `lh` at +0x10 of the tail pointer in all 18 | `Stg_wander_walk` in 18 overlays: st03 `text_801048E0.c`, st04 `text.c`, st05 `text_8010C8A0.c`, st06 `text_80107B94.c`, st08 `text_80102498.c`, st0a `text_80103168.c`, st0b `text_80101270.c`, st0c `text.c`, st0d `text_80104C9C.c`, st0f `text.c`, st10 `text.c`, st11 `text.c`, st12 `text_801018E8.c`, st13 `text_80104F90.c`, st19 `text.c`, st1a `text_80107D68.c`, st1b `text_801022D4.c`, st1c `text.c` | CANDIDATE, landed: `StgSubTail.centre_z` (`189f1a0598`), all 18 sites |
| 3 | subrec1 L240 (grp +0x58, "a padding area in StgGrp328") | `StgGrp328` +0x58 (0x380) | u32: `lw` at +0x58 of the group pointer in all 4 (the `sw` at record 0x380 is the record's own store) | `Stg_obj_links_charge_forward` (st09 `text.c`, st1d `text_801033E4.c`), `Stg_timed_turn_to_target` (st09 `text.c`; the st1d copy reads it through its file-local `Stg1dGrp328C.player` since subrec31) | CANDIDATE, landed: `StgGrp328.target` (`036eeceae9`), 3 sites |
| 4 | census (st02 / st12 scene handlers) | `StgHdlRec` +0x30 | u32: `lw` at +0x30 in all 6 | `Stg_scene_phase_step`, `St02_step_flight_effect_handoff`, `St02_step_flight_reset_and_effect_ramp`, `Stg_step_scene_paired_sweep`, `St02_flight_scene_12_place_actor_mode_5` (st02 `text.c`), `Stg_step_request_2_linked_group` (st12 `text.c`) | CANDIDATE, not landed: each st02 reader carries a comment that the raw word read keeps its load after the global stores (matching form; brief step 3), and two are in lint-baselined bodies (extentlint); only the st12 function is typeable |
| 5 | census | `StgHdlRec` +0x24 and +0x0C | u32 / s32: `lw` at +0x24 (3 functions); `sw`/`lw`/`sw` at +0x0C (3 functions) | +0x24: `Stg_step_scene_start_fx7`, `St02_flight_scene_7_place_actors` (st02 `text.c`), `St19_phase_00_cue_0E_set_saved_z_and_spawn_actor` (st19 `text_801106C4.c`); +0x0C: `Stg_scene_step_start` (st02), `Stg_stage_start_step` (st0b `text_80118D40.c`, st0c `text.c`) | CANDIDATE, not landed: +0x24 has two codegen-noted raw readers (one typeable site); +0x0C's st02 reader is in a function a live swarm claim row names (fableswarm2/opusswarm2 `Stg_scene_step_start`) and its decrement is a `u32` access |
| 6 | subrec1 L240, subrec14 L89 (grp +0x50/+0x54 "past its end") | `StgGrp328` +0x50, +0x54 (0x378, 0x37C) | u32 | `Stg_actor_with_children_defeat` (st09 `text_801059D4.c`; st1d `text_80105FB0.c`) | HELD: m7-de2swap1 (the st1d reader's file); one editable reader |
| 7 | subrec14 L92 (padding at +0x514/+0x518) | `StgRec` 0x514, 0x518 | u32: `lw` at 0x514 in both | `Stg_two_child_actor_release` (st00 `text_80106B10.c`; st09 `text_8010A13C.c`) | HELD: m7-de2swap1 (the st09 reader's file); 0x514 is also read as s16 by two st13 functions, so a u32 member would overlap that reader pair |
| 8 | census | `StgRec` 0x51A | `lhu` reads, `sh` writes at 0x51A | `Stg_actor_turn_until_anim_end` (st13 `text.c`, st1a `text_80113460.c`) | NO PAIR: the per-kind area 0x4E0..0x567 (StgRec `f4E0`, `pad502`) is read as a u32 at 0x518 by `Stg_two_child_actor_release` (row 7), which a u16 at 0x51A would overlap; one generic StgRec member cannot serve both kinds (unions: out of scope) |
| 9 | census | `StgRec` 0x520 | u32 | `St05_step_actor_response_transition`, `St05_step_kind9_animation` (st05 `text_8011A194.c`; `lw` at 0x520 in both) | CANDIDATE, not landed (time box): both readers in one file of one kind (a pool-slot address); a file-local per-kind view may fit better than a generic StgRec member |
| 10 | subrec1 L97, subrec4 L76 (+0x3E "past StgTail348") | `StgTail348` +0x3E (0x386) | s8 | `Stg_actor_update_fade` (st09, st0e, st1d) | NO PAIR: past the type's end (`PS1_LAYOUT(StgTail348, 0x3C)` must hold); `St1dTail348` (st1d_decls.h) already covers st1d |
| 11 | subrec1 L240 (+0x30 word), subrec14 L89 | `StgTail348` +0x30 (0x378) | u32 | `Stg_actor_dash_until_blocked` (st09 `text_8010A13C.c`, st0e `text_8010148C.c`) | HELD: m7-de2swap1 (both files) |
| 12 | subrec1 L240 (+0x22) | `StgTail348` +0x22 (0x36A) | u16 | `St09_damage_take_with_stun` (st09) | NO PAIR: one reader function |
| 13 | subrec1 L95, subrec4 L72, subrec14 L89 (s32 over f30C/f30E, the words at 0x350, 0x35C, 0x368, 0x378, 0x36C) | `StgRec` / `StgHalves308` | u32 over two halfwords | many | WORD VIEW: StgRec declares the halfwords; a word member would overlap them ([M34]) |
| 14 | subrec2 L107/L170 (StgEffect308 over 0x30C..0x317) | `StgEffect308` | u32 + position | `Stg_interactive_object_run` (st09, st0e) | HELD: m7-de2swap1 (st0e `text_8010148C.c`); the st09 copy alone is one reader |
| 15 | subrec15 L104 (the `s32 *` word views of the +0x18 matrix), brief (StgFx u16 at +0x1C..+0x24) | `StgFx` +0x18..+0x24 | u16 / s32 | st00 `text_80111718.c` handlers | NO PAIR: `StgFx` declares `s32 f18`, `s16 f1C/f1E/f20`, `u8 f22/f23`, `s16 f24` there; a `u16` member would overlap them at another signedness (union: out of scope) |
| 16 | subrec11 L160, subrec30 L95 (fx+0x30/+0x32/+0x34 halfword stores) | `StgFx` +0x30..+0x36 | u16 stores | census: 12 sites, 3 reader functions at +0x30 (u16) | NO PAIR: overlap with `u32 f30`, `u32 f34` |
| 17 | census | `StgFx` +0x2C/+0x2E/+0x2A, +0x38/+0x3C | u16 / s16 / s32 | 2..5 functions | NO PAIR: overlap with `u32 f2C`, `s32 f28`, `StgPos f38` / `u32 f40` |
| 18 | census | `StgSubTail` +0x1A | s16 | `Stg_near_mode2_walk` (16 overlays) | STILL OPEN, not a header carry: `StgSubTail.f1A` exists. 15 of the 16 readers carry a comment that the raw reload through the tail pointer is needed for codegen (brief step 3: kept); the st04 copy's comment still calls +0x1A padding, a site for a single-file pass. The st06 `Stg_npc_set_turn_rate` store is through another view (its comment: `pad1A`) |
| 19 | census | `StgSubTail` +0x0C as StgPos | 8-byte copy | `Stg_near_mode2_walk` (18 overlays) | NO PAIR: overlaps `u32 fC` |
| 20 | census | `StgTail348` +0x02 (u16), +0x34 (s16), +0x36 | halfword | 4 functions | NO PAIR: overlap with `u8 f2`/`cnt` and `u32 f34` |
| 21 | census | `StgDamageTail` +0x14 | u32 | `Stg_actor_shadow_take_hit` (st0c, st10, st11) | WORD VIEW: over the declared `s16 f14`/`f16` |
| 22 | census | `StgMove` +0x44 | s16 | `Stg_slot_emitter_spiral_step` (FAKEMATCH), `Stg_slot_emitter_single_step` (st0b `text_8010A110.c`) | NO PAIR: inside `StgPos32 ang`; one MATCHING reader |
| 23 | census | `StgSub` +0x02 | u16 | `Stg_watch_player_fidget` (st04, st10) | NO PAIR: overlaps `u8 f2`/`cnt` |
| 24 | subrec5 L101/L204 | `StgTail440` +0x0A, +0x18, +0x38 (st06_decls.h) | s16 / StgPos | `Stg_update_flyer` (st06 `text_80117290.c`) | NO PAIR: one reader function in the census (the +0x82 halfword likewise) |
| 25 | subrec8 L95 (0x158/0x15A scale halfwords) | `StgRec` 0x158 | u16 | st13 | NO PAIR: inside `u32 scale_xy` |
| 26 | subrec8 L95 (0x504 word) | `StgRec` 0x504 | u32 | census: 2 writers, no reader | NO PAIR: no reader |
| 27 | subrec14 L91 (+0x384 halfword) | `StgRec` 0x384 | s16 | st09/st0e | NO PAIR: overlaps `u8 f384`/`s8 f385` |
| 28 | subrec5 L100, subrec30 L93 (PL_WORK 0x3A8/0x507/0x508) | `PL_WORK` (`include/plwork.h`) | bytes / SVECTOR | st0a, st06, st11 | STILL OPEN: `plwork.h` is not one of this brief's headers |
| 29 | subrec7 L107-109 (StgFx byte puns, StgBlk52 + SVECTOR at +0x44, the floater StgSub at +0xBC) | `StgFx`, `StgRec` | bytes / SVECTOR | st05 `text_8011A194.c` | STILL OPEN: one file; not re-measured in this pass |
| 30 | subrec11 L161 | `St11SpriteRec` = `St05SpriteRec` | type unification | st11, st05 | STILL OPEN: a new shared type, not a member |
| 31 | subrec46 L127 | `St1bRoute` = `St12Route` | type unification | st1b, st12 | HELD: m7-subrec46 (`include/ovl/st1b_route.h`, `st12_route.h` in this brief's hold list) |
| 32 | subrec36 L105 (TitleCtl slot words) | `TitleCtl` (`include/ovl/titlectl.h`) | u32 array | one file | STILL OPEN: not one of this brief's headers |
| 33 | hard-m7-subrec2 m7-subrec18 (`StgSub308` +0x16/+0x18/+0x1A/+0x26 `lhu` against `s16`) | `StgSub308` (st0b, file-local) | u16 | st0b `text_8010A110.c` | NO PAIR: file-local type, and the field exists with the other signedness |
| 34 | subrec3 L81-83 | `St1dGrpC4`, `St1dTail348`, `St1dSnd64` | | st1d | GONE: in `include/ovl/st1d_decls.h` since subrec3 (`8b9e6e033d`, `f6a858a55f`, `7b0706f255`) |

## Note: the hex-literal cap

`include/ovl/stgrec.h` holds exactly 1024 hex literals at BASE, the cap of `tools/check_hygiene.py` (MAX_HEX_LITERALS, per C/H file).
A new member must add none on balance: m7-subrechdr1 wrote the split pads in decimal (`u8 padC[8]`) and named masks and record
offsets by field name in the comments. The next shared-header pass hits the same wall; raising the cap for headers (or a per-path
exception) is a tooling question for the orchestrator.

