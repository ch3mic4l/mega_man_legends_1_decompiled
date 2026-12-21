# Rule [M43] and its first use, m7-of3arg1 r1

User ruling OF3-Q1 (a), 2026-12-02 22:4x (asked in m7-opusform3, `hard-m7-opusform3.md`): an unused trailing parameter is an admitted
MATCHING form under the four conditions of [M43] (`docs/lane-rules-promotion.md`).

| Row, function, unit | Before | After | Conditions |
|---|---|---|---|
| F223 `St1a_actor_init_with_owner`, st1a | FUNCTIONAL, 1 line | MATCHING | passes its own parameter `owner`; its asm moves a1 to s1 in the jal's delay slot, so a1 still holds the incoming owner at the call |
| F1 `St1a_init_actor_owner_states`, st1a | FAKEMATCH (do-while boundary) | MATCHING, device removed | passes its own parameter `owner`, the incoming a1 at the call |
| `St1a_init_record_eighth_scale`, st1a (callee) | MATCHING, one parameter | MATCHING, `(StgRec *record, void *owner)` | never reads a1 (sets it to 0 for `func_8002F9C4` first); one prototype in `include/ovl/st1a_decls.h`; the comment above it names the evidence |

## Follow-up candidates (not applied: the brief limits [M43] to these two)

Rows whose logs name an argument the callee ignores; each needs its own check of the four conditions.

- st06 `St06_test_heading_ray_hit` (`hard-m7-sweep100.md`): unprototyped because two callers pass an ignored second argument
  (`src/ovl/st06/flyers_and_routes.c`); a real prototype with an unused second parameter may now fit, if each caller passes a named value
  its asm holds in a1.
- st02 `Stg_init_sequence_actor_cd` (`hard-m7-retry25d.md`): matches only with a third argument (a2 = 0) to `func_8002F9C4`; a constant
  is not a caller's named value (condition 2), and the callee is shared main code, so [M43] most likely does not fit; listed for a look.
- st03 `func_80100BF8` (`hard-m7-solsw4.md`, `hard-m7-stagesingle1.md`): an argument (0) to a callee that takes none, refused 11-02;
  same doubt as above (a constant, not a named value).
