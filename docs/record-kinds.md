# Per-kind record types (m7-rectype1, lane4, 2026-11-17; form 2 approved 2026-11-18)

The 2026-11-10 ruling left a group of FUNCTIONAL functions "until the post-1.0 per-kind record types": a record's bytes reached
through a type the generic record does not give them there (the whole `StgPos` copy to +0x364, word views, sub-record views).
This page records the design, the adopted layouts and the original census. The census tool is `tools/recviews.py`.

## Access ruling (user, 2026-11-18 19:45)

Form 2 is allowed in MATCHING C. A handler keeps the dispatcher's `StgRec *rec` signature and casts
at the kind-specific access, for example `((StgLeashRec *)rec)->home` or
`&((St14BossRec *)rec)->work`. The selected kind must have the declared layout and enough storage
for the fields used. The shared declarations and offset assertions document the layout.

The original proposal also measured a handler-wide cast into a local kind pointer (form 1).
The m7-rectype1fix reverts preceded the ruling. The review recorded this objection:

> At `src/ovl/st05/leashed_route_actors.c:1678` and `:1730`, the init and state handlers cast the incoming `StgRec *` to a distinct flat
> struct. The state handler uses both struct types on the same slot, and the dispatcher at `:1664` passes a `StgRec *`. The new
> declaration at `include/ovl/stgrec.h:617` introduces no owning object or union member. In the PC port the backing RAM is a declared
> byte array (`src/pc/runtime/ps1ram.c:14`). Sharing member declarations and asserting the size establish layout, while the kind
> byte establishes dispatch. None establishes a C object of the new type or a defined conversion from the generic view to that
> object.

## The design

- **A stage object's kind** is its byte `f02`: it indexes the overlay's handler table (`SCRATCHPAD(0x60)`, e.g. st05
  `text.c:3321`) and the per-kind table `D_80098844[f02]`. Each kind's handlers lay out the bytes after the head as they need.
- **`StgRec` is built from region macros** (`include/ovl/stgrec.h`): `STG_REC_HEAD` (0x000..0x34F), `STG_REC_350_GENERIC`,
  `STG_REC_354` (0x354..0x363), `STG_REC_364_GENERIC`, `STG_REC_36C` (0x36C..0x573). `StgRec` is the regions in order: the
  same flat fields, names and offsets as before (byte-identical; the lints read the same 232 fields, checked field by field).
- **A kind type** is the same flat record from the same regions, with the kind's own fields in place of a generic region:
  `StgLeashRec` = `STG_REC_HEAD`, `s32 home_dist` (0x350), `STG_REC_354`, `StgPos home` (0x364).
  `PS1_LAYOUT(StgLeashRec, 0x36C)` and `STG_OFF` assert the size and member offsets.
- **A handler keeps its table's `StgRec *`** (the call type; tablecheck stays clean) and uses the kind at the field access (form 2, approved). The trials compared two forms:
  - form 1, every access through the kind: `StgLeashRec *obj = (StgLeashRec *)rec;` (the spawn set-up, st10 `func_801085DC`);
  - form 2, the `StgRec *` still passed to calls: a cast per tail access, `((StgLeashRec *)r)->home`. Measured: a second pointer
    local takes its own saved register (st10 `func_80108734`: 15 lines, 236 B against 224 B); the per-access cast matches.
- **A new kind** splits a region where its layout starts to differ (a new `STG_REC_*` macro; `StgRec` stays the regions in
  order, `make check` proves it). Declare a shared kind next to `StgLeashRec` and an overlay-only kind in the overlay's unit,
  after the region macros are available. Name a kind for what its handlers do.
- **Tools:** `tools/fieldmacros.py` expands the field-list macros for the lints that read struct bodies with regexes
  (`extentlint`, `devicelint`); the compilers expand them themselves.

## The leash kind

