# Typed record trials (m7-typefields2 r1)

The starting tip was `8f0b88b2e7403c8f57cf9a1bec830d05b6b2ed41`, after the st1d +0x426/+0x428/+0x430 halfwords and the 400 B promotion of `func_80102864`. The census used the cast-read, cast read, untyped and PS1-layout rows in the hard logs and the `blocker_class` and `newest_row` columns in `functriage3.tsv`.

## Candidate and result table

Sizes and differences refer to the linked PS1 function. The score is the `tools/diff.py` score. A scratch declaration was discarded after each failed trial.

| Function | Unit | Bytes | Record and offsets | Hard row | Linked result |
|---|---|---:|---|---|---|
| `func_80107334` | st09/stage_entry_and_linked_chaser | 968 | Stage child +0x0C..0x0F, parent/group slots +0x374 and above | [retry21a](hard-m7-retry21a.md), [pairstudy1](hard-m7-pairstudy1.md) | Screened. The child word spans four live byte fields. The parent slots also have a backwards traversal and other record kinds use these offsets as halfwords. |
| `func_8011917C` | st00/sprite_palette_anim | 540 | `D_80122640` property table, 3 rows × 0x40, second half +0x20 | [retry31a](hard-m7-retry31a.md) | 32 differing lines, score 880, 520/540 B with typed rows. Trial also updated the six row copy destinations in `func_80118FF4`; used two scalar words for the local split value. |
| `func_8010F268` | st14/boss_and_lake_group | 444 | Boss near slots +0x51C, draw words +0x54C/+0x550 | [retry34a](hard-m7-retry34a.md), [retry25a](hard-m7-retry25a.md) | Typed FUNCTIONAL body is byte-identical with the existing D7 device. Inlining the one use of the player address gave 17 differing lines, score 689, 436/444 B. |
| `func_8010ED0C` | st14/boss_and_lake_group | 396 | Boss near-slot status words at +0x51C, hit result +0x56E, lock +0x570, warning +0x572 | [retry34a](hard-m7-retry34a.md) | FUNCTIONAL (m7-typefields2fix2): the matching form needs the per-kind record cast, pending the user's ruling in record-kinds.md; functest `st14_St14_boss_apply_hits` kept. |
| `func_8011DE74` | st05/stage_objects | 352 | Stage object +0x520/+0x524 | [retry34a](hard-m7-retry34a.md), [retry26a](hard-m7-retry26a.md) | 15 differing lines, score 225, 348/352 B with typed words. The trial covered the st05 producer/reader set (`func_8011AFA0`, `func_8011D6F8`, `func_8011DDF8`, `func_8011DE74`, `func_8011E334`). The st1a tail at +0x520 has a different role; these offsets need a st05-specific type. |
| `func_8010EE98` | st14/boss_and_lake_group | 352 | Boss vectors +0x4EC, near slots +0x51C, draw words +0x54C..+0x560 | [retry34a](hard-m7-retry34a.md) | FUNCTIONAL (m7-typefields2fix2): the matching form needs the per-kind record cast, pending the user's ruling in record-kinds.md; functest `st14_St14_boss_update_near_slots` kept. |
| `func_8010F110` | st14/boss_and_lake_group | 344 | Boss distance +0x564 and timer +0x568 | [retry33a](hard-m7-retry33a.md) | Typed FUNCTIONAL body is byte-identical with the existing D7 device. Inlining the one use of the player address gave 16 differing lines, score 560, 332/344 B. |
| `func_80108EDC` | st1b/walker_talk_actor | 332 | `StgTabRec.f00` at object +0x4E0 | [retry33a](hard-m7-retry33a.md) | 12 differing lines, score 449, 324/332 B with the declared member at both sites. The sibling handler and initializer already use the declared field. |
| `func_80111C1C` | st1d/stage_entry_and_path_actor | 304 | `D_80115258` rows, +0/+2/+4/+6/+8 | [retry20c](hard-m7-retry20c.md), [retry26b](hard-m7-retry26b.md) | Screened. Prior typed ten-byte row: 24 differing lines, score 1225, 308/304 B. Prior typed request-record pass still differed at scalar versus array addressing in a separate branch. |
| `func_8010EFF8` | st14/boss_and_lake_group | 248 | Boss flags +0x4E0 | [retry34a](hard-m7-retry34a.md) | Typed FUNCTIONAL body is byte-identical with the existing early address of the single field (D7). Direct member access gave 11 differing lines, score 449, 240/248 B. |
| `func_80116C10` | st1a/actor_chaser | 248 | `Stg1aActorTail.ground_flags` at object +0x4F4 | [retry33a](hard-m7-retry33a.md) | 11 differing lines, score 449, 240/248 B with direct field use. Trial converted the four sites and the initialization in `func_80116780`. |

