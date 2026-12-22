# Naming log: st1d

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name st1d most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-solsw16 r1 (review fixes)

- Reaction family: st0e `Stg_actor_reaction_begin`, st1d `Stg_actor_reaction_begin` and `Stg_actor_reaction_begin_alt` retain their symbols, readable `actor`, `reaction` and `tint` locals, and short animation/heading/tint comments. All three are restored to the base FUNCTIONAL bodies with byte pointers and StgRec heading accesses. The private ReactionTail view is removed: rerouting a base-addressed heading access did not remove D7. Original historical byte-identity equivalence comments remain; there are no standalone fixtures to retire.

- Variant initializer family: st0e/st1d `Stg_actor_variant_init` retains its name, short descriptor/motion/animation comment, and readable `actor`, `block`, `type_life` and `type_flags` locals. Both are restored to the base FUNCTIONAL bodies, including the original descriptor-flags temporary and store order. VariantTail is removed; +0x385 again uses StgRec and +0x384 keeps its uncertain offset access. Original historical byte-identity equivalence comments remain; neither copy has a standalone fixture.

- st1d `func_8010D27C`: retains the short initialization comment and the `h` to `actor_bytes`, `sub` to `tail`, and `v` to `type_life` renames in its restored FUNCTIONAL body. The actor kind and descriptor table retain their address names. VariantTail is removed and the original StgRec/byte-offset accesses return. The independent assembly-derived fixture `st1d_func_8010D27C` remains registered and unchanged.

## m7-names19 r1

Naming-only pass from `6e9b42182` without merging master. Existing body forms, types, member spellings and comments are retained. Four-branch per-file checks found no competing edits before each file; six-branch checks of both named families found no competing edits at the initial census. Lint-exposing candidates below remain proposals, without repairs to their bodies.

