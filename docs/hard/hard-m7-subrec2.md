# m7-subrec2 (lane 4, r1, 2026-12-05): PS1-layout sub-record sites whose typed form changes the bytes

Sites in MATCHING bodies of st0b `effects_and_shots.c`, `scene_and_near_actors.c` and st0e `text_8010148C.c` that went back to their tagged
`/* PS1-layout */` form after the typed form failed `make check` (or a lint). The function stays MATCHING; only the site keeps its cast.

| Function | Unit | Site | Typed form tried | Why it went back | Lever |
|---|---|---|---|---|---|
| `St0b_step_child_spawn_bursts` | st0b `scene_and_near_actors.c` | `*(u16 *)(sub + 0xC) == 0` (and with it the `sub` base pointer, so the `+0xE0` word reads stay raw) | `StgSub380 *sub`, `sub->f0C == 0`, `sub->fE0` | `StgSub380.f0C` is `s16`: `lh v0,0xc(a1)` where the original has `lhu`; `st0b.bin` sector 27218 differs (MJS 261205-173705-8d6d96, `tools/diff.py` one line) | a `u16` view of `f0C` once another reader shows the field's signedness (the 0x38C readers in this unit not yet surveyed for signedness) |
| `St0b_apply_multi_part_damage` | st0b `scene_and_near_actors.c` | `*(u16 *)((u8 *)base + 0xA)` (the high halfword of `f08`) | `StgSub380 *base`, the half read through the typed base | builds, but devicelint D22 (a byte-offset cast read on a typed object, MJS 261205-164256-9ea1e1) | split `f08` into two halves once its word readers allow it |
| `Stg_interactive_object_run` | st0e `text_8010148C.c` | the `f30C` word and the `f310` position pass | `StgEffect308 *` with `&grp->f30C` / `&grp->f310` | builds, but extentlint: 2 hits, the pointers are read past their fields (MJS 261205-164256-9ea1e1) | a wider `StgEffect308` member covering 0x30C..0x317 (shared header: out of scope) |

## m7-subrec19

Second pass on st0e `text_8010148C.c` (r1, 2026-12-07). The function stays MATCHING; only the site keeps its cast.

| Function | Unit | Site | Typed form tried | Why it went back | Lever |
|---|---|---|---|---|---|
| `Stg_leaper_approach_step` | st0e `text_8010148C.c` | `*(s16 *)((u8 *)rec + 0x10A) = -0x20` | `((St0eLeaperRec *)rec)->rock_step = -0x20` (`rock_step` u16: the read of the same field in this function is lhu) | `li v0,0xffe0` where the original has `li v0,-0x20`; 1 differing line, score 5 (`tools/diff.py --unit st0e/text_8010148C`, MJS 261207-001451-e76167, scratch commit 96792991a6) | an s16 view of the store only, once a second s16 reader of 0x10A shows the field's signedness differs by access |

## m7-subrec18

