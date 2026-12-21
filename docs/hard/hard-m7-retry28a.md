# m7-retry28a r1: the functriage2 first batch (swfix)

Batch one of the functriage2 census (`.team/functriage2-report.md` in the swfix tree, not committed): the FUNCTIONAL members of
families whose sibling is MATCHING, plus three near-misses. 11 functions tried, **6 MATCHING** (st03 / st06 `Stg_near_actor_init`,
st10 `func_8010D2AC`, st19 `func_8010DDB4`, st09 `Stg_obj_init_links`, st0b `func_8010DB7C`), 5 kept FUNCTIONAL (below). Figures
are `tools/diff.py` on the PS1 build with the function promoted alone.

## Misses (each keeps its FUNCTIONAL form and functest)

| unit | function | file | B | form tried | result | why it stays |
|---|---|---|---:|---|---|---|
| st13 | `func_8010EFD4` | objects_and_actors.c | 828 | the FUNCTIONAL body promoted unchanged (its `STG_SET_BYTE_PAIR_HALF` at +0x34A already in place) | MATCH | The body copies `*(StgPos *)&record->f180[0]` whole into the `StgFxTail` view at +0x360 and clears the view's `fx0.head` / `fx1.head` words over StgRec's +0x368 / +0x378 fields: the record-tail copy through a view that the 11-10 ruling keeps FUNCTIONAL until the post-1.0 per-kind record types. Its MATCHING sibling st09 `func_8010E480` holds the same copy, plus an empty `if` arm and a `goto` that keep two tests apart (found work). |
| st09 | `func_801131FC` | slam_and_throwables.c | 660 | none: compared with the MATCHING sibling st00 `func_8010F9F4` first | not built | The sibling's `s32 pad[4]` cites frame siblings in other overlays (st03 / st05), refused 11-04 and 11-07 (same file only), so it cannot be copied. The st09 body also keeps D12 identical arms. Found work: the sibling is a demotion candidate. |
| st06 | `func_8011D4AC` | flyers_and_routes.c | 628 | none: compared with the MATCHING sibling st00 `func_8010F674` first | not built | The sibling's `s32 pad[6]` cites `func_80102600`, which is in st00 but not in the sibling's file `text_8010A9C8.c` (11-07: same file only). Found work: the sibling is a demotion candidate. |
| st0b | `func_8010AE94` | effects_and_shots.c | 260 | `StgRec.f0F` retyped `s8` in `include/ovl/stgrec.h` (struct work, measured first), so the store is plain `rec->f0F = -0x10;` | `make check` FAILED: the ST0E and ST12 archives no longer build (other functions change); reverted | The plain store builds `li 0xF0` for the asm's `li -0x10` (1 line, retry25d), and the `s8` cast store is D16. The retype is not free: it changes other functions. Stays FUNCTIONAL. |
| st1d | `func_8010CDE4` | gunner_and_patrol.c | 404 | read only (remb2 R178) | not built | The honest source is the real field `f180[child_index + 1]`, an `SVECTOR`, copied into `pos`, a `StgPos`: a copy across two types that no ruling covers. The byte-offset form only matches by flipping the addition order. Stays FUNCTIONAL. |

## Found work (MATCHING siblings that hold forms refused since)

- st10 `func_801085DC` (MATCHING; the 256 B family's only C member, 8 FUNCTIONAL copies: st03 `func_8010E5C8`, st05 `func_80116668`,
  st06 `func_80115BAC`, st08 `func_80107C70`, st0a `func_8010B938`, st0c `func_801088B8`, st12 `func_80105308`, st1b `func_80107334`):
  `*(StgPos *)((u8 *)obj + 0x364) = obj->pos;` is the whole `StgPos` copy to +0x364 through a view, refused 11-10. A demotion candidate.
- st0d `func_80102068` (sibling of st17 `func_80108A28`): `init = (StgInitA *)((u8 *)obj + 0x4E0)`, a raw `u8 *` + K pointer
  passed to two calls whose parameters are `void *` (d7study1 P7). The 11-08 two-call rule needs a real type passed uncast.
- st00 `func_8010F674` and st00 `func_8010F9F4`: frame pads that cite siblings outside their own file (above).
- st09 `func_8010E480`: the `StgPos` copy into a view and the empty-arm `goto` (above).
- st09 `func_8010BED8` (sibling of st1d `func_8010E278`) and st0e `func_80100B38` (sibling of st14 `func_8010E03C`): devicelint
  `--tree` reports `[D7 early-address]` in both.
- st00 `func_80106B10` and the other MATCHING F270 copies (siblings of st1d `func_80113238`) keep the `next` carry temp
  (ctstudy1 S3), which the 11-11 Carry Q2 covers only for a may-alias pair with no temp-free order.