### src/ovl/st1d/stage_entry_and_path_actor.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80100E38` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80100FE0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010101C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80101904` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80102B08` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80102EC0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_8010068C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_801027AC` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80102D5C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st1d/linked_obj.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x801036B0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80103870` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x801038B0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80103920` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80103FB4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010478C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80104974` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80104B20` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80104C7C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80105060` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x801052A0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80105724` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80105914` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80105B78` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_801033E4` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80103D6C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_801040F8` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80105318` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80105CC8` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st1d/patrol_actors.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010738C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80107AF0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80107F58` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010802C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x801092E4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x801094D4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109538` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109590` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x801095C0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109878` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x801098C8` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109990` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109B00` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109BF4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109DB8` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109E60` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109E7C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109EA4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109EDC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010A41C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010A500` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_80105FB0` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_801062D4` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80106868` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80106BA0` | `arg0` to `rec` | Existing D15 carry temp b across an unrelated store; naming-only task cannot repair the body. |
| `st1d func_80106E6C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80107110` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_801074C4` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_801081D0` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_801083E4` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80108808` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010944C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st1d/gunner_and_patrol.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010A570` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010A844` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010AA80` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010AAC0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010AB28` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010ABE0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010AC80` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010AD08` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010ADCC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010AF10` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010B5D4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010B6F8` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010B75C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010C684` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010CD64` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010DF00` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E154` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E1AC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E494` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E4E4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E5AC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E804` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E9C8` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010EA70` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010EA8C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010EAB4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010EAEC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F02C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F110` | `arg0` to `record_bytes` | local / comment | The local is the u8 * view of the existing rec parameter. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_8010A8CC` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010B8D0` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010BAEC` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010BE94` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010C070` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010C9AC` | `arg0` to `rec`, `arg1` to `mode_or_cosine` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010D424` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010E068` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010E1DC` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010E710` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st1d/enemy_shots.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010F180` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F690` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F6D0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F890` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F918` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F9B4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010FB78` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010FDE0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010FE4C` | `arg1` to `fx`, `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. The StgFx * parameter receives the position and effect settings. |
| `st1d 0x8010FE8C` | `arg1` to `fx`, `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. The StgFx * parameter receives the position and effect settings. |
| `st1d 0x801101C4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80110420` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80110638` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_8010FEF8` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st1d/key_door.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80111BA8` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80111BEC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80111D6C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80112524` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80112588` | `arg0` to `fx` | local / comment | The pointer is declared as StgFx * and supplies the effect-field accesses. |
| `st1d 0x801126C0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80112808` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80112B54` | `arg0` to `fx` | local / comment | The pointer is declared as StgFx * and supplies the effect-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_80112294` | `arg0` to `fx` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st1d/street_messages.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80112F64` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8011309C` | `sp18` to `offset_pos`, `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. func_80113C18 writes this position before it is copied to the +0x310 point. |

### src/ovl/st1d/interactive_object.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80113238` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80113A34` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80113AAC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80113B18` | `sp10` to `result_words`, `sp20` to `test_params`, `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. func_80030418 receives the result-word array and the halfword test parameters {2, 9, 4}. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_801138E8` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st03/area_spawns_and_forest_scenes.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x8010093C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80100ECC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80100F10` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101114` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101158` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x801011AC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801011F0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101234` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101278` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801012BC` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x801012C4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101308` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010134C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101390` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801013D4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101418` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010145C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801014A0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801014E4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101528` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010156C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801015B0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801015F4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101638` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010167C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801016C0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101704` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101778` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801017D8` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101918` | `arg0` to `variant` | local / comment | The parameter selects the spawn-table variant in the switch. |
| `st03 0x80101D54` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80103578` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80103AB0` | `arg0` to `entry_index` | local / comment | The parameter indexes D_80116578 after the existing s8 cast. |
| `st03 0x801048D8` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_80101064` | `temp_v0` to `spawned` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st03/near_actors.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x80104A74` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80104CFC` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x80104EBC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010A3AC` | `arg0` to `kind` | local / comment | Callers pass the record kind f02, which this helper tests. |
| `st03 0x8010A44C` | `arg0` to `kind` | local / comment | Callers pass the record kind f02, which this helper tests. |
| `st03 0x8010A45C` | `arg0` to `kind` | local / comment | Callers pass the record kind f02, which this helper tests. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_80105178` | `arg0` to `rec`, `temp_a1` to `animation` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_80108194` | `arg0` to `rec` | func_80108194: `(StgSubTail *)&rec->sub` reads past the field `sub` (8 bytes): base the view on the enclosing record, `(T *)((u8 *)rec + 0xOFF) /* PS1-layout */`. |
| `st03 func_80108560` | `arg0` to `rec` | func_80108560: `(StgSubTail *)&rec->sub` reads past the field `sub` (8 bytes): base the view on the enclosing record, `(T *)((u8 *)rec + 0xOFF) /* PS1-layout */`. |
| `st03 func_80109AF0` | `arg0` to `rec` | func_80109AF0: `pl[0x14]  [pl = D_800B51B0]` reaches Player_work + 0x14, the field `pos` of PL_WORK: use `PL_WORK *pl = (PL_WORK *)D_800B51B0;` and `pl->pos` (plwork.h: never spell a named field as `D_800B51B0 + n`). |
| `st03 func_80109E94` | `arg0` to `rec` | func_80109E94: `pl[0x14]  [pl = D_800B51B0]` reaches Player_work + 0x14, the field `pos` of PL_WORK: use `PL_WORK *pl = (PL_WORK *)D_800B51B0;` and `pl->pos` (plwork.h: never spell a named field as `D_800B51B0 + n`). |
| `st03 func_8010A49C` | `arg1` to `mode` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st03/forest_dialog_partner.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x8010B444` | `arg0` to `obj` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010BA38` | `arg0` to `obj` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_8010B63C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010B96C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st03/talk_npcs.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x8010C0B4` | `arg1` to `turn_flags` | local / comment | The StgFx * parameter receives the position and effect settings. |
| `st03 0x8010C24C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010C37C` | `arg1` to `advance` | local / comment | The StgFx * parameter receives the position and effect settings. |
| `st03 0x8010CB4C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_8010BB0C` | `arg1` to `unused` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010BF4C` | `arg0` to `rec`, `arg1` to `unused`, `temp_v0` to `turn` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010C204` | `arg0` to `rec`, `arg1` to `enabled` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010C224` | `arg0` to `rec`, `arg1` to `enabled` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010C3F0` | `arg0` to `rec`, `arg1` to `out_hit_flags` | func_8010C3F0: `func_8002FEA4(... &rec->f00 ...)` passes the address of the record's first BYTE member to a callee that takes the record: pass `(u8 *)rec`. |
| `st03 func_8010C560` | `arg0` to `rec`, `temp_v0` to `height`, `temp_v1` to `next_state` | func_8010C560: `func_800322A8(... &rec->f00 ...)` passes the address of the record's first BYTE member to a callee that takes the record: pass `(u8 *)rec`. |
| `st03 func_8010C7E8` | `arg0` to `rec`, `temp_a1` to `animation` | func_8010C7E8: `(u16 *)&rec->state` reads past the field `state` (1 bytes): base the view on the enclosing record, `(T *)((u8 *)rec + 0xOFF) /* PS1-layout */`. |