## st14 consumers

`St14Area4E0` starts at object +0x4E0 and has PS1 size 0x98. The same area supplies six eight-byte joint positions, six eight-byte near slots (status at +0, auxiliary word at +4), six draw words, and the halfword controls. `func_8010EA18` initializes it; `func_8010ED0C`, `func_8010EE98`, `func_8010EFF8`, `func_8010F110`, `func_8010F268`, `func_8010F424` and `func_8010F934` use the typed fields. `func_8010EB70` and `Stg_countdown_gate_step` already used the typed area. The +0x500 sub-records used by earlier handlers in the file are separate object kinds. The common layout and those handlers keep their existing declarations.

## st14 record-kind trials (m7-typefields2fix r1)

These linked measurements are from the previous review range `684a184af..b565ce58c`. Form A used the
padded work-area view and generic halfword fields. Form B used the proposed `St14BossRec.work` member
through a per-kind cast while retaining generic accesses elsewhere. The all-boss variant used the
per-kind pointer throughout each body.

| Function | A | B | All-boss variant |
|---|---|---|---|
| `St14_boss_apply_hits` | 2 differing lines, score 20 | MATCH, 396 B | 4 differing lines, score 20 |
| `St14_boss_update_near_slots` | MATCH, 352 B | MATCH, 352 B | 9 differing lines, score 45 |
| `func_8010F934` | 6 differing lines, 116/120 B, score 135 | MATCH, 120 B | 2 differing lines, score 10 |
| `func_8010EA18` | MATCH, 344 B | MATCH, 344 B | 11 differing lines, 356/344 B, score 348 |

Form A produced 0x167FC bytes, 4 B short of the exact 0x16800-byte ST14.BIN size, so the rebuild
was not byte-identical. The all-boss variant produced 0x1680C bytes and also failed packing.
Form B passed `make check`. Its access form is pending the ruling in
[the per-kind record proposal](../record-kinds.md). The hit and near-slot routines returned to
FUNCTIONAL with their fixtures in m7-typefields2fix2.

## Other screened rows

| Function | Unit | Bytes | Record and offsets | Hard row | Disposition |
|---|---|---:|---|---|---|
| `func_801048FC`, `func_801058E4`, `func_801045F8`, `func_80105DF4` | st0b/scene_and_near_actors | 2076, 1252, 772, 748 | Stage/part record | `remb6:17,31`, `remb4f:31`, `retry23c:21` | Lane3 changed this unit. |
| `func_80106B70` | st17/group_06_scripts | 804 | Scene control +0x07 | [cgen1g](hard-m7-cgen1g.md) | Inside the live s32 scene state at +0x04. Main's scene-control file is also in lane3/lane6. |
| `func_8010702C` | st17/scene_text_groups | 692 | Stage initializer +0x00 | [retry28b](hard-m7-retry28b.md) | Existing `StgInit.f00`. Lane3 changed this unit. |
| `Shl05_initialize_shot` | shl_05/landing_shot | 616 | Shot record +0xC8..+0xCB | [rul28b](hard-m7-rul28b.md) | Reserved for the lane6 +0xC8 layout work, as recorded in the hard row. |
| `func_80011DA8` | logo/main_80011A64 | 480 | Scene/fade byte globals, 0x80059C50..0x80059C57 | [retry26f](hard-m7-retry26f.md), [retry33a](hard-m7-retry33a.md) | Two overlapping word stores reach separate globals and unread bytes. A private view would invent a record. |
| `func_80027BE0` | main/world_draw | 436 | Bias globals 0x80098550/0x80098554 | [retry26a](hard-m7-retry26a.md) | Lane3 changed this unit. The current C has no cast store. |
| `func_8010BBFC`, `func_80117380` | st05/hoppers_and_offset_actors, paprika_and_talkers | 272 each | Stage position at +0x374..+0x37B | [retry28b](hard-m7-retry28b.md) | Whole position overlaps declared live halfwords; other stage kinds use the parent slots at the same offsets. |
| `func_8011602C`, `func_8010AE94` | st0b | 264, 260 | Stack value and stage +0x0F respectively | `retry16b:37`, `retry28a:15` | Lane3 changed both units. Both blockers concern already-declared objects. |
| `func_8010E5C8` | st03/leash_objects | 256 | Sub-record +0x34C | [pairstudy1](hard-m7-pairstudy1.md) | A single halfword; the historical honest form was 18 lines away. No independent member accesses to support the sub-record view. |