A stage object of kind `f02 = 0x4E` (`recviews.py --kinds`: st03, st05, st06 and st08 resolve it through the callers of their state
tables) drifts near the ground (st10 `func_80108834`) and turns back towards the position it took at spawn when it strays
`f0D` units away. The `Actor_step_pool_20` dispatcher routes kind 0x4E through scratchpad +0x58 and uses 0x3C0-byte
`D_8009F108` slots. The 0x36C type ends at the saved home position and fits those slots. The state 0 initializer
`Stg_leash_obj_init` uses form 2 in all nine overlays (st03, st05, st06, st08, st0a, st0c, st10, st12, st1b).

| family | copies | bytes each | historical BASE form | measured with the proposal (m7-rectype1, reverted) |
|---|---:|---:|---|---|
| the spawn set-up (st10 `func_801085DC`, state 0) | 9 | 256 | FUNCTIONAL: 5 through `*(StgPos *)((u8 *)rec + 0x364) = rec->pos` (refused 11-10), 4 with field stores that miss; functests kept | byte-identical, `obj->home = obj->pos;` |
| the leash state handler (st10 `func_80108734`) | 9 | 224 | MATCHING through `PS1-layout` byte casts at 0x350 / 0x364 | byte-identical through `StgLeashRec` (36 byte-offset sites gone: 35 casts and st05's pair-macro store over f350/f352) |

## The shooter kind and the probe kinds (m7-matchsweep4, lane6)

`STG_REC_HEAD_TAIL` is split into `STG_REC_010`, `STG_REC_0C4_GENERIC`, `STG_REC_0CC`, `STG_REC_180_GENERIC` (f180..`pad1E0[0xE8]`,
the generic array whole), `STG_REC_2C8` and `STG_REC_308`, and `STG_REC_36C_PREFIX` into `STG_REC_36C_GENERIC` (0x36C..0x36F) and
`STG_REC_370`; the old names are their compositions (byte-identical).

- `StgProbeRec` (0x350): `SVECTOR probe` at +0xC4, the position the walking and shooting kinds of st0a/st0c/st10/st11 copy from
  `f180[0..2]` (one eight-byte SVECTOR copy). The reader of those positions is `Actor_probe_target_direction`: it subtracts the record's
  +0xC4/+0xC6/+0xC8 from the player's (`src/main/game_8002D004.c`, `Actor_probe_target_direction`); the walker (st0a `func_8010A6C0`) calls it right
  after the `f180[0]` copy. The probe `Actor_probe_player_direction` these kinds also call reads the positions at +0x14/+0x16/+0x18 instead, writes
  the turned offset through its fourth argument and returns the test bits; it neither reads nor writes +0xC4 (m7-matchsweep4fix2 r1).
- `StgShooterRec` (0x370): the probe plus `StgShooter308 shooter` at +0x308, the shooter's 0x308..0x36F as one region struct
  (the generic `STG_REC_308_HEAD` to 0x347; the kind's own `s32 prev_f80` at 0x348, `SVECTOR probe_shift` at 0x34C and
  `VECTOR probe_offset` at 0x354..0x363, `Actor_probe_player_direction`'s third and fourth arguments; then `364_GENERIC`, `cooldown` 0x36C,
  `burst` 0x36D, `countdown` 0x36E). Evidence for 0x348..0x363 (m7-matchsweep4fix r1; st0a state tables `D_801161BC` and
  `D_801161C8`): the init `func_8010AC9C` stores f80 at 0x348 (`sw`) and 2, 9, 4 at 0x34C/0x34E/0x350 (`sh`); `func_8010B548`
  compares f80 with the word at 0x348 and stores the current f80 back there before it returns (so it holds the previous update's
  f80); no handler of the kind reads 0x352..0x363. The generic `StgSub sub` / `f350` / `f354` views stay in
  `StgRec`; the kind type has only the vectors.
  The handlers keep the region's address in a register and reach the burst bytes from it: `StgShooter308 *sh =
  &((StgShooterRec *)r)->shooter;` (a real member's typed pointer, several fields). This is the countdown form the orchestrator asked
  for (2026-11-19: a typed region struct, named fields, generic arrays unchanged). It is a member of the kind type, not of `StgRec`:
  cc1 2.6..2.8 has no anonymous struct members, and a named member in `StgRec` would rename about 4,900 accesses to f308..f36F
  in 123 files.
- `St0dVertexRec` (st0d, in its unit; 0x350): `SVECTOR vtx[20]` over 0x180..0x21F (st0d `func_80102B14` sets slots 0..19) and
  `pad220[0xA8]`, opaque in this kind: no handler of the kind (`D_8010D5E0`: `func_80102B14`, `func_80102C00`, `St0d_step_boat_shop_actor_walk_cues`)
  reads 0x220..0x2C7 (m7-matchsweep4fix r1; was `vtx[41]`).

Moved by m7-matchsweep4: st0a `func_8010B0A8`, st0c `func_80108028`, st10 `func_80107D4C`, st11 `func_80106964` (716 B each) and
st0d `func_80102B14` (236 B) FUNCTIONAL -> MATCHING; the 12 MATCHING `+0xC4` probe copies of `func_8010A6C0` / `func_8010AF04` and
their copies typed. Not yet converted: the MATCHING `func_8010B374` family (st0a/st0c/st10/st11) still reaches the burst bytes through
`u8 *sub = (u8 *)r + 0x308` (`PS1-layout`), and st10 `walker_and_shots.c` `Stg_walker_check_player_behind` keeps one `+0xC4` copy.

## The st14 boss

`St14BossRec` shares the common prefix through +0x4DF and places `St14Area4E0 work` at +0x4E0.
`St14_boss_update_near_slots`, `func_8010F934` and `func_8010EA18` keep their `StgRec *` signatures and
take `&((St14BossRec *)rec)->work` at the access. `St14_boss_apply_hits` was measured in
[the typed record trials](hard/hard-m7-typefields2.md) and remains FUNCTIONAL in this pass.

The scratchpad +0x5C table `St14_pool_40_handler_rows[0x17]` selects the boss through `D_801144F0[0]` and `func_8010E9DC`.
The main dispatcher `Actor_step_pool_40` and the allocator `Pool_take_class40_actor` both use 0x5A4-byte `Pool_class40_records` slots.
The gate word at +0x574 fits within the boss type's 0x578-byte extent.

## st0b kind 0x1D

- `St0bOscillatingRec` ends at 0x10 and declares the +0x0F yaw step as signed. The initializer copies it
  into the state record, whose update applies it to yaw. `D_801190DC[0x1D]` reaches the initializer through
  `D_80119058[3]` and `func_8010ADC4`. The dispatcher selects the 0x3C0-byte pool through
  scratchpad +0x58.

## The census (BASE `e12468f99`, 526 FUNCTIONAL functions)

`tools/recviews.py` finds 245 FUNCTIONAL bodies with a view or byte-offset site; 240 (144,420 B) on a record base (`StgRec` 221,
`PL_WORK` 6, `ObjHdr` 4, others 1-4). `tools/functriage.py --measure` on them, with each row's newest hard-doc class:

| tier | rows | bytes |
|---|---:|---:|
| A: builds byte-identical, no device but D14/D16, no other refused form in its hard row | 28 | 17,180 |
| B: byte-identical, another device too (D7, D10, D5, D6, ...) | 46 | 24,400 |
| C: not byte-identical, hard row class word-over-halfwords | 25 | 18,432 |
| D: the site is not the blocker (codegen, frame, carry, ... first) | 141 | 84,408 |

StgRec offsets by overlay (tiers A-C, the census output) cluster in three bands: the head pairs read or written as one word
(0x0A/0x0C, 0x44, 0x48, 0x64, 0x90..0x97), 0x15C, and the tail 0x308..0x570 (0x308, 0x328, 0x348..0x37A, 0x384..0x388,
0x4E0..0x4F4, 0x500). 60 more FUNCTIONAL rows of class word-over-halfwords hold no site the lexical census sees (pair macros,
cast pointer locals, the 4 field-store copies of the leash init).

### Per kind (`recviews.py --kinds`, BASE form of the FUNCTIONAL bodies)

The figures below were measured after the prototype reverts at the census BASE.
One line per base, unit and selected kind `f02=K`, with its offsets, functions, bytes and how each site's kind was found: `store`
/ `guard` (`VAR->f02 = K` / `== K` in the body), `caller` (the function sits in, or is called only from, kind K's dispatch-table
entries: `SCRATCHPAD(0x58)`/`(0x60)` in the unit ELF, `jal`s and table addresses the code forms), `arg` (a C caller passes a
variable it selects), `fixture`, `hard`; `f02=?` is unresolved. StgRec: 221 functions (128,168 B), 117 with at least one resolved
site, 104 (62,740 B) unresolved; 3 mixed-kind functions (2,284 B) are listed under each of their kinds and counted once in the
base total. Site sources: caller 525, store 67, hard 5, guard 3, arg 1, unresolved 421. The review's st06 example resolves:

    st06   f02=0x20         1 fn    276 B  offs 328      by store=1   fns Stg_linked_slot_create  mixed Stg_linked_slot_create
    st06   f02=0x20|0x23    1 fn    276 B  offs 328      by arg=1     fns Stg_linked_slot_create  mixed Stg_linked_slot_create
    st06   f02=0x23         1 fn   1232 B  offs 328,364  by caller=5  fns Stg_path_mover_step

(the new slot's +0x328 is kind 0x20 from its own `slot->f02 = 0x20`; the owner's is the slot `Stg_step_city_hall_linked_slots` passes, which that body
both tests against 0x23 and, elsewhere, stores 0x20 into: the lexical resolver keeps both). The resolver is lexical and one-way
(no data flow): read a line's functions before acting on it.

## Reach

A kind type fixes a site where one kind lays out bytes otherwise than `StgRec`. It does not fix a word access over two head
fields that the same kind also reads as halves (the pair macros, or a read twin of them, are that lever), `PL_WORK` (not a
kind), `MATRIX` padding (refused), or one function that uses both widths at one offset (the +0x15C word then halfword).

Rechecked in m7-rectype1fix (review P2-3) against each row's BASE body as well as its hard class: +0x15C..+0x15F is the head's
f15C/f15E pair (not a kind field), a byte-offset access through a `u8 *` that is not the record (the scene record's +9 / +0x10 in
st17 and st19) is another record's layout, and a body comment naming another refused form (st06 `Stg_linked_slot_create`: the
narrow copies of its word parameters across `func_80031418`, refused 11-04) is another blocker.

| rows (tiers A-C, 99 rows, 60,012 B) | rows | bytes |
|---|---:|---:|
| every blocking site a kind field, no other blocker (A) | 5 | 1,380 |
| kind fields plus head pairs (A) | 3 | 932 |
| kind fields plus another record's bytes (the scene record), with or without head pairs (A) | 5 | 5,776 |
| kind fields, other devices too (A with a refused form in its body, B, C) | 5 | 2,420 |
| kind fields plus head pairs, other devices too (B, C) | 13 | 5,252 |
| no kind site (head pairs, `PL_WORK`, `MATRIX`, other records) | 64 | 43,216 |
| no blocking site the census sees (a form it misses, e.g. st00 `func_8010648C`'s one-field word at +0x384) | 4 | 1,036 |

The census estimated the design would reach **5 rows (1,380 B) outright**: 4 leash spawn set-ups (st03, st05, st06, st08; the
other 5 copies sit in other rows through stale classes or the field-store form, and all 9 were measured byte-identical) and st09
`func_80105870` (+0x35C words, the +0x36C sub-record pass). **8 rows (2,312 B)** with a head-pair read macro beside it, **13 (8,088 B)**
with the scene record typed as well, and at most **31 rows (15,760 B)** once the other devices of A*, B and C are lifted. Moved out
of the kind-only bucket by the recheck: st06 `Stg_linked_slot_create` (276 B, narrow copies), st17 `func_80106B70` (scene record),
`func_80108668`, `func_80109A58` (+0x15C as a word, scene record), st19 `func_801141F4`, `func_801158C4` (scene record). A kind type
is only honest when every handler of that kind uses the bytes that way: read the kind's handlers (`recviews.py --kinds`) first.

## st1a kind 0x11 and the st17 cursor effect group (m7-matchsweep5, lane6)

- `St1aActorRec` (st1a, `src/ovl/st1a/actor_chaser.c`; lane1's m7-foundwork1 trial, ported): the generic head through
  `STG_REC_36C_PREFIX`, then `Stg1aActorTail work` at 0x4E0 (`ground_flags` at +0x14). Entry `D_8012D7C0[0x11]` selects
  `D_8012D5FC[0]`, the dispatcher `func_80116744`, which reaches the ground-contact step `func_80116C10` through `func_80116874`;
  scratchpad +0x5C selects the pool with 0x5A4-byte slots, which covers the 0x51C-byte layout. `func_80116C10` is FAKEMATCH(D7):
  the tail address is held across two calls.
- `St17CursorRec` (st17, `src/ovl/st17/orbit_actor.c`): `StgPos points[15]` at 0x180 (indices 0..14 from `D_8011BCC8` and
  `D_8011BD50`; the generic layout's `SVECTOR f180[11]` stops at 0x1D8), opaque 0x1F8..0x2C7, the generic 0x2C8..0x4DF, and
  `StgCursorFx cursor` at 0x4E0 (the four effect-record words at 0x504..0x513, which the original itself stores, so the slot holds
  at least 0x514 bytes). `func_8010B7A4` (MATCHING) uses form 2 at each kind access; `func_8010B68C` (FUNCTIONAL) keeps its
  `StgEffectPoints` view. The pick table `D_8011BCC8` is `St17PointPick[4]` (`point`, `drop`); splat's `D_8011BCC9` is `.drop` of
  entry 0.

## st0e kinds 0 and 7: the turning gate and the child link (m7-castread1, lane6)

- `StgChildLinkRec` (0x4C, shared: st0e, st13, st14): kind 7 of st0e `D_80110604` (update `func_8010B810`, states `D_8011068C`; st13
  `D_801177A8`, st14 `St14_switch_gate_states`). State 0 `Stg_obj_init_child` stores the new child's address at 0x48 as one word; state 1
  (`func_8010B9D0` and copies, FAKEMATCH(D7)) reads `child` and sets the child's f08.
- `StgTurnGateRec` (0x38, shared: st0e, st13, st14): kind 0 of st0e `D_80110604` (`func_80109DB0` runs `D_80110624[f08]`; state 1
  `func_8010A228` runs `D_80110630[f09]`), an actor of the 0x50-byte `Pool_classE0_records` pool. `StgTurnGate2C gate` at 0x2C: `u32 ground_y`,
  then `SVECTOR rot` at 0x30 (state 0 `Stg_init_entry_object` stores 0 / the heading / 0 and hands it to `RotMatrixYXZ`); `func_8010A2A4`
  and copies (FAKEMATCH(D7)) read `gate.rot.vy`. `Stg_init_entry_object` itself stays FUNCTIONAL (a narrow copy).
- Both are built on swfix's region macros (`STG_REC_010_B`, `STG_REC_02C_GENERIC`, `STG_REC_038`, `STG_REC_048_GENERIC`), taken verbatim
  so the branches merge cleanly.

## st14 title-controller region (m7-swpromo3fix r1)

`StgTitleRec` in `src/ovl/st14/boss_and_lake_group.c` composes the shared region macros, replacing
0x180..0x2C7 with 24 `SVECTOR` entries and opaque remainder, and 0x500 with `StgTabRec script`.
The init writes entries 0..23 and sets entry 21's brightness bit; offset assertions cover the last
brightness halfword (0x23E) and script (0x500), with total extent 0x514. The st14 scratchpad +0x5C
table `St14_pool_40_handler_rows[5]` selects the row at 0x801144CC; subkind 6 selects `Stg_title_controller_run`,
whose state 0 selects `Stg_title_controller_init`. `Actor_step_pool_40` supplies 0x5A4-byte slots.
The accesses use form 2. The init is FAKEMATCH(D7): its script address survives two calls for one
use; forming it at its use gives 16 differing lines / 236 B against 252 B. The registered
assembly-derived fixture remains.

## st1d gunner initializer regions (m7-swpromo3fix r1)

The local `StgGunnerRec` owns `StgTmr timer` at 0x1D8 and `StgGunner348 gunner` at
0x348. The shared head/region macros preserve the remaining generic declarations.
The gunner region has named 0x350/0x354 words, a 16-byte chase record (Chase_init
writes offsets 6, 7 and 15), ground word at 0x3A8 and heading/countdown halfwords
at 0x3AC/0x3AE; the record extent 0x3B8 also includes the byte written at 0x3B4.
The class-0x20 dispatch selects `Stg_gunner_run` at kind 0x57 and then initializer
slot 0 of `St1d_gunner_handlers`. Its 0x3C0-byte pool slot covers the declared record.
The init uses form 2 and is FAKEMATCH(D7), retaining its registered fixture: moving
the timer assignment to its declaration misses 7 lines; eliminating the pointer
misses 21 (344 vs 356 B). The st1a copy now uses the same owning layout and
FAKEMATCH(D7) form (m7-swpromo5 r1); its linked comparison is MATCH and the
section-level branch clash check replaces the former file-level exclusion.
For both initializers the class-0x20 kind is 0x57, below the 104 entries in
either kind table selected by `Stage_select_kind_tables` (`Stage_class_20_kinds_normal` to
`Stage_class_40_kinds_normal`, or `Stage_class_20_kinds_mode2` to `Stage_class_40_kinds_mode2`). `Table_lookup_entry`, called by
`func_8002F9C4`, leaves the kind byte unchanged; `Chase_init` only writes its
16-byte chase record. Thus both descriptor reads retain the dispatched kind.
The fixture's extended synthetic kind table tests callback reloads separately
from that production dispatch-bound argument, and asserts exact RAM and hook
restoration.

The st1d actor-with-children initializer uses `StgChildrenRec` (0x388): the
region at +0x328 owns five contiguous address words starting at +0x374. Slot 0
is the linked class-0x20 actor; slots 1..4 are the four effect records. The
allocation-failure path decrements i=0 to -1 and reads slot i+1=0, within that
same declared array. `*(slots + i + 1)` matches; indexing `slots[i+1]` misses
three linked operand-order lines. Kind 0x0E dispatches through
`Stg_actor_with_children_frame` and `St1d_actor_with_children_handlers[0]` to this initializer;
`Actor_step_pool_20` supplies 0x3C0-byte slots. Its `St1dChildSpawnRow` is the
20-byte descriptor shape (D_80113FC0 through D_80113FFC: three stored rows);
position and fixed-position copies use the existing `StgMove` view. The
initializer is FAKEMATCH(ps1-split): the descriptor header word uses
`PS1_SET_BYTE_QUAD_WORD`, and the original equivalence fixture stays registered.

## st19 part initializer region (m7-swpromo3fix r1)

`St19PartRec` composes the shared region macros through +0x2C8, then owns
`St19PartWork`: three `StgEnt8` entries at +0x2E8, chase bytes at +0x300,
and the separately addressed bytes +0x349..+0x34D. Assertions cover the
entries, byte +0x34C and total extent 0x350. Class-0x20 kind 0x40 selects
`St19_step_actor_with_attachment_flash`, whose `D_801179D8[0]` selects
`St19_init_part_record`; the 0x3C0-byte pool slot covers its extent. The
initializer uses form 2, with several member uses across the animation
call. This removes its raw-region D7 form and the narrow cast at +0x34C.
The unsigned-byte counter preserves observed narrowing (s32 misses 24
lines / 352 B against 388 B). Plain linked C matches; its FUNCTIONAL
fixture and registry entries are removed. No configure_pc entry names it.

## st19 eight-point initializer (m7-swpromo3fix r1)

The initializer now shares the existing `St19MuzzleRec` and `St19MuzzleWork`
with its update. Class-0x20 kind 0x41 uses the 0x3C0-byte pool; the declared
0x36C record owns the +0x2E8 work region and +0x334 chase bytes. The existing
layout assertions cover the angles, counts and dispatch state. This uses form 2.
Two initial halfword zero writes are explicitly volatile before their later
0xF0/0x68 overwrites: removing either misses two/one linked lines respectively.
The allowed volatile class makes this FAKEMATCH, with its existing registered
assembly-derived fixture retained, including NULL-child low-RAM behavior.