### src/ovl/st03/forest_dialog_lead.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x8010CD68` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_8010D020` | `arg0` to `rec`, `temp_v0` to `height` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010D4C0` | `arg0` to `rec`, `temp_a0` to `state_byte`, `temp_t0` to `group`, `temp_v0` to `turn` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010DAE8` | `arg0` to `rec`, `temp_a1` to `animation` | func_8010DAE8: `(u16 *)&rec->state` reads past the field `state` (1 bytes): base the view on the enclosing record, `(T *)((u8 *)rec + 0xOFF) /* PS1-layout */`. |
| `st03 func_8010DC74` | `arg0` to `rec`, `temp_v0` to `dx`, `temp_v0_2` to `dz`, `temp_v1` to `state_index`, `temp_a0` to `state_byte`, `temp_s1` to `group` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st03/walkers.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x80110148` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8011027C` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x801103F0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80110768` | short handler comment | local / comment | The sole statement passes the supplied record to func_800318D8. |
| `st03 0x80110BEC` | `arg0` to `fx` | local / comment | The pointer is declared as StgFx * and supplies the effect-field accesses. |
| `st03 0x80111070` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_8010F7EC` | `arg1` to `hit_flags` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010F878` | `arg1` to `advance` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010FA58` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010FB74` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_801105B8` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_80110D70` | `arg0` to `rec`, `sp10` to `scale` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_801111A4` | `arg0` to `rec`, `temp_a1` to `path_offset`, `temp_v0` to `distance` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st03/hoverers_tile_cubes.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x80112300` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80112324` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801125F8` | short handler comment | local / comment | The body updates height and movement and branches on the result of func_8004B414. |
| `st03 0x80112B18` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801132AC` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x801132B4` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x801133AC` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x8011348C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8011379C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_80112190` | `arg0` to `rec` | func_80112190: `(u16 *)&rec->state` reads past the field `state` (1 bytes): base the view on the enclosing record, `(T *)((u8 *)rec + 0xOFF) /* PS1-layout */`. |

### Families and remaining work

The st1d tint copy at `0x80109768` takes `Stg_state_tint_step_alt`: its family is already named `Stg_state_tint_step`, and st1d already defines that name at `0x8010E384`. `tools/rename.py` updated its symbols and consumers; the same-overlay historical reference was reviewed and updated. No other overlay was renamed.

Proposed `st03:func_8010A4EC` to `Stg_player_in_front_box` was restored: its rename exposes four duplicate declarations and the existing player-position access in `func_80109AF0`. Its entire 18-overlay family was free in all six branch checks, but those repairs exceed this naming-only pass. The existing named family copies remain named, and the remaining address-named copies await later work.

`src/ovl/st03/forest_script_dialog.c`: `func_8010A788` (rec, animation), `func_8010B2CC` (rec) remain proposals because of existing extent findings.

No globals, fields, types or source filenames were renamed. Unknown object identities and offset fields retain their existing names. FUNCTIONAL symbols stay address-named; only their local identifiers or missing human comments were considered. The prohibited functions and frame family were untouched.

## m7-solsw126 r1

`st1d:func_8010253C` stays FUNCTIONAL (D7): the trial promotion was refused in review (the match needed the D7 one-use pointer behind the overlapping `StgSpawnCfg` view), and the conversion and its local renames were reverted. The behaviour-based name `Stg_link_wait_step` remains proposed in `docs/naming.md`; the symbol is unchanged. No pool function is newly finished.

## m7-matchsweep1 r1

One function promoted to MATCHING by m7-matchsweep1 got its naming pass ("The naming pass" in `docs/naming.md`). It is not renamed: the
stage object's kind is not known.

| Function | Unit | Name | Locals and parameters | Globals / fields |
|---|---|---|---|---|
| `func_8010ADCC` | `ovl/st1d/text_8010A570.c` | none (the set-up step of an st1d stage object of unknown kind) | `obj` -> `joint_src` (the record func_80036294 returns, whose matrix rows the object copies), `src` -> `row`, `v` -> `hp` (the hit points stored to f6E / fB0 / fB2) | none |

## m7-framesib2 r1
- st1d `func_8010CF78` (MATCHING, frame R2): parameter `rec_bytes` (the table's `u8 *` argument), locals `owner` (the object id f0C
  names) and `links[2]` (the objects ids f0D and f0E name). The function keeps its `func_` name: it is state 1 of the step table
  `D_80114E2C` (state 0 `func_8010CDE4`, state 2 the release `func_8010D084`) and the objects' identities are unknown.

## m7-nearperm1 r1
- st1d `func_8010CF78` (MATCHING): locals were already role names (`owner`, `links[2]` the two linked records, `rec_bytes` the
  record); the comment says what it reads, writes and calls. It keeps its `func_` name: which st1d object kind owns state 1 of
  `D_80114E2C` is not established.
- main `func_800137D4` (MATCHING): locals `buffer_index` (the scratchpad byte 0 buffer select) and `db` (the display buffer). It
  keeps its `func_` name: it runs on the title and on the card screens (game.c callers), so a title-only name would be wrong and the
  shared role is not settled.

## m7-stgsingle24 r1

No renames: 87 proposal rows only (12,664 linked bytes of MATCHING single-overlay functions: st17 30 (4,836 B), st19 35
(3,696 B), st1a 8 (1,412 B), st14 4 (720 B), st1d 4 (652 B), st10 1 (552 B), st13 2 (508 B), st1b 2 (188 B), st15 1 (100 B)),
covering every unexamined single above 16 B except three (addendum, m7-stgsingle26 r1: st1a `func_80119114`, a within-unit pair; st1d `func_8010E838`, no honest name; st1d `func_8010E0F0`, held as a likely `_alt` twin; the two st1d functions gain proposals below, `Stg_actor_update_fade_alt` and `Stg_actor_countdown_reset_speed_alt`, and the st1a pair stays deferred to lane3 (corrected in m7-stgsingle26fix r1)); the stubs of 16 B or less are left. In `docs/naming.md`
`### m7-stgsingle24 r1`. Ruling 21 (user 2026-11-22) lets a pass rename only in files no other lane has ever claimed. At BASE
d19aff71c2 every one of the 83 C files in `src/ovl/st10`..`st1f` has such a row by namepreflight's matcher. Rows whose
scope names the whole `src/ovl/` directory alone cover them all (lane "3" m7-card-t9l..t9x, t9zd, t9ze, t9zg and t9zz3/4;
match m7-headers1/2; swfix m7-swfix/m7-swfix2). Without those broad rows, 18 files would be free, and their 31 address-named
singles had nearly all been proposed or kept by earlier passes already.
Candidates: the 113 C-defined `func_` functions of st10-st1f that `tools/dupes.py --list` puts in no group (cross-unit,
within-unit, loose or uncertain) and that no `docs/naming*.md` row names, largest first. Left out: st1a `func_80119114`
(328 B; the same asm as st1a `func_80111C40`: a within-unit pair, for lane3) and st1d `func_8010E838` (340 B; no honest name
yet: "attack" or "close" would be a guess, and fA7 == -1 as the animation end is unproved). Y words: only st17 `func_8010F520`
says "descend", which rests on `pos.y += 8` (positive Y is down); st14 `func_8010E934` says "down", resting on `pos.y += 3` (positive Y is down), and st19 `func_8010464C` says "not below", resting on the tested comparison player pos.y <= record pos.y (negative Y is up, so the player is level or above; addendum, m7-stgsingle26 r1). st19 `func_80113930` says `slide_z` (Z only), and the
st1a quad rows name a yaw and a Y scale, which carry no direction. Devicelint: only st10 `func_80100C10` has findings (2
inherited D16 cast-wide-store), which would also hold a later rename.
Families found on reading (dupes.py had not grouped them; not proposed here, left for lane6 / lane3): st1a `func_801006F8` and
st1b `func_801007A8` are the `Stg_install_object_tables` body of st16, st18, st1c and st1e (st1d `func_80100288` too); st10
`func_801002EC`, st11 `func_801000B4`, st12 `func_801001D4` and st13 `func_801002E8` are one 104 B body (that table install
without the `D_800B5320` clear), identical apart from the six addresses. Held: st1d `func_8010E0F0` (100 B; probably the
`_alt` twin of `func_801094D4`, unchecked). Near-copies that differ only in constants stay singles (st19 group 09 clips
07/08/09, st17 cues 03/07/09, st1d areas 0/1).