Second pass on st0b `effects_and_shots.c` (farmhits, r1, 2026-12-07). No typed form tried in this pass changed the bytes; the sites
left tagged were not tried because no existing field or two-reader field fits them (see the task report for the list and reasons):
an `lhu` read of a field other readers read `lh` (`StgSub308` +0x16, +0x18 in `St0b_step_lake_actor_chase`, +0x1A in
`St0b_step_lake_actor_dispatch`, +0x26), a halfword inside a word (+0x1E/+0x22/+0x26 of the 16.16 position, +0x2C/+0x30 of the
dispatcher's spot), word stores over two halfwords (+0xBC, +0xC8, +0x18 of the matrix effects) and owner extents passed to callees.

## m7-subrec18fix1

Fix round of m7-subrec18 r1 (farmhits, 2026-12-07; review P2 #1). Twelve stores that subrec18 r1 had moved onto a typed field
whose signedness differs from the original access went back to their raw tagged form. The bytes never changed (a store `sh`/`sw`
is the same either way); the rule is that a typed access keeps the C type of the original one. Kept raw, with the field each would
have used: `St0b_step_lake_actor_dispatch` `*(u32 *)` +0x34 (`StgSub308.f34` is `s32`); `St0b_init_actor_chase_group` `*(s16 *)`
+0x24 (`f24` is `u16`); `St0b_step_lake_actor_chase` three `*(u16 *)` +0x18 stores (`f18` is `s16`); `St0b_init_ground_probe_actor`
`*(s16 *)` +0x14 (`f14` is `u16`) and `*(s32 *)` +0x2C (`f2C` is `u32`); `Stg_homing_orb_grow` the three `StgPos` (`s16`) stores at
+0x90..+0x95 (`St0bSpriteRec.sprite_x/y/z` are `u16`); `Stg_fx_spawn_arc_burst` `*(s16 *)` +0x28 and +0x2C (`St0bRiseFx.vel_x/vel_z`
are `u16`). Lever: none needed for matching; a typed form would need a field of the original signedness at that offset.

## m7-subrechdr1

First shared-header pass of the subrec family (lane3, r1, 2026-12-08, BASE `8bd14c177f`). The worklist and its method are in
`docs/hard/subrec-shared-carries.md` (34 carried groups: 6 CANDIDATE, 1 GONE, 5 HELD, 15 NO PAIR, 5 STILL OPEN, 2 WORD VIEW).
Landed: `StgTail348.hit_flags` (+0x14, 13 sites), `StgSubTail.centre_z` (+0x10, 18 sites), `StgGrp328.target` (+0x58, 3 sites);
`git grep -c 'PS1-layout' src/ovl` 8553 -> 8520. No typed form changed the bytes, so no site of this pass is NEEDED. Kept raw, with
the reason: the five `Stg_hopper_wait_hit` copies of st05, st06, st0a, st10, st11 (a formlint baseline keyed on the body's hash: an
edit re-activates the inherited finding) and the `Stg_roamer_frame` store (st03, extentlint baseline). Left for a follow-up: the
`StgHdlRec` words at +0x30 / +0x24 (their st02 readers carry matching-form comments: the raw word read keeps its load after the global
stores), StgRec 0x520 (st05, one file of one kind), and the HELD rows once m7-de2swap1 and m7-subrec46 release their files.

Fix round m7-subrechdr1fix1 (lane3, 2026-12-08, BASE `c8f337aa58`; review P2 #1): the worklist now reconciles every subrec report,
fix rounds included, re-measured at the fix-round BASE with MJS objdump jobs `261208-132450-2fd2d5`, `261208-132822-997184` and
`261208-133253-0b1b5e`. It has 45 rows (9 CANDIDATE: 3 landed, 6 open; 23 NO PAIR; 6 WORD VIEW; 6 STILL OPEN; 1 GONE; 0 HELD, the
holds having ended). Changed figures: r1's row 7 said st13 reads StgRec 0x514 as s16; the objdump shows `sh` stores, so 0x514 is a
CANDIDATE; the r1 HELD rows 6 (StgGrp328 +0x50/+0x54: CANDIDATE), 11 (stores only: NO PAIR) and 14 (WORD VIEW) are reclassified;
new: StgFx +0x44 (two `lw` readers in st17: CANDIDATE). No code changed in the fix round. The follow-up ranking (StgGrp328
+0x50/+0x54 first, then StgRec 0x514 and StgFx +0x44) is at the end of `docs/hard/subrec-shared-carries.md`.

Fix round m7-subrechdr1fix2 (lane3, 2026-12-08, BASE `128a418b80`; review of fix1 P2): four subrec28 carries fix1 missed are now
rows 46-49 (StgRec 0x90/0x92/0x94 and the 0x1E/0x22/0x26 high halfwords, counted over the overlays: four and 37 `lhu` reader
functions; the u16 at 0x98; the word stores at 0xFC), all NO PAIR. Row 42 names its 215 descriptor-byte reader functions by table
and byte offset (all `lbu`), and rows 15, 18, 30, 31, 33, 34, 40, 41, 43 and 44 gained missing readers, files or opcodes (MJS
`261208-153655-0990f0`, `261208-154020-dac5ae`, `261208-154309-307167`, `261208-154732-216e1d`). It has 49 rows (9 CANDIDATE;
27 NO PAIR; 6 WORD VIEW; 6 STILL OPEN; 1 GONE; 0 HELD); the follow-up ranking is unchanged. No code changed.

## m7-subrechdr2

Second shared-header pass (lane4, r1, 2026-12-09, BASE `e22d1e818a`), the groups m7-subrechdr1 ranked, by its method. Opcodes of
every access at BASE: MJS `261209-093211-a02b19`. Landed: `StgGrp328.child0` / `child1` (+0x50/+0x54, both
`Stg_actor_with_children_defeat` copies; their group local becomes a `StgGrp328 *`), `StgFx.anchor` (+0x44, member only: both st17
readers HELD by m7-subrec67fix1), `StgHdlRec.link30` (+0x30, the st12 reader; the five st02 readers keep their matching-form raw
reads), `StgHdlRec.countdown` (+0x0C, st0c `Stg_stage_start_step`; st0b's is extentlint-baselined), and the row-1 straggler in st14
`Stg_actor_dash_until_blocked`. `include/ovl/stgrec.h` stays at 1024 hex literals (pads split in decimal).

Not landed, with the reason: StgRec 0x514 (row 7) and 0x520 (row 9) stay file-local. `StgRec` covers 0x502..0x567 with `pad502`, and
st05 indexes it up to `pad502[0x29]`, the FAKEMATCH `St05_step_ground_wave` included: a member there re-indexes that body, which the
brief keeps untouched. Row 9's three readers (all st05) read the word three ways (a pool-slot address, a packed row number, a threshold),
so the kind-9 reader goes through the file's `St05Kind9Rec.linked_slot` instead; row 7's readers already have the file-local
`Stg4E0Grp.link34` (st00 uses it; st09's read is HELD by m7-subrec88). StgHdlRec +0x24 (row 5): no typeable site, every raw reader
carries a hoist note. `git grep -c 'PS1-layout' src/ovl` 8149 -> 8133. Rows and the ranking for m7-subrechdr3 are in
`docs/hard/subrec-shared-carries.md`.
