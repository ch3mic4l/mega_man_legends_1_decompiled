# m7-retry8a: lane 3 stage FUNCTIONAL retries under the 11-01..11-03 rulings

Lane 3, task m7-retry8a r1, base `446b4e03f`. Pool: the FUNCTIONALs in st09 `ground_objects.c`, st14 `stage_objects.c`,
st00 `text_80111718.c`, st1a `ground_actors.c`/`quad_actors_shutters.c`/`effects.c`, st09 `tile_triggers_and_shootables.c` and st1d
`key_door.c`/`interactive_object.c` (no other lane changes these files). Each function was checked against its logged device to see
whether a ruling from 2026-11-01..03 now allows the form. Forms already logged elsewhere are named, not measured again.

## Now MATCHING

| Function | Ruling | Note |
| --- | --- | --- |
| st1d `Stg_anim_palette_step` | 11-01 independent store order | The one-store form of st00's MATCHING copy. Busy copies, listed and not ported: st03 `func_801134F4`, st05 `func_8012D61C`, and the st08, st0b and st17 copies. |
| st00 `func_80112E80` | 11-02 frame gap: a slot that one sibling shares | The unused res/mul slots are the same offsets in the asm frame of sibling `func_80112D14` (0x80 bytes). Earlier logs said "no sibling". |
| st00 `func_80112F70` | 11-02 frame gap: a slot that one sibling shares | The same sibling, `func_80112D14`, covers it. Its functest was dropped. |
| st14 `func_8010335C` | 11-01 independent store order | The stores f08, f40, f0D, f09, f0E have no read or call between them, so only the D10 comment was dropped. The plain ascending order was 6 lines off (devsweep2). Busy copies in st0e/st13 can follow the same ruling. |

## Retried, still FUNCTIONAL

| Function | Why it stays |
| --- | --- |
| st00 `func_801164A8` | Frame 0x50 with `s32 pad[8]` at sp+0x20..0x3F. A scan of every built st00 object found no single sibling that addresses those offsets: only `func_8011917C` (frame 0x48) touches 0x10 and 0x20. A union of siblings is refused (11-02). This confirms devsweep2. |
| st14 `func_80103B10` | `u32 *timer = &rec->f2C` reads one field twice. That counts as one use (11-02, leftover1), so it is still D7. The direct form was 12 lines off (devsweep2). The st13 copy `func_80107640` (busy file) has the same device, so there is no honest form to port. |
| st00 `func_80111718` | The -1 is parked in a local (D4). The 11-02 stagebig1 amendment extends the named-const ruling to code with no loop, so the form was measured (m7-retry8-r1fix): `const s32 none = -1;` is 43 lines off, 244 vs 248 B, the same as the plain constants (cc1 folds a `const` local into each store); the non-const local matches but devicelint flags it (D4, 1 finding). The 11-01 fallback (a comment in place of `const`) is not taken: the original holds -1 in `$a0` across loads and stores but no later test, which the 11-02 wording names. Blocker: only the non-const local matches. |
| st09 `func_8010F8E8`, st1a `func_8010FB10` (+ st13 `func_8011043C`, busy) | The early table load `lim` before `func_80031F84` is a plain load and is allowed now (11-03 retry9a). What still blocks is the early `ext = rec + 0x348` pointer: address arithmetic held across the call, used on one field (+0xC) in three statements, so D7 (11-02: the same field twice is still one use; 11-03: early address arithmetic stays refused). The original keeps it in `$s3` from the prologue. Measured (m7-retry8-r1fix), table load early and `rec->f354` in place of `ext`: 18 lines off, 372 vs 384 B (score 474) in both copies. The comma condition and the D10 comments remain too. Figures: hard-m7-retry1a. |
| st1a `func_8010CBD4` | The mode is read early; the only match is the st1d carry temp, refused 11-02. Figures: hard-m7-retry1a. |
| st09 `func_8010A13C` | A member of the `func_8010CBD4` family. Its match uses a register-steering local plus a store order. The plain packed-delay form was 41 lines off, 1040 vs 1080 B (devsweep2). The store order alone is allowed (11-01); the steering local is not covered by any ruling. |
| st09 `func_8010BED8` | A raw `u8 *` pointer to one field with a single use. 11-02 says it stays D7: there is no second field and no typed pass. |
| st00 `func_801129D4` | Retried seven statement orders. The best plain form (the source order, or with f40 before f0D) is 6 lines off (score 80): the only remaining difference is that the `lbu` of f08 is scheduled before the z table load. Matching it needs f08 read early and carried across the init stores (a carry temp, refused 11-02). The permuter's best was score 30 (smallasm1/stagesingle1). |

## Surveyed, not retried (no new ruling covers the logged device)

| Function | Logged device | Where logged |
| --- | --- | --- |
| st09 `func_8010DB84`, st1a `func_8010DDAC`, st14 `func_8010BCD8`; st09 `func_8010D6EC` (`sub` is only passed to func_8003648C); st09 `func_8010E94C`, st1a `func_8010EB74`; st00 `func_80114170`, st09 `func_80118DC0` (inlined: 16 lines off, 500 vs 512 B); st14 `func_801023E4` (inlined: 29 lines off, 808 vs 820 B) | A D7 pointer with a single use (it only survives a call, or is used once) | stageasm42/52, devsweep2, stagesingle4 |
| st1d `func_80113788` (the 352 B family: st09 `func_8010A68C`, st1a `func_8010D124`, st14 `func_801087E0`, ...) | The 0-line form holds an address in a pointer that survives a call (single-use D7) | stageasm45/49/55, devsweep2 |
| st14 `func_80105578` | Only a device improves the plain form | stageasm52 |
| st09 `func_8010E248`, st1a `func_8010E470` | State-load scheduling; the 0-line form is an empty loop or `do {} while (0)` (11-03: a device) | families3/18, stageasm52 |
| st09 `func_8010A68C`, `Stg_actor_variant_init`, `Stg_actor_reaction_begin`, `Stg_actor_init`; st14 `func_80103810`, `Stg_obj_init_child` | Family devices; the 0-line members are busy-file copies or single-use D7 | stageasm45/51/53/55, stagefam1/4 |
| st14 `func_801059A8`, st1a `func_80128F2C` (864 B) | 134..177 lines off; no ruling helps | stagebig1, stageasm52 |