## m7-stgsingle26 r1

No renames: 146 proposal rows only (25,280 linked bytes of single-overlay functions: st1a 52 (9,492 B), st1d 23 (5,788 B),
st17 19 (4,248 B), st14 20 (2,368 B), st19 22 (2,056 B), st10 2 (476 B), st16 2 (224 B), st18 2 (216 B),
st12 2 (212 B), st15 1 (124 B), st1b 1 (76 B)), in `docs/naming.md` `### m7-stgsingle26 r1`. Ruling 21 (user 2026-11-22):
at BASE cd24918339 all 83 C files of `src/ovl/st10`..`st1f` still have another lane's claim row by namepreflight's matcher.
Candidates: earlier passes (stgsingle24 and before) skipped every function any `docs/naming*.md` line mentioned, so functions
named there only in local-rename or comment rows never got a name row. This pass keys on `docs/naming.md` rows by address
instead: 178 such functions above 16 B; 14 whose source comment already says the identity is unknown were left; the rest
were read (body, table slot or callers, callees). Cross-overlay check: opcodes compared over every overlay ELF with
`jal`/`lui` targets and `%lo` offsets masked (a copy differing only in constants stays a single).
Families found (left to lane6 / lane3): st14 `func_801001E8` (the 104 B table install of st00-st15 without the
`D_800B5320` clear), st19 `func_8010055C` (the `Stg_install_object_tables` body), st17 `func_80107AEC` (also st0b
`func_80102DD8`/`func_80103410`, st19 `func_80113A2C`), st1b `func_8010157C` (st03 `func_80101B70`), st15 `func_80100A84`
(st1b `func_80101C00`), st1a `func_801177CC` (st13 `func_80101BF8`), st1d `func_801094D4` (st09/st0e/st13/st14: the 5-copy
base of the proposed `_alt` row st1d `func_8010E0F0`). Already proposed earlier, not repeated: st16 `func_80100970`,
`func_80100328`, `func_801002D4`, st18 `func_80101C08`, `func_80101D94`. Kept: st17 `func_801069BC` (glow-packet filler;
the effect is not proved). The 16 B-and-under stubs left by stgsingle24 are all cross-overlay copies (`D_800989FC = 0` in
8 overlays, `f08 = 1; f09 = 0` in 3, `(v & 0xFF) == 0x11` in 3, `f08 = 1` in 2) or `return 1`: none is a single.
Y words cite their sign in each row (negative Y is up): st14 `func_8010E8A0` (up, pos.y -= 6), `func_8010E95C` (pos.y += 5
down, -= 1 up), st1a `func_8011F208` (above the player, pos.y -= 0x3E8), `func_8011F150`/`func_8011F1AC` (height clamps),
st1d `func_8010F02C` (f46 = -0x300, upward launch), st17 `func_8010FAA0` (y = -0xBB8, above the origin), st19
`func_80107560`/`func_801052E8` (above zero) and `func_8010533C` (below zero); st18 `func_801019CC` claims no direction.