Additional triage accounts for historical labels on already-typed fields. The 1216 B stage-watch family is register allocation (`cgen1h:16`, `retry25d:21`); the 932 B st09/st1a family writes a pair of declared halfwords at +0x44/+0x46 (`cgen1h:14–15`). The 968 B st1d `func_80107AF0` hits the declared +0x15C/+0x15E pair (`solsw127:20`). The st05 `Stg_init_actor_companion` (1152 B) crosses declared bytes at +0x08 and halfword pairs (`retry25c:11`); the st1d `func_80113238` (1080 B) writes across a declared SVECTOR (`fakematch2:51`). Main `func_8003AD14` (1068 B) and `func_800477A0` (1064 B) belong to lane3 and lane6 files. Raw MATRIX stores, copies over the declared position halves at +0x364, and the actor initializer family's existing +0x108/+0x109 and +0x350/+0x352 pairs do not gain new fields.

- Reserved by the brief, `m7-retry34c` Q1: main `func_80058F18` (996 B), `func_800598C8` (636 B) and `Moji_cmd_EC_swap_answers` (548 B), all `MojiSlot` +0xB8/+0xBA.
- Other work: main `actor_actions.c`, `stage_fx.c`, `start_menu.c` (namesmain1), and `collide_moji_hud.c` (lane3/decomp); st1a `boss_and_shots.c` (lane3), `near_actor_modes.c` and `ground_actors.c` (farmhits). The named formfix1 st0e/st1a sites stay with that brief. cgenpat1 covers a general codegen census; the st14 functions above had no named overlap. Swfix and lane6 had no overlapping file among the measured trials.
- [retry26b](hard-m7-retry26b.md): st1d `func_8010B988` (356 B) and `func_8010ADCC` (324 B), st1a `func_80110090` (356 B), st19 `func_801039B8` (388 B), `func_8010556C` (684 B), and `St19_fire_muzzle` (540 B) have live overlapping widths (+0x70/+0x73, +0x74) or already-typed halfwords (+0x364/+0x366). The st1d/st1a +0x350/+0x354 candidates also have independent store/scheduling blockers.
- Existing typed pairs or non-field blockers: st06 `func_80105D20` (2296 B, position pair and frame), `func_8011146C` (1232 B, +0x364/+0x366), `func_80108F6C` (388 B, bytes f2/count); st0e `func_8010B9D0` (628 B, +0x48/+0x4A); st00 `func_8010F9F4` (660 B, typed pair at +0x44 and frame); st09 `func_8010BED8` (268 B, f08..f0B); st0d `func_80102B14` (236 B, joint extent and frame); st17 `func_80117AA4` and st19 `func_80111C08` (100 B each, typed arrays and a carried temporary); st0e/st13/st14 820 B family (high half of f30 and D7, [retry36a](hard-m7-retry36a.md)); st0b `func_8010179C` (200 B, already-typed +0x24 and ordering).
- Already typed or matched since the historical cast row: st09 `func_80107D28`, `func_801035F4`, `func_8010FD88`; st00 `func_80102410`, `func_8010648C`, `func_8010A844`, `func_801078B8`; st1d `func_80102864`.