## m7-stgapply6fix r1

Fix round of m7-stgapply6 r1 (ruling 23). The last three per-copy rows that m7-stgapply4fix r1 left (its rows 8028, 8029 and 8040; `docs/naming.md`, m7-stgname15 r1 section) were measured again at BASE 7ff32f2719 on a scratch trial branch (deleted after the trial; trial commits b6da3b1235, c178892765, ea25c5b9d8, 97c14dabf4):
- **Row 8029, applied:** `Stg_actor_reaction_turn_hold_tint` (st09 `func_8010D2FC`, st0e `func_80104B34`, st13 `func_8010ED4C`, st14 `func_8010B450`, st1d `func_8010AA80`) and `Stg_actor_reaction_turn_hold_tint_alt` (st1d `func_8010F690`, the second foe), six copies in one commit (2b93e501d1). No live claim (namepreflight `--evidence`: 0 LIVE), `tools/branchclash.py` OK, formlint (6 functions clean), devicelint and extentlint 0 in the range.
- **Row 8028, kept as a proposal:** `Stg_actor_reaction_turn_quarter` / `_alt`. Inherited formlint at BASE in four copies: st13 `objects_and_actors.c`, st14 `interactive_and_patrol_actors.c`, st1d `patrol_actors.c` and st1d `_alt` in `gunner_and_patrol.c` (each `5 variants, 1 PLAIN MATCHES, 2 NEEDED without a comment`). Owner: a formlint fix of the body, then a later apply round.
- **Row 8040, kept as a proposal:** the 50 per-copy spawn-list names (`St08_spawn_list_set_FF_2FC8_5` ...). Lints are clean, but `tools/branchclash.py` reports CONFLICT with the open branch farmhits in st08 `near_actors.c`, `walkers_and_painter.c`, `awards_and_trials.c` and `puff_and_tile_fx.c`. Those step tables name the st08 copies, and farmhits changed the same lines. The family is renamed as a whole, so all 50 stay. Owner: an apply round after farmhits merges.

## m7-stgapply74fix r1: demoted FAKEMATCH to FUNCTIONAL caller

The group-87 rename in `421ce205bf` left `func_80100460` declared in
`include/ovl/st1d_decls.h` until `573ae4e1f9`. The final declaration is correct,
but the FAKEMATCH history proof requires the complete rename in its original
commit. st1d `Stg_entry_setup` was demoted FAKEMATCH → FUNCTIONAL in `ac1a707af3`, preserving its
C body and registered equivalence fixture. The ten group-87 callee names remain.
The final history comparison must distinguish the 41 inherited BASE findings
from the two findings introduced by that incomplete transition. No history was rewritten.

## m7-stgfam5plus5 r1: st1d

- `st1d:func_80100E38` -> `St1d_defer_class40_free_0E38`: sole direct callee `Pool_defer_class40_free` establishes the pool release; identifier-only rename and complete consumers.
- `st1d:func_80105B78` -> `St1d_defer_record_3C0_free_5B78`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st1d:func_8010B5B4` -> `St1d_defer_record_3C0_free_B5B4`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st1d:func_8010BE74` -> `St1d_defer_record_3C0_free_BE74`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st1d:func_8010D084` -> `St1d_defer_record_3C0_free_D084`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st1d:func_8010DD38` -> `St1d_defer_record_3C0_free_DD38`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st1d:func_80111D4C` -> `St1d_defer_classE0_free_1D4C`: sole direct callee `Pool_defer_classE0_free` establishes the pool release; identifier-only rename and complete consumers.
- `st1d:func_80113AAC` -> `St1d_defer_record_3C0_free_3AAC`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st1d:func_80112B90` -> `St1d_defer_record_24_free_2B90`: New individual name, sole direct callee `func_800319F4`; no constant arguments. Verified behaviour in src/main/pool_bearing.c; identifier-only rename and complete consumers.

## m7-namepass2 r1

3 MATCHING definitions (24 linked bytes). See the [per-address evidence](../naming/st1d.md#m7-namepass2-r1).

## m7-namepass10 r1

92 overlay data names. [Addresses, readers and linked slots](../naming/st1d.md#m7-namepass10-r1). All defined functions already have names.

## m7-namepass15 r1

One name stem per stage-shared role across st00..st1e (data `St<NN>_<stem>`). Rows: [docs/naming/st1d.md](../naming/st1d.md#m7-namepass15-r1).

- `Subcity_wandering_actor_states` -> `St1d_actor_frame_handlers` (role `actor_frame_handlers`; identifier-only).
- `Subcity_gunner_attack_handlers` -> `St1d_gunner_attack_pickers` (role `gunner_attack_pickers`; identifier-only).
- `Subcity_anim_palette_fades` -> `St1d_anim_palette_fades` (role `anim_palette_fades`; identifier-only).
- `Subcity_actor_slot_handlers` -> `St1d_actor_slot_handlers` (role `actor_slot_handlers`; identifier-only).
- `Subcity_anim_scripts` -> `St1d_anim_scripts` (role `anim_scripts`; identifier-only).
- `Subcity_anim_handlers` -> `St1d_anim_handlers` (role `anim_handlers`; identifier-only).
- `Subcity_area_handler_rows` -> `St1d_area_handler_rows` (role `area_handler_rows`; identifier-only).
- `Subcity_sprite_drop_handlers` -> `St1d_sprite_drop_states` (role `sprite_drop_states`; identifier-only).
- `Subcity_watch_spawn_pairs` -> `St1d_watch_spawn_pairs` (role `watch_spawn_pairs`; identifier-only).
- `Subcity_interactive_actor_states` -> `St1d_interactive_object_handlers` (role `interactive_object_handlers`; identifier-only).
- `Subcity_approach_states` -> `St1d_approach_states` (role `approach_states`; identifier-only).
- `D_80114F08` -> `St1d_enemy_shot_handlers` (role `enemy_shot_handlers`; identifier-only).
- `Subcity_turn_choice_weights` -> `St1d_turn_choice_weights` (role `turn_choice_weights`; identifier-only).
- `Subcity_wandering_actor_modes` -> `St1d_actor_mode_handlers` (role `actor_mode_handlers`; identifier-only).
- `Subcity_variant_actor_states` -> `St1d_variant_actor_states` (role `variant_actor_states`; identifier-only).
- `Subcity_actor_patrol_handlers` -> `St1d_actor_patrol_handlers` (role `actor_patrol_handlers`; identifier-only).
- `Subcity_close_range_states` -> `St1d_close_range_states` (role `close_range_states`; identifier-only).
- `Subcity_actor_hop_handlers` -> `St1d_actor_hop_handlers` (role `actor_hop_handlers`; identifier-only).
- `Subcity_actor_reaction_handlers` -> `St1d_actor_reaction_handlers` (role `actor_reaction_handlers`; identifier-only).
- `Subcity_linked_actor_modes` -> `St1d_linked_actor_modes` (role `linked_actor_modes`; identifier-only).
- `Subcity_branch_heading_offsets` -> `St1d_branch_heading_offsets` (role `branch_heading_offsets`; identifier-only).
- `Subcity_actor_with_children_handlers` -> `St1d_actor_with_children_handlers` (role `actor_with_children_handlers`; identifier-only).
- `Subcity_actor_with_children_modes` -> `St1d_actor_with_children_modes` (role `actor_with_children_modes`; identifier-only).
- `Subcity_gunner_burst_point_indices` -> `St1d_gunner_burst_point_indices` (role `gunner_burst_point_indices`; identifier-only).
- `Subcity_burst_heading_offsets` -> `St1d_burst_heading_offsets` (role `burst_heading_offsets`; identifier-only).
- `Subcity_gunner_mode_handlers` -> `St1d_gunner_mode_handlers` (role `gunner_mode_handlers`; identifier-only).
- `Subcity_gunner_handlers` -> `St1d_gunner_handlers` (role `gunner_handlers`; identifier-only).
- `Subcity_anim_palette_bases` -> `St1d_anim_palette_bases` (role `anim_palette_bases`; identifier-only).

## m7-namepass15fix1 r1

Fix round of m7-namepass15 r1 (review P2 #1, #2 and the slot census it asked for). Each table copy's ordered slot handlers were read
from the linked `build/us/ovl/st??.elf` files; a copy whose slots differ by name from the stem source leaves the family and gets its
earlier spelling back (identifier-only, `make check` byte-identical per commit).
- st1b `St1b_actor_slot_handlers` -> `D_8010E700` (slots `Stg_roaming_npc_step`, `Stg_talk_npc_step`; st00's are the interactive-object pair).
- st1d `St1d_actor_patrol_handlers` -> `Subcity_actor_patrol_handlers` (slot 6 `Stg_chase_player_timed_b`; the others `Stg_chase_player_timed`).
- Patrol stem re-counted over st09, st0e, st13, st14: the only earlier spelling is `St14_patrol_states`, so `St<NN>_actor_patrol_handlers` -> `St<NN>_patrol_states` in those four units (st14 back to its earlier name).
- st0e `St0e_variant_actor_states` -> `D_801102F8`, st13 `St13_variant_actor_states` -> `D_80118480`, st1d `St1d_variant_actor_states` -> `Subcity_variant_actor_states` (slot 2 `Stg_actor_variant_release`; st09 and st14 have their own `St<NN>_defer_record_3C0_free_*` there). st09 keeps `St09_variant_actor_states` (same slots as st14).

## m7-namepass21 r1

Identifier-only data names; types, access forms and codegen comments retained. Evidence: [name rows](../naming/st1d.md#m7-namepass21-r1).

- `D_80114858` -> `St1d_entry_scratchpad50_words`: Entry-indexed word copied to scratchpad 0x50; no stronger interpretation claimed. Existing pointer forms are retained.
- `D_801140A4` -> `St1d_pool_20_handler_rows`: Installed at scratchpad 0x58; main game_states.c pool dispatch consumes this table.
- `D_80114244` -> `St1d_pool_40_handler_rows`: Installed at scratchpad 0x5C; main game_states.c pool dispatch consumes this table.
- `D_80114394` -> `St1d_pool_E0_handlers`: Installed at scratchpad 0x6C; main game_states.c pool dispatch consumes this table.

## m7-namepass46 r1

The four words `Stg_watch_update` keeps as last frame's copies of the pool-class bit words (classes 0x20, 0x40, 0x60, 0xE0) for its `STG_EDGE` change test: `St1d_watch_previous_pool_{20,40,60,E0}_mask`, identifier-only. [Address rows](../naming/st1d.md#m7-namepass46-r1). The other st1d leftovers are in `patrol_actors.c` (held by lane8carry3) or are main globals.

## m7-frenb1 r1 (row D)

Field rename batch 1, row D of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 31 member(s) of `St1dChan64`, `St1dChildSpawnRow`, `St1dFx308`, `St1dFxGrp`, `St1dRec328`, `Stg1dGrp328C`, `Stg1dGrp328D` renamed with the NAMEABLE map only (sites from a scoped `tools/rename.py field --dry-run` per type copy at 56f6c227be). D+ (plan 2, Stg1dGrp328D f0A=timer) joins D as plan 2 says. No PS1 byte changes.

## m7-frenb1 r1 (row 1a)

Field rename batch 1, row 1a of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 5 member(s) of `StgTmr` renamed with the NAMEABLE map only (sites from a scoped `tools/rename.py field --dry-run` per type copy at 56f6c227be). No PS1 byte changes.

## m7-frenb3 r1 (row 09)

Field rename batch 3, row 09 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 16 member(s) of `Stg02Timer`, `Stg09Grp328D`, `Stg1dGrp328E` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st1d.md`). No PS1 byte changes.

## m7-frenb4 r1 (row h1D)

Field rename batch 4, row h1D of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 22 member(s) of `St1dFx3E0`, `St1dGrpC4`, `St1dSnd64`, `St1dTail348`, `StgActTail` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1d.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSTG)

Field rename batch 4, row hSTG of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 7 member(s) of `StgBox318`, `StgBytes64`, `StgHitC4` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1d.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `StgFx` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1d.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hTAIL)

Field rename batch 4, row hTAIL of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgTail348B` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1d.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R5)

Field rename batch 4, row R5 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgBurst`, `StgBurstSub` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1d.md`). No PS1 byte changes.

## m7-frenb4 r1 (row T+)

Field rename batch 4, row T+ of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 7 member(s) of `StgTail90` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1d.md`). No PS1 byte changes.

## m7-filenames3 r1 (file names, 1.0.1)

Address-named source files of st1d renamed (user 2026-12-20, `docs/naming.md` "File names"; `tools/rename.py file`, path-only):

| Old | New | Why |
|---|---|---|
| `src/ovl/st1d/text_801033E4.c` | `src/ovl/st1d/linked_obj.c` | the linked object (Stg_obj_links_*) and the actor set-up |
| `src/ovl/st1d/text_80105FB0.c` | `src/ovl/st1d/patrol_actors.c` | actor attacks, the actor with children and the patrol variant actor (Stg_actor_patrol_*) |
| `src/ovl/st1d/text_8010A570.c` | `src/ovl/st1d/gunner_and_patrol.c` | the reaction steps, the linked part, the gunner (Stg_gunner_*), the object with children and the alternate patrol actor |
| `src/ovl/st1d/text_8010F180.c` | `src/ovl/st1d/enemy_shots.c` | the alternate reaction steps, the sprite drop and the enemy shot (Stg_enemy_shot_*) |
| `src/ovl/st1d/text_801108AC.c` | `src/ovl/st1d/key_door.c` | the watch, the key door (Subcity_*key_door*), sprite effects and the stage animation |
| `src/ovl/st1d/text_80112BB0.c` | `src/ovl/st1d/street_messages.c` | the street messages and the key count (Subcity_step_street_messages, Subcity_step_key_count) |
| `src/ovl/st1d/text_80113238.c` | `src/ovl/st1d/interactive_object.c` | the interactive object (Stg_interactive_object_*) |

## m7-textnames1 r1 (file name, 2.0)

The first source file of st1d renamed (`docs/naming.md` "File names"; `tools/rename.py file`, path-only). A bare `text.c` in an older row of this
file or of `docs/naming/st1d.md` is this file:

| Old | New | Why |
|---|---|---|
| `src/ovl/st1d/text.c` | `src/ovl/st1d/stage_entry_and_path_actor.c` | the entry set-up and the path-following actor with its damage dispatch |
